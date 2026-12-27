#pragma once

#include <QString>
#include <vector>

#include "chat-platforms.hpp"

// Reading and writing chats.json, free of OBS so it can be tested; SettingsStore gives it OBS's path and log.
namespace SettingsFile {

struct DockSettings {
	QString activeId;
	// "tabs", "stacked" or "side".
	QString layout = QStringLiteral("tabs");
};

bool isLayout(const QString &layout);

// Fills in what is saved and puts the configs in the saved order.
DockSettings load(std::vector<ChatConfig> &configs, const QString &path);
// False when the file could not be written.
bool save(const std::vector<ChatConfig> &configs, const DockSettings &settings, const QString &path);

} // namespace SettingsFile
