#include "bsp_key.h"

// 上电时采样的按键「松开」电平，供中断服务函数判断边沿极性
// 这块板子按键按下接 3V3（高电平有效），松开由下拉电阻拉低，故常态为 0；
// 用采样值比较而不是写死 0/1，可兼容按下为低电平的其它板子。
volatile uint8_t g_key_idle_level[2] = {0, 0};

/**
 * @brief  两个按键改用 EXTI 外部中断 + NVIC 配置
 *         K1 -> PA0  -> EXTI_Line0   -> EXTI0_IRQn
 *         K2 -> PC13 -> EXTI_Line13  -> EXTI15_10_IRQn
 *         中断服务函数写在 stm32f10x_it.c 中，只置事件邮箱，不操作 GPIO 输出。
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

    // 2. 本板按键一端接 3V3、按下为高电平，故配置为下拉输入（松开稳定为低）
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_0;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPD;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOA, &GPIO_InitStructure);

    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_13;
    GPIO_Init(GPIOC, &GPIO_InitStructure);

    // 3. 把 PA0 / PC13 复用到 EXTI Line0 / Line13
    GPIO_EXTILineConfig(GPIO_PortSourceGPIOA, GPIO_PinSource0);
    GPIO_EXTILineConfig(GPIO_PortSourceGPIOC, GPIO_PinSource13);

    // 4. EXTI 线配置：中断模式、上升沿+下降沿都触发
    //    由中断服务函数读引脚电平并与常态比较，只在「真的按下」时置事件，
    //    松开的那一次边沿被过滤掉，因此一次按下只触发一次。
    EXTI_InitStructure.EXTI_Line = EXTI_Line0 | EXTI_Line13;
    EXTI_InitStructure.EXTI_Mode = EXTI_Mode_Interrupt;
    EXTI_InitStructure.EXTI_Trigger = EXTI_Trigger_Rising_Falling;
    EXTI_InitStructure.EXTI_LineCmd = ENABLE;
    EXTI_Init(&EXTI_InitStructure);

    // 5. 采样松手时的电平（上电瞬间用户不会按着按键）
    g_key_idle_level[0] = GPIO_ReadInputDataBit(GPIOA, GPIO_Pin_0);
    g_key_idle_level[1] = GPIO_ReadInputDataBit(GPIOC, GPIO_Pin_13);

    // 6. NVIC 使用全抢占优先级分组（FreeRTOS 要求），共 16 级 0~15
    NVIC_PriorityGroupConfig(NVIC_PriorityGroup_4);

    // 7. NVIC 使能两个 EXTI 中断通道：优先级须 >=
    //    configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY(5) 才能调用 ...FromISR()
    NVIC_InitStructure.NVIC_IRQChannel = EXTI0_IRQn;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 7;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority = 0;
    NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
    NVIC_Init(&NVIC_InitStructure);

    NVIC_InitStructure.NVIC_IRQChannel = EXTI15_10_IRQn;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 7;
    NVIC_Init(&NVIC_InitStructure);
}
