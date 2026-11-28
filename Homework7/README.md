## Game Design

### Concept
**Bomb Defusal** is a time-pressured physical puzzle game inspired by *Keep Talking and Nobody Explodes*. The player must disarm a ticking bomb by clearing four sequential hardware modules before the global countdown reaches zero. Instead of standard arcade movement, each physical sensor acts as a real-world defusal tool—measuring hand distance, light blocking, and tilt stability.

### Gameplay
The game flows through four main states: **Start Screen**, **Active Gameplay**, **Defused (Win)** / **Exploded (Game Over)**, and **Restart**.

Once started, a 60-second global timer begins counting down and the player must complete four modules in order:
1. **Module 1 – Frequency Lock (HC-SR04):** Hold your hand within the target distance window until the lock progress bar fills continuously for 2 seconds.
2. **Module 2 – Optical Reflex (Photoresistor):** A cursor sweeps across the screen. Cover the photoresistor right as it passes through the target zone (`[X]`). Three successful hits clear the module, with speed increasing after each hit. Missing triggers a `-5s` time penalty.
3. **Module 3 – Gyro Stabilizer (MPU6050):** Tilt the IMU board to guide a balance indicator into the center zone and hold it steady for 2 seconds.
4. **Module 4 – Final Cut (LDR + MPU6050 + Button):** Three wires (`W1`, `W2`, `W3`) appear on screen. Cover the photoresistor to reveal which wire is safe (UV scan), tilt the MPU6050 to highlight that wire, and press the physical **CUT** button. Cutting the right wire disarms the bomb; cutting the wrong one triggers an instant explosion.

If the timer hits `00:00` at any point, the bomb explodes. Pressing the button on the end screen restarts the game.

### Controls
* **HC-SR04 (Ultrasonic):** Controls the frequency cursor position in Module 1 based on hand distance.
* **Photoresistor (LDR):** Triggers the reflex capture in Module 2 and activates the wire scanner in Module 4 when covered.
* **MPU6050 (IMU):** Controls the balance bubble in Module 3 and selects between wires (`W1` / `W2` / `W3`) in Module 4 via left/right tilt.
* **Pushbutton:** Starts/restarts the game and acts as the **CUT** trigger in Module 4.

### Feedback
* **Visual (16x2 LCD):** Custom 5×8 CGRAM characters for an animated burning-fuse bomb on the start screen, progress/target markers, safe/danger wire icons, and a multi-frame explosion animation on failure. Brief status banners (`MODULE CLEARED!`, `-5s PENALTY!`) confirm key events.
* **Audio (Passive Buzzer):** Distinct non-blocking sound effects for module completion, penalty errors, victory melody, and explosion. To avoid audio fatigue, countdown warning ticks only play during the final seconds.

### Screen Layout (16×2 LCD)

**Start Screen** (animated fuse):
```text
+----------------+
| * BOMB DEFUSAL |
| Press to Start |
+----------------+