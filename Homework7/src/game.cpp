#include "game.h"
#include "lcd.h"
#include "buzzer.h"
#include "button.h"
#include "ultrasonic.h"
#include "ldr.h"
#include "mpu6050.h"
#include "esp_timer.h"
#include "esp_log.h"
#include <cstdio>

static const char *TAG = "GAME";

// personalized characters for LCD (slot 0..7)
enum CustomChar : uint8_t {
    CHAR_BOMB_1 = 0,
    CHAR_BOMB_2 = 1,
    CHAR_BOOM_1 = 2,
    CHAR_BOOM_2 = 3,
    CHAR_BLOCK  = 4, // full block (█) for filling progress bars
    CHAR_CHECK  = 5, // checkmark (✓)
    CHAR_SKULL  = 6, // danger (X)
    CHAR_ARROW  = 7  // cursor / selector (→)
};

static const uint8_t PAT_BOMB_1[8] = {0b00101,0b00010,0b00100,0b01110,0b11111,0b11111,0b01110,0b00000};
static const uint8_t PAT_BOMB_2[8] = {0b00010,0b00101,0b00100,0b01110,0b11111,0b11111,0b01110,0b00000};
static const uint8_t PAT_BOOM_1[8] = {0b00100,0b10101,0b01110,0b11111,0b01110,0b10101,0b00100,0b00000};
static const uint8_t PAT_BOOM_2[8] = {0b10001,0b01010,0b00100,0b10001,0b00100,0b01010,0b10001,0b00000};
static const uint8_t PAT_BLOCK[8]  = {0b11111,0b11111,0b11111,0b11111,0b11111,0b11111,0b11111,0b11111};
static const uint8_t PAT_CHECK[8]  = {0b00000,0b00001,0b00011,0b10110,0b11100,0b01000,0b00000,0b00000};
static const uint8_t PAT_SKULL[8]  = {0b01110,0b10101,0b11111,0b01110,0b01010,0b00000,0b00000,0b00000};
static const uint8_t PAT_ARROW[8]  = {0b00100,0b01110,0b11111,0b00100,0b00100,0b00000,0b00000,0b00000};

// --- Game states ---
enum class GameState {
    START_SCREEN,
    PLAYING,
    MODULE_CLEARED, // short banner (0.9s) between modules
    DEFUSED,        // WIN
    EXPLODED        // GAME OVER
};

static constexpr int INITIAL_TIME_SEC = 60;

static GameState state = GameState::START_SCREEN;
static int currentModule = 1; // 1..4
static int timeLeftSec   = INITIAL_TIME_SEC;

static int64_t lastTickUs      = 0; // for the global timer (1s)
static int64_t lastAnimUs      = 0; // for the animations on the LCD
static int64_t stateEnterUs    = 0; // when I entered the current state
static uint8_t animFrame       = 0; // for simple 2-frame animations (bomb, explosion, etc.)

// Internal functions

static void loadCustomChars() {
    lcdCreateChar(CHAR_BOMB_1, PAT_BOMB_1);
    lcdCreateChar(CHAR_BOMB_2, PAT_BOMB_2);
    lcdCreateChar(CHAR_BOOM_1, PAT_BOOM_1);
    lcdCreateChar(CHAR_BOOM_2, PAT_BOOM_2);
    lcdCreateChar(CHAR_BLOCK,  PAT_BLOCK);
    lcdCreateChar(CHAR_CHECK,  PAT_CHECK);
    lcdCreateChar(CHAR_SKULL,  PAT_SKULL);
    lcdCreateChar(CHAR_ARROW,  PAT_ARROW);
}

static void changeState(GameState newState) {
    state = newState;
    stateEnterUs = esp_timer_get_time();
    animFrame = 0;
    lcdClear();

    switch (state) {
        case GameState::START_SCREEN:
            ESP_LOGI(TAG, "State -> START_SCREEN");
            lcdSetCursor(2, 0);
            lcdPrint("BOMB DEFUSAL");
            lcdSetCursor(1, 1);
            lcdPrint("Press to Start");
            break;

        case GameState::PLAYING:
            ESP_LOGI(TAG, "State -> PLAYING (Module %d)", currentModule);
            break;

        case GameState::MODULE_CLEARED: {
            ESP_LOGI(TAG, "Module %d CLEARED!", currentModule);
            buzzerPlay(SoundEffect::MODULE_CLEAR);

            // 1st row: "MODULE 1/4  ✓"
            char top[17];
            snprintf(top, sizeof(top), " MODULE %d/4  ", currentModule);
            lcdSetCursor(0, 0);
            lcdPrint(top);
            lcdWriteChar(CHAR_CHECK);

            // 2nd row: "[✓] [✓] [ ] [ ]" (4 slots, checkmark for cleared modules)
            lcdSetCursor(0, 1);
            for (int i = 1; i <= 4; i++) {
                lcdWriteChar('[');
                lcdWriteChar(i <= currentModule ? CHAR_CHECK : ' ');
                lcdWriteChar(']');
                if (i < 4) lcdWriteChar(' ');
            }
            break;
        }

        case GameState::DEFUSED: {
            ESP_LOGI(TAG, "State -> DEFUSED! Time left: %ds", timeLeftSec);
            buzzerPlay(SoundEffect::WIN);
            char buf[17];
            snprintf(buf, sizeof(buf), "Time left: %02ds  ", timeLeftSec);
            lcdSetCursor(1, 0);
            lcdWriteChar(CHAR_CHECK);
            lcdPrint(" BOMB DEFUSED");
            lcdSetCursor(0, 1);
            lcdPrint(buf);
            break;
        }

        case GameState::EXPLODED:
            ESP_LOGI(TAG, "State -> EXPLODED!");
            buzzerPlay(SoundEffect::BOOM);
            lcdSetCursor(3, 0);
            lcdPrint("BOOOOOOM!!");
            lcdSetCursor(1, 1);
            lcdPrint("Press: Restart");
            break;
    }
}

