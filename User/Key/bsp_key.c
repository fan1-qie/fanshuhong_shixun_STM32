#include "bsp_key.h"
#include "bsp_systick.h"
void KEY_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    
    // 开启 GPIOA 和 GPIOC 时钟
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA | RCC_APB2Periph_GPIOC, ENABLE);
    
    // K1 -> PA0，上拉输入
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_0;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU; 
    GPIO_Init(GPIOA, &GPIO_InitStructure);
    
    // K2 -> PC13，上拉输入
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_13;
    GPIO_Init(GPIOC, &GPIO_InitStructure);
}

// 非阻塞按键扫描（20ms 软件防抖，按住只触发一次，不等待松手）
uint8_t KEY_Scan(void)
{
    static uint32_t key1_press_tick = 0;
    static uint32_t key2_press_tick = 0;
    static uint8_t key1_reported = 0;
    static uint8_t key2_reported = 0;
    uint8_t ret = 0;

    // --- K1 (PA0) 判断 ---
    if (GPIO_ReadInputDataBit(GPIOA, GPIO_Pin_0) == 0)
    {
        if (key1_press_tick == 0)
        {
            key1_press_tick = Get_Tick(); // 记录按下瞬间的时间戳
        }
        else if (!key1_reported && (Get_Tick() - key1_press_tick) >= 20)
        {
            key1_reported = 1;           // 已上报，按住期间不再重复触发
            ret = 1;
        }
    }
    else
    {
        key1_press_tick = 0;
        key1_reported = 0;               // 松手后才允许下一次触发
    }

    // --- K2 (PC13) 判断 ---
    if (GPIO_ReadInputDataBit(GPIOC, GPIO_Pin_13) == 0)
    {
        if (key2_press_tick == 0)
        {
            key2_press_tick = Get_Tick();
        }
        else if (!key2_reported && (Get_Tick() - key2_press_tick) >= 20)
        {
            key2_reported = 1;
            ret = 2;
        }
    }
    else
    {
        key2_press_tick = 0;
        key2_reported = 0;
    }

    return ret;
}
