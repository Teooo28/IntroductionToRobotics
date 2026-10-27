#include <Arduino.h>

const int potPin = 34;
const int fanLedPin = 18;
const int redPin = 25;
const int greenPin = 26;
const int bluePin = 27;
const int buzzerPin = 23;
const int builtInLedPin = 2;

unsigned long previousMillisHeartbeat = 0;
bool builtInLedState = LOW;

unsigned long previousMillisDebug = 0;
const int debugInterval = 500;

int currentLevel = 0; 
int previousLevel = 0;

// Date pentru melodia non-blocantă (Arpegiu de notificare: Do-Mi-Sol-Do)
const int melody[] = {523, 659, 784, 1047}; 
const int noteDurations[] = {150, 150, 150, 400}; // Durata fiecărei note în milisecunde
const int totalNotes = 4;

int currentNote = 0;
unsigned long previousNoteMillis = 0;
bool isMelodyPlaying = false;

void setup() {
  Serial.begin(115200);
  pinMode(fanLedPin, OUTPUT);
  pinMode(redPin, OUTPUT);
  pinMode(greenPin, OUTPUT);
  pinMode(bluePin, OUTPUT);
  pinMode(buzzerPin, OUTPUT);
  pinMode(builtInLedPin, OUTPUT);
}

void loop() {
  unsigned long currentMillis = millis();

  // System Heartbeat
  if (currentMillis - previousMillisHeartbeat >= 500) {
    previousMillisHeartbeat = currentMillis;
    builtInLedState = !builtInLedState;
    digitalWrite(builtInLedPin, builtInLedState);
  }

  // Fan Speed Control - Resolved the hardware ground bounce issue by capping the minimum ADC threshold to 270 and constraining PWM limits.
  int potValue = analogRead(potPin);
  int pwmValue = map(potValue, 270, 4095, 0, 255);
  if (pwmValue < 0) pwmValue = 0;
  if (pwmValue > 255) pwmValue = 255;
  analogWrite(fanLedPin, pwmValue);

  // Hysteresis Implementation - Prevents RGB flickering and multiple buzzer triggers by introducing buffer zones between state transitions.
  if (currentLevel == 0) {
    if (potValue < 1400) currentLevel = 1;
    else if (potValue <= 2700) currentLevel = 2;
    else currentLevel = 3;
  } 
  else if (currentLevel == 1 && potValue >= 1400) {
    currentLevel = 2;
  } else if (currentLevel == 2) {
    if (potValue < 1300) currentLevel = 1;
    if (potValue > 2800) currentLevel = 3;
  } else if (currentLevel == 3 && potValue <= 2700) {
    currentLevel = 2;
  }

  // RGB Status Indicator
  if (currentLevel == 1) {
    // LOW: Blue
    digitalWrite(redPin, LOW);
    digitalWrite(greenPin, LOW);
    digitalWrite(bluePin, HIGH);
  } else if (currentLevel == 2) {
    // MEDIUM: Yellow
    digitalWrite(redPin, HIGH);
    digitalWrite(greenPin, HIGH);
    digitalWrite(bluePin, LOW);
  } else if (currentLevel == 3) {
    // HIGH: Red
    digitalWrite(redPin, HIGH);
    digitalWrite(greenPin, LOW);
    digitalWrite(bluePin, LOW);
  }

  // Sound Notifications
  if (currentLevel == 3 && previousLevel != 3) {
    isMelodyPlaying = true;
    currentNote = 0;
    tone(buzzerPin, melody[currentNote]);
    previousNoteMillis = currentMillis;
  }
  previousLevel = currentLevel;

  if (isMelodyPlaying) {
    if (currentMillis - previousNoteMillis >= noteDurations[currentNote]) {
      currentNote++;
      if (currentNote < totalNotes) {
        tone(buzzerPin, melody[currentNote]);
        previousNoteMillis = currentMillis;
      } else {
        noTone(buzzerPin);
        isMelodyPlaying = false;
      }
    }
  }

  // Serial Debugging
  if (currentMillis - previousMillisDebug >= debugInterval) {
    previousMillisDebug = currentMillis;
    Serial.print("ADC: "); Serial.print(potValue);
    Serial.print(" | PWM: "); Serial.print(pwmValue);
    Serial.print(" | Level: ");
    if (currentLevel == 1) Serial.println("LOW");
    else if (currentLevel == 2) Serial.println("MEDIUM");
    else Serial.println("HIGH");
  }
}
