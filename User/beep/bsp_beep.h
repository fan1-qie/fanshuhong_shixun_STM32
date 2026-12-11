#ifndef __BSP_BEEP_H
#define __BSP_BEEP_H

#include "stm32f10x.h"

/* 野火指南者：有源蜂鸣器 BEEP 接 PA8，经 R19(1K) 驱动 NPN 三极管 Q4，
   PA8 输出高电平 -> Q4 导通 -> 蜂鸣器响；外部 R12(10K) 下拉保证上电不响 */
#define BEEP_PORT   GPIOA
#define BEEP_CLK    RCC_APB2Periph_GPIOA
#define BEEP_PIN    GPIO_Pin_8

/* on: 1=响, 0=停 */
#define BEEP(on)    do { if (on) GPIO_SetBits(BEEP_PORT, BEEP_PIN); \
                         else    GPIO_ResetBits(BEEP_PORT, BEEP_PIN); } while (0)

void BEEP_GPIO_Config(void);

#endif /* __BSP_BEEP_H */
