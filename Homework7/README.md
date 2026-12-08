# Homework 7 - Sensor Arcade: Bomb Defusal

## Tech Stack
**C++ | ESP-IDF | FreeRTOS | LEDC PWM | ADC | I2C**

## Game Design

### Concept
**Bomb Defusal** is a time-pressured puzzle game inspired by *Keep Talking and Nobody Explodes*. A bomb is ticking and the player has to defuse it by clearing four modules, one after another, before the 40 second timer reaches zero. Every module uses a different sensor, so the player uses hands and body (distance, light, tilt) instead of a normal gamepad.

### Gameplay
The game has these states: **Start Screen -> Playing -> Module Cleared (short banner) -> Defused (win) / Exploded (game over) -> back to Start Screen**.

When the game starts, the global timer shows 40 seconds and counts down. The four modules are played in order:

1. **Module 1 - Distance Lock (HC-SR04):** a random target distance is chosen (10, 12, 14 or 16 cm). The player holds a hand over the sensor, inside the target window (from the target cm up to target + 2 cm), for **3 seconds**. If the hand leaves the window, the progress bar goes down faster than it went up.
2. **Module 2 - Optical Reflex (photoresistor):** a cursor `*` sweeps left and right on the second row. The player covers the photoresistor exactly when the cursor is on the target `[]`. **3 hits** clear the module and the cursor gets faster after every hit (130 ms -> 105 ms -> 80 ms per step). A miss costs **-5 seconds**.
3. **Module 3 - Gyro Stabilizer (MPU6050):** the player tilts the board so both bubbles (X and Y) go on their targets `=` and holds it steady for **2.5 seconds**. If one of the axes leaves the target, the progress goes down.
4. **Module 4 - Blind Cut (photoresistor + wires):** the game shows **3 combinations** (for example `DARK+RED`), one at a time, and the player has to memorize them (the timer is paused while they are shown). After that the screen only says `BLIND CUT 0/3`. For each step the player must **pull out the requested wire** (RED / GRN / BLU) while the photoresistor is covered (`DARK`) or uncovered (`LITE`), as shown in the combination. The wires come in a random order and every wire is used once. A correct cut goes to the next step. A wrong wire or a wrong light state costs **-5 seconds**, all the wires have to be plugged back in (the screen shows which one is missing) and the sequence is shown again from step 1. After 3 correct cuts the bomb is defused.

If the timer reaches `00:00` at any moment, the bomb explodes. On the end screens, pressing the button restarts the game.

**High score (saved in flash):** after every win the game saves the best time (the fastest defuse, so the lower the better, calculated as 40 s minus the seconds left) and the total number of wins. The data is kept in NVS, so it stays after a reset or after the power is turned off. On the start screen the second row alternates every 2 seconds between `Press to Start` and the record (for example `Best:00:26 (3W)`). If no game was won yet, it shows `No Record Yet`.

### Controls
| Input | What it does |
|---|---|
| HC-SR04 (ultrasonic) | Position of the hand marker in Module 1 (distance in cm) |
| Photoresistor (LDR) | "Fire" trigger in Module 2 (cover = hit). In Module 4 it must be covered (DARK) or uncovered (LITE) when a wire is pulled |
| MPU6050 (accelerometer) | Two bubbles (X, Y) in Module 3 |
| Pushbutton | Start / restart the game |
| Wires (3 jumper wires: red, green, blue) | Pulling a wire out is the "cut" in Module 4 |

No sensor just displays a value: every one of them changes what happens in the game.

### Feedback
**LCD (16x2), 8 custom characters (CGRAM):**
- Start screen: bomb with a burning fuse, 2 animation frames (changes every 300 ms).
- Game over screen: explosion, 2 animation frames (changes every 250 ms).
- Hand marker, target marker, check mark and filled block for the progress bars. The hold progress bar in Module 1 and 3 is drawn with one extra custom character that is redrawn at runtime (partial block), so the 4 cells fill pixel by pixel (20 steps) and not in 4 big jumps.
- Short banners: `MODULE x/4 ✓`, `-5s PENALTY!`, `BOMB DEFUSED` (or `NEW RECORD!` when the fastest time is beaten), `BOOOOOOM!!`.

**Buzzer (passive, 6 different sounds, played from a separate task so the game never freezes):**

| Sound | When | Notes |
|---|---|---|
| TICK | Every second between 10 and 5 seconds left, then every 0.5 seconds in the last 5 seconds (faster ticking for more tension), end of memorizing in Module 4 | 1200 Hz, short beep |
| HIT | Hit in Module 2, correct cut in Module 4 | two quick rising notes (988 -> 1319 Hz) |
| MODULE_CLEAR | A module is completed | 660 -> 880 Hz |
| PENALTY | Miss in Module 2, wrong cut in Module 4 | low double note (220 -> 160 Hz) |
| WIN | Bomb defused | small melody C-E-G-C |
| BOOM | Bomb exploded | falling tone 400 -> 100 Hz |

**RGB LED (a color hint that follows the game, not just decoration):**

