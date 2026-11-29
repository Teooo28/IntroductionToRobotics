#include "lcd.h"
#include "buzzer.h"
#include "button.h"
#include "ultrasonic.h"
#include "ldr.h"
#include "mpu6050.h"
#include "game.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

extern "C" void app_main(void) {
    lcdInit();
    buzzerInit();
    buttonInit();
    ultrasonicInit();
    ldrInit();
    mpuInit();

    gameInit();

    while (true) {
        gameUpdate();
        vTaskDelay(pdMS_TO_TICKS(30));
    }
}