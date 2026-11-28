#include "lcd.h"
#include "pins.h"
#include "driver/gpio.h"
#include "esp_err.h"
#include "esp_rom_sys.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

static constexpr gpio_num_t LCD_DATA[4] = {
    PIN_LCD_D4, PIN_LCD_D5, PIN_LCD_D6, PIN_LCD_D7
};

static void lcdWriteNibble(uint8_t value) {
    for (int i = 0; i < 4; i++) {
        gpio_set_level(LCD_DATA[i], (value >> i) & 1);
    }
    esp_rom_delay_us(1);
    gpio_set_level(PIN_LCD_E, 1);
    esp_rom_delay_us(2);
    gpio_set_level(PIN_LCD_E, 0);
    esp_rom_delay_us(1);
}

static void lcdWriteByte(uint8_t value, bool isData) {
    gpio_set_level(PIN_LCD_RS, isData ? 1 : 0);
    lcdWriteNibble(value >> 4);
    lcdWriteNibble(value & 0x0F);
    esp_rom_delay_us(50);
}

static void lcdCommand(uint8_t cmd) {
    lcdWriteByte(cmd, false);
    if (cmd == 0x01 || cmd == 0x02) {
        esp_rom_delay_us(2000);
    }
}

void lcdWriteChar(uint8_t c) {
    lcdWriteByte(c, true);
}

void lcdClear() {
    lcdCommand(0x01);
}

void lcdSetCursor(uint8_t col, uint8_t row) {
    if (col >= 16 || row >= 2) return;
    lcdCommand((row == 0 ? 0x80 : 0xC0) + col);
}

void lcdPrint(const char *text) {
    while (*text) {
        lcdWriteChar(static_cast<uint8_t>(*text++));
    }
}

void lcdCreateChar(uint8_t slot, const uint8_t pattern[8]) {
    if (slot >= 8) return;
    lcdCommand(0x40 | (slot << 3));
    for (int i = 0; i < 8; i++) {
        lcdWriteChar(pattern[i] & 0x1F);
    }
}

void lcdInit() {
    gpio_config_t cfg = {};
    cfg.pin_bit_mask = (1ULL << PIN_LCD_RS) | (1ULL << PIN_LCD_E);
    for (gpio_num_t pin : LCD_DATA) {
        cfg.pin_bit_mask |= (1ULL << pin);
    }
    cfg.mode = GPIO_MODE_OUTPUT;
    ESP_ERROR_CHECK(gpio_config(&cfg));

    gpio_set_level(PIN_LCD_RS, 0);
    gpio_set_level(PIN_LCD_E, 0);

    vTaskDelay(pdMS_TO_TICKS(50));

    // standard LCD initialization sequence for 4-bit mode
    lcdWriteNibble(0x03);
    esp_rom_delay_us(5000);
    lcdWriteNibble(0x03);
    esp_rom_delay_us(5000);
    lcdWriteNibble(0x03);
    esp_rom_delay_us(200);
    lcdWriteNibble(0x02);

    lcdCommand(0x28); // 4-bit, 2 lines, 5x8
    lcdCommand(0x08); // Display OFF
    lcdCommand(0x01); // Clear
    lcdCommand(0x06); // Entry mode (cursor increments automatically, no display shift)
    lcdCommand(0x0C); // Display ON, cursor OFF
}