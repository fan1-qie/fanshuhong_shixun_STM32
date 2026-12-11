/**
  ******************************************************************************
  * @file    bsp_key.c
  * @brief   KEY1(PA0) / KEY2(PC13) 输入初始化与带消抖的按下事件扫描
  ******************************************************************************
  */
#include "bsp_key.h"

#define KEY_DEBOUNCE_MS   20     /* 软件消抖时间，配合板上 104 电容足够 */

typedef struct
{
    uint8_t  raw;                /* 最近一次读到的电平 */
    uint8_t  stable;             /* 已确认的稳定电平 */
    uint32_t change_ms;          /* 电平开始变化的时刻 */
} KeyState_TypeDef;

static KeyState_TypeDef s_key[2];

void KEY_GPIO_Config(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;

    RCC_APB2PeriphClockCmd(KEY1_CLK | KEY2_CLK, ENABLE);

    /* 板上已有 4.7K 下拉，用浮空输入即可 */
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_IN_FLOATING;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;

    GPIO_InitStructure.GPIO_Pin = KEY1_PIN;
    GPIO_Init(KEY1_PORT, &GPIO_InitStructure);

    GPIO_InitStructure.GPIO_Pin = KEY2_PIN;
    GPIO_Init(KEY2_PORT, &GPIO_InitStructure);

    s_key[0].raw = s_key[0].stable = 0;
    s_key[1].raw = s_key[1].stable = 0;
    s_key[0].change_ms = s_key[1].change_ms = 0;
}

/**
  * @brief  单个按键的消抖状态机，只在"稳定按下"这一沿返回一次 1
  */
static uint8_t Key_Filter(uint8_t index, uint8_t level, uint32_t now_ms)
{
    KeyState_TypeDef *k = &s_key[index];

    if (level != k->raw)
    {
        k->raw       = level;
        k->change_ms = now_ms;
        return 0;
    }

    if (((uint32_t)(now_ms - k->change_ms) >= KEY_DEBOUNCE_MS) &&
        (level != k->stable))
    {
        k->stable = level;
        if (level == KEY_PRESSED)
        {
            return 1;           /* 一次有效按下 */
        }
    }
    return 0;
}

uint8_t KEY_Scan(uint32_t now_ms)
{
    uint8_t event = 0;

    if (Key_Filter(0, GPIO_ReadInputDataBit(KEY1_PORT, KEY1_PIN), now_ms))
        event |= KEY1_EVENT;

    if (Key_Filter(1, GPIO_ReadInputDataBit(KEY2_PORT, KEY2_PIN), now_ms))
        event |= KEY2_EVENT;

    return event;
}

/*********************************************END OF FILE**********************/
