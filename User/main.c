/**
  ******************************************************************************
  * @file    main.c
  * @brief   野火指南者(STM32F103VET6) 综合实验
  *
  *   功能：
  *     1. 蜂鸣器可以响：BEEP(PA8) 高电平响，低电平停
  *     2. RGB 三色灯依次亮：红 -> 绿 -> 蓝 -> 白，最后停在白色
  *     3. KEY1(PA0)  切换蜂鸣器 响/停（按一次开，再按一次关）
  *        KEY2(PC13) 切换 LED   亮/灭（关时全灭，再开时重新依次亮并停在白色）
  *
  *   硬件依据：野火_指南者原理图_2020-05-06.pdf
  *     BEEP  PA8                 高电平响
  *     LED_R PB5(TIM3_CH2,470R) 共阳极，低电平亮
  *     LED_G PB0(TIM3_CH3,330R) 共阳极，低电平亮
  *     LED_B PB1(TIM3_CH4,100R) 共阳极，低电平亮
  *     KEY1  PA0 / KEY2 PC13     外部 4.7K 下拉，按下接 3V3 -> 高电平
  *
  *   实现说明：SysTick 提供 1ms 时基，主循环为非阻塞状态机，
  *   按键在任何时刻都能被响应，不会被延时函数卡住。
  ******************************************************************************
  */
#include "stm32f10x.h"
#include "bsp_systick.h"
#include "bsp_beep.h"
#include "bsp_key.h"
#include "bsp_led.h"

#define LED_STEP_MS   600        /* 每种颜色停留时间(ms)，可自行调整 */

int main(void)
{
    uint32_t now;
    uint8_t  event;
    uint8_t  beep_enable = 0;   /* 蜂鸣器开关，默认不响 */
    uint8_t  led_enable  = 1;   /* LED 开关，默认亮 */
    uint8_t  led_step    = 1;   /* 1红 2绿 3蓝 4白，4 为终点 */
    uint32_t step_ms;           /* 进入当前颜色的时刻 */

    /* 时基与外设初始化 */
    SysTick_Init();
    LED_GPIO_Config();
    BEEP_GPIO_Config();
    KEY_GPIO_Config();

    BEEP(0);
    LED_ColorStep(led_step);
    step_ms = SysTick_GetTick();

    while (1)
    {
        now   = SysTick_GetTick();
        event = KEY_Scan(now);

        /* KEY1：切换蜂鸣器是否响 */
        if (event & KEY1_EVENT)
        {
            beep_enable = !beep_enable;
            BEEP(beep_enable);
        }

        /* KEY2：切换 LED 是否亮 */
        if (event & KEY2_EVENT)
        {
            led_enable = !led_enable;
            if (led_enable)
            {
                led_step = 1;               /* 重新演示 红->绿->蓝->白 */
                LED_ColorStep(led_step);
                step_ms = now;
            }
            else
            {
                led_step = 0;
                LED_RGB(0, 0, 0);          /* 全灭 */
            }
        }

        /* 三色依次点亮，到白色(步骤4)后停止切换 */
        if (led_enable && (led_step > 0) && (led_step < 4) &&
            ((uint32_t)(now - step_ms) >= LED_STEP_MS))
        {
            led_step++;
            step_ms = now;
            LED_ColorStep(led_step);
        }
    }
}

/*********************************************END OF FILE**********************/
