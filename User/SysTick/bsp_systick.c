/**
  ******************************************************************************
  * @file    bsp_systick.c
  * @brief   SysTick 毫秒时基，为主循环的按键扫描与流水灯定时提供时间
  ******************************************************************************
  */
#include "bsp_systick.h"

static volatile uint32_t s_msTick      = 0;  /* 上电以来的毫秒计数 */
static volatile uint32_t s_TimingDelay = 0;  /* Delay_ms 用的倒计时 */

void SysTick_Init(void)
{
    /* SystemCoreClock 由 SystemInit() 配置为 72000000，除以 1000 即 1ms */
    if (SysTick_Config(SystemCoreClock / 1000))
    {
        /* 参数非法，停在这里方便排查 */
        while (1);
    }
}

uint32_t SysTick_GetTick(void)
{
    return s_msTick;
}

void Delay_ms(__IO uint32_t ms)
{
    s_TimingDelay = ms;
    while (s_TimingDelay != 0);
}

void TimingDelay_Decrement(void)
{
    s_msTick++;
    if (s_TimingDelay != 0)
    {
        s_TimingDelay--;
    }
}

/*********************************************END OF FILE**********************/
