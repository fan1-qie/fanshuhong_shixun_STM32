#ifndef __BSP_KEY_H
#define __BSP_KEY_H

#include "stm32f10x.h"

/* 野火指南者按键：
   KEY1 -> PA0，KEY2 -> PC13
   两路按键电路相同：按键一端接 3V3，IO 经 1K 串阻到按键节点，
   节点由 4.7K 电阻下拉到 GND，并有 104 电容硬件消抖。
   因此：未按下 = 低电平，按下 = 高电平。                     */
#define KEY1_PORT   GPIOA
#define KEY1_CLK    RCC_APB2Periph_GPIOA
#define KEY1_PIN    GPIO_Pin_0

#define KEY2_PORT   GPIOC
#define KEY2_CLK    RCC_APB2Periph_GPIOC
#define KEY2_PIN    GPIO_Pin_13

#define KEY_PRESSED 1

/* KEY_Scan 返回的事件位 */
#define KEY1_EVENT  0x01
#define KEY2_EVENT  0x02

void KEY_GPIO_Config(void);

/**
  * @brief  按键扫描（非阻塞，需在主循环里反复调用）
  * @param  now_ms: 当前毫秒时基（SysTick_GetTick()）
  * @retval 本次检测到的"按下"事件位，KEY1_EVENT / KEY2_EVENT 的组合
  */
uint8_t KEY_Scan(uint32_t now_ms);

#endif /* __BSP_KEY_H */
