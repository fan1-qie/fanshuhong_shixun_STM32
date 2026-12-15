#ifndef __BSP_USART_H
#define __BSP_USART_H

#include "stm32f10x.h"
#include <stdio.h>

void USART1_Config(void);
void USART_SendChar(uint8_t ch);
void USART_SendString(char *str);

/* 串口命令邮箱：RXNE 中断写入，主循环读取后清零
   '1' 红灯亮 / '2' 红灯灭 / '3' 蜂鸣器响 / '4' 蜂鸣器停，0=无待处理命令 */
extern volatile uint8_t g_uart_cmd;

#endif
