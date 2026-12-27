#pragma once
#include "probridge_config.h"
namespace ConfigUtils {
void load(BridgeConfig& config);
bool save(BridgeConfig& config);
void initUnsetPropertiesWithDefaults(BridgeConfig& config);
}
