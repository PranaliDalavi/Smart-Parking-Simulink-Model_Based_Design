REQ-01  Startup: park_state shall be SAFE.
        SUPERSEDED by REQ-14 on 2026-12-07 (C version starts with all LEDs on).
        Former verification step changed to REQ-14 in TC_Debounce_REQ01_04_05.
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
REQ-12  The controller shall be supervised by the independent watchdog (IWDG):
        if the 60 ms step does not complete for ~200 ms (nominal; 136-376 ms over
        LSI tolerance), the MCU shall reset. Refresh only at the end of the step,
        after the LED outputs are written. Added 2026-12-05.
        Verified by: execution order check (WdgRefresh last in SmartParking_STM32);
        On target T-HW-06, T-HW-07, 2026-12-05
REQ-13  No echo (no object in range, echo pulse > 40 ms) shall be reported as "far"
        (500 cm -> SAFE), not as 0. Only a missing pulse or a pulse < 100 us is 0.
        Added 2026-12-05 after field finding (all-on flashes with no object; bug
        inherited from the hand-written C driver, clone sensor pulse > 40 ms).
        Verified by: On target T-HW-08, T-HW-09, 2026-12-05
REQ-14  After power-on or reset, park_state shall be SENSOR_ERROR (all 4 LEDs on)
        until a distance zone has been confirmed for CONFIRM_LIMIT (3) consecutive
        samples. Added 2026-12-07 to match the C version (leds_safe_state() at init):
        no valid output is shown before a confirmed measurement.
        Verified by: TS_ParkController / TC_Debounce_REQ01_04_05, step Init (T-REQ14-01):
        SENSOR_ERROR until 0.24 s, SAFE after (t=0 default transition + 3 samples
        + 1-sample harness feedback delay). Back-to-back: TS_SIL PASS 2026-12-07.
        On target: T-HW-10 PASS 2026-12-07
REQ-15  When park_state is CRITICAL, a SAFE reading ("no echo", e.g. object inside the
        sensor blind zone < ~2 cm) shall be held as CRITICAL for up to BLIND_HOLD_LIMIT
        (34) consecutive samples (2.04 s). After that, the normal 3-sample confirmation
        to SAFE applies. Added 2026-12-07 after on-target finding: object touching the
        sensor showed green (REQ-13 maps no-echo to 500 cm).
        History: v1 (commit e584c29) held CRITICAL forever; rejected 2026-12-07 because
        a hand lifted out of the beam kept CRITICAL until reset.
        Guarantee: CRITICAL held >= 2 s. Touching the sensor held CRITICAL in all
        on-target tests (likely intermittent near echoes reset hold_cnt; not measured).
        Residual risk: an object giving continuous no-echo shows SAFE after ~2.2 s.
        Verified by: TS_ParkController / TC_Debounce_REQ01_04_05, steps BlindZone,
        LeaveViaDanger, LeaveToSafe (T-REQ15-01), ReCritical, BlindRelease (T-REQ15-02);
        ParkController decision/condition/MCDC 100%. Back-to-back: TS_SIL PASS 2026-12-08.
        Edge case (new touch right after release, hold_cnt reset in transition 1):
        design + review; dedicated test TODO.
        On target: T-HW-11, T-HW-12 PASS 2026-12-08
       
 Update 2026-12-07 (REQ-15 v2): hold is released after BLIND_HOLD_LIMIT = 34 samples
        (2.04 s) of continuous no-echo, then normal 3-sample confirmation to SAFE.
        Reason: object removed without passing 10-30 cm (hand lifted) kept CRITICAL forever.
        Residual risk: an object resting on the sensor shows SAFE after ~2.2 s.
        Verified by: TC_Debounce steps ReCritical, BlindRelease (T-REQ15-02).
        Edge case (new touch right after release, hold_cnt reset in transition 1):
        design + review; dedicated test TODO.


Back-to-back (model vs generated C, SIL): TS_SIL / TC_Equiv_Normal_vs_SIL,
4 LED outputs identical (tol 0), generated code execution coverage 100% (2026-12-02,
rerun PASS 2026-12-07).
Finding 2026-12-07: SmartParking.slx held an unlinked copy of SmartParkingCtrl, so the
unit and SIL tests ran on the old logic. TS_SIL exposed it after the REQ-14 change
(LED mismatch 0-0.18 s). Fix: Subsystem Reference in all models, harnesses recreated
on SmartParkingCtrl.slx, coverage filter repointed (SmartParkingCtrl:9).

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
| T-HW-06 | normal run, 30 s | LEDs steady, no watchdog resets | PASS 2026-12-05 |
| T-HW-07 | refresh disabled in park_wdg.c (fault injection) | reset loop (green blinking, no reaction) | PASS 2026-12-05 |
| T-HW-08 | nothing in front, 30 s | green steady, no all-on flashes | PASS after fix 2026-12-05 |
| T-HW-09 | ECHO wire removed after REQ-13 fix | all 4 on (REQ-11 still met) | PASS 2026-12-05 |
| T-HW-10 | power on / press RESET, nothing in range | all 4 on for ~0.2 s, then green steady | PASS 2026-12-07 |
| T-HW-11 | touch sensor after CRITICAL, hold 5 s | blue held | PASS 2026-12-08 |
| T-HW-12 | hand lifted out of beam after CRITICAL | green after ~2 s | PASS 2026-12-08 |

Finding T-HW-05: first run returned to SAFE after < 1 s (fail-unsafe). Cause: PA2 floating,
noise accepted as a valid echo. Fix: PA2 pull-down in SmartParking_STM32.ioc. Retest PASS.
Limitation: manual, approximate distances; VCC/GND loss not yet tested.

2026-12-04: Code Generation Advisor (objectives MISRA C:2023, Safety precaution) 22/22 on
SmartParking and SmartParking_STM32. Regression: all suites + TS_SIL PASS.
Note: model-level MISRA guideline checks only; generated code not checked with Polyspace.