#include "stm32f10x.h"
#include "bsp_systick.h"
#include "bsp_beep.h"
#include "bsp_led.h"
#include "bsp_key.h"
#include "bsp_usart.h" // 新增引入串口头文件

// 颜色状态枚举
typedef enum { COLOR_RED = 0, COLOR_GREEN, COLOR_BLUE, COLOR_WHITE } ColorState_t;

// SOS 序列表
typedef struct {
    uint8_t beep_on;
    uint16_t duration;
} MorseStep_t;

const MorseStep_t sos_seq[] = {
    {1, 100}, {0, 100}, {1, 100}, {0, 100}, {1, 100}, {0, 300}, // S
    {1, 300}, {0, 100}, {1, 300}, {0, 100}, {1, 300}, {0, 300}, // O
    {1, 100}, {0, 100}, {1, 100}, {0, 100}, {1, 100}, {0, 1000} // S + 间隔
};
#define SOS_STEPS (sizeof(sos_seq) / sizeof(MorseStep_t))

int main(void)
{
    // Keil ARMCC 默认使用 C90，所有变量声明必须放在语句块的最前面
    uint8_t beep_enable = 0;                    // 蜂鸣器 SOS 开关
    uint8_t led_enable = 0;                     // RGB 灯开关
    ColorState_t current_color = COLOR_RED;     // 当前颜色
    uint8_t step_index = 0;                     // SOS 序列索引
    uint32_t step_start_tick = 0;               // 当前步起始时间

    // 1. 初始化硬件
    Delay_Init();    // 非中断滴答定时器（原 SysTick_Init 并不存在）
    BEEP_Init();
    LED_Init();
    KEY_Init();
    USART1_Config(); // 初始化串口1 (115200)

    // 2. 【实现复位发送 reset】上电/复位后立即发送
    printf("reset\r\n");

    while (1)
    {
        uint8_t key; // 同样必须放在 while 块的开头

        // 串口接收已改为 USART1 RXNE 中断处理（见 stm32f10x_it.c）

        // ---------------- 按键处理 ----------------
        key = KEY_Scan();

        if (key == 1) // K1: 控制灯
        {
            led_enable = !led_enable;
            printf("LED: %s\r\n", led_enable ? "ON" : "OFF"); // 状态反馈到电脑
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
            printf("BEEP: %s\r\n", beep_enable ? "ON" : "OFF");
            if (!beep_enable)
            {
                BEEP_Off();
                step_index = 0;
                step_start_tick = Get_Tick();
            }
            else
            {
                step_start_tick = Get_Tick();
            }
        }

        // ---------------- 3. 非阻塞 SOS 状态机 ----------------
        if (beep_enable)
        {
            if ((Get_Tick() - step_start_tick) >= sos_seq[step_index].duration)
            {
                step_start_tick = Get_Tick();
                step_index++;

                if (step_index >= SOS_STEPS)
                {
                    step_index = 0;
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
            if (sos_seq[step_index].beep_on) BEEP_On();
            else BEEP_Off();
        }
        else
        {
            BEEP_Off();
        }
    }
}
