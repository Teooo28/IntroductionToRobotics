#include "ldr.h"
#include "pins.h"
#include "esp_adc/adc_oneshot.h"
#include "esp_err.h"
#include "esp_log.h"

static const char *TAG = "LDR";

static adc_oneshot_unit_handle_t adcHandle = nullptr;
static float ambientLevel = 2500.0f; // "normal" light level (raw ADC), tracked slowly while uncovered
static bool coveredState = false;
static int warmupCalls = 0;          // > 0 right after a calibration: the ambient adapts faster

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
    static int lastRaw = 2000;
    int raw = 0;
    esp_err_t err = adc_oneshot_read(adcHandle, LDR_ADC_CHANNEL, &raw);
    if (err != ESP_OK) {
        // A failed read must not crash the game: reuse the last good value
        ESP_LOGW(TAG, "ADC read failed (%s), reusing the last value", esp_err_to_name(err));
        return lastRaw;
    }
    lastRaw = raw;
    return raw;
}

// Non-blocking: starts from the current reading, then the ambient adapts quickly
// for ~1.2 s (warm-up) and slowly afterwards (see ldrIsCovered).
void ldrCalibrateAmbient() {
    ambientLevel = static_cast<float>(ldrReadRaw());
    coveredState = false;
    warmupCalls  = 40;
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

    // While uncovered, the ambient follows the room light (fast during warm-up, slow afterwards)
    if (!coveredState) {
        float alpha = (warmupCalls > 0) ? 0.10f : 0.02f;
        ambientLevel += alpha * (val - ambientLevel);
    }
    if (warmupCalls > 0) warmupCalls--;

    float ratio = toX(static_cast<float>(val)) / toX(ambientLevel);

    if (!coveredState && ratio > COVER_RATIO) {
        coveredState = true;
    } else if (coveredState && ratio < UNCOVER_RATIO) {
        coveredState = false;
    }

    ESP_LOGD(TAG, "raw=%d ambient=%.0f ratio=%.2f covered=%d", val, ambientLevel, ratio, coveredState);
    return coveredState;
}
