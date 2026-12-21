#ifndef __DELAY_H
#define __DELAY_H

#include "stm32f10x.h"

void Delay_Init(void);
void SysTick_Increment(void);  /* Increment the millisecond counter from the SysTick ISR */
uint32_t Get_Tick(void);       /* Return the current millisecond count */

#endif
