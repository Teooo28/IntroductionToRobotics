#include "lcd.h"
#include "buzzer.h"
#include "rgb.h"
#include "wires.h"
#include "button.h"
#include "ultrasonic.h"
#include "ldr.h"
#include "mpu6050.h"
#include "game.h"
#include "storage.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

extern "C" void app_main(void) {
    lcdInit();
    buzzerInit();
    buttonInit();
    ultrasonicInit();
    ldrInit();
    mpuInit();
    rgbInit();
    wiresInit();
    storageInit();

    gameInit();

    while (true) {
        gameUpdate();
        vTaskDelay(pdMS_TO_TICKS(30));
    }
}