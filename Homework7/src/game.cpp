#include "game.h"
#include "lcd.h"
#include "buzzer.h"
#include "button.h"
#include "wires.h"
#include "rgb.h"
#include "ultrasonic.h"
#include "ldr.h"
#include "storage.h"
#include "mpu6050.h"
#include "esp_timer.h"
#include "esp_log.h"
#include "esp_random.h"
#include <cstdio>

static const char *TAG = "GAME";

// --- CGRAM custom character slots (max 8) ---
static constexpr uint8_t CHAR_BOMB_1  = 0;
static constexpr uint8_t CHAR_BOMB_2  = 1;
static constexpr uint8_t CHAR_BOOM_1  = 2;
static constexpr uint8_t CHAR_BOOM_2  = 3;
static constexpr uint8_t CHAR_BLOCK   = 4;
static constexpr uint8_t CHAR_CHECK   = 5;
static constexpr uint8_t CHAR_PARTIAL = 6; // Dynamic pixel-level progress cell
static constexpr uint8_t CHAR_ARROW   = 7;

static const uint8_t PAT_BOMB_1[8] = {0b00101,0b00010,0b00100,0b01110,0b11111,0b11111,0b01110,0b00000};
static const uint8_t PAT_BOMB_2[8] = {0b00010,0b00101,0b00100,0b01110,0b11111,0b11111,0b01110,0b00000};
static const uint8_t PAT_BOOM_1[8] = {0b00100,0b10101,0b01110,0b11111,0b01110,0b10101,0b00100,0b00000};
static const uint8_t PAT_BOOM_2[8] = {0b10001,0b01010,0b00100,0b10001,0b00100,0b01010,0b10001,0b00000};
static const uint8_t PAT_BLOCK[8]  = {0b11111,0b11111,0b11111,0b11111,0b11111,0b11111,0b11111,0b11111};
static const uint8_t PAT_CHECK[8]  = {0b00000,0b00001,0b00011,0b10110,0b11100,0b01000,0b00000,0b00000};
static const uint8_t PAT_ARROW[8]  = {0b00100,0b01110,0b11111,0b00100,0b00100,0b00000,0b00000,0b00000};

// --- Game states ---
enum class GameState {
    START_SCREEN,
    PLAYING,
    MODULE_CLEARED, // short banner (0.9s) between modules
    DEFUSED,        // WIN
    EXPLODED        // GAME OVER
};

static constexpr int INITIAL_TIME_SEC = 40;

static GameState state = GameState::START_SCREEN;
static int currentModule = 1; // 1..4
static int64_t timeLeftUs = INITIAL_TIME_SEC * 1000000LL; // global countdown, in microseconds

static int64_t lastAnimUs      = 0; // for the animations on the LCD
static int64_t stateEnterUs    = 0; // when the current state started
static uint8_t animFrame       = 0; // for simple 2-frame animations (bomb, explosion, etc.)

static int64_t lastUpdateUs = 0;

// --- Module 1 (HC-SR04) ---
static float m1TargetCm   = 0.0f;
static float m1HoldTimeMs = 0.0f;
static constexpr float M1_REQUIRED_MS  = 3000.0f; // 3 seconds

// --- Module 2 state (LDR Optical Reflex) ---
static constexpr int M2_TRACK_LEN   = 12;
static constexpr int M2_TARGET_HITS = 3;
static constexpr int M2_PENALTY_SEC = 5;

static int   m2CursorPos      = 0;
static int   m2Direction      = 1;     // +1 right, -1 left
static int   m2TargetCenter   = 0;     // Left cell of the 2-cell target "[]"
static int   m2Hits           = 0;
static float m2StepTimerMs    = 0.0f;
static float m2StepIntervalMs = 0.0f;
static float m2FeedbackMs     = 0.0f;  // Shows brief "-5s PENALTY!" banner
static bool  m2WasCovered     = false;

// --- Module 3 state (MPU6050 2D Spirit Level: 7 slots per axis) ---
static constexpr int   M3_SLOTS       = 7;       // Slots 0..6 (center is 3)
static constexpr float M3_REQUIRED_MS = 2500.0f; // Hold both axes aligned for 2.5s
static constexpr float M3_MAX_TILT_G  = 0.6f;    // +/-0.6g maps to slots 0..6

