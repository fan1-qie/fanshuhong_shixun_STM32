#include "bsp_key.h"

// Idle (released) key level sampled at power-up, used by the ISR to detect edge polarity
// On this board a pressed key is tied to 3V3 (active high) and the pull-down keeps it low when released,
// so the idle level is 0. Sampling it instead of hardcoding also supports active-low boards.
volatile uint8_t g_key_idle_level[2] = {0, 0};

/**
 * @brief  Configure both keys with EXTI external interrupts and NVIC
 *         K1 -> PA0  -> EXTI_Line0   -> EXTI0_IRQn
 *         K2 -> PC13 -> EXTI_Line13  -> EXTI15_10_IRQn
 *         The ISRs live in stm32f10x_it.c and only post events, never drive GPIO outputs.
 */
void KEY_EXTI_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    EXTI_InitTypeDef EXTI_InitStructure;
    NVIC_InitTypeDef NVIC_InitStructure;

    // 1. Enable GPIOA / GPIOC / AFIO clocks (AFIO is required for EXTI pin mapping)
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA |
                           RCC_APB2Periph_GPIOC |
                           RCC_APB2Periph_AFIO, ENABLE);

    // 2. Keys are tied to 3V3 and active high, so use pull-down inputs (stable low when released)
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_0;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPD;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOA, &GPIO_InitStructure);

    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_13;
    GPIO_Init(GPIOC, &GPIO_InitStructure);

    // 3. Map PA0 / PC13 to EXTI Line0 / Line13
    GPIO_EXTILineConfig(GPIO_PortSourceGPIOA, GPIO_PinSource0);
    GPIO_EXTILineConfig(GPIO_PortSourceGPIOC, GPIO_PinSource13);

    // 4. EXTI lines: interrupt mode, both rising and falling edges
    //    The ISR reads the pin level, compares it with the idle level and posts an event only on a real press,
    //    so the release edge is filtered out and one press yields exactly one event.
    EXTI_InitStructure.EXTI_Line = EXTI_Line0 | EXTI_Line13;
    EXTI_InitStructure.EXTI_Mode = EXTI_Mode_Interrupt;
    EXTI_InitStructure.EXTI_Trigger = EXTI_Trigger_Rising_Falling;
    EXTI_InitStructure.EXTI_LineCmd = ENABLE;
    EXTI_Init(&EXTI_InitStructure);

    // 5. Sample the released level (no key is pressed at power-up)
    g_key_idle_level[0] = GPIO_ReadInputDataBit(GPIOA, GPIO_Pin_0);
    g_key_idle_level[1] = GPIO_ReadInputDataBit(GPIOC, GPIO_Pin_13);

    // 6. NVIC uses full preemption priority grouping (required by FreeRTOS), 16 levels 0..15
    NVIC_PriorityGroupConfig(NVIC_PriorityGroup_4);

    // 7. Enable the two EXTI IRQ channels; priority must be >=
    //    configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY(5) to allow ...FromISR() calls
    NVIC_InitStructure.NVIC_IRQChannel = EXTI0_IRQn;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 7;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority = 0;
    NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
    NVIC_Init(&NVIC_InitStructure);

    NVIC_InitStructure.NVIC_IRQChannel = EXTI15_10_IRQn;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 7;
    NVIC_Init(&NVIC_InitStructure);
}
