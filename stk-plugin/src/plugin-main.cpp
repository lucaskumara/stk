#include <obs-module.h>
#include <obs-frontend-api.h>
#include <plugin-support.h>

#include <QMainWindow>
#include <QMessageBox>
#include <QStringList>

#include <cstring>

#include <curl/curl.h>

#include "chat/chat-dock.hpp"
#include "core/json-file.hpp"
#include "core/migration.hpp"
#include "manager/manager-dock.hpp"
#include "multistream/multistream-dock.hpp"

OBS_DECLARE_MODULE()

namespace {

// Old STK plugins still installed beside this one, by title, to tell the user once OBS has started.
QStringList oldPluginsLoaded;

// The ids are the ones the separate plugins used, so OBS puts each dock back where the user had it.
template<class Dock> void addDock(const char *id, const char *title)
{
	for (const Migration::OldPlugin &old : Migration::OLD_PLUGINS) {
		// That plugin's own dock has this id. Showing both would mean two copies of the dock, and two
		// Multistream docks would start every extra stream twice.
		if (std::strcmp(old.dockId, id) == 0 && obs_get_module(old.name)) {
			obs_log(LOG_WARNING, "%s is installed separately; remove it to use STK's %s dock", old.title, title);
			oldPluginsLoaded.append(QString::fromUtf8(old.name));
			return;
		}
	}
	auto *dock = new Dock();
	// OBS takes ownership of the widget and manages its dock chrome and layout. When it refuses (the id is
	// taken), the widget must go: a hidden Multistream dock would still start extra streams.
	if (!obs_frontend_add_dock_by_id(id, title, dock))
		delete dock;
}

void warnAboutOldPlugins(enum obs_frontend_event event, void *)
{
	if (event != OBS_FRONTEND_EVENT_FINISHED_LOADING)
		return;
	obs_frontend_remove_event_callback(warnAboutOldPlugins, nullptr);
	QMessageBox::warning(
		static_cast<QMainWindow *>(obs_frontend_get_main_window()), QStringLiteral("STK"),
		QStringLiteral("STK now includes Multistream, Chat and Stream Manager, but the separate plugins are "
			       "still installed, so their docks are shown instead of STK's.\n\nClose OBS, delete "
			       "these folders from OBS's plugins folder, then start OBS again:\n\n%1")
			.arg(oldPluginsLoaded.join(QLatin1Char('\n'))));
}

} // namespace

bool obs_module_load(void)
{
	// Reference-counted, so this is safe alongside OBS's own use of curl.
	curl_global_init(CURL_GLOBAL_DEFAULT);
	for (const QString &file : Migration::copyOldSettings(JsonFile::path("")))
		obs_log(LOG_INFO, "Brought over settings from %s", qUtf8Printable(file));
	obs_log(LOG_INFO, "plugin loaded successfully (version %s)", PLUGIN_VERSION);
	return true;
}

void obs_module_post_load(void)
{
	addDock<MultistreamDock>("stk-multistream-dock", "STK Multistream");
	addDock<ChatDock>("stk-chat-dock", "STK Chat");
	addDock<ManagerDock>("stk-stream-manager-dock", "STK Stream Manager");
	if (!oldPluginsLoaded.isEmpty())
		obs_frontend_add_event_callback(warnAboutOldPlugins, nullptr);
}

void obs_module_unload(void)
{
	curl_global_cleanup();
}
