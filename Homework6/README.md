# Homework 6 - Three-Floor Elevator Controller

## Tech Stack
**C++ | ESP-IDF | FreeRTOS | Multicore Processing | Hardware PWM**

## System Overview
This project simulates a realistic, event-driven three-floor elevator control system using an ESP32. The system handles hardware inputs, maintains a message queue for pending requests, and coordinates multiple outputs without using blocking delays. 

**Hardware Component Roles:**
- **3x Pushbuttons:** Act as physical floor call buttons.
- **3x Pending LEDs:** Illuminate to indicate which floor requests have been registered and are waiting in the queue to be serviced.
- **1x Moving LED:** Blinks continuously while the elevator is in transit between floors.
- **1x 7-Segment Display:** Updates dynamically to show the current position of the elevator (passing through intermediate floors sequentially).
- **1x Passive Buzzer:** Provides auditory feedback (warnings and chimes) generated via hardware PWM.

## Main Functionalities
- **State Machine Architecture:** The main elevator logic operates on a precise 4-state machine (`DOORS_OPEN`, `DOORS_CLOSING`, `MOVING`, `DOORS_OPENING`). This structure allows the system to seamlessly handle travel delays, intermediate floor updates, and independent peripheral blinking without using blocking delays or busy-waiting loops.
- **7-Segment Bitmasking:** The current floor (1, 2, or 3) is displayed on a common-cathode 7-segment display without the need for external shift registers. The logic uses direct ESP32 GPIOs driven by 8-bit lookup tables (bitmasking) for optimized, hardware-level segment multiplexing.
- **LEDC Hardware PWM:** A passive buzzer generates two distinct auditory notifications: a rapid warning double-beep when doors are closing, and a harmonious two-tone "Ding-Dong" arrival chime. These are implemented directly via the ESP32's LEDC peripheral, ensuring PWM generation does not block the CPU.

---

## Bonus Implementations

The following advanced features were implemented beyond the mandatory assignment requirements:

### 1. Custom Sound Effects (Hardware PWM)
Different auditory notifications were implemented for distinct events using the ESP32's **LEDC peripheral**.
- **Door Closing:** A rapid double-beep warning at 1000 Hz.
- **Arrival:** A melodic, two-tone "Ding-Dong" chime (2000 Hz followed by 1500 Hz).
Generating frequencies via hardware timers ensures the CPU remains completely unblocked during sound playback.

### 2. Multiple FreeRTOS Tasks
The system is decoupled into two separate FreeRTOS tasks to separate concerns and avoid inconsistent shared states:
- **Task A (Input Handler):** Dedicated strictly to reading GPIO inputs, edge-detection, and software debouncing.
- **Task B (Elevator Controller):** Dedicated to consuming commands, updating the State Machine, and driving the display/LEDs.
- **Safe Communication:** The tasks communicate exclusively via a Thread-Safe **FreeRTOS Queue** (`xQueueSend` / `xQueueReceive`), ensuring requests are never lost when the elevator is busy.

### 3. Multicore Execution (`xTaskCreatePinnedToCore`)
The tasks are explicitly assigned to different CPU cores on the ESP32 to maximize hardware efficiency.
- **Architectural Rationale:** 
  - The `InputHandlerTask` is pinned to **Core 0**. High-frequency polling (every 10ms) requires uninterrupted execution to guarantee no button presses are missed during debouncing.
  - The `ElevatorControllerTask` is pinned to **Core 1**. Since this task heavily relies on `vTaskDelay` to simulate door mechanisms and transit times, placing it on a separate core ensures its sleeping cycles never block the input polling. Real-time logging (`ESP_LOGI`) demonstrates this clear task affinity.

### 4. Intelligent Floor Scheduling (Smart Stop)
Instead of a basic FIFO queue (where an elevator travels from 1 to 3, then goes back down to 2), a real-time queue-processing algorithm was implemented. 
- While the elevator is in the `MOVING` state, it continuously polls the internal request list. 
- **Behavior:** If traveling from Floor 1 to Floor 3 and a request for Floor 2 is intercepted mid-route, the elevator performs a **Smart Stop**. It halts at Floor 2, opens the doors, clears the pending LED, and then seamlessly resumes its initial journey to Floor 3.

---

## Hardware Setup
- **Microcontroller:** ESP32 DevKit V1
- **Floor Request Buttons:** (Configured as `GPIO_MODE_INPUT` with internal `GPIO_PULLUP_ENABLE`)
  - Floor 1 -> GPIO 19 | Floor 2 -> GPIO 21 | Floor 3 -> GPIO 22
- **Feedback Indicators:**
  - Floor LEDs -> GPIO 25 (F1), GPIO 26 (F2), GPIO 27 (F3)
  - Moving LED -> GPIO 23
  - Buzzer (LEDC_CHANNEL_0) -> GPIO 18
- **1-Digit 7-Segment Display (Common Cathode to GND):**
  - Segments (A, B, C, D, E, G) -> GPIO 32, 33, 4, 16, 17, 14 (protected by 220Ω resistors).

## Schematics & Media
- **Circuit Schematic:**
  
  <img src="./images/schematic.png" alt="Circuit Schematic" width="400">

- **Breadboard Assembly:**

  <img src="./images/circuit.jpeg" alt="Assembled Circuit" width="400">
  
- **Video Demonstration:**

  [Watch the video here](https://drive.google.com/file/d/1goX-yymPzmElbtn1QQ1Ao9xqBCEOZYX-/view?usp=sharing)