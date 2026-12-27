#pragma once

#include <vector>

#include "chat-platforms.hpp"
#include "settings-file.hpp"

// chats.json in OBS's per-module config folder: the user's order, each chat's channel, switch and lock, and
// the tab that was open and the layout. Channels are public names, so nothing here is secret.
namespace SettingsStore {

using SettingsFile::DockSettings;
using SettingsFile::isLayout;

// Fills in what is saved and puts the configs in the saved order.
DockSettings load(std::vector<ChatConfig> &configs);
void save(const std::vector<ChatConfig> &configs, const DockSettings &settings);

} // namespace SettingsStore
