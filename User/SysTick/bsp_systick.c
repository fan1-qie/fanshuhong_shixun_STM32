#include "bsp_systick.h"

static volatile uint32_t g_ms_ticks = 0;

// SysTick 1 ms interrupt time base (72 MHz / 1000)
void Delay_Init(void)
{
    SysTick->LOAD = SystemCoreClock / 1000 - 1;
    SysTick->VAL  = 0;
    // Core clock + interrupt enable + start the timer
    SysTick->CTRL = SysTick_CTRL_CLKSOURCE_Msk | SysTick_CTRL_TICKINT_Msk | SysTick_CTRL_ENABLE_Msk;
}

// Called every 1 ms by SysTick_Handler in stm32f10x_it.c
void SysTick_Increment(void)
{
    g_ms_ticks++;
}

// Return the number of milliseconds since power-up
uint32_t Get_Tick(void)
{
    return g_ms_ticks;
}
