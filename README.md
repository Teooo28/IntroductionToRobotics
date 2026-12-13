# 🤖 Introduction to Robotics

This repository contains all laboratory assignments and homework projects completed for the **Introduction to Robotics** course at the **Faculty of Mathematics and Computer Science (FMI), University of Bucharest**.

> **📁 How to navigate this repository:**  
> Every assignment lives in its own dedicated folder. Open any folder below to find its **individual `README.md`** with full project explanations, hardware setup, circuit schematics, source code, and demo media.

---

## 📋 Projects Overview

| Folder | Project | Key Concepts & Hardware | Environment |
| :--- | :--- | :--- | :--- |
| [`Homework 1 & 2`](./Homework2) | **Basic Electrical Circuits** | Ohm's Law, Kirchhoff's Laws (KVL/KCL), RC charging/discharging time constants | Falstad Circuit Simulator |
| [`Homework 3`](./Homework3) | **Fan Control & Status Panel** | 12-bit ADC to 8-bit PWM conversion, potentiometer, RGB LED with hysteresis thresholds, non-blocking 4-note buzzer alert | ESP32 · PlatformIO (C++) |
| [`Homework 4`](./Homework4) | **Smart Lamp Controller** | 4-state software debouncing state machine, `FALLING` hardware interrupts, non-blocking `millis()` timing, multi-mode LED control | ESP32 · PlatformIO (C++) |
| [`Homework 5`](./Homework5) | **"Stop the Counter!" Reaction Game** | 74HC595 shift register, 4-digit 7-segment display, analog joystick, non-blocking state machine, custom difficulty & edit modes | ESP32 · PlatformIO (C++) |
| [`Homework 6`](./Homework6) | **3-Floor Elevator Controller** | FreeRTOS tasks, multicore execution, FIFO request queue, real-time state management | ESP32 · FreeRTOS |
| [`Homework 7`](./Homework7) | **Bomb Defusal Game** | Modular firmware architecture, 16x2 LCD with custom pixel progress bar, HC-SR04 ultrasonic sensor, MPU6050 IMU, LDR, passive buzzer, RGB LED, 3 defusal wires (1 kΩ safety resistors), NVS persistent high scores | ESP32 · Native ESP-IDF |

---

## 🛠️ Tech Stack & Tools

* **Microcontroller:** ESP32
* **Languages:** C / C++
* **Frameworks & RTOS:** Arduino Framework (PlatformIO), Native ESP-IDF, FreeRTOS
* **Simulation & Schematics:** Falstad Circuit Simulator, Fritzing
* **IDE & Tooling:** Visual Studio Code, PlatformIO, Git / GitHub

---

## 👩‍💻 Author

**Andra Teodora Aghirasimoae**  
Computer Science Student — Faculty of Mathematics and Computer Science, University of Bucharest
