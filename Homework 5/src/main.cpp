#include <Arduino.h>

// 74HC595 connections
const uint8_t dataPin = 23;  // DS
const uint8_t clockPin = 18; // SHCP
const uint8_t latchPin = 22; // STCP

// Four-digit display connections
const uint8_t displayDigits[4] = {25, 26, 27, 33};
const uint8_t displayCount = 4;

// Joystick
const uint8_t JOY_X = 34;  // X axis
const uint8_t JOY_Y = 35;  // Y axis
const uint8_t JOY_SW = 32; // Button

// Set according to your display type
const bool COMMON_ANODE = false;
// Display control logic
const uint8_t DIGIT_ON = COMMON_ANODE ? HIGH : LOW;
const uint8_t DIGIT_OFF = COMMON_ANODE ? LOW : HIGH;

// Segment order: A B C D E F G DP
const uint8_t byteEncodings[16] = {
    0b11111100, // 0
    0b01100000, // 1
    0b11011010, // 2
    0b11110010, // 3
    0b01100110, // 4
    0b10110110, // 5
    0b10111110, // 6
    0b11100000, // 7
    0b11111110, // 8
    0b11110110, // 9
    0b11101110, // A
    0b00111110, // b
    0b10011100, // C
    0b01111010, // d
    0b10011110, // E
    0b10001110  // F
};

const uint8_t BLANK_DIGIT = 0b00000000; // every segment off
uint8_t displayBuffer[4] = {BLANK_DIGIT, BLANK_DIGIT, BLANK_DIGIT, BLANK_DIGIT};

// Multiplexing timing
const uint32_t REFRESH_INTERVAL_MS = 2;
uint32_t lastRefreshMs = 0;
uint8_t currentDigit = 0;

// game logic
enum GameState
{
  STATE_INIT,
  STATE_PLAYING,
  STATE_STOPPED,
  STATE_HACKER_MODE
};
GameState gameState = STATE_INIT;

const uint16_t TARGET_VALUE = 5000;
const uint16_t START_VALUE = 9999;
const uint32_t COUNTDOWN_SPEED_MS = 1; // 1 unit per 1 ms (~5 seconds from 9999 to 5000)

uint16_t currentValue = TARGET_VALUE;
uint32_t lastCountdownUpdateMs = 0;

// Debouncing Joystick
bool lastButtonReading = HIGH;
bool buttonState = HIGH;
uint32_t lastDebounceTime = 0;
const uint32_t DEBOUNCE_DELAY = 50;

// Long press detection
uint32_t buttonPressStartTime = 0;
bool isLongPressDetected = false;
const uint32_t LONG_PRESS_DURATION = 2000; // 2 seconds for long press

// Hacker mode
int8_t hackerDigitIndex = 3; // Index of the digit being modified in hacker mode
const uint8_t DP_MASK = 0b00000001; // Mask for the decimal point

enum DifficultyLevel
{
  EASY,
  MEDIUM,
  HARD
};
DifficultyLevel difficulty = EASY;

enum JoyAxisStateY
{
  AXIS_Y_CENTER,
  AXIS_Y_UP,
  AXIS_Y_DOWN
};
JoyAxisStateY lastYState = AXIS_Y_CENTER;

enum JoyAxisStateX
{
  AXIS_X_CENTER,
  AXIS_X_LEFT,
  AXIS_X_RIGHT
};
JoyAxisStateX lastXState = AXIS_X_CENTER;

// Function to get countdown speed based on difficulty
uint32_t getCountdownSpeed()
{
  if (difficulty == EASY)
  {
    return 4; // 1 unit per 4 ms
  }
  else if (difficulty == MEDIUM)
  {
    return 2; // 1 unit per 2 ms
  }
  else // HARD
  {
    return 1; // 1 unit per 1 ms
  }
}

// Function to print the current difficulty level
void printDifficulty()
{
  Serial.print("Difficulty: ");
  if (difficulty == EASY)
  {
    Serial.println("EASY");
  }
  else if (difficulty == MEDIUM)
  {
    Serial.println("MEDIUM");
  }
  else // HARD
  {
    Serial.println("HARD");
  }
}

void deactivateAllDigits()
{
  for (uint8_t i = 0; i < displayCount; i++)
  {
    digitalWrite(displayDigits[i], DIGIT_OFF);
  }
}

void activateDisplay(uint8_t displayNumber)
{
  if (displayNumber < displayCount)
  {
    digitalWrite(displayDigits[displayNumber], DIGIT_ON);
  }
}

