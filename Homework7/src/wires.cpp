#include "wires.h"
#include "pins.h"
#include "driver/gpio.h"
#include <cstdint>

static constexpr int WIRE_COUNT = 3;
static constexpr gpio_num_t WIRE_PINS[WIRE_COUNT] = {
    PIN_WIRE_RED,
    PIN_WIRE_GRN,
    PIN_WIRE_BLU
};

static bool    wasConnected[WIRE_COUNT]    = {true, true, true};
static uint8_t disconnectTicks[WIRE_COUNT] = {0, 0, 0};

void wiresInit() {
    gpio_config_t io = {};
    io.pin_bit_mask = (1ULL << PIN_WIRE_RED) |
                      (1ULL << PIN_WIRE_GRN) |
                      (1ULL << PIN_WIRE_BLU);
    io.mode         = GPIO_MODE_INPUT;
    io.pull_up_en   = GPIO_PULLUP_ENABLE;
    io.pull_down_en = GPIO_PULLDOWN_DISABLE;
    io.intr_type    = GPIO_INTR_DISABLE;
    gpio_config(&io);

    wiresResetTracking();
}

bool wiresIsConnected(int index) {
    if (index < 0 || index >= WIRE_COUNT) return false;
    return gpio_get_level(WIRE_PINS[index]) == 0;
}

bool wiresAllConnected() {
    for (int i = 0; i < WIRE_COUNT; i++) {
        if (!wiresIsConnected(i)) return false;
    }
    return true;
}

void wiresResetTracking() {
    for (int i = 0; i < WIRE_COUNT; i++) {
        wasConnected[i]    = wiresIsConnected(i);
        disconnectTicks[i] = 0;
    }
}

int wiresGetPulled() {
    for (int i = 0; i < WIRE_COUNT; i++) {
        bool connected = wiresIsConnected(i);
        if (connected) {
            wasConnected[i]    = true;
            disconnectTicks[i] = 0;
        } else if (wasConnected[i]) {
            disconnectTicks[i]++;
            if (disconnectTicks[i] >= 2) {
                wasConnected[i]    = false;
                disconnectTicks[i] = 0;
                return i;
            }
        }
    }
    return -1;
}