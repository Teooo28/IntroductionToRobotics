#include <cstdio>
#include "lcd.h"
#include "ultrasonic.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

static const char *TAG = "TEST_HC_SR04";

extern "C" void app_main(void) {
    lcdInit();
    ultrasonicInit();

    lcdClear();
    lcdSetCursor(0, 0);
    lcdPrint("HC-SR04 Test:");

    char line[17];
    while (true) {
        float dist = ultrasonicGetDistanceCm();
        if (dist > 0.0f) {
            snprintf(line, sizeof(line), "Dist: %5.1f cm  ", dist);
            ESP_LOGI(TAG, "Distance: %.1f cm", dist);
        } else {
            snprintf(line, sizeof(line), "No valid echo   ");
            ESP_LOGW(TAG, "No valid echo");
        }

        lcdSetCursor(0, 1);
        lcdPrint(line);
        vTaskDelay(pdMS_TO_TICKS(100));
    }
}