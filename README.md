# Smart Parking Assistant – Model-Based Design on STM32

## 1. Overview

A parking assistant that measures the distance to an obstacle with an HC-SR04
ultrasonic sensor and warns the driver with 4 LEDs on an STM32F407G-DISC1 board.
The logic was designed and tested in Simulink/Stateflow (model-based design),
and the C code running on the board is generated with Embedded Coder.

**Highlights**
- Controller split into 4 units (2 Stateflow charts, 2 MATLAB Functions), shared by simulation and STM32 model as a single file
- 15 numbered requirements (1 superseded), each traced to simulation tests, on-target tests or code inspection
- 100% decision coverage per unit; 100% MC/DC on the ParkController state machine
- SIL back-to-back: generated C identical to the model (0 mismatches)
- 6 engineering findings, incl. 2 fail-unsafe cases (blind zone, floating ECHO pin) found and fixed on target

![CRITICAL – object close](docs/images/board_critical.jpeg)
![SAFE – no obstacle](docs/images/board_safe.jpeg)

## 2. What it does

| Distance | State | LED |
|---|---|---|
| ≥ 30 cm or no echo | SAFE | green steady |
| 20–30 cm | WARNING | orange blinking slowly (400 ms) |
| 10–20 cm | DANGER | red blinking (200 ms) |
| < 10 cm, or touching | CRITICAL | blue blinking fast (100 ms) |
| sensor broken / at startup | SENSOR_ERROR | all 4 on |

Blink half-periods are rounded up to the 60 ms task rate (actual 420 / 240 / 120 ms).

To avoid flickering, the controller separates the raw zone (from the latest reading) from the confirmed parking state.
A new zone is accepted only after 3 consecutive readings agree (about 180 ms), so a single wrong echo cannot change the LEDs.

At startup the system shows SENSOR_ERROR (all 4 LEDs on) until 3 valid readings are confirmed, so it never shows "safe" before it has actually measured.
A sensor fault (distance 0, e.g. a disconnected echo wire) also gives SENSOR_ERROR.

Very close to the sensor (blind zone), the HC-SR04 returns no echo, which would normally look like "no obstacle". After a CRITICAL reading the controller
therefore holds CRITICAL (blue blinking) while the echo is missing, and returns to SAFE only after about 2 s without a valid close reading (REQ-15).
Touching the sensor stays blue; lifting the hand gives green after about 2 s.

## 3. Architecture

```
HC-SR04 ──> park_sensor_read_cm (C driver, PA1/PA2)
               │ dist_cm (uint16)
               ▼
 ┌──────────── SmartParkingCtrl.slx (hardware-free logic) ────────────┐
 │ ZoneClassifier ──> ParkController ──> LedDriver ──> LedMapper      │
 │ (MATLAB Fcn)       (Stateflow)        (Stateflow)   (MATLAB Fcn)   │
 │ dist → raw zone    debounce + hold    blinking      state → 4 LEDs │
 └────────────────────────────────────────────────────────────────────┘
               │ led_green / orange / red / blue
               ▼
         GPIOD PD12–PD15
```

The control logic (SmartParkingCtrl.slx) contains no hardware access, so it can be tested in Simulink Test harnesses on the PC without the board.
The same file is referenced by both the simulation model and the STM32 model; only the sensor driver and GPIO blocks differ.
Blocks that need memory between samples (debounce, blinking) are Stateflow charts; stateless mappings (distance → zone, state → LEDs) are MATLAB Function blocks.

## 4. Model-based workflow

| # | Step | Tools used | Why |
|---|---|---|---|
| 1 | Project setup | MATLAB Project, Git, Data Dictionary (`SmartParking.sldd`) | All thresholds and the state enum are defined once, versioned in Git, and shared by all models |
| 2 | Design | Simulink, Stateflow (`SmartParkingCtrl.slx`) | Logic is visible and simulated before any hardware exists |
| 3 | Unit testing | Test harnesses, Test Sequence, Test Manager, coverage | Every requirement (REQ-xx) has a test; coverage proves every branch was executed |
| 4 | Software-in-the-loop (SIL) | Generated C run on the PC against the same tests | Proves the generated code behaves exactly like the model |
| 5 | Code generation | Embedded Coder, MISRA C:2023 modeling checks | Code is generated from the tested model, not rewritten by hand |
| 6 | Integration and on-target test | STM32CubeMX, C Caller (sensor driver), T-HW tests | Real sensor and LEDs; final check on the board |

