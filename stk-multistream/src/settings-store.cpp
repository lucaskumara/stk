#include "settings-store.hpp"

#include <obs-module.h>
#include <plugin-support.h>

#include "settings-file.hpp"

namespace {

QString settingsPath()
{
	char *path = obs_module_config_path("destinations.json");
	const QString result = QString::fromUtf8(path);
	bfree(path);
	return result;
}

void warn(const QString &message)
{
	obs_log(LOG_WARNING, "%s", qUtf8Printable(message));
}

} // namespace

namespace SettingsStore {

bool load(std::vector<DestinationConfig> &configs)
{
	return SettingsFile::load(configs, settingsPath(), warn);
}

void save(const std::vector<DestinationConfig> &configs)
{
	SettingsFile::save(configs, settingsPath(), warn);
}

} // namespace SettingsStore
