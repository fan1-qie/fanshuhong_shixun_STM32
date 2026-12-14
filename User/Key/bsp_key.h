#ifndef __KEY_H
#define __KEY_H

#include "stm32f10x.h"

void KEY_Init(void);
uint8_t KEY_Scan(void); // 返回 0:无按键, 1:K1按下, 2:K2按下

#endif
