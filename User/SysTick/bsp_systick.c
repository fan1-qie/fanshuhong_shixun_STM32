#include "bsp_systick.h"

static volatile uint32_t g_ms_ticks = 0;

// SysTick 1ms 中断时基（72MHz / 1000）
void Delay_Init(void)
{
    SysTick->LOAD = SystemCoreClock / 1000 - 1;
    SysTick->VAL  = 0;
    // 内核时钟 + 使能中断 + 启动定时器
    SysTick->CTRL = SysTick_CTRL_CLKSOURCE_Msk | SysTick_CTRL_TICKINT_Msk | SysTick_CTRL_ENABLE_Msk;
}

// 由 stm32f10x_it.c 的 SysTick_Handler 每 1ms 调用一次
void SysTick_Increment(void)
{
    g_ms_ticks++;
}

// 返回上电以来的毫秒数
uint32_t Get_Tick(void)
{
    return g_ms_ticks;
}
