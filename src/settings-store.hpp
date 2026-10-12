#pragma once

#include <vector>

#include "destination-config.hpp"

namespace SettingsStore {

// Fills in the saved fields of the configs whose id matches a saved entry.
void load(std::vector<DestinationConfig> &configs);
void save(const std::vector<DestinationConfig> &configs);

} // namespace SettingsStore
