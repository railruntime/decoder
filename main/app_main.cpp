// SPDX-License-Identifier: GPL-3.0-only
#include "simulation.hpp"
#include "esp_log.h"

// Only the in-memory exercise runs. Returning leaves no application control task.
extern "C" void app_main() {
    if (railruntime::decoder::self_test()) {
        ESP_LOGI("decoder", "Simulation passed. Idle. No radio or actuator configured.");
    } else {
        ESP_LOGE("decoder", "Simulation failed. Idle.");
    }
}