| Where | Color | Meaning |
|---|---|---|
| Start screen | dim blue | waiting for the button |
| Module 1 | green / yellow / red | hand on the target / one slot (2 cm) away / far away or no hand |
| Module 2 | green / dim blue | cursor on the target / cursor elsewhere |
| Module 3 | green / cyan / blue | both axes aligned / one axis aligned / none aligned |
| Module 4 (memorizing) | purple | a combination is shown (LED off in the short gap between steps) |
| Module 4 (waiting for wires) | orange | a wire is unplugged, all wires must be plugged back in |
| Module 4 (blind phase) | off | no hints, it is a blind cut |
| Penalty (module 2 and 4) | red | the `-5s PENALTY!` banner is shown |
| Module cleared | green | short banner between modules |
| Bomb defused | bright green | win |
| Bomb exploded | red | game over |

### Screen Layout (16x2 LCD)
`*` and `^` are custom characters (bomb, hand marker). `✓` is the custom check mark and `█` is the custom filled block (the last cell of the bar can be a partial block).

**Start screen**
```text
+----------------+   +----------------+
|* BOMB DEFUSAL *|   |* BOMB DEFUSAL *|
| Press to Start |   |Best:00:26 (3W) |
+----------------+   +----------------+
```
The second row alternates every 2 seconds between the two versions.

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

**Module 4 - Blind Cut** (memorizing phase, waiting for wires, then blind phase with cuts done / total)
```text
+----------------+     +----------------+     +----------------+
|M4:CUT     00:38|     |M4:CUT     00:34|     |M4:CUT     00:30|
|MEM 1: DARK+RED |     |Plug: R . .     |     |BLIND CUT    0/3|
+----------------+     +----------------+     +----------------+
```
In the `Plug:` screen a letter (R / G / B) shows the wire that is still unplugged and a dot shows a plugged wire.

**Module cleared / Defused / Exploded**
```text
+----------------+   +----------------+   +----------------+
| MODULE 2/4  ✓  |   | ✓ BOMB DEFUSED |   |*  BOOOOOOM!!  *|
|[✓] [✓] [ ] [ ] |   |Time:00:23  #3  |   | Press: Restart |
+----------------+   +----------------+   +----------------+
```

---

## How the Sensors Affect the Game

### HC-SR04 (Module 1)
The distance is measured in a separate task every 60 ms. The game maps 4 - 22 cm to the 9 slots between `[` and `]` (2 cm per slot). The hand has to be in the same slot as the target for the progress bar to fill.

### MPU6050 (Module 3)
The accelerometer is read every 40 ms in its own task (range +-2 g). The X and Y values (+-0.6 g) are mapped to 7 slots each, and a bubble is on its target when its slot is the same as the target slot.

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

The ambient is set at the start of Module 2 (non-blocking) and it slowly follows the room light while the sensor is uncovered, so a small light change does not break the game. In Module 2, a hit is counted only when the sensor goes from uncovered to covered (rising edge), so holding it covered does nothing. In Module 4 the same covered / uncovered state is checked at the moment a wire is pulled (the sensor is read in every frame, so the state is always up to date).

### Wires (Module 4)
The three wires are digital inputs with the internal pull-up. A wire that connects the pin to GND is "plugged" (LOW), and when the wire is pulled out the pin goes HIGH. A pull is accepted only if the pin stays HIGH for 2 frames in a row (about 60 ms), so a contact that shakes for a moment is not counted as a cut. If a wire is missing at the start of the module or after a mistake, the game waits until all wires are plugged back in.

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
| Buzzer (passive) | PWM (LEDC channel 0) | 12 |
| Button | to GND, internal pull-up | 33 |
| RGB LED | R (red) | 16 |
| RGB LED | G (green) | 5 |
| RGB LED | B (blue) | 15 |
| Wire RED | to GND, internal pull-up | 13 |
| Wire GREEN | to GND, internal pull-up | 32 |
| Wire BLUE | to GND, internal pull-up | 4 |

