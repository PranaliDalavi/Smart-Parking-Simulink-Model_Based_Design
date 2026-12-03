REQ-01  Startup: park_state shall be SAFE.
        Verified by: TS_ParkController / TC_Debounce_REQ01_04_05
REQ-02  Zones: dist <10 cm CRITICAL, <20 DANGER, <30 WARNING, else SAFE.
        Verified by: TS_ZoneClassifier / TC_Boundaries_REQ02_03
REQ-03  dist_cm = 0 shall be treated as SENSOR_ERROR.
        Verified by: TS_ZoneClassifier / TC_Boundaries_REQ02_03
REQ-04  A new zone shall be accepted only after 3 consecutive samples.
        Verified by: TS_ParkController / TC_Debounce_REQ01_04_05
REQ-05  A glitch of 1 or 2 samples shall NOT change park_state.
        Verified by: TS_ParkController / TC_Debounce_REQ01_04_05
REQ-06  Blink half-period: WARNING 400, DANGER 200, CRITICAL 100 ms
        (rounded up to the 60 ms task rate: 420 / 240 / 120 ms).
        Verified by: TS_LedDriver / TC_Blink_REQ06_10 (steps WARN, DANGER, CRIT)
REQ-07  SAFE: green steady on. SENSOR_ERROR: all 4 LEDs steady on.
        Verified by: TS_LedMapper / TC_Outputs_REQ07_08 (steps SAFE_On/Off, ERR_On/Off)
REQ-08  WARNING/DANGER/CRITICAL: only that zone's LED is active.
        Verified by: TS_LedMapper / TC_Outputs_REQ07_08 (steps WARN/DANGER/CRIT On/Off)
REQ-09  Any undefined state shall turn all 4 LEDs on (fail-safe).
        Verified by: Not reachable in simulation (ParkState enum blocks invalid values).
        Coverage justified: tests/LedMapper_cov_filter.cvf
        Verified by code inspection: codegen/SmartParkingCtrl_ert_rtw/SmartParkingCtrl.c,
        LedMapper switch default: sets all 4 LEDs on (generated 2026-12-01).
REQ-10  On entering a blinking zone, its LED shall turn on immediately.
        (Deliberate change from the C version, where the first phase was off.)
        Verified by: TS_LedDriver / TC_Blink_REQ06_10 (zone change during ON at 1.5 s
        and during OFF at 2.34 s)
Back-to-back (model vs generated C, SIL): TS_SIL / TC_Equiv_Normal_vs_SIL,
4 LED outputs identical (tol 0), generated code execution coverage 100% (2026-12-02).
On-target check (STM32F407G-DISC1, SmartParking_STM32.slx, constant dist_cm), 2026-12-03:
dist 50 SAFE green steady; 25 WARNING orange blink; 15 DANGER red blink; 5 CRITICAL blue blink; 
0 SENSOR_ERROR all on. All as expected (REQ-02, 03, 06, 07, 08).
