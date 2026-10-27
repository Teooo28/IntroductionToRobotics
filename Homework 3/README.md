# Homework 3 - Fan Control and Status Panel

## Project Description
This project acts as a control panel for a ventilation system using an ESP32. A potentiometer works as a speed knob to control a fan, which is simulated here by the brightness of a white LED. An RGB LED acts as a status indicator, changing colors based on the current speed: Blue for low, Yellow for medium, and Red for high. A buzzer plays a short sound only when the speed enters the high level.

## Main Functionalities
* **ADC to PWM Conversion:** The ESP32 reads the potentiometer using a 12-bit ADC (values from 0 to 4095). Because the fan LED brightness is controlled via an 8-bit PWM signal, I mapped these readings to a 0-255 range. I also capped the minimum ADC threshold to fix some hardware ground bounce noise when the dial is at zero.
* **Non-Blocking Architecture:** The code runs completely without `delay()`, using `millis()` instead. This allows the built-in LED to blink continuously as a heartbeat without pausing the sensor readings or the LED updates.
* **Hysteresis Logic:** I added buffer zones between the speed levels to stop the RGB LED from flickering and the buzzer from triggering multiple times when the potentiometer sits right on the edge of a threshold.
* **Audio Alert:** Using a state-tracking variable, the buzzer plays a short 300ms tone strictly when entering the high-speed state, avoiding continuous ringing.

## Hardware Connections
* **Potentiometer:** `GPIO34` (Powered via 3.3V)
* **Fan LED (White):** `GPIO18` (in series with a 220Ω resistor)
* **RGB LED (Common Cathode):** `GPIO25` (Red), `GPIO26` (Green), `GPIO27` (Blue) — each in series with a 220Ω resistor
* **Passive Buzzer:** `GPIO23` (in series with a 220Ω resistor)
* **Heartbeat LED:** `GPIO2` (Built-in ESP32 LED)

## Schematics & Media
* **Circuit Schematic:**
  
 ![Circuit Schematic](./schematic.png)
* **Breadboard Assembly:**

  ![Assembled Circuit](./circuit_photo.jpg)
* **Video Demonstration:**

  [Watch the video here](INSERT_LINK)