The idea of this workflow is to find bugs early, on the PC, with automatic requirements-based tests. Each later step (generated code in SIL,
then the real board) is then checked to still behave the same as the tested model, so the board is the final confirmation rather than the place where bugs are first found.

## 5. Verification

Requirements are listed in [docs/requirements.md](docs/requirements.md); each has an ID (REQ-xx) and is linked to the tests that verify it (T-REQxx-yy for simulation, T-HW-xx on the board).

| Level | What it checks | Result |
|---|---|---|
| Unit tests (Simulink Test, 4 harnesses) | Each unit meets its requirements | All pass |
| Structural coverage | Tests execute every decision | 100% decision coverage per unit; ParkController also 100% condition and MC/DC |
| SIL back-to-back | Generated C matches the model | 4/4 LED outputs identical, 0 mismatches |
| On-target (STM32F407G-DISC1) | Real sensor, LEDs, watchdog | All T-HW tests pass, incl. blind zone and disconnected echo wire |

Coverage shows the tests exercise every decision; the assertions in each test show the outputs are correct.
The lower coverage of the SIL scenario is expected, since it only compares model and generated code on one scenario.
Full test report (all suites + coverage): [docs/TestReport.pdf](docs/TestReport.pdf)

## 6. Engineering findings

### LED started dark after a zone change (REQ-10)
- **Problem:** In the hand-written C version, a new blinking zone started in its OFF phase, so after moving closer the driver briefly saw no light.
- **Found by:** Boundary test of the LED driver: zone change during the ON phase and during the OFF phase (TC_Blink_REQ06_10).
- **Fix:** New requirement REQ-10: the new zone's LED turns on immediately.
- **Lesson:** Test state changes at every phase of a timer, not just one.

### Dead logic removed with coverage analysis
- **Problem:** A saturation check on the blind-zone counter (hold_cnt) could never be false, because the chart leaves that state before the limit is reached.
- **Found by:** Decision coverage stuck at 94% on ParkController.
- **Fix:** Removed the unreachable check; coverage 100%, all tests still pass.
- **Lesson:** Coverage below 100% means either a missing test or dead code; both need action.

### Stale copy of the controller caught by SIL
- **Problem:** When the controller was moved into its own file (SmartParkingCtrl.slx), the original block in SmartParking.slx stayed as an independent copy. After a requirement change (REQ-14), the unit tests still passed — but they were running on the old copy.
- **Found by:** SIL back-to-back test: model and generated code gave different outputs.
- **Fix:** Replaced the copy with a Subsystem Reference, so both models use one single file.
- **Lesson:** A passing test only means something if you know exactly which logic it ran. Keep a single source for each unit.

### Blind zone: touching the sensor showed green (REQ-15)
- **Problem:** Closer than ~2 cm, the HC-SR04 returns no echo, which the driver correctly reports as "far" (REQ-13). An object touching the sensor therefore showed SAFE.
- **Found by:** On-target test with a hand on the sensor; no simulation test had modelled this sensor behaviour.
- **Fix:** After CRITICAL, a no-echo reading is held as CRITICAL for up to 2 s (REQ-15), then normal confirmation to SAFE. Tested in simulation (T-REQ15-01/02) and on target (T-HW-11/12).
- **Lesson:** 100% coverage only covers the scenarios you imagined; real sensor tests are still needed.

### Floating ECHO pin: broken wire showed SAFE (REQ-11)
- **Problem:** With the ECHO wire disconnected, PA2 floated and picked up noise; the driver accepted it as valid echoes and the system returned to SAFE within 1 s (fail-unsafe).
- **Found by:** Fault injection on the board (ECHO wire removed, T-HW-05).
- **Fix:** Internal pull-down on PA2 (STM32CubeMX); new requirement REQ-11. Retest: SENSOR_ERROR held for 10 s.
- **Lesson:** Test what happens when hardware fails, not only when it works; an unconnected input must have a defined level.

