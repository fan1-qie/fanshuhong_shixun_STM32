#ifndef __BSP_SYSTICK_H
#define __BSP_SYSTICK_H

#include "stm32f10x.h"

/**
  * @brief  配置 SysTick 为 1ms 一次中断（系统时钟 72MHz）
  * @param  无
  * @retval 无
  */
void SysTick_Init(void);

/**
  * @brief  获取上电以来的毫秒计数
  * @retval 毫秒计数值（约 49.7 天回绕一次，程序用差值判断，不受影响）
  */
uint32_t SysTick_GetTick(void);

/**
  * @brief  阻塞延时（毫秒）
  * @param  ms: 延时毫秒数
  * @retval 无
  */
void Delay_ms(__IO uint32_t ms);

/**
  * @brief  SysTick 中断服务函数中调用，用于维护时基
  *         （stm32f10x_it.c 中已有 extern 声明）
  * @param  无
  * @retval 无
  */
void TimingDelay_Decrement(void);

#endif /* __BSP_SYSTICK_H */
