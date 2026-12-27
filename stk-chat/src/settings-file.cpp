#include "settings-file.hpp"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>

#include <algorithm>

namespace {

// The real file is a few hundred bytes; anything much bigger is not ours.
constexpr qint64 MAX_FILE_BYTES = 64 * 1024;

} // namespace

namespace SettingsFile {

bool isLayout(const QString &layout)
{
	return layout == QLatin1String("tabs") || layout == QLatin1String("stacked") || layout == QLatin1String("side");
}

DockSettings load(std::vector<ChatConfig> &configs, const QString &path)
{
	DockSettings settings;
	QFile file(path);
	if (!file.exists() || file.size() > MAX_FILE_BYTES || !file.open(QIODevice::ReadOnly))
		return settings;

	const QJsonObject root = QJsonDocument::fromJson(file.readAll()).object();
	std::vector<ChatConfig> ordered;
	for (const QJsonValue &value : root.value("chats").toArray()) {
		const QJsonObject entry = value.toObject();
		const QString id = entry.value("id").toString();
		const auto it = std::find_if(configs.begin(), configs.end(), [&](const ChatConfig &c) { return c.id == id; });
		if (it == configs.end())
			continue;
		// Re-checked like anything typed in, so a hand-edited file can't load a bad channel.
		QString problem;
		const QString channel = Channels::normalise(it->id, entry.value("channel").toString(), problem);
		it->channel = problem.isEmpty() ? channel : QString();
		it->enabled = it->isConfigured() && entry.value("enabled").toBool();
		it->locked = entry.value("locked").toBool();
		ordered.push_back(*it);
		configs.erase(it);
	}
	// Anything the file didn't mention keeps its default place at the end.
	ordered.insert(ordered.end(), configs.begin(), configs.end());
	configs = std::move(ordered);
	settings.activeId = root.value("active").toString();
	const QString layout = root.value("layout").toString();
	if (isLayout(layout))
		settings.layout = layout;
	return settings;
}

bool save(const std::vector<ChatConfig> &configs, const DockSettings &settings, const QString &path)
{
	QJsonArray chats;
	for (const ChatConfig &config : configs)
		chats.append(QJsonObject{{"id", config.id},
					 {"channel", config.channel},
					 {"enabled", config.enabled},
					 {"locked", config.locked}});

	QDir().mkpath(QFileInfo(path).absolutePath());
	QSaveFile file(path);
	if (!file.open(QIODevice::WriteOnly))
		return false;
	file.write(
		QJsonDocument(QJsonObject{{"chats", chats}, {"active", settings.activeId}, {"layout", settings.layout}})
			.toJson());
	return file.commit();
}

} // namespace SettingsFile
