#include "lcd.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

static const char *TAG = "MAIN";

// Frame 1: bomb with a spark
static const uint8_t BOMB_FRAME_1[8] = {
    0b00101,
    0b00010,
    0b00100,
    0b01110,
    0b11111,
    0b11111,
    0b01110,
    0b00000
};

// Frame 2: bomb with a slightly different spark
static const uint8_t BOMB_FRAME_2[8] = {
    0b00010,
    0b00101,
    0b00100,
    0b01110,
    0b11111,
    0b11111,
    0b01110,
    0b00000
};

extern "C" void app_main(void) {
    ESP_LOGI(TAG, "Initializing LCD...");
    lcdInit();

    lcdCreateChar(0, BOMB_FRAME_1);
    lcdCreateChar(1, BOMB_FRAME_2);

    lcdClear();
    lcdSetCursor(2, 0);
    lcdPrint("BOMB DEFUSAL");
    lcdSetCursor(1, 1);
    lcdPrint("Press to Start");

    uint8_t frame = 0;
    while (true) {
        lcdSetCursor(0, 0);
        lcdWriteChar(frame);
        lcdSetCursor(15, 0);
        lcdWriteChar(frame);

        frame = 1 - frame;
        vTaskDelay(pdMS_TO_TICKS(300));
    }
}