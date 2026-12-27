#include "settings-store.hpp"

#include <obs-module.h>
#include <plugin-support.h>

namespace {

QString settingsPath()
{
	char *path = obs_module_config_path("chats.json");
	const QString result = QString::fromUtf8(path);
	bfree(path);
	return result;
}

} // namespace

namespace SettingsStore {

DockSettings load(std::vector<ChatConfig> &configs)
{
	return SettingsFile::load(configs, settingsPath());
}

void save(const std::vector<ChatConfig> &configs, const DockSettings &settings)
{
	if (!SettingsFile::save(configs, settings, settingsPath()))
		obs_log(LOG_WARNING, "Could not save chat settings");
}

} // namespace SettingsStore
