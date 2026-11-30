#include "ldr.h"
#include "pins.h"
#include "esp_adc/adc_oneshot.h"
#include "esp_err.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

static const char *TAG = "LDR";

static adc_oneshot_unit_handle_t adcHandle = nullptr;
static float ambientLevel = 2500.0f; // Default value, will be calibrated at runtime
static bool coveredState = false;

void ldrInit() {
    adc_oneshot_unit_init_cfg_t unitCfg = {};
    unitCfg.unit_id = ADC_UNIT_1;
    ESP_ERROR_CHECK(adc_oneshot_new_unit(&unitCfg, &adcHandle));

    adc_oneshot_chan_cfg_t chanCfg = {};
    chanCfg.bitwidth = ADC_BITWIDTH_12;
    chanCfg.atten    = ADC_ATTEN_DB_12;
    ESP_ERROR_CHECK(adc_oneshot_config_channel(adcHandle, LDR_ADC_CHANNEL, &chanCfg));

    ldrCalibrateAmbient();
}

int ldrReadRaw() {
    int raw = 0;
    ESP_ERROR_CHECK(adc_oneshot_read(adcHandle, LDR_ADC_CHANNEL, &raw));
    return raw;
}

void ldrCalibrateAmbient() {
    long sum = 0;
    constexpr int SAMPLES = 10;
    for (int i = 0; i < SAMPLES; i++) {
        sum += ldrReadRaw();
        vTaskDelay(pdMS_TO_TICKS(10));
    }
    ambientLevel = static_cast<float>(sum) / SAMPLES;
    ESP_LOGI(TAG, "Ambient light calibrated: %.0f", ambientLevel);
}

// Converts a raw ADC value into the LDR resistance expressed in units of the fixed
// divider resistor (10k). Derived from the voltage divider: R_ldr = R_fixed * (4095 - raw) / raw
static float toX(float raw) {
    if (raw < 1.0f)    raw = 1.0f;
    if (raw > 4090.0f) raw = 4090.0f;
    return (4095.0f - raw) / raw;
}

// Thresholds on the ratio between the current LDR resistance and the ambient LDR resistance.
// Resistance reacts to light changes the same way in bright and dark rooms, so one ratio works everywhere.
constexpr float COVER_RATIO   = 1.8f; // enters COVERED when R_ldr > 1.8x ambient R_ldr
constexpr float UNCOVER_RATIO = 1.4f; // exits COVERED when R_ldr < 1.4x ambient R_ldr (hysteresis)

bool ldrIsCovered() {
    int val = ldrReadRaw();

    if (!coveredState) {
        ambientLevel += 0.02f * (val - ambientLevel); // Slow exponential moving average for ambient light
    }

    float x     = toX(static_cast<float>(val));
    float xAmb  = toX(ambientLevel);
    float ratio = x / xAmb;

    if (!coveredState && ratio > COVER_RATIO) {
        coveredState = true;
    } else if (coveredState && ratio < UNCOVER_RATIO) {
        coveredState = false;
    }

    return coveredState;
}