// Manually transmit an 8-bit segment pattern
void writeReg(uint8_t logicalPattern)
{
  // Convert logical segments to electrical levels
  uint8_t pattern = COMMON_ANODE
                        ? static_cast<uint8_t>(~logicalPattern)
                        : logicalPattern;
  digitalWrite(latchPin, LOW);
  // Transmit 8 bits, MSB first
  for (int i = 7; i >= 0; i--)
  {
    // Extract the current bit
    uint8_t bit = (pattern >> i) & 0x01;
    // Generate the clock signal manually
    digitalWrite(clockPin, LOW);
    digitalWrite(dataPin, bit);
    digitalWrite(clockPin, HIGH);
    digitalWrite(clockPin, LOW);
  }
  // Update the parallel outputs
  digitalWrite(latchPin, HIGH);
}

void refreshDisplay()
{
  uint32_t now = millis();
  // Is it time to refresh the next digit?
  if (now - lastRefreshMs < REFRESH_INTERVAL_MS)
  {
    return;
  }
  lastRefreshMs = now;
  // Prevent ghosting
  deactivateAllDigits();
  // Update the segments for the current digit
  writeReg(displayBuffer[currentDigit]);
  // Enable the selected digit
  activateDisplay(currentDigit);
  // Move to the next digit
  currentDigit = (currentDigit + 1) % displayCount;
}

// Update the display buffer with a new number
void setDisplayNumber(uint16_t number)
{
  if (number > 9999)
    number = 9999;

  for (int i = displayCount - 1; i >= 0; i--)
  {
    if (number > 0 || i == displayCount - 1)
    {
      uint8_t digit = number % 10;
      displayBuffer[i] = byteEncodings[digit];
      number /= 10;
    }
    else
    {
      displayBuffer[i] = BLANK_DIGIT;
    }
  }
}

// game logic functions
void stopGame()
{
  gameState = STATE_STOPPED;
  int error = abs((int)currentValue - (int)TARGET_VALUE);

  Serial.println("\n--- GAME STOPPED ---");
  Serial.print("Target:\t\t");
  Serial.println(TARGET_VALUE);
  Serial.print("Stopped at:\t");
  Serial.println(currentValue);
  Serial.print("Error:\t\t");
  Serial.println(error);

  if (error == 0)
  {
    Serial.println("PERFECT STOP! YOU WIN!");
  }
}

void startGame()
{
  gameState = STATE_PLAYING;
  currentValue = START_VALUE;
  lastCountdownUpdateMs = millis();
  Serial.println("\n--- GAME STARTED ---");
}

void resetGame()
{
  gameState = STATE_INIT;
  currentValue = TARGET_VALUE;
  setDisplayNumber(currentValue);
  Serial.println("\n--- GAME RESET ---");
  Serial.print("Waiting to start. Target: ");
  Serial.println(TARGET_VALUE);
  Serial.print("Current difficulty: ");
  printDifficulty();
}

void updateHackerModeDisplay()
{
  setDisplayNumber(currentValue);
  displayBuffer[hackerDigitIndex] |= DP_MASK; // Turn on the decimal point for the selected digit
}

