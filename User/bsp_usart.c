#include "bsp_usart.h"

// No global command mailbox: the RXNE ISR posts directly to the queue defined in app_config.h

// USART1 initialization (PA9 TX, PA10 RX)
void USART1_Config(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    USART_InitTypeDef USART_InitStructure;
    NVIC_InitTypeDef NVIC_InitStructure;

    // 1. Enable GPIOA and USART1 clocks
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_USART1 | RCC_APB2Periph_GPIOA, ENABLE);

    // 2. PA9 (TX) alternate function push-pull
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_9;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOA, &GPIO_InitStructure);

    // 3. PA10 (RX) floating input
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_10;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN_FLOATING;
    GPIO_Init(GPIOA, &GPIO_InitStructure);

    // 4. USART1 parameters: 115200 8-N-1
    USART_InitStructure.USART_BaudRate = 115200;
    USART_InitStructure.USART_WordLength = USART_WordLength_8b;
    USART_InitStructure.USART_StopBits = USART_StopBits_1;
    USART_InitStructure.USART_Parity = USART_Parity_No;
    USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
    USART_InitStructure.USART_Mode = USART_Mode_Rx | USART_Mode_Tx;
    USART_Init(USART1, &USART_InitStructure);

    // 5. Enable the USART
    USART_Cmd(USART1, ENABLE);

    // 6. RXNE interrupt (priority must be >= configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY under FreeRTOS)
    NVIC_InitStructure.NVIC_IRQChannel = USART1_IRQn;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 6;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority = 0;
    NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
    NVIC_Init(&NVIC_InitStructure);

    USART_ITConfig(USART1, USART_IT_RXNE, ENABLE);
}

// Maximum loop count while waiting for TXE, avoids an endless wait when the UART is not ready
#define USART_TX_TIMEOUT   0xFFFFu

// Send one character: wait for TXE (data register empty) before writing DR
void USART_SendChar(uint8_t ch)
{
    uint32_t timeout = USART_TX_TIMEOUT;

    while ((USART_GetFlagStatus(USART1, USART_FLAG_TXE) == RESET) && (timeout != 0))
    {
        timeout--;
    }
    if (timeout == 0) return;          /* TXE never became set, drop this character */

    USART_SendData(USART1, (uint16_t)ch);
}

// Send a string: check for a NULL pointer first, then call USART_SendChar per character
void USART_SendString(char *str)
{
    if (str == 0) return;

    while (*str != '\0')
    {
        USART_SendChar((uint8_t)*str);
        str++;
    }
}

// Retarget the C library printf to USART1 (enable Use MicroLIB in Keil)
int fputc(int ch, FILE *f)
{
    USART_SendChar((uint8_t)ch);
    return ch;
}

// Note: USART1_IRQHandler is defined in stm32f10x_it.c;
// defining it again here would cause linker error L6200E (duplicate symbol).
