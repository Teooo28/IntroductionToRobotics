#include "ultrasonic.h"
#include "pins.h"
#include "driver/gpio.h"
#include "esp_err.h"
#include "esp_rom_sys.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

static constexpr int64_t ECHO_TIMEOUT_US = 30000; // 30 ms (~5 m max)
static volatile float latestDistanceCm = -1.0f;

static bool measureOnce(float &distanceCm) {
    if (gpio_get_level(PIN_ECHO) == 1) {
        return false;
    }

    // TRIG pulse: 10us HIGH
    gpio_set_level(PIN_TRIG, 0);
    esp_rom_delay_us(2);
    gpio_set_level(PIN_TRIG, 1);
    esp_rom_delay_us(10);
    gpio_set_level(PIN_TRIG, 0);

    // waits for ECHO to go HIGH, with a timeout
    int64_t start = esp_timer_get_time();
    while (gpio_get_level(PIN_ECHO) == 0) {
        if (esp_timer_get_time() - start > ECHO_TIMEOUT_US) {
            return false;
        }
    }

    // measures the duration of the ECHO pulse, with a timeout
    int64_t pulseStart = esp_timer_get_time();
    while (gpio_get_level(PIN_ECHO) == 1) {
        if (esp_timer_get_time() - pulseStart > ECHO_TIMEOUT_US) {
            return false;
        }
    }

    int64_t durationUs = esp_timer_get_time() - pulseStart;
    distanceCm = (durationUs * 0.0343f) / 2.0f;
    return (distanceCm >= 2.0f && distanceCm <= 400.0f);
}

static void ultrasonicTask(void *arg) {
    while (true) {
        float dist = -1.0f;
        if (measureOnce(dist)) {
            latestDistanceCm = dist;
        } else {
            latestDistanceCm = -1.0f;
        }
        vTaskDelay(pdMS_TO_TICKS(60));
    }
}

void ultrasonicInit() {
    gpio_config_t trigCfg = {};
    trigCfg.pin_bit_mask = (1ULL << PIN_TRIG);
    trigCfg.mode = GPIO_MODE_OUTPUT;
    ESP_ERROR_CHECK(gpio_config(&trigCfg));
    gpio_set_level(PIN_TRIG, 0);

    gpio_config_t echoCfg = {};
    echoCfg.pin_bit_mask = (1ULL << PIN_ECHO);
    echoCfg.mode = GPIO_MODE_INPUT;
    ESP_ERROR_CHECK(gpio_config(&echoCfg));

    xTaskCreate(ultrasonicTask, "ultrasonic_task", 2048, nullptr, 2, nullptr);
}

float ultrasonicGetDistanceCm() {
    return latestDistanceCm;
}