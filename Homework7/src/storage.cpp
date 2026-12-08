#include "storage.h"
#include "nvs_flash.h"
#include "nvs.h"
#include "esp_log.h"
#include <cstdint>

static const char *TAG           = "STORAGE";
static const char *NVS_NAMESPACE = "bomb_game";
static const char *KEY_BEST_TIME = "best_elapsed";
static const char *KEY_WIN_COUNT = "win_count";

static int32_t cachedBestTime = 0;
static int32_t cachedWinCount = 0;

void storageInit() {
    esp_err_t err = nvs_flash_init();
    if (err == ESP_ERR_NVS_NO_FREE_PAGES || err == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        err = nvs_flash_init();
    }
    ESP_ERROR_CHECK(err);

    nvs_handle_t handle;
    err = nvs_open(NVS_NAMESPACE, NVS_READONLY, &handle);
    if (err == ESP_OK) {
        nvs_get_i32(handle, KEY_BEST_TIME, &cachedBestTime);
        nvs_get_i32(handle, KEY_WIN_COUNT, &cachedWinCount);
        nvs_close(handle);
        ESP_LOGI(TAG, "NVS loaded -> Best: %lds, Wins: %ld",
                 (long)cachedBestTime, (long)cachedWinCount);
    } else if (err == ESP_ERR_NVS_NOT_FOUND) {
        ESP_LOGI(TAG, "No NVS records yet (first boot)");
    } else {
        ESP_LOGW(TAG, "nvs_open failed: %s", esp_err_to_name(err));
    }
}

int storageGetBestTimeSec() {
    return static_cast<int>(cachedBestTime);
}

int storageGetWinCount() {
    return static_cast<int>(cachedWinCount);
}

bool storageRecordWin(int timeTakenSec) {
    // Lower is better; 0 means there is no record yet
    bool isNewRecord = (cachedBestTime == 0) || (timeTakenSec < cachedBestTime);
    if (isNewRecord) {
        cachedBestTime = timeTakenSec;
    }
    cachedWinCount++;

    nvs_handle_t handle;
    esp_err_t err = nvs_open(NVS_NAMESPACE, NVS_READWRITE, &handle);
    if (err == ESP_OK) {
        nvs_set_i32(handle, KEY_BEST_TIME, cachedBestTime);
        nvs_set_i32(handle, KEY_WIN_COUNT, cachedWinCount);
        nvs_commit(handle);
        nvs_close(handle);
        ESP_LOGI(TAG, "NVS saved -> Best: %lds, Wins: %ld (new=%d)",
                 (long)cachedBestTime, (long)cachedWinCount, isNewRecord);
    } else {
        ESP_LOGE(TAG, "NVS write failed: %s", esp_err_to_name(err));
    }

    return isNewRecord;
}