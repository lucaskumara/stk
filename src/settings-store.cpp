#include "settings-store.hpp"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>

#include <obs-module.h>
#include <plugin-support.h>

namespace {

QString settingsPath()
{
	char *path = obs_module_config_path("destinations.json");
	const QString result = QString::fromUtf8(path);
	bfree(path);
	return result;
}

} // namespace

namespace SettingsStore {

void load(std::vector<DestinationConfig> &configs)
{
	QFile file(settingsPath());
	if (!file.open(QIODevice::ReadOnly))
		return;

	const QJsonArray saved = QJsonDocument::fromJson(file.readAll()).object().value("destinations").toArray();
	for (const QJsonValue &value : saved) {
		const QJsonObject entry = value.toObject();
		for (DestinationConfig &config : configs) {
			if (config.id != entry.value("id").toString())
				continue;
			config.enabled = entry.value("enabled").toBool();
			config.customServer = entry.value("customServer").toBool();
			config.serverUrl = entry.value("serverUrl").toString();
			config.streamKey = entry.value("streamKey").toString();
		}
	}
}

void save(const std::vector<DestinationConfig> &configs)
{
	QJsonArray destinations;
	for (const DestinationConfig &config : configs) {
		destinations.append(QJsonObject{
			{"id", config.id},
			{"enabled", config.enabled},
			{"customServer", config.customServer},
			{"serverUrl", config.serverUrl},
			{"streamKey", config.streamKey},
		});
	}

	const QString path = settingsPath();
	QDir().mkpath(QFileInfo(path).absolutePath());

	QSaveFile file(path);
	if (!file.open(QIODevice::WriteOnly)) {
		obs_log(LOG_WARNING, "Could not write settings to %s", qUtf8Printable(path));
		return;
	}
	file.write(QJsonDocument(QJsonObject{{"destinations", destinations}}).toJson());
	if (!file.commit())
		obs_log(LOG_WARNING, "Could not save settings to %s", qUtf8Printable(path));
}

} // namespace SettingsStore