static int   m3TargetX    = 1;
static int   m3TargetY    = 5;
static float m3HoldTimeMs = 0.0f;

// --- Module 4 state (Memory Interlock + Physical Wire Cut) ---
static constexpr int   M4_TOTAL_CUTS   = 3;
static constexpr int   M4_PENALTY_SEC  = 5;
static constexpr float M4_STEP_SHOW_MS = 1600.0f; // Duration each step stays visible
static constexpr float M4_STEP_GAP_MS  = 200.0f;  // Brief blank pulse between steps

static bool    m4SeqDark[M4_TOTAL_CUTS];
static int     m4SeqWire[M4_TOTAL_CUTS]; // 0 = RED, 1 = GRN, 2 = BLU

static int     m4CutsDone    = 0;
static bool    m4Showing     = true;
static bool    m4NeedReplug  = false;
static int     m4ShowIndex   = 0;
static float   m4ShowTimerMs = 0.0f;
static float   m4FeedbackMs  = 0.0f;

// Remaining whole seconds for the LCD (rounded up, so a fresh 40 s timer shows 40)
static int timeSec() { return static_cast<int>((timeLeftUs + 999999) / 1000000); }

// Internal functions
static void loadCustomChars() {
    lcdCreateChar(CHAR_BOMB_1, PAT_BOMB_1);
    lcdCreateChar(CHAR_BOMB_2, PAT_BOMB_2);
    lcdCreateChar(CHAR_BOOM_1, PAT_BOOM_1);
    lcdCreateChar(CHAR_BOOM_2, PAT_BOOM_2);
    lcdCreateChar(CHAR_BLOCK,  PAT_BLOCK);
    lcdCreateChar(CHAR_CHECK,  PAT_CHECK);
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
            rgbSetColor(0, 40, 120);
            lcdSetCursor(2, 0);
            lcdPrint("BOMB DEFUSAL");
            lcdSetCursor(1, 1);
            lcdPrint("Press to Start");
            break;

        case GameState::PLAYING:
            ESP_LOGI(TAG, "State -> PLAYING (Module %d)", currentModule);
            rgbOff();
            break;

        case GameState::MODULE_CLEARED: {
            ESP_LOGI(TAG, "Module %d CLEARED!", currentModule);
            rgbSetColor(0, 220, 0);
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
            int takenSec = INITIAL_TIME_SEC - timeSec(); // time spent = total - left
            bool isNewRecord = storageRecordWin(takenSec);
            int winCount = storageGetWinCount();
            ESP_LOGI(TAG, "State -> DEFUSED! Time: %ds, Wins: %d, NewRec: %d", takenSec, winCount, isNewRecord);

            rgbSetColor(0, 255, 0);
            buzzerPlay(SoundEffect::WIN);

            lcdSetCursor(1, 0);
            lcdWriteChar(CHAR_CHECK);
            if (isNewRecord) {
                lcdPrint(" NEW RECORD! ");
            } else {
                lcdPrint(" BOMB DEFUSED");
            }

            char buf[40];
            snprintf(buf, sizeof(buf), "Time:00:%02d  #%-3d", takenSec, winCount);
            lcdSetCursor(0, 1);
            lcdPrint(buf);
            break;
        }

        case GameState::EXPLODED:
            ESP_LOGI(TAG, "State -> EXPLODED!");
            rgbSetColor(255, 0, 0);
            buzzerPlay(SoundEffect::BOOM);
            lcdSetCursor(3, 0);
            lcdPrint("BOOOOOOM!!");
            lcdSetCursor(1, 1);
            lcdPrint("Press: Restart");
            break;
    }
}

