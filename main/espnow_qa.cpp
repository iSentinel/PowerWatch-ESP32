#include "sdkconfig.h"

#if defined(CONFIG_POWERWATCH_ESPNOW_QA) && CONFIG_POWERWATCH_ESPNOW_QA
#include "espnow_smoke.hpp"
extern "C" bool pw_espnow_qa() {
    return powerwatch::espnow::offline_voltage_smoke();
}
#endif
