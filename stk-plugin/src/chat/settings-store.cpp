#include "settings-store.hpp"

#include <QJsonArray>
#include <QJsonObject>

#include "core/json-file.hpp"

namespace {

constexpr const char *FILE_NAME = "chats.json";

} // namespace

namespace ChatSettings {

bool isLayout(const QString &layout)
{
	return layout == QLatin1String("tabs") || layout == QLatin1String("stacked") || layout == QLatin1String("side");
}

DockSettings load(std::vector<ChatConfig> &configs)
{
	DockSettings settings;
	const QJsonObject root = JsonFile::read(FILE_NAME);
	std::vector<ChatConfig> ordered;
	for (const QJsonValue &value : root.value("chats").toArray()) {
		const QJsonObject entry = value.toObject();
		for (auto it = configs.begin(); it != configs.end(); ++it) {
			if (it->id != entry.value("id").toString())
				continue;
			// Re-checked like anything typed in, so a hand-edited file can't load a bad channel.
			QString problem;
			const QString channel = Channels::normalise(it->id, entry.value("channel").toString(), problem);
			it->channel = problem.isEmpty() ? channel : QString();
			it->enabled = it->isConfigured() && entry.value("enabled").toBool();
			it->locked = entry.value("locked").toBool();
			ordered.push_back(*it);
			configs.erase(it);
			break;
		}
	}
	// Anything the file didn't mention keeps its default place at the end.
	ordered.insert(ordered.end(), configs.begin(), configs.end());
	configs = std::move(ordered);

	const QString active = root.value("active").toString();
	for (const ChatConfig &config : configs)
		if (config.id == active)
			settings.activeId = active;
	const QString layout = root.value("layout").toString();
	if (isLayout(layout))
		settings.layout = layout;
	return settings;
}

void save(const std::vector<ChatConfig> &configs, const DockSettings &settings)
{
	QJsonArray chats;
	for (const ChatConfig &config : configs)
		chats.append(QJsonObject{{"id", config.id},
					 {"channel", config.channel},
					 {"enabled", config.enabled},
					 {"locked", config.locked}});
	JsonFile::write(FILE_NAME,
			QJsonObject{{"chats", chats}, {"active", settings.activeId}, {"layout", settings.layout}},
			"chat settings");
}

} // namespace ChatSettings