// Draws a 4-cell (20-pixel wide) progress bar at (col, row) via dynamic CGRAM updates
static void drawPixelProgressBar(int col, int row, float ratio) {
    if (ratio < 0.0f) ratio = 0.0f;
    if (ratio > 1.0f) ratio = 1.0f;

    int totalPixels = static_cast<int>(ratio * 20.0f + 0.5f);
    int fullCells   = totalPixels / 5;
    int remPixels   = totalPixels % 5;

    static int lastRemPixels = -1;
    if (remPixels > 0 && remPixels != lastRemPixels) {
        // Fill remPixels columns from left to right: e.g. 3 -> 0b11100
        uint8_t rowMask = static_cast<uint8_t>((0x1F << (5 - remPixels)) & 0x1F);
        uint8_t pat[8]  = {rowMask, rowMask, rowMask, rowMask,
                           rowMask, rowMask, rowMask, rowMask};
        lcdCreateChar(CHAR_PARTIAL, pat);
        lastRemPixels = remPixels;
    }

    // Must call lcdSetCursor AFTER lcdCreateChar to return HD44780 from CGRAM to DDRAM
    lcdSetCursor(col, row);
    for (int i = 0; i < 4; i++) {
        if (i < fullCells) {
            lcdWriteChar(CHAR_BLOCK);
        } else if (i == fullCells && remPixels > 0) {
            lcdWriteChar(CHAR_PARTIAL);
        } else {
            lcdWriteChar('.');
        }
    }
}

// === Module 1 (HC-SR04) ===
static void initModule1() {
    // Set a random target distance between 10cm and 16cm (10, 12, 14, or 16)
    m1TargetCm   = 10.0f + (esp_random() % 4) * 2.0f;
    m1HoldTimeMs = 0.0f;
    ESP_LOGI(TAG, "M1 started -> Target window: %.0f-%.0f cm", m1TargetCm, m1TargetCm + 2.0f);
}

static void updateModule1(float dtMs) {
    float dist = ultrasonicGetDistanceCm();

    // Map 4..22 cm onto 9 inner LCD slots (2 cm per slot)
    int targetSlot = static_cast<int>((m1TargetCm - 4.0f) / 2.0f);
    int handSlot   = -1;
    if (dist >= 2.0f && dist <= 26.0f) {
        handSlot = static_cast<int>((dist - 4.0f) / 2.0f);
        if (handSlot < 0) handSlot = 0;
        if (handSlot > 8) handSlot = 8;
    }

    // Logic matches visuals 1:1 — valid only when cursor is directly on '='
    bool inZone = (handSlot == targetSlot);

    if (inZone) {
        m1HoldTimeMs += dtMs;
        if (m1HoldTimeMs >= M1_REQUIRED_MS) {
            changeState(GameState::MODULE_CLEARED);
            return;
        }
    } else {
        m1HoldTimeMs -= dtMs * 1.8f;
        if (m1HoldTimeMs < 0.0f) m1HoldTimeMs = 0.0f;
    }


    // RGB proximity feedback: Green = locked, Yellow = 1 slot away, Red = far
    int diff = handSlot - targetSlot;
    if (diff < 0) diff = -diff;

    if (inZone) {
        rgbSetColor(0, 220, 0); // Green
    } else if (handSlot >= 0 && diff == 1) {
        rgbSetColor(220, 130, 0); // Yellow
    } else {
        rgbSetColor(200, 0, 0); // Red
    }

    // Draw Row 2: "[----=----] ██.."
    lcdSetCursor(0, 1);
    lcdWriteChar('[');
    for (int i = 0; i < 9; i++) {
        if (i == handSlot) {
            lcdWriteChar(inZone ? CHAR_CHECK : CHAR_ARROW);
        } else if (i == targetSlot) {
            lcdWriteChar('=');
        } else {
            lcdWriteChar('-');
        }
    }
    lcdWriteChar(']');
    lcdWriteChar(' ');

    // Draw 20-pixel fine progress bar at columns 12..15
    drawPixelProgressBar(12, 1, m1HoldTimeMs / M1_REQUIRED_MS);
}

// === Module 2 (LDR Optical Reflex) ===
static void initModule2() {
    m2CursorPos      = 0;
    m2Direction      = 1;
    m2TargetCenter   = 2 + (esp_random() % 8); // Left cell of the 2-cell target "[]"
    m2Hits           = 0;
    m2StepTimerMs    = 0.0f;
    m2StepIntervalMs = 130.0f;
    m2FeedbackMs     = 0.0f;
    ldrCalibrateAmbient();
    m2WasCovered     = ldrIsCovered();
    ESP_LOGI(TAG, "M2 started -> Target center: %d", m2TargetCenter);
}

