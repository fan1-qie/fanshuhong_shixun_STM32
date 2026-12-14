#ifndef __DELAY_H
#define __DELAY_H

#include "stm32f10x.h"

void Delay_Init(void);
uint32_t Get_Tick(void);    // 非中断查询当前毫秒数

#endif
