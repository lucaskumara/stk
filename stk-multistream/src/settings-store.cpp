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

#include "secret-store.hpp"

namespace {

// The real file is a few hundred bytes; anything much bigger is not ours.
constexpr qint64 MAX_FILE_BYTES = 64 * 1024;
constexpr int MAX_FIELD_LENGTH = 2048;

QString settingsPath()
{
	char *path = obs_module_config_path("destinations.json");
	const QString result = QString::fromUtf8(path);
	bfree(path);
	return result;
}

QString clipped(QString text)
{
	text.truncate(MAX_FIELD_LENGTH);
	return text;
}

} // namespace

namespace SettingsStore {

bool load(std::vector<DestinationConfig> &configs)
{
	QFile file(settingsPath());
	if (!file.exists() || file.size() > MAX_FILE_BYTES || !file.open(QIODevice::ReadOnly))
		return false;

	bool needsResave = false;
	// Entries are saved in the user's order; matching configs move to the front in that order.
	std::vector<DestinationConfig> ordered;
	const QJsonArray saved = QJsonDocument::fromJson(file.readAll()).object().value("destinations").toArray();
	for (const QJsonValue &value : saved) {
		const QJsonObject entry = value.toObject();
		for (auto it = configs.begin(); it != configs.end(); ++it) {
			DestinationConfig &config = *it;
			if (config.id != entry.value("id").toString())
				continue;

			config.enabled = entry.value("enabled").toBool();
			config.locked = entry.value("locked").toBool();
			config.serverUrl = clipped(entry.value("serverUrl").toString());

			QString key;
			switch (SecretStore::unprotect(clipped(entry.value("streamKey").toString()), key)) {
			case SecretStore::Result::Ok:
				break;
			case SecretStore::Result::Legacy:
				needsResave = SecretStore::isEncrypted();
				break;
			case SecretStore::Result::Failed:
				obs_log(LOG_WARNING, "Could not decrypt the saved %s stream key; please enter it again",
					qUtf8Printable(config.id));
				key.clear();
				break;
			}
			config.streamKey = key;
			ordered.push_back(std::move(config));
			configs.erase(it);
			break;
		}
	}
	ordered.insert(ordered.end(), configs.begin(), configs.end());
	configs = std::move(ordered);
	return needsResave;
}

void save(const std::vector<DestinationConfig> &configs)
{
	QJsonArray destinations;
	for (const DestinationConfig &config : configs) {
		const QString protectedKey = SecretStore::protect(config.streamKey);
		if (protectedKey.isEmpty() && !config.streamKey.isEmpty())
			obs_log(LOG_WARNING, "Could not protect the %s stream key, so it was not saved",
				qUtf8Printable(config.id));

		destinations.append(QJsonObject{
			{"id", config.id},
			{"enabled", config.enabled},
			{"locked", config.locked},
			{"serverUrl", config.serverUrl},
			{"streamKey", protectedKey},
		});
	}

	const QString path = settingsPath();
	QDir().mkpath(QFileInfo(path).absolutePath());

	QSaveFile file(path);
	if (!file.open(QIODevice::WriteOnly)) {
		obs_log(LOG_WARNING, "Could not write the settings file");
		return;
	}
	// Owner-only before any content is written. Only after open() is there a file to restrict: called
	// earlier it does nothing.
	file.setPermissions(QFile::ReadOwner | QFile::WriteOwner);
	file.write(QJsonDocument(QJsonObject{{"destinations", destinations}}).toJson(QJsonDocument::Compact));
	if (!file.commit())
		obs_log(LOG_WARNING, "Could not save the settings file");
}

} // namespace SettingsStore