static void updateModule2(float dtMs) {
    // 1. Show brief penalty banner without blocking the timer
    if (m2FeedbackMs > 0.0f) {
        m2FeedbackMs -= dtMs;
        lcdSetCursor(0, 1);
        lcdPrint("  -5s PENALTY!  ");
        rgbSetColor(255, 0, 0); // Red
        return;
    }

    // 2. Move the sweeping cursor
    m2StepTimerMs += dtMs;
    if (m2StepTimerMs >= m2StepIntervalMs) {
        m2StepTimerMs -= m2StepIntervalMs;
        m2CursorPos += m2Direction;
        if (m2CursorPos >= M2_TRACK_LEN - 1) {
            m2CursorPos = M2_TRACK_LEN - 1;
            m2Direction = -1;
        } else if (m2CursorPos <= 0) {
            m2CursorPos = 0;
            m2Direction = 1;
        }
    }

    // 3. Detect rising edge on LDR cover (uncovered -> covered)
    bool covered = ldrIsCovered();
    bool triggered = covered && !m2WasCovered;
    m2WasCovered = covered;

    if (triggered) {
        // 2-cell target: [m2TargetCenter, m2TargetCenter + 1]
        bool hit = (m2CursorPos == m2TargetCenter) ||
                   (m2CursorPos == m2TargetCenter + 1);

        if (hit) {
            m2Hits++;
            ESP_LOGI(TAG, "M2 HIT! (%d/%d)", m2Hits, M2_TARGET_HITS);

            if (m2Hits >= M2_TARGET_HITS) {
                changeState(GameState::MODULE_CLEARED);
                return;
            }

            // Speed up and pick a new target position for the next hit
            buzzerPlay(SoundEffect::HIT);
            m2StepIntervalMs -= 25.0f; // 130 -> 105 -> 80 ms
            m2TargetCenter = 2 + (esp_random() % 8);
        } else {
            // Missed: apply -5s time penalty
            ESP_LOGW(TAG, "M2 MISS! -%ds penalty", M2_PENALTY_SEC);
            buzzerPlay(SoundEffect::PENALTY);
            timeLeftUs -= M2_PENALTY_SEC * 1000000LL;
            if (timeLeftUs <= 0) {
                timeLeftUs = 0;
                changeState(GameState::EXPLODED);
                return;
            }
            m2FeedbackMs = 600.0f;
            return;
        }
    }

    // RGB feedback: Green = cursor on target, Dim Blue = cursor off target
    bool inTarget = (m2CursorPos == m2TargetCenter) || (m2CursorPos == m2TargetCenter + 1);
    if (inTarget) {
        rgbSetColor(0, 220, 0); // Green
    } else {
        rgbSetColor(0, 40, 70); // Dim Blue
    }

    // 4. Draw Row 2: "---*--[]---- 1/3"
    lcdSetCursor(0, 1);
    for (int i = 0; i < M2_TRACK_LEN; i++) {
        if (i == m2CursorPos) {
            lcdWriteChar('*');
        } else if (i == m2TargetCenter) {
            lcdWriteChar('[');
        } else if (i == m2TargetCenter + 1) {
            lcdWriteChar(']');
        } else {
            lcdWriteChar('-');
        }
    }

    char score[5];
    snprintf(score, sizeof(score), " %d/%d", m2Hits, M2_TARGET_HITS);
    lcdPrint(score);
}

// === Module 3 (MPU6050 Gyro Stabilizer) ===
// Maps an acceleration axis [-M3_MAX_TILT_G .. +M3_MAX_TILT_G] to slots 0..6
static int mapAccelToSlot(float accelG) {
    float normalized = (accelG + M3_MAX_TILT_G) / (2.0f * M3_MAX_TILT_G);
    if (normalized < 0.0f) normalized = 0.0f;
    if (normalized > 1.0f) normalized = 1.0f;
    return static_cast<int>(normalized * (M3_SLOTS - 1) + 0.5f);
}

// Draws a 7-slot axis gauge: "X[---o---]" (10 chars total)
static void drawAxisGauge(char label, int bubbleSlot, int targetSlot, bool aligned) {
    lcdWriteChar(label);
    lcdWriteChar('[');
    for (int i = 0; i < M3_SLOTS; i++) {
        if (i == bubbleSlot) {
            lcdWriteChar(aligned ? CHAR_CHECK : 'o');
        } else if (i == targetSlot) {
            lcdWriteChar('=');
        } else {
            lcdWriteChar('-');
        }
    }
    lcdWriteChar(']');
}

