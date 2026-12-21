#include "bsp_beep.h"

/* Wildfire Zhinanzhe board: the buzzer is jumpered to PA8, active high,
      PA8 is also TIM1_CH1 / USART1_CK, neither of which is used here */
void BEEP_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);

    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_8;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOA, &GPIO_InitStructure);

    BEEP_Off();
}

void BEEP_On(void)  { GPIO_SetBits(GPIOA, GPIO_Pin_8); }
void BEEP_Off(void) { GPIO_ResetBits(GPIOA, GPIO_Pin_8); }
