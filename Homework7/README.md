# Homework 7 - Sensor Arcade: Bomb Defusal

## Tech Stack
**C++ | ESP-IDF | FreeRTOS | LEDC PWM | ADC | I2C**

## Game Design

### Concept
**Bomb Defusal** is a time-pressured puzzle game inspired by *Keep Talking and Nobody Explodes*. A bomb is ticking and the player has to defuse it by clearing four modules, one after another, before the 60 second timer reaches zero. Every module uses a different sensor, so the player uses hands and body (distance, light, tilt) instead of a normal gamepad.

### Gameplay
The game has these states: **Start Screen -> Playing -> Module Cleared (short banner) -> Defused (win) / Exploded (game over) -> back to Start Screen**.

When the game starts, the global timer shows 60 seconds and counts down. The four modules are played in order:

1. **Module 1 - Distance Lock (HC-SR04):** a random target distance is chosen (10, 12, 14 or 16 cm). The player holds a hand over the sensor, inside the target window (from the target cm up to target + 2 cm), for **3 seconds**. If the hand leaves the window, the progress bar goes down faster than it went up.
2. **Module 2 - Optical Reflex (photoresistor):** a cursor `*` sweeps left and right on the second row. The player covers the photoresistor exactly when the cursor is on the target `[]`. **3 hits** clear the module and the cursor gets faster after every hit (130 ms -> 105 ms -> 80 ms per step). A miss costs **-5 seconds**.
3. **Module 3 - Gyro Stabilizer (MPU6050):** the player tilts the board so both bubbles (X and Y) go on their targets `=` and holds it steady for **2.5 seconds**. If one of the axes leaves the target, the progress goes down.
4. **Module 4 - Blind Cut (MPU6050 + photoresistor + button):** the game shows **3 combinations** (for example `LFT+DARK`), one at a time, and the player has to memorize them (the timer is paused while they are shown). After that the screen only says `BLIND CUT`. For each step the player must tilt the board (left / center / right), cover or uncover the photoresistor (DARK / LITE) and press the **CUT** button. A correct cut goes to the next step. A wrong cut costs **-5 seconds** and the sequence is shown again from step 1. After 3 correct cuts the bomb is defused.

If the timer reaches `00:00` at any moment, the bomb explodes. On the end screens, pressing the button restarts the game.

### Controls
| Input | What it does |
|---|---|
| HC-SR04 (ultrasonic) | Position of the hand marker in Module 1 (distance in cm) |
| Photoresistor (LDR) | "Fire" trigger in Module 2 (cover = hit). DARK / LITE choice in Module 4 |
| MPU6050 (accelerometer) | Two bubbles (X, Y) in Module 3. Left / center / right tilt in Module 4 |
| Pushbutton | Start / restart the game. **CUT** button in Module 4 |

No sensor just displays a value: every one of them changes what happens in the game.

### Feedback
**LCD (16x2), 8 custom characters (CGRAM):**
- Start screen: bomb with a burning fuse, 2 animation frames (changes every 300 ms).
- Game over screen: explosion, 2 animation frames (changes every 250 ms).
- Hand marker, target marker, check mark and filled block for the progress bars.
- Short banners: `MODULE x/4 ✓`, `-5s PENALTY!`, `BOMB DEFUSED`, `BOOOOOOM!!`.

**Buzzer (passive, 6 different sounds, played from a separate task so the game never freezes):**

| Sound | When | Notes |
|---|---|---|
| TICK | Every second in the last 10 seconds, end of memorizing in Module 4 | 1200 Hz, short beep |
| HIT | Hit in Module 2, correct cut in Module 4 | two quick rising notes (988 -> 1319 Hz) |
| MODULE_CLEAR | A module is completed | 660 -> 880 Hz |
| PENALTY | Miss in Module 2, wrong cut in Module 4 | low double note (220 -> 160 Hz) |
| WIN | Bomb defused | small melody C-E-G-C |
| BOOM | Bomb exploded | falling tone 400 -> 100 Hz |

