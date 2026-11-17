#include "driver/gpio.h"
#include "driver/ledc.h"
#include "esp_log.h"
#include "esp_err.h"

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"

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

// Buzzer Pin
constexpr gpio_num_t BUZZER_PIN = GPIO_NUM_18;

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

void configureBuzzer() {
    // Configure the LEDC timer for the buzzer
    ledc_timer_config_t timer_config = {};
    timer_config.speed_mode = LEDC_LOW_SPEED_MODE;
    timer_config.timer_num = LEDC_TIMER_0;
    timer_config.duty_resolution = LEDC_TIMER_10_BIT;
    timer_config.freq_hz = 1000; // 1 kHz
    timer_config.clk_cfg = LEDC_AUTO_CLK;

    ESP_ERROR_CHECK(ledc_timer_config(&timer_config));

    // Configure the LEDC channel for the buzzer
    ledc_channel_config_t channel_config = {};
    channel_config.gpio_num = BUZZER_PIN;
    channel_config.speed_mode = LEDC_LOW_SPEED_MODE;
    channel_config.channel = LEDC_CHANNEL_0;
    channel_config.timer_sel = LEDC_TIMER_0;
    channel_config.duty = 0; // Start with buzzer off
    channel_config.hpoint = 0;

    ESP_ERROR_CHECK(ledc_channel_config(&channel_config));
}

QueueHandle_t elevatorQueue;

struct FloorButton {
    gpio_num_t pin;
    int floor;
    bool lastState;
    TickType_t lastDebounceTime;
};

const TickType_t DEBOUNCE_DELAY_MS = 50;

FloorButton buttons[3] = {
    {BTN_FLOOR_1, 1, true, 0},
    {BTN_FLOOR_2, 2, true, 0},
    {BTN_FLOOR_3, 3, true, 0}
};

// INPUT HANDLER TASK
void inputHandlerTask(void *param) {
    ESP_LOGI(TAG, "Input Handler Task started on Core %d.", xPortGetCoreID());

    while(true) {
        TickType_t currentTime = xTaskGetTickCount();

        for (int i = 0; i < 3; i++) {
            bool reading = (gpio_get_level(buttons[i].pin) != 0); // Active LOW
            
            if (reading == false && buttons[i].lastState == true) { // Button pressed
                if (currentTime - buttons[i].lastDebounceTime > pdMS_TO_TICKS(DEBOUNCE_DELAY_MS)) {
                    ESP_LOGI(TAG, "Sending request for Floor %d", buttons[i].floor);

                    if (buttons[i].floor == 1) {
                        ESP_ERROR_CHECK(gpio_set_level(LED_FLOOR_1, 1));
                    } else if (buttons[i].floor == 2) {
                        ESP_ERROR_CHECK(gpio_set_level(LED_FLOOR_2, 1));
                    } else if (buttons[i].floor == 3) {
                        ESP_ERROR_CHECK(gpio_set_level(LED_FLOOR_3, 1));
                    }

                    if (xQueueSend(elevatorQueue, &buttons[i].floor, 0) != pdPASS) {
                        ESP_LOGW(TAG, "Queue is full! Request for Floor %d ignored.", buttons[i].floor);
                    }

                    buttons[i].lastDebounceTime = currentTime;
                }
            }
            buttons[i].lastState = reading;
        }
        vTaskDelay(pdMS_TO_TICKS(10)); // Polling interval
    }
}

// DISPLAY CONTROL FUNCTION
void floorDisplay(int floor) {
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

// BUZZER CONTROL FUNCTION
void playTone(uint32_t freq) {
    // Set the frequency for the buzzer using LEDC
    ESP_ERROR_CHECK(ledc_set_freq(LEDC_LOW_SPEED_MODE, LEDC_TIMER_0, freq));
    ESP_ERROR_CHECK(ledc_set_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0, 512)); // 50% duty cycle
    ESP_ERROR_CHECK(ledc_update_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0));
}

void stopTone() {
    ESP_ERROR_CHECK(ledc_set_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0, 0)); // Turn off buzzer
    ESP_ERROR_CHECK(ledc_update_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0));
}

enum ElevatorState {
    DOORS_OPEN,
    DOORS_CLOSING,
    MOVING,
    DOORS_OPENING
};

void clearPendingLed(int floor) {
    if (floor == 1) {
        ESP_ERROR_CHECK(gpio_set_level(LED_FLOOR_1, 0));
    } else if (floor == 2) {
        ESP_ERROR_CHECK(gpio_set_level(LED_FLOOR_2, 0));
    } else if (floor == 3) {
        ESP_ERROR_CHECK(gpio_set_level(LED_FLOOR_3, 0));
    }
}

void processQueue(bool activeRequests[]) {
    int req;

    while (xQueueReceive(elevatorQueue, &req, 0) == pdTRUE) {
        if (!activeRequests[req]) {
            activeRequests[req] = true;
        }
    }
}

