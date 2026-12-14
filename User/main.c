#include "stm32f10x.h"
#include "delay.h"
#include "beep.h"
#include "led.h"
#include "key.h"

// 颜色状态枚举
typedef enum { COLOR_RED = 0, COLOR_GREEN, COLOR_BLUE, COLOR_WHITE } ColorState_t;

// SOS 序列表：{是否响(1响0停), 持续时间(ms)}
typedef struct {
    uint8_t beep_on;
    uint16_t duration;
} MorseStep_t;

// SOS序列：短(100) 短(100) 短(100) | 长(300) 长(300) 长(300) | 短(100) 短(100) 短(100) + 长停顿(1000)
const MorseStep_t sos_seq[] = {
    {1, 100}, {0, 100}, {1, 100}, {0, 100}, {1, 100}, {0, 300}, // S
    {1, 300}, {0, 100}, {1, 300}, {0, 100}, {1, 300}, {0, 300}, // O
    {1, 100}, {0, 100}, {1, 100}, {0, 100}, {1, 100}, {0, 1000} // S + 间隔
};
#define SOS_STEPS (sizeof(sos_seq) / sizeof(MorseStep_t))

int main(void)
{
    // 1. 初始化硬件
    Delay_Init();
    BEEP_Init();
    LED_Init();
    KEY_Init();
    
    // 2. 系统变量（上电默认关闭蜂鸣器和灯）
    uint8_t beep_enable = 0;     
    uint8_t led_enable = 0;      
    ColorState_t current_color = COLOR_RED; 
    
    uint8_t step_index = 0;           // SOS 步骤索引
    uint32_t step_start_tick = 0;     // 当前步骤的开始时间戳
    
    while (1)
    {
        // ---------------- 1. 按键处理 ----------------
        uint8_t key = KEY_Scan();
        
        if (key == 1) // K1: 控制灯
        {
            led_enable = !led_enable; 
            if (led_enable) 
            {
                switch (current_color) {
                    case COLOR_RED:   LED_Red();   break;
                    case COLOR_GREEN: LED_Green(); break;
                    case COLOR_BLUE:  LED_Blue();  break;
                    case COLOR_WHITE: LED_White(); break;
                }
            } 
            else LED_Off();
        }
        else if (key == 2) // K2: 控制蜂鸣器
        {
            beep_enable = !beep_enable;
            if (!beep_enable) 
            {
                BEEP_Off();                   // 立即关停
                step_index = 0;               // 重置SOS序列
                step_start_tick = Get_Tick(); // 记录复位时间
            }
            else 
            {
                step_start_tick = Get_Tick(); // 开启时重置计时，防止立刻跳变
            }
        }
        
        // ---------------- 2. 非阻塞 SOS 状态机 ----------------
        // 注意：一定要放在主循环频繁执行
        if (beep_enable)
        {
            // 检查当前步骤是否到了设定的时间
            if ((Get_Tick() - step_start_tick) >= sos_seq[step_index].duration)
            {
                step_start_tick = Get_Tick(); // 记录新步骤开始
                step_index++;                 // 切换步骤
                
                // 一轮 SOS 播放完毕
                if (step_index >= SOS_STEPS)
                {
                    step_index = 0; // 循环重置
                    
                    // 如果 RGB 灯处于开启状态，切换颜色
                    if (led_enable) 
                    {
                        current_color++;
                        if (current_color > COLOR_WHITE) current_color = COLOR_RED;
                        
                        switch (current_color) {
                            case COLOR_RED:   LED_Red();   break;
                            case COLOR_GREEN: LED_Green(); break;
                            case COLOR_BLUE:  LED_Blue();  break;
                            case COLOR_WHITE: LED_White(); break;
                        }
                    }
                }
            }
            
            // 根据当前状态执行动作
            if (sos_seq[step_index].beep_on) BEEP_On();
            else BEEP_Off();
        }
        else
        {
            BEEP_Off(); // 确保禁用状态下不响
        }
    }
}