#pragma once

#include <vector>

#include "destination-config.hpp"

// destinations.json: the user's order, each destination's switch and lock, Kick's server, and the stream
// keys, encrypted with SecretStore.
namespace MultistreamSettings {

// Fills in the saved fields of the configs whose id matches a saved entry, and puts the configs in the
// saved order (any not in the file follow the saved ones).
void load(std::vector<DestinationConfig> &configs);
void save(const std::vector<DestinationConfig> &configs);

} // namespace MultistreamSettings
