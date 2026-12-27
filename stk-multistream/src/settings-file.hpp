#pragma once

#include <QString>
#include <functional>
#include <vector>

#include "destination-config.hpp"

// The settings file's reading and writing, free of OBS so it can be tested; SettingsStore gives it OBS's
// path and log.
namespace SettingsFile {

using Warn = std::function<void(const QString &)>;

// Fills in the saved fields of the configs whose id matches a saved entry, and puts the configs in the
// saved order (any not in the file follow the saved ones).
// Returns true if the file should be saved again, e.g. to encrypt a key stored by an older version.
bool load(std::vector<DestinationConfig> &configs, const QString &path, const Warn &warn);
void save(const std::vector<DestinationConfig> &configs, const QString &path, const Warn &warn);

} // namespace SettingsFile
