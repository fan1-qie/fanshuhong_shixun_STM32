#include "bsp_usart.h"

// 串口命令邮箱：中断只置位，具体动作由 main.c 主循环执行
volatile uint8_t g_uart_cmd = 0;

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

    // 6. 接收中断 RXNE
    NVIC_InitStructure.NVIC_IRQChannel = USART1_IRQn;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 1;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority = 1;
    NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
    NVIC_Init(&NVIC_InitStructure);

    USART_ITConfig(USART1, USART_IT_RXNE, ENABLE);
}

// 单字符发送函数（轮询方式，一次只发一个字符）
void USART_SendChar(uint8_t ch)
{
    USART_SendData(USART1, ch);
    while (USART_GetFlagStatus(USART1, USART_FLAG_TXE) == RESET);
}

// 发送字符串：逐个字符调用 USART_SendChar
void USART_SendString(char *str)
{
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
