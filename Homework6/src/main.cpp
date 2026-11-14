#include "driver/gpio.h"
#include "esp_log.h"
#include "esp_err.h"

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

static const char *TAG = "ELEVATOR";

// Floor Buttons (Active LOW due to pull-up)
constexpr gpio_num_t BTN_FLOOR_1 = GPIO_NUM_19;
constexpr gpio_num_t BTN_FLOOR_2 = GPIO_NUM_21;
constexpr gpio_num_t BTN_FLOOR_3 = GPIO_NUM_22;

// Pending Floor Indicator LEDs
constexpr gpio_num_t LED_FLOOR_1 = GPIO_NUM_25;
constexpr gpio_num_t LED_FLOOR_2 = GPIO_NUM_26;
constexpr gpio_num_t LED_FLOOR_3 = GPIO_NUM_27;

// Elevator Movement Indicator
constexpr gpio_num_t LED_MOVING = GPIO_NUM_23;

// 7-Segment Display Pins
constexpr gpio_num_t SEG_A = GPIO_NUM_32;
constexpr gpio_num_t SEG_B = GPIO_NUM_33;
constexpr gpio_num_t SEG_C = GPIO_NUM_4;
constexpr gpio_num_t SEG_D = GPIO_NUM_16;
constexpr gpio_num_t SEG_E = GPIO_NUM_17;
constexpr gpio_num_t SEG_G = GPIO_NUM_14;

constexpr gpio_num_t SEG_PINS[6] = {SEG_A, SEG_B, SEG_C, SEG_D, SEG_E, SEG_G};
constexpr uint8_t FLOOR_MASKS[4] = {
    0b000000,
    0b000110, // 1
    0b111011, // 2
    0b101111  // 3
};

// HARDWARE INITIALIZATION FUNCTIONS
void configureButtons() {
    gpio_config_t config = {};
    config.pin_bit_mask = (1ULL << BTN_FLOOR_1) | 
                          (1ULL << BTN_FLOOR_2) | 
                          (1ULL << BTN_FLOOR_3);
    config.mode = GPIO_MODE_INPUT;
    config.pull_up_en = GPIO_PULLUP_ENABLE;
    config.pull_down_en = GPIO_PULLDOWN_DISABLE;
    config.intr_type = GPIO_INTR_DISABLE;

    ESP_ERROR_CHECK(gpio_config(&config));
}

void configureLEDs() {
    gpio_config_t config = {};
    config.pin_bit_mask = (1ULL << LED_FLOOR_1) | 
                          (1ULL << LED_FLOOR_2) |
                          (1ULL << LED_FLOOR_3) | 
                          (1ULL << LED_MOVING);
    config.mode = GPIO_MODE_OUTPUT;
    config.pull_up_en = GPIO_PULLUP_DISABLE;
    config.pull_down_en = GPIO_PULLDOWN_DISABLE;
    config.intr_type = GPIO_INTR_DISABLE;

    ESP_ERROR_CHECK(gpio_config(&config));

    // Turn off all LEDs
    ESP_ERROR_CHECK(gpio_set_level(LED_FLOOR_1, 0));
    ESP_ERROR_CHECK(gpio_set_level(LED_FLOOR_2, 0));
    ESP_ERROR_CHECK(gpio_set_level(LED_FLOOR_3, 0));
    ESP_ERROR_CHECK(gpio_set_level(LED_MOVING, 0));
}

void configureDisplay() {
    gpio_config_t config = {};
    config.pin_bit_mask = (1ULL << SEG_A) | 
                          (1ULL << SEG_B) | 
                          (1ULL << SEG_C) | 
                          (1ULL << SEG_D) | 
                          (1ULL << SEG_E) | 
                          (1ULL << SEG_G);
    config.mode = GPIO_MODE_OUTPUT;
    config.pull_up_en = GPIO_PULLUP_DISABLE;
    config.pull_down_en = GPIO_PULLDOWN_DISABLE;
    config.intr_type = GPIO_INTR_DISABLE;

    ESP_ERROR_CHECK(gpio_config(&config));

    // Turn off all segments
    ESP_ERROR_CHECK(gpio_set_level(SEG_A, 0));
    ESP_ERROR_CHECK(gpio_set_level(SEG_B, 0));
    ESP_ERROR_CHECK(gpio_set_level(SEG_C, 0));
    ESP_ERROR_CHECK(gpio_set_level(SEG_D, 0));
    ESP_ERROR_CHECK(gpio_set_level(SEG_E, 0));
    ESP_ERROR_CHECK(gpio_set_level(SEG_G, 0));
}

// TEST POLLING TASK
void testPollingTask(void *param) {
    ESP_LOGI(TAG, "Test Polling Task started. Press Button 1...");

    while(true) {
        int btn1_state = gpio_get_level(BTN_FLOOR_1);
        if(btn1_state == 0) {
            ESP_LOGI(TAG, "Button 1 Pressed!");
            ESP_ERROR_CHECK(gpio_set_level(LED_FLOOR_1, 1));
        }
        else {
            ESP_ERROR_CHECK(gpio_set_level(LED_FLOOR_1, 0));
        }

        vTaskDelay(pdMS_TO_TICKS(10));
    }
}

// DISPLAY CONTROL FUNCTION
void setFloorDisplay(int floor) {
    if(floor < 1 || floor > 3) {
        ESP_LOGW(TAG, "Invalid floor number: %d", floor);
        return;
    }

    uint8_t mask = FLOOR_MASKS[floor];
    for(int i = 0; i < 6; ++i) {
        int bitValue = (mask >> i) & 0x01;
        ESP_ERROR_CHECK(gpio_set_level(SEG_PINS[i], bitValue));
    }
}

extern "C" void app_main() {
    ESP_LOGI(TAG, "Starting Elevator Control System...");

    configureButtons();
    configureLEDs();
    configureDisplay();

    ESP_LOGI(TAG, "Hardware initialized successfully.");

    setFloorDisplay(1); 

    BaseType_t result = xTaskCreate(
        testPollingTask, 
        "TestPollingTask", 
        2048, 
        nullptr, 
        5, 
        nullptr
    );

    if(result != pdPASS) {
        ESP_LOGE(TAG, "Failed to create test polling task!");
        return;
    }
}