### Screen Layout (16x2 LCD)
`*` and `^` are custom characters (bomb, hand marker). `✓` is the custom check mark and `█` is the custom filled block.

**Start screen**
```text
+----------------+
|* BOMB DEFUSAL *|
| Press to Start |
+----------------+
```

**Module 1 - Distance Lock** (`=` is the target, `^` is the player's hand, `✓` appears when the hand is on the target)
```text
+----------------+
|M1:DIST    00:57|
|[--^-=----] █...|
+----------------+
```

**Module 2 - Optical Reflex** (`*` is the cursor, `[]` is the target, score at the end)
```text
+----------------+
|M2:LIGHT   00:48|
|---*--[]---- 1/3|
+----------------+
```

**Module 3 - Gyro Stabilizer** (`o` is the bubble, `=` is the target)
```text
+----------------+
|X[---o=--] 00:41|
|Y[--=----]  ██..|
+----------------+
```

**Module 4 - Blind Cut** (memorizing phase, then blind phase)
```text
+----------------+     +----------------+
|M4:CUT     00:38|     |M4:CUT     00:30|
|MEM 1: LFT+DARK |     |BLIND CUT    1/3|
+----------------+     +----------------+
```

**Module cleared / Defused / Exploded**
```text
+----------------+   +----------------+   +----------------+
| MODULE 2/4  ✓  |   | ✓ BOMB DEFUSED |   |*  BOOOOOOM!!  *|
|[✓] [✓] [ ] [ ] |   |Time left: 37s  |   | Press: Restart |
+----------------+   +----------------+   +----------------+
```

---

## How the Sensors Affect the Game

### HC-SR04 (Module 1)
The distance is measured in a separate task every 60 ms. The game maps 4 - 22 cm to the 9 slots between `[` and `]` (2 cm per slot). The hand has to be in the same slot as the target for the progress bar to fill.

### MPU6050 (Module 3 and 4)
The accelerometer is read every 40 ms in its own task (range +-2 g). In Module 3 the X and Y values (+-0.6 g) are mapped to 7 slots each. In Module 4 only the Y axis is used and it is converted to LEFT / CENTER / RIGHT with **hysteresis** (enter LEFT/RIGHT at +-0.35 g, go back to CENTER at +-0.20 g) so the value does not jump around at the limit.

### Photoresistor (Module 2 and 4)
The LDR is in a voltage divider with a 10 kΩ resistor, so the ADC value goes **down** when the LDR is covered. At first the ADC value was compared with a percentage of the normal light, but that did not work in every room: in a bright room the ADC value is almost flat, so a finger changes it very little, while in a dark room even the shadow of a finger changes it a lot. The fix was to convert the ADC value back to the LDR resistance with the divider formula:

```
R_ldr = 10k * (4095 - raw) / raw
```

and to compare it with the resistance measured in normal light (the *ambient*):

```
ratio = R_ldr(now) / R_ldr(ambient)
```

- `ratio > 1.8` -> **covered**
- `ratio < 1.4` -> **uncovered** (two thresholds = hysteresis, so it does not flicker)

In the tests with a hand over the sensor the ratio was about 2.2 - 3.0, and the shadow of a finger a few cm away stayed under 1.6, in bright and in dark rooms.

The ambient is set at the start of Module 2 (non-blocking) and it slowly follows the room light while the sensor is uncovered, so a small light change does not break the game. In Module 2, a hit is counted only when the sensor goes from uncovered to covered (rising edge), so holding it covered does nothing.

---

## Hardware

### GPIO Assignments
| Component | Signal | ESP32 GPIO |
|---|---|---|
| LCD 16x2 | RS | 23 |
| LCD 16x2 | E | 22 |
| LCD 16x2 | D4 | 21 |
| LCD 16x2 | D5 | 19 |
| LCD 16x2 | D6 | 18 |
| LCD 16x2 | D7 | 17 |
| HC-SR04 | TRIG | 14 |
| HC-SR04 | ECHO (through voltage divider) | 27 |
| MPU6050 | SDA | 25 |
| MPU6050 | SCL | 26 |
| Photoresistor (LDR) | divider midpoint (ADC1 channel 6) | 34 |
| Buzzer (passive) | PWM (LEDC channel 0) | 32 |
| Button | to GND, internal pull-up | 33 |

### Wiring Details
- **LDR:** one leg to **3.3 V**, the other leg to GPIO 34 and to a **10 kΩ** resistor that goes to **GND**. That is why the ADC value goes down when the LDR is covered.
- **HC-SR04:** powered from **5 V**. ECHO outputs 5 V, but the ESP32 pins are 3.3 V only, so a voltage divider is used: **R1 = 2.2 kΩ** between ECHO and GPIO 27 and **R2 = 3.3 kΩ** between GPIO 27 and GND (about 3.0 V at the pin). TRIG goes directly to GPIO 14.
- **MPU6050:** powered from **3.3 V**, I2C address `0x68`.
- **LCD 16x2 (4-bit parallel mode):** powered from **5 V**, **RW connected to GND** (write only). Contrast (`V0`) is set with a **10 kΩ potentiometer** between 5 V and GND. The backlight (`A` / `K`) uses 5 V through a **220 Ω** resistor and GND.
- **Buzzer:** **passive**, driven with PWM from the LEDC peripheral, the other pin to GND.
- **Button:** one pin to GPIO 33, the other to GND (active LOW, using the internal pull-up of the ESP32).

### Schematic and Photo
- **Wiring diagram (Fritzing):**

  <img src="./docs/schematic.png" alt="Wiring diagram" width="500">

- **Assembled circuit:**

  <img src="./docs/circuit.jpeg" alt="Assembled circuit" width="500">

> TODO: add the two images in the `docs/` folder.

---

## Implementation Notes

- **Non-blocking game loop:** `app_main` calls `gameUpdate()` every 30 ms. There are no long delays in the game logic: animations, the timer and the sweeping cursor all use time measured with `esp_timer` (a delta time `dt` for every frame).
- **State machine:** `START_SCREEN`, `PLAYING`, `MODULE_CLEARED`, `DEFUSED`, `EXPLODED`. Each module has its own `init` and `update` function, and the current module is stored in one variable.
- **Separate FreeRTOS tasks** for the things that can be slow:
  - *buzzer task*: the game puts a sound in a queue (`buzzerPlay`) and the task plays it, so a melody never freezes the game;
  - *ultrasonic task*: measures the distance every 60 ms and keeps the last value;
  - *MPU6050 task*: reads the accelerometer every 40 ms and keeps the last value.
  The game only reads the last stored value, so it never waits for a sensor.
- **Global timer** is kept in microseconds and decreased by the real time between frames, so it stays correct even if a frame is a bit slower. It is paused while Module 4 shows the sequence. The penalty is subtracted directly from it.
- **Button debounce:** 50 ms, and the function returns a single "pressed" event.
- **LCD driver:** own driver for the 4-bit mode, with 8 custom characters loaded once at start. Each module redraws the full line, so no leftovers remain on the screen.
- **Errors do not crash the game:** if the ADC read fails, the last value is used. If the MPU6050 does not answer at start, an error is logged and the game still starts (only the tilt modules do not respond).

### Logging
The game prints the important events with `ESP_LOGI` / `ESP_LOGW` (115200 baud), for example:

```text
I (12687) LDR: Ambient light calibrated: 2458
I (12687) GAME: M2 started -> Target center: 3
I (17067) GAME: M2 HIT! (1/3)
W (25587) GAME: M2 MISS! -5s penalty
I (19977) GAME: Module 2 CLEARED!
I (29067) GAME: State -> DEFUSED! Time left: 37s
```

---

## Build and Flash
The project is a PlatformIO project (`platformio.ini`) that uses the ESP-IDF framework for an ESP32 DevKit.

```text
pio run -t upload
pio device monitor
```

---

## Video Demonstration
> TODO: add the link here.

[Watch the video here](#)