static void initModule3() {
    // Pick targets in 1..5 (avoids extreme edges and flat-center 3,3)
    do {
        m3TargetX = 1 + (esp_random() % 5);
        m3TargetY = 1 + (esp_random() % 5);
    } while (m3TargetX == 3 && m3TargetY == 3);

    m3HoldTimeMs = 0.0f;
    ESP_LOGI(TAG, "M3 started -> Target X:%d, Y:%d", m3TargetX, m3TargetY);
}

static void updateModule3(float dtMs) {
    // 1. Read both axes and map each to slots 0..6
    int slotX = mapAccelToSlot(mpuGetAccelX());
    int slotY = mapAccelToSlot(mpuGetAccelY());

    bool alignedX = (slotX == m3TargetX);
    bool alignedY = (slotY == m3TargetY);

    // 2. Fill progress only while both axes are locked on target
    if (alignedX && alignedY) {
        m3HoldTimeMs += dtMs;
        if (m3HoldTimeMs >= M3_REQUIRED_MS) {
            changeState(GameState::MODULE_CLEARED);
            return;
        }
    } else {
        m3HoldTimeMs -= dtMs * 1.4f;
        if (m3HoldTimeMs < 0.0f) m3HoldTimeMs = 0.0f;
    }

    // RGB 2D alignment feedback: Green = both, Cyan = 1 axis, Blue = searching
    if (alignedX && alignedY) {
        rgbSetColor(0, 220, 0); // Green
    } else if (alignedX || alignedY) {
        rgbSetColor(0, 150, 180); // Cyan
    } else {
        rgbSetColor(0, 30, 200); // Blue
    }

    // 3. Draw Row 1: "X[---o---] 00:32" (16 chars exact)
    lcdSetCursor(0, 0);
    drawAxisGauge('X', slotX, m3TargetX, alignedX);
    char timerStr[12];
    snprintf(timerStr, sizeof(timerStr), " 00:%02d", timeSec());
    lcdPrint(timerStr);

    // 4. Draw Row 2: "Y[---=---]  ██.." (16 chars exact)
    lcdSetCursor(0, 1);
    drawAxisGauge('Y', slotY, m3TargetY, alignedY);
    lcdPrint("  ");

    // Draw 20-pixel fine progress bar at columns 12..15
    drawPixelProgressBar(12, 1, m3HoldTimeMs / M3_REQUIRED_MS);
}

// === Module 4 (Final Cut: LDR + physical wires) ===
// Each step = LDR state (DARK = covered / LITE = uncovered) + one wire to pull.
// The 3 wires come in a shuffled order, so every wire is used exactly once.
static void generateCutSequence() {
    int wireOrder[3] = {0, 1, 2};
    for (int i = 2; i > 0; i--) {
        int j = esp_random() % (i + 1);
        int tmp = wireOrder[i];
        wireOrder[i] = wireOrder[j];
        wireOrder[j] = tmp;
    }

    bool anyDark = false;
    for (int i = 0; i < M4_TOTAL_CUTS; i++) {
        m4SeqDark[i] = (esp_random() % 2) == 1;
        m4SeqWire[i] = wireOrder[i];
        anyDark = anyDark || m4SeqDark[i];
    }
    // Make sure the light sensor matters at least once per game
    if (!anyDark) {
        m4SeqDark[esp_random() % M4_TOTAL_CUTS] = true;
    }
}

static void initModule4() {
    generateCutSequence();
    wiresResetTracking();
    m4CutsDone    = 0;
    m4Showing     = true;
    m4NeedReplug  = !wiresAllConnected();
    m4ShowIndex   = 0;
    m4ShowTimerMs = 0.0f;
    m4FeedbackMs  = 0.0f;
    ESP_LOGI(TAG, "M4 started -> Memorize 3-wire sequence");
}

