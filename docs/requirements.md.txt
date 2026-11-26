REQ-01  Startup: park_state shall be SAFE.
REQ-02  Zones: dist <10 cm CRITICAL, <20 DANGER, <30 WARNING, else SAFE.
REQ-03  dist_cm = 0 shall be treated as SENSOR_ERROR.
REQ-04  A new zone shall be accepted only after 3 consecutive samples.
REQ-05  A glitch of 1 or 2 samples shall NOT change park_state.
REQ-06  Blink half-period: WARNING 400, DANGER 200, CRITICAL 100 ms
        (rounded up to the 60 ms task rate: 420 / 240 / 120 ms).
REQ-07  SAFE: green steady on. SENSOR_ERROR: all 4 LEDs steady on.
REQ-08  WARNING/DANGER/CRITICAL: only that zone's LED is active.
REQ-09  Any undefined state shall turn all 4 LEDs on (fail-safe).
REQ-10  On entering a blinking zone, its LED shall turn on immediately.
        (Deliberate change from the C version, where the first phase was off.)