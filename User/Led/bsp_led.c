/**
  ******************************************************************************
  * @file    bsp_led.c
  * @brief   RGB 全彩灯 GPIO 初始化与颜色显示（共阳极，低电平点亮）
  ******************************************************************************
  */
#include "bsp_led.h"

void LED_GPIO_Config(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;

    RCC_APB2PeriphClockCmd(LED_R_CLK | LED_G_CLK | LED_B_CLK, ENABLE);

    GPIO_InitStructure.GPIO_Pin   = LED_R_PIN | LED_G_PIN | LED_B_PIN;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(LED_R_PORT, &GPIO_InitStructure);

    /* 共阳极：先全部输出高电平，LED 全灭 */
    LED_RGB(0, 0, 0);
}

/**
  * @brief  直接设置三色灯状态
  * @param  r,g,b: 1=该颜色亮, 0=该颜色灭
  */
void LED_RGB(uint8_t r, uint8_t g, uint8_t b)
{
    LED_R(r);
    LED_G(g);
    LED_B(b);
}

/**
  * @brief  依次点亮的每一步对应的颜色
  * @param  step: 0=全灭, 1=红, 2=绿, 3=蓝, 4=白(红+绿+蓝，终点)
  */
void LED_ColorStep(uint8_t step)
{
    switch (step)
    {
        case 1:  LED_RGB(1, 0, 0); break;   /* 红 */
        case 2:  LED_RGB(0, 1, 0); break;   /* 绿 */
        case 3:  LED_RGB(0, 0, 1); break;   /* 蓝 */
        case 4:  LED_RGB(1, 1, 1); break;   /* 白，最后停在这一步 */
        default: LED_RGB(0, 0, 0); break;   /* 灭 */
    }
}

/*********************************************END OF FILE**********************/
