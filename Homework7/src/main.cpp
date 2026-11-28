#include <cstdio>
#include "lcd.h"
#include "ldr.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

static const char *TAG = "TEST_LDR";

extern "C" void app_main(void) {
    lcdInit();
    ldrInit(); 

    lcdClear();
    lcdSetCursor(0, 0);
    lcdPrint("LDR Test:");

    char line[17];
    while (true) {
        int raw = ldrReadRaw();
        bool covered = ldrIsCovered();

        snprintf(line, sizeof(line), "%4d  %s", raw, covered ? "COVERED  " : "LIGHT    ");
        lcdSetCursor(0, 1);
        lcdPrint(line);

        ESP_LOGI(TAG, "Raw: %d | %s", raw, covered ? "COVERED" : "LIGHT");
        vTaskDelay(pdMS_TO_TICKS(100));
    }
}