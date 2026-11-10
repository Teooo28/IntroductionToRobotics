# Homework 5 - Stop the Counter!

## Project Description
This project implements a reaction-based countdown game using an ESP32, a 74HC595 shift register, a 4-digit 7-segment display, and an analog joystick. The objective is to stop a fast-running countdown as close as possible to a predetermined target number. The system relies entirely on non-blocking logic (`millis()`), bitwise operations, and an underlying state machine, ensuring precise timing and a highly responsive user experience without using any third-party display libraries.

## Main Functionalities
- **State Machine Architecture:** The game logic is cleanly divided into distinct states (`INIT`, `PLAYING`, `STOPPED`). This ensures that joystick inputs are processed correctly based on the current context (e.g., preventing the game from restarting while the countdown is actively running).
- **Non-Blocking Logic & Precise Timing:** The core of the game runs entirely without `delay()`. The display multiplexing, joystick polling, and countdown calculations use `millis()` and time-delta tracking. The system recalculates elapsed intervals dynamically to prevent "timer drift" and ensure the countdown speed remains mathematically precise regardless of loop execution times.
- **Hardware Abstraction & Bitwise Control:** The 4-digit display is controlled exclusively via the 74HC595 shift register using direct byte transmissions (`writeReg`). All digits and characters are encoded as 8-bit masks, and logical operations (such as bit shifting) handle the serial data transfer to the physical pins.
- **Leading Zeros Suppression:** A dynamic formatting algorithm ensures that the display blanking is applied correctly. For instance, `0042` is cleanly displayed as `42`, while a true zero result remains visible as a single `0` on the rightmost digit.
- **Joystick Input Handling:** Hardware debouncing and edge-detection logic are applied to the pushbutton (SW) to prevent multiple triggers from a single press.

## Hardware Setup
- **Microcontroller:** ESP32 DevKit
- **Shift Register:** 74HC595 (Powered by 3.3V)
  - Data (DS) -> GPIO 23
  - Clock (SHCP) -> GPIO 18
  - Latch (STCP) -> GPIO 22
- **Display Module:** 4-Digit 7-Segment Display (Common Cathode)
  - Digit Selection (D1–D4) -> GPIO 25, 26, 27, 33
  - Segments (A-G, DP) routed through 1 kΩ current-limiting resistors to the 74HC595 Q0-Q7 outputs.
- **Thumb Joystick:** (Powered by 3.3V)
  - VRx (Horizontal) -> GPIO 34
  - VRy (Vertical) -> GPIO 35
  - SW (Pushbutton) -> GPIO 32 (Configured with internal `INPUT_PULLUP`)

## Bonus Implementations

- **Anti-Diagonal Joystick Filtering:** The analog X and Y axes are transformed into a stable directional D-pad by calculating the dominant axis displacement. This filters out accidental diagonal movements.
- **Difficulty Levels:** Implemented a system allowing the player to toggle between EASY, MEDIUM, and HARD modes by moving the joystick LEFT/RIGHT while in the `INIT` state. The difficulty directly scales the countdown speed (e.g., from 1ms/unit down to 4ms/unit), and the current level is printed to the Serial Monitor.
- **Hacker Mode (Secret Edit Feature):** A hidden feature activated by performing a **Long Press (holding the joystick button for 2 seconds)** while the game is in the `STOPPED` state. 
  - **Visual Cue:** The decimal point (DP) of the currently selected digit illuminates continuously as a visual "cursor" to indicate the active edit mode.
  - **Controls:** The player navigates between the digits using joystick LEFT/RIGHT and alters the value using UP/DOWN. The logic uses positional mathematical weights (1000, 100, 10, 1) and modulo arithmetic to safely manipulate the display without overflow issues.
  - **Saving:** Holding the button again for 2 seconds exits the mode, committing the "fake" score and recalculating the error in the Serial Monitor.

## Schematics & Media
- **Circuit Schematic:**
  
  <img src="./images/schematic.png" alt="Circuit Schematic" width="400">

- **Breadboard Assembly:**

  <img src="./images/circuit.jpeg" alt="Assembled Circuit" width="400">
  
- **Video Demonstration:**

  [Watch the video here](https://drive.google.com/file/d/1OBnhnlyuTsu0kIIJvhPBJUrS2uBmcqzx/view?usp=sharing)