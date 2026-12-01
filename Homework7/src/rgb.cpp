#include "rgb.h"
#include "pins.h"
#include "driver/ledc.h"
#include "esp_err.h"

// Set to true only if your RGB LED has common anode connected to 3.3V
static constexpr bool RGB_COMMON_ANODE = false;

static constexpr ledc_mode_t      RGB_SPEED_MODE = LEDC_LOW_SPEED_MODE;
static constexpr ledc_timer_t     RGB_TIMER      = LEDC_TIMER_1;
static constexpr ledc_channel_t   CH_R           = LEDC_CHANNEL_1;
static constexpr ledc_channel_t   CH_G           = LEDC_CHANNEL_2;
static constexpr ledc_channel_t   CH_B           = LEDC_CHANNEL_3;

static void configChannel(int gpio, ledc_channel_t channel) {
    ledc_channel_config_t ch = {};
    ch.gpio_num   = gpio;
    ch.speed_mode = RGB_SPEED_MODE;
    ch.channel    = channel;
    ch.intr_type  = LEDC_INTR_DISABLE;
    ch.timer_sel  = RGB_TIMER;
    ch.duty       = RGB_COMMON_ANODE ? 255 : 0;
    ch.hpoint     = 0;
    ESP_ERROR_CHECK(ledc_channel_config(&ch));
}

void rgbInit() {
    ledc_timer_config_t timer = {};
    timer.speed_mode      = RGB_SPEED_MODE;
    timer.duty_resolution = LEDC_TIMER_8_BIT;
    timer.timer_num       = RGB_TIMER;
    timer.freq_hz         = 5000;
    timer.clk_cfg         = LEDC_AUTO_CLK;
    ESP_ERROR_CHECK(ledc_timer_config(&timer));

    configChannel(PIN_RGB_R, CH_R);
    configChannel(PIN_RGB_G, CH_G);
    configChannel(PIN_RGB_B, CH_B);
    rgbOff();
}

void rgbSetColor(uint8_t r, uint8_t g, uint8_t b) {
    uint32_t dutyR = RGB_COMMON_ANODE ? (255 - r) : r;
    uint32_t dutyG = RGB_COMMON_ANODE ? (255 - g) : g;
    uint32_t dutyB = RGB_COMMON_ANODE ? (255 - b) : b;

    ledc_set_duty(RGB_SPEED_MODE, CH_R, dutyR);
    ledc_update_duty(RGB_SPEED_MODE, CH_R);

    ledc_set_duty(RGB_SPEED_MODE, CH_G, dutyG);
    ledc_update_duty(RGB_SPEED_MODE, CH_G);

    ledc_set_duty(RGB_SPEED_MODE, CH_B, dutyB);
    ledc_update_duty(RGB_SPEED_MODE, CH_B);
}

void rgbOff() {
    rgbSetColor(0, 0, 0);
}