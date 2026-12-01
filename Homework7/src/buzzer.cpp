#include "buzzer.h"
#include "pins.h"
#include "driver/ledc.h"
#include "esp_err.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"

static QueueHandle_t sfxQueue = nullptr;

// starts a tone on the buzzer at the specified frequency (in Hz) for the specified duration (in milliseconds)
static void playTone(uint32_t freqHz, uint32_t durationMs) {
    if (freqHz > 0) {
        ledc_set_freq(LEDC_LOW_SPEED_MODE, LEDC_TIMER_0, freqHz);
        ledc_set_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0, 512); // 50% of 10-bit (1024)
        ledc_update_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0);
    }
    vTaskDelay(pdMS_TO_TICKS(durationMs));
    ledc_set_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0, 0);
    ledc_update_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0);
}

static void buzzerTask(void *arg) {
    SoundEffect effect;
    while (true) {
        // Wait for a sound effect to be added to the queue
        if (xQueueReceive(sfxQueue, &effect, portMAX_DELAY) == pdTRUE) {
            switch (effect) {
                case SoundEffect::TICK:
                    playTone(1200, 40);
                    break;

                case SoundEffect::HIT:
                    playTone(988, 35);  // B5
                    vTaskDelay(pdMS_TO_TICKS(10));
                    playTone(1319, 70); // E6
                    break;

                case SoundEffect::MODULE_CLEAR:
                    playTone(660, 80);
                    vTaskDelay(pdMS_TO_TICKS(30));
                    playTone(880, 120);
                    break;

                case SoundEffect::PENALTY:
                    playTone(220, 140);
                    vTaskDelay(pdMS_TO_TICKS(40));
                    playTone(160, 200);
                    break;

                case SoundEffect::WIN:
                    playTone(523, 100); // C5
                    vTaskDelay(pdMS_TO_TICKS(30));
                    playTone(659, 100); // E5
                    vTaskDelay(pdMS_TO_TICKS(30));
                    playTone(784, 100); // G5
                    vTaskDelay(pdMS_TO_TICKS(30));
                    playTone(1047, 250); // C6
                    break;

                case SoundEffect::BOOM:
                    for (uint32_t f = 400; f >= 100; f -= 30) {
                        playTone(f, 35);
                    }
                    break;
            }
        }
    }
}

void buzzerInit() {
    ledc_timer_config_t timerCfg = {};
    timerCfg.speed_mode      = LEDC_LOW_SPEED_MODE;
    timerCfg.duty_resolution = LEDC_TIMER_10_BIT;
    timerCfg.timer_num       = LEDC_TIMER_0;
    timerCfg.freq_hz         = 1000;
    timerCfg.clk_cfg         = LEDC_AUTO_CLK;
    ESP_ERROR_CHECK(ledc_timer_config(&timerCfg));

    ledc_channel_config_t chCfg = {};
    chCfg.gpio_num   = PIN_BUZZER;
    chCfg.speed_mode = LEDC_LOW_SPEED_MODE;
    chCfg.channel    = LEDC_CHANNEL_0;
    chCfg.timer_sel  = LEDC_TIMER_0;
    chCfg.duty       = 0;
    chCfg.hpoint     = 0;
    ESP_ERROR_CHECK(ledc_channel_config(&chCfg));

    sfxQueue = xQueueCreate(5, sizeof(SoundEffect));
    xTaskCreate(buzzerTask, "buzzer_task", 2048, nullptr, 3, nullptr);
}

void buzzerPlay(SoundEffect effect) {
    if (sfxQueue != nullptr) {
        // Send the sound effect to the queue for the buzzer task to process
        xQueueSend(sfxQueue, &effect, 0);
    }
}