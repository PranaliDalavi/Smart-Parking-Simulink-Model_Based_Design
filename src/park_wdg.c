#include "park_wdg.h"
#include "stm32f4xx.h"

void park_wdg_refresh(void)
{
    /* Writing 0xAAAA to the Key Register reloads the IWDG counter
    (back to 199, i.e. another 200 ms). Reference manual RM0090, IWDG_KR. */
   IWDG->KR = 0xAAAAu;
}
