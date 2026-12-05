#ifndef PARK_WDG_H
#define PARK_WDG_H

/* Tell the independent watchdog "I'm alive".
Call once per 60 ms step, AFTER the LEDs are written. */
void park_wdg_refresh(void);

#endif /* PARK_WDG_H */