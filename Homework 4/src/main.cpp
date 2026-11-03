#include <Arduino.h>

const int buttonPin = 21;
const int lampPin = 18;
const int heartbeatPin = 2;

enum LampMode {
    MODE_OFF = 0,
    MODE_DIM = 1,
    MODE_FULL = 2,
    MODE_BLINK = 3
};

LampMode currentMode = MODE_OFF;

volatile bool buttonEventDetected = false;

enum ButtonState {
    IDLE,
    DEBOUNCING_PRESS,
    PRESSED,
    DEBOUNCING_RELEASE
};
ButtonState buttonState = IDLE;

unsigned long lastDebounceTime = 0;
const unsigned long debounceDelay = 50;

unsigned long buttonPressTime = 0;
const unsigned long longPressDuration = 1000;
bool longPressHandled = false;

unsigned long previousHeartbeatTime = 0;
const unsigned long heartbeatInterval = 500;
int heartbeatState = LOW;

unsigned long previousBlinkTime = 0;
const unsigned long blinkInterval = 500;
int blinkState = LOW;

void IRAM_ATTR handleButtonInterrupt() {
    buttonEventDetected = true;
}

void onConfirmedPress(unsigned long now) {
    buttonPressTime = now;
    longPressHandled = false;
}

void onConfirmedRelease(unsigned long now) {
    if (!longPressHandled) {
        currentMode = (LampMode)((currentMode + 1) % 4);
        Serial.print("Short Press -> Mode: ");
        Serial.println(currentMode);
    }
}

void setup() {
    Serial.begin(115200);

    pinMode(buttonPin, INPUT_PULLUP);
    pinMode(lampPin, OUTPUT);
    pinMode(heartbeatPin, OUTPUT);

    analogWrite(lampPin, 0);

    attachInterrupt(digitalPinToInterrupt(buttonPin), handleButtonInterrupt, FALLING);
}

void loop() {
    unsigned long currentMillis = millis();

    if (currentMillis - previousHeartbeatTime >= heartbeatInterval) {
        previousHeartbeatTime = currentMillis;
        heartbeatState = !heartbeatState;
        digitalWrite(heartbeatPin, heartbeatState);
    }

    switch (buttonState) {
        case IDLE:
            if (buttonEventDetected) {
                buttonEventDetected = false;
                buttonState = DEBOUNCING_PRESS;
                lastDebounceTime = currentMillis;
            }
            break;

        case DEBOUNCING_PRESS:
            if (digitalRead(buttonPin) == HIGH) {
                buttonState = IDLE;
            } else {
                if (currentMillis - lastDebounceTime >= debounceDelay) {
                    buttonState = PRESSED;
                    onConfirmedPress(currentMillis);
                }
            }
            break;

        case PRESSED:
            if (!longPressHandled && (currentMillis - buttonPressTime >= longPressDuration)) {
                currentMode = MODE_OFF;
                longPressHandled = true;
                Serial.println("Long Press -> Mode: OFF");
            }

            if (digitalRead(buttonPin) == HIGH) {
                buttonState = DEBOUNCING_RELEASE;
                lastDebounceTime = currentMillis;
            }
            break;

        case DEBOUNCING_RELEASE:
            if (digitalRead(buttonPin) == LOW) {
                buttonState = PRESSED;
            } else {
                if (currentMillis - lastDebounceTime >= debounceDelay) {
                    buttonState = IDLE;
                    onConfirmedRelease(currentMillis);
                }
            }
            break;
    }

    switch (currentMode) {
        case MODE_OFF:
            analogWrite(lampPin, 0);
            break;
        case MODE_DIM:
            analogWrite(lampPin, 64);
            break;
        case MODE_FULL:
            analogWrite(lampPin, 255);
            break;
        case MODE_BLINK:
            if (currentMillis - previousBlinkTime >= blinkInterval) {
                previousBlinkTime = currentMillis;
                blinkState = !blinkState;
                analogWrite(lampPin, blinkState ? 255 : 0);
            }
            break;
    }
}