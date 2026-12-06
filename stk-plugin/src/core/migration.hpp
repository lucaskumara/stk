#pragma once

#include <QDir>
#include <QFile>
#include <QStringList>

// STK used to be three plugins, each with its own settings folder beside ours in OBS's plugin_config/.
// Their files keep the same names and formats here, and secrets their encryption, so bringing them
// across is a copy. Needs only Qt, so the tests can use it.
namespace Migration {

struct OldPlugin {
	// The old module name: its DLL, its settings folder and its plugins/ folder.
	const char *name;
	const char *title;
	// The dock it showed, under the same id as ours.
	const char *dockId;
	const char *files[2];
};

inline constexpr OldPlugin OLD_PLUGINS[] = {
	{"stk-multistream", "STK Multistream", "stk-multistream-dock", {"destinations.json", nullptr}},
	{"stk-chat", "STK Chat", "stk-chat-dock", {"chats.json", nullptr}},
	{"stk-stream-manager", "STK Stream Manager", "stk-stream-manager-dock", {"stream-info.json", "accounts.json"}},
};

// Copies each old plugin's settings file into `configDir` (our plugin_config/stk/) when there is none
// there yet. Copies, never moves: putting an old plugin back keeps working. Returns the old files copied.
inline QStringList copyOldSettings(const QString &configDir)
{
	QStringList copied;
	const QDir ours(configDir);
	QDir parent(ours);
	if (!parent.cdUp())
		return copied;
	for (const OldPlugin &plugin : OLD_PLUGINS) {
		for (const char *file : plugin.files) {
			if (!file)
				continue;
			const QString from = parent.filePath(QStringLiteral("%1/%2").arg(plugin.name, file));
			const QString to = ours.filePath(QString::fromUtf8(file));
			if (QFile::exists(to) || !QFile::exists(from))
				continue;
			ours.mkpath(QStringLiteral("."));
			if (QFile::copy(from, to))
				copied.append(from);
		}
	}
	return copied;
}

} // namespace Migration
