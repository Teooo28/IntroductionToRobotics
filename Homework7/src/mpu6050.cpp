#include "mpu6050.h"
#include "pins.h"
#include "driver/i2c_master.h"
#include "esp_err.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

static const char *TAG = "MPU6050";

static constexpr uint8_t MPU_ADDR     = 0x68;
static constexpr uint8_t WHO_AM_I     = 0x75;
static constexpr uint8_t PWR_MGMT_1   = 0x6B;
static constexpr uint8_t ACCEL_CONFIG = 0x1C;
static constexpr uint8_t ACCEL_XOUT_H = 0x3B;

static i2c_master_bus_handle_t i2cBus = nullptr;
static i2c_master_dev_handle_t mpuDev = nullptr;

static volatile float latestAx = 0.0f;
static volatile float latestAy = 0.0f;
static TiltDir currentDir = TiltDir::CENTER;

static esp_err_t writeReg(uint8_t reg, uint8_t value) {
    uint8_t buf[2] = {reg, value};
    return i2c_master_transmit(mpuDev, buf, sizeof(buf), 100);
}

static esp_err_t readRegs(uint8_t reg, uint8_t *data, size_t len) {
    return i2c_master_transmit_receive(mpuDev, &reg, 1, data, len, 100);
}

static int16_t combineBytes(uint8_t high, uint8_t low) {
    return static_cast<int16_t>((static_cast<uint16_t>(high) << 8) | low);
}

static void mpuTask(void *arg) {
    uint8_t data[6];
    while (true) {
        if (readRegs(ACCEL_XOUT_H, data, sizeof(data)) == ESP_OK) {
            int16_t rawX = combineBytes(data[0], data[1]);
            int16_t rawY = combineBytes(data[2], data[3]);

            latestAx = rawX / 16384.0f;
            latestAy = rawY / 16384.0f;
        }
        vTaskDelay(pdMS_TO_TICKS(40));
    }
}

void mpuInit() {
    i2c_master_bus_config_t busCfg = {};
    busCfg.i2c_port = I2C_NUM_0;
    busCfg.sda_io_num = PIN_I2C_SDA;
    busCfg.scl_io_num = PIN_I2C_SCL;
    busCfg.clk_source = I2C_CLK_SRC_DEFAULT;
    busCfg.glitch_ignore_cnt = 7;
    busCfg.flags.enable_internal_pullup = true;
    ESP_ERROR_CHECK(i2c_new_master_bus(&busCfg, &i2cBus));

    i2c_device_config_t devCfg = {};
    devCfg.dev_addr_length = I2C_ADDR_BIT_LEN_7;
    devCfg.device_address = MPU_ADDR;
    devCfg.scl_speed_hz = 100000;
    ESP_ERROR_CHECK(i2c_master_bus_add_device(i2cBus, &devCfg, &mpuDev));

    uint8_t whoAmI = 0;
    if (readRegs(WHO_AM_I, &whoAmI, 1) != ESP_OK) {
        // Don't crash the whole game if the sensor is unplugged: only the tilt modules stop responding
        ESP_LOGE(TAG, "MPU6050 not responding, check the SDA/SCL wiring");
        return;
    }
    ESP_LOGI(TAG, "WHO_AM_I: 0x%02X", whoAmI);

    // wake up the MPU6050 and set accelerometer range to ±2g
    if (writeReg(PWR_MGMT_1, 0x00) != ESP_OK) {
        ESP_LOGE(TAG, "Failed to wake up the MPU6050");
        return;
    }
    vTaskDelay(pdMS_TO_TICKS(100));
    if (writeReg(ACCEL_CONFIG, 0x00) != ESP_OK) {
        ESP_LOGE(TAG, "Failed to set the accelerometer range");
        return;
    }

    xTaskCreate(mpuTask, "mpu_task", 2048, nullptr, 2, nullptr);
    ESP_LOGI(TAG, "MPU6050 initialized");
}

float mpuGetAccelX() { return latestAx; }
float mpuGetAccelY() { return latestAy; }

TiltDir mpuGetTiltDir() {
    // Use the latest Ay value to determine tilt direction with hysteresis
    float v = latestAy;

    // Hysteresis: enter LEFT if v < -0.35, enter RIGHT if v > 0.35, return to CENTER if -0.20 < v < 0.20
    if (currentDir == TiltDir::CENTER) {
        if (v < -0.35f) currentDir = TiltDir::LEFT;
        else if (v > 0.35f) currentDir = TiltDir::RIGHT;
    } else if (currentDir == TiltDir::LEFT) {
        if (v > -0.20f) currentDir = TiltDir::CENTER;
    } else if (currentDir == TiltDir::RIGHT) {
        if (v < 0.20f) currentDir = TiltDir::CENTER;
    }
    return currentDir;
}