#ifndef __KEY_H
#define __KEY_H

#include "stm32f10x.h"

// 按键事件邮箱：由 EXTI 中断服务函数置位，主循环取走并清零
// 0 = 无按键，1 = K1(PA0)，2 = K2(PC13)
extern volatile uint8_t g_key_cmd;
// 上电采样的按键松开电平：0=K1(PA0)，1=K2(PC13)，供中断判断边沿极性
extern volatile uint8_t g_key_idle_level[2];

// 配置 EXTI 外部中断 + NVIC（取代原来的 KEY_Scan 轮询）
void KEY_EXTI_Init(void);

#endif