static void startNewGame() {
    currentModule = 1;
    timeLeftSec   = INITIAL_TIME_SEC;
    lastTickUs    = esp_timer_get_time();
    ldrCalibrateAmbient(); // calibrate the LDR sensor for ambient light every time we start a new game
    changeState(GameState::PLAYING);
}

// Draws the top row of the LCD with the current module name and the remaining time
static void drawHeader() {
    const char *names[4] = {"M1:DIST ", "M2:LIGHT", "M3:GYRO ", "M4:CUT  "};
    char line[17];
    snprintf(line, sizeof(line), "%s   00:%02d", names[currentModule - 1], timeLeftSec);
    lcdSetCursor(0, 0);
    lcdPrint(line);
}

// Updates the global timer and checks for time expiration. If time runs out, it changes the state to EXPLODED. If there are 10 seconds or less remaining, it plays a ticking sound effect.
static void updateGlobalTimer(int64_t nowUs) {
    if (nowUs - lastTickUs >= 1000000) { // 1 second has passed
        lastTickUs += 1000000;
        timeLeftSec--;

        if (timeLeftSec <= 0) {
            timeLeftSec = 0;
            changeState(GameState::EXPLODED);
            return;
        }
        if (timeLeftSec <= 10) {
            buzzerPlay(SoundEffect::TICK);
        }
    }
}

// Initializes the game and sets the initial state.
void gameInit() {
    loadCustomChars();
    changeState(GameState::START_SCREEN);
}

void gameUpdate() {
    int64_t nowUs = esp_timer_get_time();
    bool btnPressed = buttonWasPressed();

    switch (state) {
        case GameState::START_SCREEN:
            if (nowUs - lastAnimUs >= 300000) {
                lastAnimUs = nowUs;
                animFrame = 1 - animFrame;
                lcdSetCursor(0, 0);  lcdWriteChar(animFrame ? CHAR_BOMB_2 : CHAR_BOMB_1);
                lcdSetCursor(15, 0); lcdWriteChar(animFrame ? CHAR_BOMB_2 : CHAR_BOMB_1);
            }
            if (btnPressed) {
                startNewGame();
            }
            break;

        case GameState::PLAYING:
            updateGlobalTimer(nowUs);
            if (state != GameState::PLAYING) break; // time ran out, we exploded, no need to continue

            drawHeader();

            // PLACEHOLDER TEMPORAR: testăm tranziția între module din buton
            lcdSetCursor(0, 1);
            lcdPrint("Test: Press Btn ");
            if (btnPressed) {
                if (currentModule < 4) {
                    changeState(GameState::MODULE_CLEARED);
                } else {
                    changeState(GameState::DEFUSED);
                }
            }
            break;

        case GameState::MODULE_CLEARED:
            // after 0.9s, go to the next module and return to PLAYING state
            if (nowUs - stateEnterUs >= 900000) {
                currentModule++;
                lastTickUs = nowUs; // reset the timer for the next module
                changeState(GameState::PLAYING);
            }
            break;

        case GameState::DEFUSED:
            if (btnPressed) {
                changeState(GameState::START_SCREEN);
            }
            break;

        case GameState::EXPLODED:
            if (nowUs - lastAnimUs >= 250000) {
                lastAnimUs = nowUs;
                animFrame = 1 - animFrame;
                lcdSetCursor(0, 0);  lcdWriteChar(animFrame ? CHAR_BOOM_2 : CHAR_BOOM_1);
                lcdSetCursor(15, 0); lcdWriteChar(animFrame ? CHAR_BOOM_2 : CHAR_BOOM_1);
            }
            if (btnPressed) {
                changeState(GameState::START_SCREEN);
            }
            break;
    }
}