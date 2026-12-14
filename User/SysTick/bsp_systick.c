#include "bsp_systick.h"
static volatile uint32_t g_ms_ticks = 0;

// 初始化滴答定时器（非中断模式）
void Delay_Init(void)
{
    // 配置 SysTick 为 1ms 周期 (SystemCoreClock 为 72MHz)
    SysTick->LOAD = SystemCoreClock / 1000 - 1;
    SysTick->VAL = 0;
    // 使用内核时钟，使能定时器，但不开启中断 (SysTick_CTRL_TICKINT_Msk 为 0)
    SysTick->CTRL = SysTick_CTRL_CLKSOURCE_Msk | SysTick_CTRL_ENABLE_Msk;
}

// 获取当前毫秒数（完全依靠主循环轮询查询）
uint32_t Get_Tick(void)
{
    // 如果 COUNTFLAG 为 1，说明刚好发生了 1ms 的回绕
    if (SysTick->CTRL & SysTick_CTRL_COUNTFLAG_Msk)
    {
        g_ms_ticks++; // 只加1次，读取 CTRL 会自动清除该标志位
    }
    return g_ms_ticks;
}
