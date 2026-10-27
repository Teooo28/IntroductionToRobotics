# Homework 2 - Basic Electrical Circuits

## 1. Series Circuit (5V DC)
**Description:** 
For this part, I built a series circuit using a 5V power source, two resistors (R1 and R2), and a red LED. The assignment required the LED current to be between 5 and 20 mA, so I calculated the resistor values to get exactly 20 mA.

**Theoretical Calculations:**
- Source voltage: 5V
- LED voltage drop: ~2V (standard for a red LED)
- Target current: 20 mA (which is 0.02 A)
- Total resistance needed using Ohm's Law: 
  * R = (5V - 2V) / 0.02A = 150 Ohms.
- Since the task requires at least two resistors, I split the 150 Ohms into:
  * R1 = 100 Ohms
  * R2 = 50 Ohms

**Voltage Drops and Power Dissipation:**
- For R1 (100 Ohms): 
  * Voltage = 0.02A * 100 Ohms = 2V
  * Power = 2V * 0.02A = 0.04W (40 mW)
- For R2 (50 Ohms): 
  * Voltage = 0.02A * 50 Ohms = 1V
  * Power = 1V * 0.02A = 0.02W (20 mW)

**KVL (Kirchhoff's Voltage Law) Verification:**
KVL says that the sum of all voltage drops must equal the source voltage. 
* 2V (from R1) + 1V (from R2) + 2V (from the LED) = 5V. 
This perfectly matches the source, so KVL is verified.

**Simulation Results (Falstad):**
When running the circuit in Falstad, the values validate the theory. The current is around 18-20 mA (depending on the simulator's exact LED model), and the voltage drops across both resistors match my calculations perfectly.

**Circuit Screenshot:**

<img width="1278" height="1100" alt="Screenshot 2026-10-18 205123" src="https://github.com/user-attachments/assets/17a85d60-06fb-41fe-a83f-c5aeaa3f38a0" />

---

## 2. Parallel Circuit (9V DC)
**Description:** 
For the second part, I built a parallel circuit using a 9V power source. The circuit splits into two parallel branches, and each branch has one resistor and one red LED. The assignment required different currents for each branch, both between 5 and 20 mA. I chose 10 mA for the first branch and 20 mA for the second.

**Theoretical Calculations:**
- Source voltage: 9V
- LED voltage drop: ~2V (standard red LED)
- Voltage remaining for resistors in each branch: 
  * 9V - 2V = 7V.
- Branch 1 target current: 10 mA (0.01 A)
  * Branch 1 resistance: R1 = 7V / 0.01A = 700 Ohms.
- Branch 2 target current: 20 mA (0.02 A)
  * Branch 2 resistance: R2 = 7V / 0.02A = 350 Ohms.

**Currents and Power Dissipation:**
- Branch 1 (R1 = 700 Ohms): 
  * Current = 10 mA
  * Power = 7V * 0.01A = 0.07W (70 mW)
- Branch 2 (R2 = 350 Ohms): 
  * Current = 20 mA
  * Power = 7V * 0.02A = 0.14W (140 mW)
- Total circuit current: 
  * 10 mA + 20 mA = 30 mA

**KCL and KVL Verification:**
- KCL (Kirchhoff's Current Law): The total current entering the parallel junction (30 mA) equals the sum of the currents leaving it on each branch (10 mA + 20 mA). KCL is verified.
- KVL (Kirchhoff's Voltage Law): For each parallel loop, the sum of voltage drops equals the source. 
  * Branch 1: 7V (R1) + 2V (LED) = 9V. 
  * Branch 2: 7V (R2) + 2V (LED) = 9V. 
KVL is verified.

**Simulation Results (Falstad):**
The simulator shows the currents splitting into the two branches exactly as calculated. The LED with the 350 Ohm resistor is visibly brighter because it receives more current, confirming the theoretical current distribution.

**Circuit Screenshot:**

<img width="1272" height="1098" alt="Screenshot 2026-10-18 205921" src="https://github.com/user-attachments/assets/09b4f97b-f386-49ce-b090-28491dbc4358" />

---

## 3. RC Circuit (12V DC)

### Part A: Capacitors in Series
**Description:** 
I built an RC circuit using a 12V power source, a push button, a red LED, two resistors, and two 1000 uF capacitors connected in series. I chose larger capacitors (1000 uF) and a 1000 Ohm resistor to make the fade-out effect clearly visible. I used a 100 Ohm resistor near the switch to safely limit the initial charging current. Pressing the button charges the capacitors, and releasing it makes the LED fade out gradually.

**Theoretical Calculations (Series Configuration):**
- Equivalent Capacitance (C_eq): 
  * For capacitors in series: (1000 * 1000) / (1000 + 1000) = 500 uF (which is 0.0005 F).
- Charging Time Constant (Tau): 
  * The capacitors charge through the 100 Ohm resistor. 
  * Tau = 100 Ohms * 0.0005 F = 0.05 seconds.
- Discharging Time Constant (Tau): 
  * When the button is released, the capacitors discharge through both resistors (1100 Ohms total). 
  * Tau = 1100 Ohms * 0.0005 F = 0.55 seconds.

**Threshold Times (Target = 6V):**
I chose a threshold of 6V (half of the source voltage) to calculate the time (t) needed during charging and discharging.
- Charging (from 0V to 6V): 
  * Time = -0.05 * ln(1 - (6/12)) = 0.034 seconds.
- Discharging (from 12V to 6V): 
  * Time = -0.55 * ln(6/12) = 0.38 seconds.

**Simulation Results:**
With these values, the RC time constant is well balanced. In the Falstad simulation, pressing the button charges the circuit almost instantly, and when released, the LED clearly fades out over more than a second, accurately reflecting the calculated 0.55 seconds discharging time constant.

**Circuit Screenshot:**

<img width="1258" height="1078" alt="image" src="https://github.com/user-attachments/assets/a54785dc-5092-428b-9cd5-5c29071a8e8d" />

### Part B: Capacitors in Parallel
**Description:** 
For the final configuration, I kept the exact same components (12V source, 100 Ohm and 1000 Ohm resistors, red LED) but connected the two 1000 uF capacitors in parallel. This allows a direct comparison with the series circuit. By placing them in parallel, the total capacity to store energy increases, which makes the LED fade out much slower.

**Theoretical Calculations (Parallel Configuration):**
- Equivalent Capacitance (C_eq): 
  * For parallel configurations, capacitors add up. 
  * C_eq = 1000 + 1000 = 2000 uF (which is 0.002 F).
- Charging Time Constant (Tau): 
  * The capacitors charge through the 100 Ohm resistor. 
  * Tau = 100 Ohms * 0.002 F = 0.2 seconds.
- Discharging Time Constant (Tau): 
  * When releasing the button, they discharge through both resistors (1100 Ohms total). 
  * Tau = 1100 Ohms * 0.002 F = 2.2 seconds.

**Threshold Times (Target = 6V):**
Using the same 6V threshold to calculate the times:
- Charging (from 0V to 6V): 
  * Time = -0.2 * ln(1 - (6/12)) = 0.138 seconds.
- Discharging (from 12V to 6V): 
  * Time = -2.2 * ln(6/12) = 1.52 seconds.

**Simulation Results:**
Comparing this to the series configuration, the RC time constant here is four times larger. In the Falstad simulation, the fade-out effect is very pronounced and easy to see with the naked eye. The LED stays lit and slowly dims over a few seconds, perfectly matching the 2.2 seconds discharging time constant.

**Circuit Screenshot:**

<img width="1268" height="1090" alt="image" src="https://github.com/user-attachments/assets/3918a697-2ea4-4522-b33e-a31905eb97db" />

---

## Conclusion
Through this assignment, I successfully applied fundamental circuit laws (Ohm's Law, KVL, and KCL) and verified them using the Falstad simulator. The practical comparison between series and parallel RC configurations clearly demonstrated how equivalent capacitance dictates the time constants and the visual fade-out effect of the LEDs. The calculated theoretical values matched the simulation measurements perfectly across all implemented circuits.
