# Homework 4 - Smart Lamp Controller

## Project Description
This project implements a smart lamp controlled by a single pushbutton using an ESP32. The lamp features multiple lighting modes (OFF, DIM, FULL, BLINK, and a bonus BREATHE effect). A built-in LED acts as a continuous system heartbeat. The application successfully distinguishes between short presses to cycle through modes and long presses to immediately turn the lamp off, utilizing hardware interrupts and software debouncing for highly responsive and reliable input handling.

## Main Functionalities
- **Operating Modes & Press Detection:** The system supports multiple modes cycled by a short press (confirmed upon button release). A long press (held for over 1000ms) acts as an override to instantly turn the lamp OFF. I also implemented a bonus "Breathe" mode using a mathematical wave based on `millis()` to smoothly fade the LED in and out.
- **Non-Blocking Timing:** The code runs entirely without `delay()`, relying exclusively on `millis()`. This allows the heartbeat LED, the lamp's blink/breathe effects, and the button hold duration to be tracked simultaneously without freezing the microcontroller.
- **Debouncing via State Machine:** To fix the mechanical bouncing of the physical button, I built a 4-step state machine (`IDLE`, `DEBOUNCING_PRESS`, `PRESSED`, `DEBOUNCING_RELEASE`). It requires the signal to be perfectly stable for 50ms before validating a press or a release, safely ignoring the physical noise.
- **Interrupt-Assisted Button Handling:** Instead of continuously polling the button pin in the background, a `FALLING` hardware interrupt wakes up the system. The Interrupt Service Routine (ISR) is kept extremely short (just flipping a volatile boolean flag), leaving the heavy lifting and debouncing to the main loop.
- **Interrupt Statistics (Bonus Feature):** I added a serial monitor tracker to compare the raw hardware interrupt triggers against the software-confirmed presses. This proves the debouncing works, showing how one physical press generates multiple hardware bounces that get successfully filtered into a single logical event.

## Hardware Setup
* **Microcontroller:** ESP32 Dev Module
* **Pushbutton:** Connected to `GPIO 21` and `GND` (Active-Low configuration using `INPUT_PULLUP`).
* **Smart Lamp (External LED):** Connected to `GPIO 18` via a 220Ω current-limiting resistor to `GND`.
* **Heartbeat LED:** Built-in ESP32 LED (`GPIO 2`).

## Schematics & Media
- **Circuit Schematic:**
  
  <img src="./images/schematic.png" alt="Circuit Schematic" width="400">

- **Breadboard Assembly:**

  <img src="./images/circuit.jpeg" alt="Assembled Circuit" width="400">
  
- **Video Demonstration:**

  [Watch the video here](https://drive.google.com/file/d/1z6FwMu3OaUYQyZ7pYG-cwds-I5MW0U_k/view?usp=sharing)