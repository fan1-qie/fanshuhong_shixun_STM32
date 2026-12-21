#ifndef __BSP_USART_H
#define __BSP_USART_H

#include "stm32f10x.h"
#include <stdio.h>

void USART1_Config(void);
void USART_SendChar(uint8_t ch);
void USART_SendString(char *str);

/* UART command mailbox: written by the RXNE ISR, read and cleared by the main loop.
   '1' red LED on / '2' red LED off / '3' buzzer on / '4' buzzer off, 0 = no pending command */

#endif
