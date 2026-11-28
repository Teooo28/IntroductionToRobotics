#include "button.h"
#include "pins.h"
#include "driver/gpio.h"
#include "esp_err.h"
#include "esp_timer.h"

static bool lastStableState = true;  // true = not pressed (pull-up)
static bool lastRawState    = true;
static int64_t lastChangeUs = 0;

static constexpr int64_t DEBOUNCE_US = 50000; // 50 ms

void buttonInit() {
    gpio_config_t cfg = {};
    cfg.pin_bit_mask = (1ULL << PIN_BUTTON);
    cfg.mode         = GPIO_MODE_INPUT;
    cfg.pull_up_en   = GPIO_PULLUP_ENABLE;
    cfg.pull_down_en = GPIO_PULLDOWN_DISABLE;
    ESP_ERROR_CHECK(gpio_config(&cfg));
}

bool buttonWasPressed() {
    bool raw = (gpio_get_level(PIN_BUTTON) == 1);
    int64_t now = esp_timer_get_time();

    if (raw != lastRawState) {
        lastRawState = raw;
        lastChangeUs = now;
    }

    if ((now - lastChangeUs) >= DEBOUNCE_US && raw != lastStableState) {
        lastStableState = raw;
        if (!lastStableState) { // 1 -> 0 = button pressed
            return true;
        }
    }
    return false;
}