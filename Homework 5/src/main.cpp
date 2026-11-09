#include <Arduino.h>
// 74HC595 connections
const uint8_t dataPin = 23;  // DS
const uint8_t clockPin = 18; // SHCP
const uint8_t latchPin = 22; // STCP
// Four-digit display connections
const uint8_t displayDigits[4] = {25, 26, 27, 33};
const uint8_t displayCount = 4;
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

uint8_t displayBuffer[4] = {
    byteEncodings[1],
    byteEncodings[2],
    byteEncodings[3],
    byteEncodings[4]};
// Multiplexing timing
const uint32_t REFRESH_INTERVAL_MS = 2;
uint32_t lastRefreshMs = 0;
uint8_t currentDigit = 0;

void deactivateAllDigits()
{
    for (uint8_t i = 0; i < displayCount; i++)
    {
        digitalWrite(displayDigits[i], DIGIT_OFF);
    }
}

void activateDisplay(uint8_t displayNumber)
{
    deactivateAllDigits();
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

void setDisplayNumber(uint16_t number)
{
    // Keep only the last four decimal digits
    number %= 10000;
    // Fill the display from right to left
    for (int i = displayCount - 1; i >= 0; i--)
    {
        uint8_t digit = number % 10;
        displayBuffer[i] = byteEncodings[digit];
        number /= 10;
    }
}

void setup()
{
    pinMode(dataPin, OUTPUT);
    pinMode(clockPin, OUTPUT);
    pinMode(latchPin, OUTPUT);
    digitalWrite(dataPin, LOW);
    digitalWrite(clockPin, LOW);
    digitalWrite(latchPin, LOW);
    // Initially disable all four digits
    for (uint8_t i = 0; i < displayCount; i++)
    {
        pinMode(displayDigits[i], OUTPUT);
        digitalWrite(displayDigits[i], DIGIT_OFF);
    }
    // Initially turn off all segments
    writeReg(0b00000000);
    setDisplayNumber(4321);
}
void loop()
{
    refreshDisplay();
}