// reading joystick input with debouncing
void readJoystick()
{
  // Read the button state with debouncing
  bool reading = digitalRead(JOY_SW);
  if (reading != lastButtonReading)
  {
    lastDebounceTime = millis();
  }

  // If the button state has been stable for the debounce delay, update the button state
  if ((millis() - lastDebounceTime) > DEBOUNCE_DELAY)
  {
    if (reading != buttonState)
    {
      buttonState = reading;
      if (buttonState == LOW)
      {
        buttonPressStartTime = millis();
        isLongPressDetected = false;

        if (gameState == STATE_PLAYING)
        {
          stopGame();
        }
      }
    }
  }

  // Check for long press
  if (buttonState == LOW && !isLongPressDetected)
  {
    if ((millis() - buttonPressStartTime) >= LONG_PRESS_DURATION)
    {
      isLongPressDetected = true;
      if (gameState == STATE_STOPPED)
      {
        gameState = STATE_HACKER_MODE;
        hackerDigitIndex = 3; // Start with the rightmost digit
        Serial.println("\n*** [HACKER MODE ACTIVATED] ***");
        updateHackerModeDisplay();
      }
      else if (gameState == STATE_HACKER_MODE)
      {
        gameState = STATE_STOPPED;
        Serial.println("\n*** [HACKER MODE DEACTIVATED] ***");
        setDisplayNumber(currentValue);
        int newError = abs((int)currentValue - (int)TARGET_VALUE);
        Serial.print("New Value:\t"); Serial.println(currentValue);
        Serial.print("New Error:\t"); Serial.println(newError);
      }
    }
  }
  lastButtonReading = reading;

  // Read joystick axes
  int16_t xValue = analogRead(JOY_X);
  int16_t yValue = analogRead(JOY_Y);

  // Center the joystick if one axis is dominant
  int16_t xDiff = abs(xValue - 2048);
  int16_t yDiff = abs(yValue - 2048);

  if (xDiff > yDiff)
  {
    yValue = 2048; // Center Y if X is dominant
  }
  else
  {
    xValue = 2048; // Center X if Y is dominant
  }

  JoyAxisStateX currentXState = AXIS_X_CENTER;
  if (xValue < 1000)
  {
    currentXState = AXIS_X_LEFT;
  }
  else if (xValue > 3000)
  {
    currentXState = AXIS_X_RIGHT;
  }

  // edge detection for X-axis movement only when in INIT state
  if (currentXState != lastXState)
  {
    if (gameState == STATE_INIT)
    {
      if (currentXState == AXIS_X_RIGHT)
      {
        // Easy -> Medium -> Hard -> Easy
        if (difficulty == EASY)
          difficulty = MEDIUM;
        else if (difficulty == MEDIUM)
          difficulty = HARD;
        else if (difficulty == HARD)
          difficulty = EASY;
        printDifficulty();
      }
      else if (currentXState == AXIS_X_LEFT)
      {
        // Hard -> Medium -> Easy -> Hard
        if (difficulty == EASY)
          difficulty = HARD;
        else if (difficulty == MEDIUM)
          difficulty = EASY;
        else if (difficulty == HARD)
          difficulty = MEDIUM;
        printDifficulty();
      }
    }

    if (gameState == STATE_HACKER_MODE)
    {
      if (currentXState == AXIS_X_RIGHT)
      {
        // Move to the next digit to the right
        hackerDigitIndex = (hackerDigitIndex + 1) % displayCount;
        updateHackerModeDisplay();
      }
      else if (currentXState == AXIS_X_LEFT)
      {
        // Move to the next digit to the left
        hackerDigitIndex = (hackerDigitIndex - 1 + displayCount) % displayCount;
        updateHackerModeDisplay();
      }
    }
    lastXState = currentXState;
  }

  JoyAxisStateY currentYState = AXIS_Y_CENTER;
  if (yValue < 1000)
  {
    currentYState = AXIS_Y_UP;
  }
  else if (yValue > 3000)
  {
    currentYState = AXIS_Y_DOWN;
  }

  // Handle Y-axis movement only when in PLAYING state
  if (currentYState != lastYState)
  {
    if (currentYState == AXIS_Y_UP && (gameState == STATE_INIT || gameState == STATE_STOPPED))
    {
      startGame();
    }
    else if (currentYState == AXIS_Y_DOWN && gameState == STATE_STOPPED)
    {
      resetGame();
    }

    if (gameState == STATE_HACKER_MODE)
    {
      const uint16_t weights[4] = {1000, 100, 10, 1};
      uint16_t w = weights[hackerDigitIndex];

      uint8_t currentDigitValue = (currentValue / w) % 10;

      if (currentYState == AXIS_Y_UP)
      {
        if (currentDigitValue < 9)
        {
          currentValue += w;
        }
        else
        {
          currentValue -= 9 * w; // Wrap around to 0
        }
      }
      else if (currentYState == AXIS_Y_DOWN)
      {
        if (currentDigitValue > 0)
        {
          currentValue -= w;
        }
        else
        {
          currentValue += 9 * w; // Wrap around to 9
        }
      }
      updateHackerModeDisplay();
    }
    lastYState = currentYState;
  }
}

void setup()
{
  Serial.begin(115200);

  pinMode(dataPin, OUTPUT);
  pinMode(clockPin, OUTPUT);
  pinMode(latchPin, OUTPUT);
  digitalWrite(dataPin, LOW);
  digitalWrite(clockPin, LOW);
  digitalWrite(latchPin, LOW);
  pinMode(JOY_SW, INPUT_PULLUP);

  // Initially disable all four digits
  for (uint8_t i = 0; i < displayCount; i++)
  {
    pinMode(displayDigits[i], OUTPUT);
    digitalWrite(displayDigits[i], DIGIT_OFF);
  }

  // Initially turn off all segments
  writeReg(0b00000000);
  resetGame();
}
void loop()
{
  refreshDisplay();

  readJoystick();

  if (gameState == STATE_PLAYING)
  {
    uint32_t now = millis();
    uint32_t countdownSpeed = getCountdownSpeed();

    if (now - lastCountdownUpdateMs >= countdownSpeed)
    {
      uint32_t steps = (now - lastCountdownUpdateMs) / countdownSpeed;
      if (currentValue > steps)
      {
        currentValue -= steps;
      }
      else
      {
        currentValue = 0;
      }

      lastCountdownUpdateMs += steps * countdownSpeed;
      setDisplayNumber(currentValue);

      if (currentValue == 0)
      {
        stopGame();
      }
    }
  }
}