#include "bsp_usart.h"

// 串口命令不再使用全局邮箱：RXNE 中断直接投递到 app_config.h 定义的事件队列

// 串口1初始化 (PA9 TX, PA10 RX)
void USART1_Config(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    USART_InitTypeDef USART_InitStructure;
    NVIC_InitTypeDef NVIC_InitStructure;

    // 1. 开启 GPIOA 和 USART1 时钟
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_USART1 | RCC_APB2Periph_GPIOA, ENABLE);

    // 2. PA9 (TX) 复用推挽输出
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_9;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOA, &GPIO_InitStructure);

    // 3. PA10 (RX) 浮空输入
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_10;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN_FLOATING;
    GPIO_Init(GPIOA, &GPIO_InitStructure);

    // 4. USART1 参数：115200 8N1
    USART_InitStructure.USART_BaudRate = 115200;
    USART_InitStructure.USART_WordLength = USART_WordLength_8b;
    USART_InitStructure.USART_StopBits = USART_StopBits_1;
    USART_InitStructure.USART_Parity = USART_Parity_No;
    USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
    USART_InitStructure.USART_Mode = USART_Mode_Rx | USART_Mode_Tx;
    USART_Init(USART1, &USART_InitStructure);

    // 5. 使能串口
    USART_Cmd(USART1, ENABLE);

    // 6. 接收中断 RXNE（FreeRTOS 下须 >= configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY）
    NVIC_InitStructure.NVIC_IRQChannel = USART1_IRQn;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 6;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority = 0;
    NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
    NVIC_Init(&NVIC_InitStructure);

    USART_ITConfig(USART1, USART_IT_RXNE, ENABLE);
}

// 等待 TXE 的最大循环次数，避免串口未就绪时死等（参数/状态边界检查）
#define USART_TX_TIMEOUT   0xFFFFu

// 单字符发送：先判断发送数据寄存器为空(TXE)，再写 DR
void USART_SendChar(uint8_t ch)
{
    uint32_t timeout = USART_TX_TIMEOUT;

    while ((USART_GetFlagStatus(USART1, USART_FLAG_TXE) == RESET) && (timeout != 0))
    {
        timeout--;
    }
    if (timeout == 0) return;          // 发送缓冲区一直非空，放弃本次发送

    USART_SendData(USART1, (uint16_t)ch);
}

// 发送字符串：先做空指针边界检查，再逐字符调用 USART_SendChar
void USART_SendString(char *str)
{
    if (str == 0) return;

    while (*str != '\0')
    {
        USART_SendChar((uint8_t)*str);
        str++;
    }
}

// 重定向 C 库 printf 到 USART1（Keil 需勾选 Use MicroLIB）
int fputc(int ch, FILE *f)
{
    USART_SendChar((uint8_t)ch);
    return ch;
}

// 注意：USART1_IRQHandler 放在 stm32f10x_it.c，
// 此处不能再定义一次，否则链接报 L6200E 重复定义。
