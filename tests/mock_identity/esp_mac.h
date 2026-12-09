#pragma once
#include "esp_err.h"
#include <cstdint>
esp_err_t esp_efuse_mac_get_default(std::uint8_t* mac);
