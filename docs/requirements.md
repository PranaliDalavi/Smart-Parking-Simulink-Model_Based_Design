REQ-01  Startup: park_state shall be SAFE.
        Verified by: TS_ParkController / TC_Debounce_REQ01_04_05
REQ-02  Zones: dist <10 cm CRITICAL, <20 DANGER, <30 WARNING, else SAFE.
        Verified by: TS_ZoneClassifier / TC_Boundaries_REQ02_03
        On target (HC-SR04): T-HW-01..04, 2026-12-04
REQ-03  dist_cm = 0 shall be treated as SENSOR_ERROR.
        Verified by: TS_ZoneClassifier / TC_Boundaries_REQ02_03
        On target (HC-SR04): T-HW-05 (driver returns 0 on missing echo), 2026-12-04
REQ-04  A new zone shall be accepted only after 3 consecutive samples.
        Verified by: TS_ParkController / TC_Debounce_REQ01_04_05
REQ-05  A glitch of 1 or 2 samples shall NOT change park_state.
        Verified by: TS_ParkController / TC_Debounce_REQ01_04_05
REQ-06  Blink half-period: WARNING 400, DANGER 200, CRITICAL 100 ms
        (rounded up to the 60 ms task rate: 420 / 240 / 120 ms).
        Verified by: TS_LedDriver / TC_Blink_REQ06_10 (steps WARN, DANGER, CRIT)
        On target (HC-SR04): T-HW-02..04, visual only (blink rate not measured)
REQ-07  SAFE: green steady on. SENSOR_ERROR: all 4 LEDs steady on.
        Verified by: TS_LedMapper / TC_Outputs_REQ07_08 (steps SAFE_On/Off, ERR_On/Off)
        On target (HC-SR04): T-HW-01 (SAFE), T-HW-05 (SENSOR_ERROR), 2026-12-04
REQ-08  WARNING/DANGER/CRITICAL: only that zone's LED is active.
        Verified by: TS_LedMapper / TC_Outputs_REQ07_08 (steps WARN/DANGER/CRIT On/Off)
        On target (HC-SR04): T-HW-02..04, 2026-12-04
REQ-09  Any undefined state shall turn all 4 LEDs on (fail-safe).
        Verified by: Not reachable in simulation (ParkState enum blocks invalid values).
        Coverage justified: tests/LedMapper_cov_filter.cvf
        Verified by code inspection: codegen/SmartParkingCtrl_ert_rtw/SmartParkingCtrl.c,
        LedMapper switch default: sets all 4 LEDs on (generated 2026-12-01).
REQ-10  On entering a blinking zone, its LED shall turn on immediately.
        (Deliberate change from the C version, where the first phase was off.)
        Verified by: TS_LedDriver / TC_Blink_REQ06_10 (zone change during ON at 1.5 s
        and during OFF at 2.34 s)
REQ-11  If the ECHO line is disconnected, the system shall stay in SENSOR_ERROR
        (no false SAFE). Added 2026-12-04 after fault-injection finding.
        Verified by: On target T-HW-05 (PA2 pull-down), hold 10 s.

Back-to-back (model vs generated C, SIL): TS_SIL / TC_Equiv_Normal_vs_SIL,
4 LED outputs identical (tol 0), generated code execution coverage 100% (2026-12-02).

On-target check (STM32F407G-DISC1, SmartParking_STM32.slx, constant dist_cm), 2026-12-03:
dist 50 SAFE green steady; 25 WARNING orange blink; 15 DANGER red blink; 5 CRITICAL blue blink; 
0 SENSOR_ERROR all on. All as expected (REQ-02, 03, 06, 07, 08).

## On-target verification (STM32F407G-DISC1 + HC-SR04)

Date: 2026-12-04. Model: models/SmartParking_STM32.slx (generated code, Embedded Coder),
sensor driver src/hcsr04_sensor.c via C Caller. Manual test with a hand as the obstacle.

| Test | Distance / action | Expected | Result |
|---|---|---|---|
| T-HW-01 | nothing within 30 cm | green steady (SAFE) | PASS |
| T-HW-02 | about 25 cm | orange blinking (WARNING) | PASS |
| T-HW-03 | about 15 cm | red blinking (DANGER) | PASS |
| T-HW-04 | about 5 cm | blue blinking fast (CRITICAL) | PASS |
| T-HW-05 | ECHO wire removed, hold 10 s | all 4 on (SENSOR_ERROR) held | PASS after fix |

Finding T-HW-05: first run returned to SAFE after < 1 s (fail-unsafe). Cause: PA2 floating,
noise accepted as a valid echo. Fix: PA2 pull-down in SmartParking_STM32.ioc. Retest PASS.
Limitation: manual, approximate distances; VCC/GND loss not yet tested.

2026-12-04: Code Generation Advisor (objectives MISRA C:2023, Safety precaution) 22/22 on
SmartParking and SmartParking_STM32. Regression: all suites + TS_SIL PASS.
Note: model-level MISRA guideline checks only; generated code not checked with Polyspace.