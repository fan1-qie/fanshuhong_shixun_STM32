#ifndef __DELAY_H
#define __DELAY_H

#include "stm32f10x.h"

void Delay_Init(void);
void SysTick_Increment(void);  // SysTick 中断里累加毫秒
uint32_t Get_Tick(void);       // 返回当前毫秒数

#endif
