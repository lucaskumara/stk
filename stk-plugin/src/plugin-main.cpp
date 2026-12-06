#include <obs-module.h>
#include <obs-frontend-api.h>
#include <plugin-support.h>

#include <curl/curl.h>

#include "chat/chat-dock.hpp"
#include "manager/manager-dock.hpp"
#include "multistream/multistream-dock.hpp"

OBS_DECLARE_MODULE()

namespace {

// The ids are the ones the separate plugins used, so OBS puts each dock back where the user had it.
void addDock(const char *id, const char *title, QWidget *dock)
{
	// OBS takes ownership of the widget and manages its dock chrome and layout. When it refuses (the id is
	// taken), the widget must go: a hidden Multistream dock would still start extra streams.
	if (!obs_frontend_add_dock_by_id(id, title, dock))
		delete dock;
}

} // namespace

bool obs_module_load(void)
{
	// Reference-counted, so this is safe alongside OBS's own use of curl.
	curl_global_init(CURL_GLOBAL_DEFAULT);
	obs_log(LOG_INFO, "plugin loaded successfully (version %s)", PLUGIN_VERSION);
	return true;
}

void obs_module_post_load(void)
{
	addDock("stk-multistream-dock", "STK Multistream", new MultistreamDock());
	addDock("stk-chat-dock", "STK Chat", new ChatDock());
	addDock("stk-stream-manager-dock", "STK Stream Manager", new ManagerDock());
}

void obs_module_unload(void)
{
	curl_global_cleanup();
}