void elevatorControllerTask(void *param) {
    ESP_LOGI(TAG, "Elevator Controller Task started on Core %d.", xPortGetCoreID());

    ElevatorState state = DOORS_OPEN;
    int currentFloor = 1;
    int targetFloor = 1;

    bool activeRequests[4] = {false, false, false, false}; // Index 0 unused

    while(true) {
        processQueue(activeRequests);

        switch (state) {
            case DOORS_OPEN: 
            {
                if (activeRequests[currentFloor]) {
                    activeRequests[currentFloor] = false;
                    clearPendingLed(currentFloor);
                    processQueue(activeRequests);
                }

                int nextTarget = 0;
                if (activeRequests[1]) nextTarget = 1;
                else if (activeRequests[2]) nextTarget = 2;
                else if (activeRequests[3]) nextTarget = 3;

                if (nextTarget != 0 && nextTarget != currentFloor) {
                    targetFloor = nextTarget;
                    ESP_LOGI(TAG, "Next target floor: %d.", targetFloor);
                    state = DOORS_CLOSING;
                }
                else {
                    vTaskDelay(pdMS_TO_TICKS(100)); // Wait for new requests
                }
                break;
            }
            case DOORS_CLOSING: 
            {
                ESP_LOGI(TAG, "Doors are closing...");

                // Play two short beeps to indicate doors are closing
                playTone(1000); 
                vTaskDelay(pdMS_TO_TICKS(200));
                stopTone();
                vTaskDelay(pdMS_TO_TICKS(200));
                playTone(1000);
                vTaskDelay(pdMS_TO_TICKS(200));
                stopTone();

                // The rest of the door closing process until 1500 ms is up
                vTaskDelay(pdMS_TO_TICKS(900));

                ESP_LOGI(TAG, "Doors closed.", targetFloor);
                state = MOVING;
                break;
            }
            case MOVING: 
            {
                int direction = (targetFloor > currentFloor) ? 1 : -1;

                while (currentFloor != targetFloor) {
                    for (int i = 0; i < 6; ++i) {
                        gpio_set_level(LED_MOVING, 1);
                        vTaskDelay(pdMS_TO_TICKS(250));
                        gpio_set_level(LED_MOVING, 0);
                        vTaskDelay(pdMS_TO_TICKS(250));

                        processQueue(activeRequests);
                    }
                    currentFloor += direction;
                    floorDisplay(currentFloor);

                    // Check if there are any active requests for the current floor while moving
                    if (activeRequests[currentFloor] && currentFloor != targetFloor) {
                        ESP_LOGW(TAG, "SMART STOP: Intercepted request for Floor %d on the way to %d!", currentFloor, targetFloor);
                        break;
                    }
                }
                ESP_LOGI(TAG, "Elevator arrived at Floor %d.", currentFloor);
                state = DOORS_OPENING;
                break;
            }
            case DOORS_OPENING: 
            {
                ESP_LOGI(TAG, "Doors are opening...");
                clearPendingLed(currentFloor);

                // Ding-dong sound to indicate arrival
                playTone(2000); // higher note
                vTaskDelay(pdMS_TO_TICKS(400));
                playTone(1500); // lower note
                vTaskDelay(pdMS_TO_TICKS(600));
                stopTone();

                // rest of the door opening process until 1500 ms is up
                vTaskDelay(pdMS_TO_TICKS(500));

                ESP_LOGI(TAG, "Doors open.");
                state = DOORS_OPEN;
                break;
            }
            default:
                ESP_LOGE(TAG, "Unknown state encountered!");
                state = DOORS_OPEN; // Reset to a safe state
                break;
        }
    }
}

extern "C" void app_main() {
    ESP_LOGI(TAG, "Starting Elevator Control System...");

    configureButtons();
    configureLEDs();
    configureDisplay();
    configureBuzzer();

    ESP_LOGI(TAG, "Hardware initialized successfully.");

    floorDisplay(1); 

    elevatorQueue = xQueueCreate(10, sizeof(int));
    if (elevatorQueue == NULL) {
        ESP_LOGE(TAG, "Failed to create elevator queue!");
        return;
    }

    BaseType_t result = xTaskCreatePinnedToCore(
        inputHandlerTask, 
        "InputHandlerTask", 
        2048, 
        nullptr, 
        5, 
        nullptr, 
        0 // core id
    );

    if(result != pdPASS) {
        ESP_LOGE(TAG, "Failed to create test polling task!");
        return;
    }

    BaseType_t result2 = xTaskCreatePinnedToCore(
        elevatorControllerTask, 
        "ElevatorControllerTask", 
        2048, 
        nullptr, 
        4, 
        nullptr, 
        1 // core id
    );

    if(result2 != pdPASS) {
        ESP_LOGE(TAG, "Failed to create elevator controller task!");
        return;
    }
}