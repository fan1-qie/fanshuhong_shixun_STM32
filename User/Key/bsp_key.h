#ifndef __KEY_H
#define __KEY_H

#include "stm32f10x.h"

// 上电采样的按键松开电平：0=K1(PA0)，1=K2(PC13)，供中断判断边沿极性
extern volatile uint8_t g_key_idle_level[2];

// 配置 EXTI 外部中断 + NVIC（取代原来的 KEY_Scan 轮询）
void KEY_EXTI_Init(void);

#endif
