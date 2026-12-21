#ifndef __KEY_H
#define __KEY_H

#include "stm32f10x.h"

// Released key levels sampled at power-up: 0=K1(PA0), 1=K2(PC13); used for edge polarity
extern volatile uint8_t g_key_idle_level[2];

// Configure EXTI interrupts + NVIC (replaces the old KEY_Scan polling)
void KEY_EXTI_Init(void);

#endif
