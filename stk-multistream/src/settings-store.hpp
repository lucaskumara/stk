#pragma once

#include <vector>

#include "destination-config.hpp"

namespace SettingsStore {

// Fills in the saved fields of the configs whose id matches a saved entry, and puts the configs in the
// saved order (any not in the file follow the saved ones).
// Returns true if the file should be saved again, e.g. to encrypt a key stored by an older version.
bool load(std::vector<DestinationConfig> &configs);
void save(const std::vector<DestinationConfig> &configs);

} // namespace SettingsStore