static void updateModule4(float dtMs) {
    // 1. Show brief penalty banner
    if (m4FeedbackMs > 0.0f) {
        m4FeedbackMs -= dtMs;
        lcdSetCursor(0, 1);
        lcdPrint("  -5s PENALTY!  ");
        rgbSetColor(255, 0, 0);
        return;
    }

    // Sampled every frame so the hysteresis and the ambient light keep tracking
    bool curDark = ldrIsCovered();

    // 2. If any wire is disconnected (before start or after a mistake), wait for replug
    if (m4NeedReplug) {
        if (wiresAllConnected()) {
            m4NeedReplug = false;
            wiresResetTracking();
        } else {
            lcdSetCursor(0, 1);
            lcdPrint("Plug: ");
            lcdWriteChar(wiresIsConnected(0) ? '.' : 'R');
            lcdWriteChar(' ');
            lcdWriteChar(wiresIsConnected(1) ? '.' : 'G');
            lcdWriteChar(' ');
            lcdWriteChar(wiresIsConnected(2) ? '.' : 'B');
            lcdPrint("     ");
            rgbSetColor(220, 130, 0);
            return;
        }
    }

    // 3. Phase A: Display the 3 combinations sequentially ("MEM 1: DARK+RED " = 16 chars)
    if (m4Showing) {
        m4ShowTimerMs += dtMs;
        if (m4ShowTimerMs >= M4_STEP_SHOW_MS) {
            m4ShowTimerMs = 0.0f;
            m4ShowIndex++;
            if (m4ShowIndex >= M4_TOTAL_CUTS) {
                m4Showing = false;
                wiresResetTracking();
                buzzerPlay(SoundEffect::TICK);
                return;
            }
        }

        lcdSetCursor(0, 1);
        if (m4ShowTimerMs > (M4_STEP_SHOW_MS - M4_STEP_GAP_MS)) {
            rgbOff();
            lcdPrint("                ");
        } else {
            rgbSetColor(160, 0, 200);
            const char *lightStr = m4SeqDark[m4ShowIndex] ? "DARK" : "LITE";
            const char *wireStr  = (m4SeqWire[m4ShowIndex] == 0) ? "RED"
                                 : (m4SeqWire[m4ShowIndex] == 1) ? "GRN" : "BLU";

            lcdPrint("MEM ");
            lcdWriteChar('0' + (m4ShowIndex + 1));
            lcdPrint(": ");
            lcdPrint(lightStr);
            lcdWriteChar('+');
            lcdPrint(wireStr);
            lcdWriteChar(' ');
        }
        return;
    }

    // 4. Phase B: Blind execution — pull the matching wire while the LDR is in the right state
    rgbOff();
    int pulledWire = wiresGetPulled();
    if (pulledWire != -1) {
        bool interlockReady = (pulledWire == m4SeqWire[m4CutsDone]) &&
                              (curDark    == m4SeqDark[m4CutsDone]);

        if (interlockReady) {
            m4CutsDone++;
            ESP_LOGI(TAG, "M4 WIRE %d CUT OK! (%d/%d)", pulledWire, m4CutsDone, M4_TOTAL_CUTS);

            if (m4CutsDone >= M4_TOTAL_CUTS) {
                changeState(GameState::DEFUSED);
                return;
            }
            buzzerPlay(SoundEffect::HIT);
        } else {
            ESP_LOGW(TAG, "M4 WRONG WIRE/STATE! -%ds penalty", M4_PENALTY_SEC);
            buzzerPlay(SoundEffect::PENALTY);
            timeLeftUs -= M4_PENALTY_SEC * 1000000LL;
            if (timeLeftUs <= 0) {
                timeLeftUs = 0;
                changeState(GameState::EXPLODED);
                return;
            }

            m4CutsDone    = 0;
            m4FeedbackMs  = 600.0f;
            m4NeedReplug  = true;
            m4Showing     = true;
            m4ShowIndex   = 0;
            m4ShowTimerMs = 0.0f;
            return;
        }
    }

    // Draw Row 2: "BLIND CUT    0/3" = cuts done / total (16 chars exact)
    lcdSetCursor(0, 1);
    lcdPrint("BLIND CUT    ");
    lcdWriteChar('0' + m4CutsDone); // cuts already done, same as in the log
    lcdWriteChar('/');
    lcdWriteChar('0' + M4_TOTAL_CUTS);
}

static void startNewGame() {
    currentModule = 1;
    timeLeftUs    = INITIAL_TIME_SEC * 1000000LL;
    initModule1();
    changeState(GameState::PLAYING);
}

