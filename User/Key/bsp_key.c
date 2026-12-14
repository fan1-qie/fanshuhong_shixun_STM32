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

// 非阻塞按键扫描（带软件防抖）
uint8_t KEY_Scan(void)
{
    static uint32_t key1_press_tick = 0;
    static uint32_t key2_press_tick = 0;
    
    // --- K1 (PA0) 判断 ---
    if (GPIO_ReadInputDataBit(GPIOA, GPIO_Pin_0) == 0)
    {
        if (key1_press_tick == 0) 
        {
            key1_press_tick = Get_Tick(); // 记录按下瞬间的时间戳
        }
        else if ((Get_Tick() - key1_press_tick) >= 20) // 稳定保持 20ms 低电平
        {
            // 等待松手，防止长按连续触发
            while (GPIO_ReadInputDataBit(GPIOA, GPIO_Pin_0) == 0) 
            {
                Get_Tick(); // 必须一直轮询以防丢 Tick
            }
            key1_press_tick = 0;
            return 1; // K1 触发
        }
    }
    else 
    {
        key1_press_tick = 0; // 电平恢复高，清除时间戳
    }

    // --- K2 (PC13) 判断 ---
    if (GPIO_ReadInputDataBit(GPIOC, GPIO_Pin_13) == 0)
    {
        if (key2_press_tick == 0) 
        {
            key2_press_tick = Get_Tick();
        }
        else if ((Get_Tick() - key2_press_tick) >= 20) 
        {
            while (GPIO_ReadInputDataBit(GPIOC, GPIO_Pin_13) == 0) 
            {
                Get_Tick();
            }
            key2_press_tick = 0;
            return 2; // K2 触发
        }
    }
    else 
    {
        key2_press_tick = 0;
    }
    
    return 0;
}
