#include "lcd.h"
#include "buzzer.h"
#include "button.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

static const char *TAG = "TEST_STEP2";

static const SoundEffect EFFECTS[] = {
    SoundEffect::TICK,
    SoundEffect::MODULE_CLEAR,
    SoundEffect::PENALTY,
    SoundEffect::WIN,
    SoundEffect::BOOM
};

static const char *EFFECT_NAMES[] = {
    "SFX: TICK       ",
    "SFX: MODULE CLEAR  ",
    "SFX: PENALTY    ",
    "SFX: WIN        ",
    "SFX: BOOM       "
};

extern "C" void app_main(void) {
    lcdInit();
    buzzerInit();
    buttonInit();

    lcdClear();
    lcdSetCursor(0, 0);
    lcdPrint("Press Button:");
    lcdSetCursor(0, 1);
    lcdPrint("Ready...");

    int idx = 0;
    while (true) {
        if (buttonWasPressed()) {
            ESP_LOGI(TAG, "Playing %s", EFFECT_NAMES[idx]);
            lcdSetCursor(0, 1);
            lcdPrint(EFFECT_NAMES[idx]);
            buzzerPlay(EFFECTS[idx]);

            idx = (idx + 1) % 5;
        }
        vTaskDelay(pdMS_TO_TICKS(10));
    }
}