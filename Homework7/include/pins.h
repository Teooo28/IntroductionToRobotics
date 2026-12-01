#pragma once
#include "driver/gpio.h"
#include "esp_adc/adc_oneshot.h"

// LCD 16x2 (4-bit mode)
constexpr gpio_num_t PIN_LCD_RS = GPIO_NUM_23;
constexpr gpio_num_t PIN_LCD_E  = GPIO_NUM_22;
constexpr gpio_num_t PIN_LCD_D4 = GPIO_NUM_21;
constexpr gpio_num_t PIN_LCD_D5 = GPIO_NUM_19;
constexpr gpio_num_t PIN_LCD_D6 = GPIO_NUM_18;
constexpr gpio_num_t PIN_LCD_D7 = GPIO_NUM_17;

// HC-SR04 (Ultrasonic)
constexpr gpio_num_t PIN_TRIG = GPIO_NUM_14;
constexpr gpio_num_t PIN_ECHO = GPIO_NUM_27;

// MPU6050 (I2C)
constexpr gpio_num_t PIN_I2C_SDA = GPIO_NUM_25;
constexpr gpio_num_t PIN_I2C_SCL = GPIO_NUM_26;

// Photoresistor (LDR) - GPIO34 = ADC1 Channel 6
constexpr adc_channel_t LDR_ADC_CHANNEL = ADC_CHANNEL_6;

// Buzzer & Button
constexpr gpio_num_t PIN_BUZZER = GPIO_NUM_12; // strapping pin: safe here, the passive buzzer goes to GND so the pin is LOW at boot
constexpr gpio_num_t PIN_BUTTON = GPIO_NUM_33;

// RGB LED (common cathode, 220 ohm resistors)
constexpr gpio_num_t PIN_RGB_R = GPIO_NUM_16;
constexpr gpio_num_t PIN_RGB_G = GPIO_NUM_5;
constexpr gpio_num_t PIN_RGB_B = GPIO_NUM_15;

// Physical cut wires for Module 4 (connected to GND, internal pull-up)
constexpr gpio_num_t PIN_WIRE_RED = GPIO_NUM_13;
constexpr gpio_num_t PIN_WIRE_GRN = GPIO_NUM_32;
constexpr gpio_num_t PIN_WIRE_BLU = GPIO_NUM_4;