### Recurring "shared utility folder" error
- **Problem:** Switching between the SIL test and the board build failed with "model configuration differs ... shared utility folder"; the workaround was deleting slprj each time.
- **Found by:** Comparing the code generation settings of both models side by side: only ProdLongLongMode (64-bit long long support) differed.
- **Fix:** Enabled it in both models; both builds now share the folder without errors.
- **Lesson:** Fix the root cause, not the symptom. In a larger project, a shared Configuration Reference would prevent settings drifting apart.

## 7. Hand-written C vs model-based

### Behaviour

| Item | Hand-written C | Model-based version |
|---|---|---|
| Zones, thresholds 10/20/30 cm, 3-sample debounce, 60 ms loop | ✔ | ✔ same |
| Startup | all LEDs on | same, now a tested requirement (REQ-14) |
| LED on zone change | started in OFF phase | on immediately (REQ-10) |
| No echo (nothing in range) | reported as sensor error (all-on flashes) | reported as far → SAFE (REQ-13) |
| Disconnected ECHO wire | not tested | SENSOR_ERROR via PA2 pull-down (REQ-11) |
| Object touching sensor | showed SAFE | CRITICAL held (REQ-15) |
| Watchdog | none | IWDG, ~200 ms (REQ-12) |
| Blink half-periods | 400/200/100 ms | 420/240/120 ms (rounded to 60 ms task) |

### Way of working

| Aspect | Hand-written C | Model-based |
|---|---|---|
| Testing | by hand on the board | automated tests on PC, 100% unit coverage |
| Requirements | in my head | numbered REQ-xx, each linked to tests |
| Code | typed by hand | generated by Embedded Coder from the tested model |
| Model vs code check | — | SIL back-to-back, 0 mismatches |
| Bugs found | on the board, late | mostly on PC, early |

## 8. Limitations and next steps

### Limitations
- **Generated code not statically analysed:** model checked against MISRA C:2023 modeling guidelines (Code Generation Advisor); no Polyspace, so no claim of MISRA-compliant code.
- **On-target tests are manual:** a hand as obstacle, approximate distances; blink timing checked visually, not measured.
- **Blind-zone residual risk (REQ-15):** an object giving continuous no-echo shows SAFE after ~2.2 s. Edge case "new touch right after release" verified by review only.
- **SIL runs one scenario:** model and code match on it, but the full unit suite is not yet run in SIL mode.
- **Not tested:** loss of sensor power (VCC/GND).
- **Traceability is manual:** requirement IDs in docs/requirements.md (no Requirements Toolbox).
- **Blink periods** are rounded up to the 60 ms task rate (e.g. 120 ms instead of 100 ms).
- ECHO (5 V) connected directly to PA2, relying on the pin's 5 V tolerance; a production design would add a voltage divider or level shifter.

## 9. How to run

**Requirements:** MATLAB R2026a with Simulink, Stateflow, Simulink Test, Simulink Coverage, Embedded Coder and the STM32 Microcontroller Blockset; STM32CubeMX 6.12; STM32F407G-DISC1 board and HC-SR04 sensor.

**Wiring:** HC-SR04 TRIG → PA1, ECHO → PA2 (5 V-tolerant pin, no level shifter), VCC → 5V, GND → GND. LEDs are the on-board PD12–PD15.

**Simulation and tests:**
1. Open MATLAB in this folder and run `openProject(pwd)`.
2. Open `tests/ParkController_Tests.mldatx` in Test Manager and click Run.

**Board:**
1. The `hw/SmartParking_STM32/Drivers/` folder is not included. Open `hw/SmartParking_STM32/SmartParking_STM32.ioc` in STM32CubeMX 6.12 and click Generate Code to recreate it.
2. Open `models/SmartParking_STM32.slx`, then Hardware tab → Build, Deploy & Start.

### Next steps
- Run all unit tests in SIL mode for generated-code coverage.
- Shared Configuration Reference for both models.
- Hysteresis on the zone thresholds, and a STOP state for "very close".
- Measure blink timing and the raw echo in the blind zone with a logic analyser.