// Draws the top row of the LCD with the current module name and the remaining time
static void drawHeader() {
    const char *names[4] = {"M1:DIST ", "M2:LIGHT", "M3:GYRO ", "M4:CUT  "};
    char line[24];
    snprintf(line, sizeof(line), "%s   00:%02d", names[currentModule - 1], timeSec());
    lcdSetCursor(0, 0);
    lcdPrint(line);
}

// Counts the global timer down by dtUs. When it reaches zero the bomb explodes.
// In the last 10 seconds a tick sound plays every time a full second passes.
static void updateGlobalTimer(int64_t dtUs) {
    int64_t prevUs = timeLeftUs;
    timeLeftUs -= dtUs;

    if (timeLeftUs <= 0) {
        timeLeftUs = 0;
        changeState(GameState::EXPLODED);
        return;
    }

    // Last 5 s: tick every 500 ms. Before that (10..6 s): tick every 1 s.
    bool lastFive = (timeLeftUs <= 5000000);
    int64_t step  = lastFive ? 500000 : 1000000;
    bool crossed  = ((timeLeftUs + step - 1) / step) != ((prevUs + step - 1) / step);
    if (crossed && timeLeftUs <= 10000000) {
        buzzerPlay(SoundEffect::TICK);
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

    int64_t dtUs = (lastUpdateUs == 0) ? 30000 : (nowUs - lastUpdateUs); // time since the previous frame
    float dtMs = dtUs / 1000.0f;
    lastUpdateUs = nowUs;

    switch (state) {
        case GameState::START_SCREEN:
            if (nowUs - lastAnimUs >= 300000) {
                lastAnimUs = nowUs;
                animFrame = 1 - animFrame;
                lcdSetCursor(0, 0);  lcdWriteChar(animFrame ? CHAR_BOMB_2 : CHAR_BOMB_1);
                lcdSetCursor(15, 0); lcdWriteChar(animFrame ? CHAR_BOMB_2 : CHAR_BOMB_1);
            }
            if (!wiresAllConnected()) {
                lcdSetCursor(0, 1);
                lcdPrint("Plug: ");
                lcdWriteChar(wiresIsConnected(0) ? '.' : 'R');
                lcdWriteChar(' ');
                lcdWriteChar(wiresIsConnected(1) ? '.' : 'G');
                lcdWriteChar(' ');
                lcdWriteChar(wiresIsConnected(2) ? '.' : 'B');
                lcdPrint("     ");
            } else {
                bool showStats = (((nowUs - stateEnterUs) / 2000000LL) % 2) == 1;
                lcdSetCursor(0, 1);
                if (showStats) {
                    int wins = storageGetWinCount();
                    if (wins > 0) {
                        char raw[36];
                        char line[40];
                        snprintf(raw, sizeof(raw), "Best:00:%02d (%dW)", storageGetBestTimeSec(), wins);
                        snprintf(line, sizeof(line), "%-16s", raw);
                        lcdPrint(line);
                    } else {
                        lcdPrint("No Record Yet   ");
                    }
                } else {
                    lcdPrint(" Press to Start ");
                }

                if (btnPressed) {
                    startNewGame();
                }
            }
            break;

        case GameState::PLAYING: {
            // the global timer is paused while Module 4 shows the sequence
            if (!(currentModule == 4 && m4Showing)) {
                updateGlobalTimer(dtUs);
            }
            if (state != GameState::PLAYING) break; // time ran out, we exploded, no need to continue

            if (currentModule != 3) {
                drawHeader();
            }

            switch (currentModule) {
                case 1:
                    updateModule1(dtMs);
                    break;
                case 2:
                    updateModule2(dtMs);
                    break;
                case 3:
                    updateModule3(dtMs);
                    break;
                case 4:
                    updateModule4(dtMs);
                    break;
                default:
                    break;
            }
            break;
        }
        case GameState::MODULE_CLEARED:
            // after 0.9s, go to the next module and return to PLAYING state
            if (nowUs - stateEnterUs >= 900000) {
                currentModule++;
                if (currentModule == 2) initModule2();
                if (currentModule == 3) initModule3();
                if (currentModule == 4) initModule4();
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