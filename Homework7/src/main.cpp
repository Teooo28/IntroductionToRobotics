#include <cstdio>
#include "lcd.h"
#include "mpu6050.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

static const char *TAG = "TEST_MPU";

extern "C" void app_main(void) {
    lcdInit();
    mpuInit();

    lcdClear();

    char line1[17];
    char line2[17];
    while (true) {
        float ax = mpuGetAccelX();
        float ay = mpuGetAccelY();
        TiltDir dir = mpuGetTiltDir();

        const char *dirStr = (dir == TiltDir::LEFT) ? "LEFT  "
                           : (dir == TiltDir::RIGHT) ? "RIGHT "
                           : "CENTER";

        snprintf(line1, sizeof(line1), "X:%+.2f Y:%+.2f ", ax, ay);
        snprintf(line2, sizeof(line2), "Tilt: %s    ", dirStr);

        lcdSetCursor(0, 0);
        lcdPrint(line1);
        lcdSetCursor(0, 1);
        lcdPrint(line2);

        ESP_LOGI(TAG, "X=%.2f Y=%.2f -> %s", ax, ay, dirStr);
        vTaskDelay(pdMS_TO_TICKS(100));
    }
}