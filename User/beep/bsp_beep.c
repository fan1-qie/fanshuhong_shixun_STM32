/**
  ******************************************************************************
  * @file    bsp_beep.c
  * @brief   蜂鸣器（PA8，高电平响）GPIO 初始化
  ******************************************************************************
  */
#include "bsp_beep.h"

void BEEP_GPIO_Config(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;

    RCC_APB2PeriphClockCmd(BEEP_CLK, ENABLE);

    GPIO_InitStructure.GPIO_Pin   = BEEP_PIN;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(BEEP_PORT, &GPIO_InitStructure);

    /* 上电默认不响 */
    BEEP(0);
}

/*********************************************END OF FILE**********************/
