#include "bsp_key.h"

// 按键事件邮箱：EXTI 中断里置位，main.c 主循环取走执行
// 0 = 无按键，1 = K1(PA0)，2 = K2(PC13)
volatile uint8_t g_key_cmd = 0;

/**
 * @brief  两个按键改用 EXTI 外部中断（GPIO 下降沿触发）+ NVIC 配置
 *         K1 -> PA0  -> EXTI_Line0   -> EXTI0_IRQn
 *         K2 -> PC13 -> EXTI_Line13  -> EXTI15_10_IRQn
 *         中断服务函数写在 stm32f10x_it.c 中。
 */
void KEY_EXTI_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    EXTI_InitTypeDef EXTI_InitStructure;
    NVIC_InitTypeDef NVIC_InitStructure;

    // 1. 开启 GPIOA / GPIOC / AFIO 时钟（EXTI 引脚映射必须开 AFIO）
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA |
                           RCC_APB2Periph_GPIOC |
                           RCC_APB2Periph_AFIO, ENABLE);

    // 2. 按键按下为低电平，故配置为上拉输入
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_0;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOA, &GPIO_InitStructure);

    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_13;
    GPIO_Init(GPIOC, &GPIO_InitStructure);

    // 3. 把 PA0 / PC13 复用到 EXTI Line0 / Line13
    GPIO_EXTILineConfig(GPIO_PortSourceGPIOA, GPIO_PinSource0);
    GPIO_EXTILineConfig(GPIO_PortSourceGPIOC, GPIO_PinSource13);

    // 4. EXTI 线配置：中断模式、下降沿触发（按下瞬间由高变低）
    EXTI_InitStructure.EXTI_Line = EXTI_Line0 | EXTI_Line13;
    EXTI_InitStructure.EXTI_Mode = EXTI_Mode_Interrupt;
    EXTI_InitStructure.EXTI_Trigger = EXTI_Trigger_Falling;
    EXTI_InitStructure.EXTI_LineCmd = ENABLE;
    EXTI_Init(&EXTI_InitStructure);

    // 5. NVIC 优先级分组（整个工程只设置一次）
    NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2);

    // 6. NVIC 使能两个 EXTI 中断通道
    NVIC_InitStructure.NVIC_IRQChannel = EXTI0_IRQn;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 2;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority = 0;
    NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
    NVIC_Init(&NVIC_InitStructure);

    NVIC_InitStructure.NVIC_IRQChannel = EXTI15_10_IRQn;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority = 1;
    NVIC_Init(&NVIC_InitStructure);
}
