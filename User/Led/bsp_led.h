#ifndef __BSP_LED_H
#define __BSP_LED_H

#include "stm32f10x.h"

/* 野火指南者 RGB 全彩灯 D3 为共阳极（公共端接 3V3），
   IO 输出低电平时对应颜色点亮，高电平熄灭。
   原理图 LED 区标注：
     TIM3_CH2 LED_R PB5  (470R) 红
     TIM3_CH3 LED_G PB0  (330R) 绿
     TIM3_CH4 LED_B PB1  (100R) 蓝                       */
#define LED_R_PORT  GPIOB
#define LED_R_CLK   RCC_APB2Periph_GPIOB
#define LED_R_PIN   GPIO_Pin_5

#define LED_G_PORT  GPIOB
#define LED_G_CLK   RCC_APB2Periph_GPIOB
#define LED_G_PIN   GPIO_Pin_0

#define LED_B_PORT  GPIOB
#define LED_B_CLK   RCC_APB2Periph_GPIOB
#define LED_B_PIN   GPIO_Pin_1

/* 共阳极：亮 = 低电平 */
#define LED_SET(port, pin, on) \
        do { if (on) GPIO_ResetBits((port), (pin)); \
             else    GPIO_SetBits((port), (pin)); } while (0)

/* on: 1=亮, 0=灭 */
#define LED_R(on)   LED_SET(LED_R_PORT, LED_R_PIN, (on))
#define LED_G(on)   LED_SET(LED_G_PORT, LED_G_PIN, (on))
#define LED_B(on)   LED_SET(LED_B_PORT, LED_B_PIN, (on))

void LED_GPIO_Config(void);
void LED_RGB(uint8_t r, uint8_t g, uint8_t b);
void LED_ColorStep(uint8_t step);

#endif /* __BSP_LED_H */