### Wiring Details
- **LDR:** one leg to **3.3 V**, the other leg to GPIO 34 and to a **10 kΩ** resistor that goes to **GND**. That is why the ADC value goes down when the LDR is covered.
- **HC-SR04:** powered from **5 V**. ECHO outputs 5 V, but the ESP32 pins are 3.3 V only, so a voltage divider is used: **R1 = 2.2 kΩ** between ECHO and GPIO 27 and **R2 = 3.3 kΩ** between GPIO 27 and GND (about 3.0 V at the pin). TRIG goes directly to GPIO 14.
- **MPU6050:** powered from **3.3 V**, I2C address `0x68`.
- **LCD 16x2 (4-bit parallel mode):** powered from **5 V**, **RW connected to GND** (write only). Contrast (`V0`) is set with a **10 kΩ potentiometer** between 5 V and GND. The backlight (`A` / `K`) uses 5 V through a **220 Ω** resistor and GND.
- **Buzzer:** **passive**, driven with PWM from the LEDC peripheral, the other pin to GND. GPIO 12 is a strapping pin of the ESP32 (it must be LOW at boot), but the buzzer goes to GND, so the pin stays LOW and booting is not affected.
- **Button:** one pin to GPIO 33, the other to GND (active LOW, using the internal pull-up of the ESP32).
- **RGB LED:** **common cathode** (the long leg goes to GND). Each color pin (R, G, B) goes to its GPIO through its own **220 Ω** resistor. If an LED with common anode is used, `RGB_COMMON_ANODE` in `rgb.cpp` must be set to `true`.
- **Wires (Module 4):** three jumper wires, each one connects its GPIO (RED = 13, GREEN = 32, BLUE = 4) to **GND**. The pins use the internal pull-up, so a plugged wire reads LOW and a pulled wire reads HIGH. Each wire has a **1 kΩ resistor in series** (between the GPIO and the wire), to limit the current if a wire is plugged into 5 V by mistake (about 1 mA instead of a short circuit). The resistor does not change the reading: with the internal pull-up (about 45 kΩ) a plugged wire still gives about 0.07 V, which is a clear LOW.

### Schematic and Photo
- **Wiring diagram (Fritzing):**

  <img src="./docs/schematic.png" alt="Wiring diagram" width="500">

- **Assembled circuit:**

  <img src="./docs/circuit.jpeg" alt="Assembled circuit" width="500">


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
- **RGB LED:** each color is a PWM channel (LEDC timer 1, channels 1-3, 8 bit, 5 kHz), separate from the buzzer (timer 0), so the two never disturb each other. The active module sets the color in every frame, so the LED always shows the current state and nothing blocks.
- **LCD driver:** own driver for the 4-bit mode, with 7 custom characters loaded once at start and the 8th one (partial block of the progress bar) rewritten at runtime. Each module redraws the full line, so no leftovers remain on the screen.
- **NVS storage (`storage.cpp`):** the best time and the win count are read once at boot and kept in RAM, and written to flash (`nvs_set_i32` + `nvs_commit`) only when a game is won. The game reads the cached values, so it never waits for the flash while playing.
- **Errors do not crash the game:** if the ADC read fails, the last value is used. If the MPU6050 does not answer at start, an error is logged and the game still starts (only Module 3 does not respond).

### Logging
The game prints the important events with `ESP_LOGI` / `ESP_LOGW` (115200 baud), for example:

```text
I (12687) LDR: Ambient light calibrated: 2458
I (12687) GAME: M2 started -> Target center: 3
I (17067) GAME: M2 HIT! (1/3)
W (25587) GAME: M2 MISS! -5s penalty
I (19977) GAME: Module 2 CLEARED!
I (29067) GAME: State -> DEFUSED! Time: 23s, Wins: 3, NewRec: 1
I (29072) STORAGE: NVS saved -> Best: 23s, Wins: 3
```

---

## Bonus Features
These are the parts that go beyond the minimum requirements (they do not interfere with the mandatory ones):

- **High score saved with NVS:** the fastest defuse time and the total number of wins are kept in flash, so they survive a restart or a power off. The record is shown on the start screen and `NEW RECORD!` appears on the win screen.
- **Additional sensors:** the game uses three sensors from the lab (HC-SR04, MPU6050 and the photoresistor), and each one controls its own module. The photoresistor is used in two different ways (reflex in Module 2, light state in Module 4).
- **Physical wire-cutting interaction:** in Module 4 the player pulls real wires out of the breadboard (3 wires read with the internal pull-up, with 1 kΩ series resistors for protection). It is combined with the light state, so the player has to memorize the sequence and do two things at once.
- **Additional actuator (RGB LED):** a common cathode RGB LED shows the state of the game (module colors, proximity in Module 1, alignment in Module 3, red for penalty / explosion, green for win). It is driven with PWM on its own LEDC timer.
- **Advanced graphics:** custom characters with 2-frame animations (bomb, explosion) and a progress bar made with a **dynamic CGRAM update**: one custom character is rewritten at runtime, so the 4-cell bar fills pixel by pixel (20 steps).
- **Advanced sounds:** 6 different context-dependent sound effects (tick, hit, module clear, penalty, win, boom). The tick gets faster in the last 5 seconds (every 0.5 s) to build tension.
- **More complex gameplay:** four different mini-games in a single run with a global timer, a time penalty system and a memory challenge. Module 2 also gets faster after every hit (130 -> 105 -> 80 ms), so the difficulty grows inside the module.
- **Automatic light calibration (original feature):** the photoresistor threshold is not fixed. It uses the resistance ratio compared to the ambient light, which is tracked slowly, so the game works in a bright or in a dark room without changing the code.

---

## Build and Flash
The project is a PlatformIO project (`platformio.ini`) that uses the ESP-IDF framework for an ESP32 DevKit.

```text
pio run -t upload
pio device monitor
```

---

## Video Demonstration

[Watch the video here](https://drive.google.com/file/d/1IlxcLoAcKWwRvjIkGSFFgxifU4AYGyBY/view?usp=sharing)
