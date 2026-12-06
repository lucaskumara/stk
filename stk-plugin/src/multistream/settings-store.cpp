#include "settings-store.hpp"

#include <QJsonArray>
#include <QJsonObject>

#include <obs-module.h>
#include <plugin-support.h>

#include "core/json-file.hpp"
#include "core/secret-store.hpp"

namespace {

constexpr const char *FILE_NAME = "destinations.json";
constexpr int MAX_FIELD_LENGTH = 2048;

QString clipped(QString text)
{
	text.truncate(MAX_FIELD_LENGTH);
	return text;
}

} // namespace

namespace MultistreamSettings {

void load(std::vector<DestinationConfig> &configs)
{
	// Entries are saved in the user's order; matching configs move to the front in that order.
	std::vector<DestinationConfig> ordered;
	const QJsonArray saved = JsonFile::read(FILE_NAME).value("destinations").toArray();
	for (const QJsonValue &value : saved) {
		const QJsonObject entry = value.toObject();
		for (auto it = configs.begin(); it != configs.end(); ++it) {
			DestinationConfig &config = *it;
			if (config.id != entry.value("id").toString())
				continue;

			config.enabled = entry.value("enabled").toBool();
			config.locked = entry.value("locked").toBool();
			config.serverUrl = clipped(entry.value("serverUrl").toString());
			if (!SecretStore::unprotect(clipped(entry.value("streamKey").toString()), config.streamKey,
						    SecretStore::STREAM_KEY))
				obs_log(LOG_WARNING, "Could not decrypt the saved %s stream key; please enter it again",
					qUtf8Printable(config.id));
			ordered.push_back(std::move(config));
			configs.erase(it);
			break;
		}
	}
	ordered.insert(ordered.end(), configs.begin(), configs.end());
	configs = std::move(ordered);
}

void save(const std::vector<DestinationConfig> &configs)
{
	QJsonArray destinations;
	for (const DestinationConfig &config : configs) {
		const QString protectedKey = SecretStore::protect(config.streamKey, SecretStore::STREAM_KEY);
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
	JsonFile::write(FILE_NAME, QJsonObject{{"destinations", destinations}}, "the Multistream settings");
}

} // namespace MultistreamSettings
