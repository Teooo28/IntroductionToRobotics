#include "ldr.h"
#include "pins.h"
#include "esp_adc/adc_oneshot.h"
#include "esp_err.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

static const char *TAG = "LDR";

static adc_oneshot_unit_handle_t adcHandle = nullptr;
static int ambientLevel = 2500;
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
    ambientLevel = static_cast<int>(sum / SAMPLES);
    ESP_LOGI(TAG, "Ambient light calibrated: %d", ambientLevel);
}

bool ldrIsCovered() {
    int val = ldrReadRaw();
    // Histerezis: enters the COVERED state when the light level drops below 60% of the ambient level,
    // and exits the COVERED state when the light level rises above 72% of the ambient level.
    int darkThreshold  = static_cast<int>(ambientLevel * 0.60f);
    int lightThreshold = static_cast<int>(ambientLevel * 0.72f);

    if (!coveredState && val < darkThreshold) {
        coveredState = true;
    } else if (coveredState && val > lightThreshold) {
        coveredState = false;
    }
    return coveredState;
}