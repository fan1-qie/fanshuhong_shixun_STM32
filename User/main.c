#include "stm32f10x.h"
#include "bsp_systick.h"
#include "bsp_beep.h"
#include "bsp_led.h"
#include "bsp_key.h"
#include "bsp_usart.h"
#include "bsp_dht11.h"

/*
 * 串口命令控制版（115200 8-N-1，USART1 RXNE 中断接收）
 *   发 1 -> 红灯亮，发 2 -> 红灯灭
 *   发 3 -> 蜂鸣器响，发 4 -> 蜂鸣器不响
 * 命令由 stm32f10x_it.c 的 USART1_IRQHandler 写入 g_uart_cmd，
 * 主循环取出后执行，中断里只做回显和置位，不做 GPIO 操作。
 *
 * 保留原有功能：
 *   SysTick 1ms 中断时基 + 500ms 红绿自动转换（上电默认开，打印 RED/GREEN）
 *   K1 暂停/继续红绿转换，K2 蜂鸣器 SOS，reset 字符串回显
 * 按键已改为 EXTI 外部中断（上升沿/下降沿双边沿触发 + NVIC），由
 * stm32f10x_it.c 的 EXTI0_IRQHandler / EXTI15_10_IRQHandler 置 g_key_cmd，
 * 主循环取走执行，不再使用 KEY_Scan() 轮询。
 * 本板 K1/K2 按下接 3V3（高电平有效），故 GPIO 用下拉输入、上电自动采样
 * 松手电平，中断里只在电平偏离常态时置事件，松开边沿被过滤。
 * 说明：发 1/2 会暂停 500ms 自动转换，保证红灯状态不被覆盖；按 K1 可恢复。
 *       发 3/4 会接管蜂鸣器（停 SOS），按 K2 可恢复 SOS。
 * 新增：DHT11 温湿度（PE6 单总线），每 2.5s 采样并打印 TEMP / HUMI。
 */

#define TRAFFIC_PERIOD_MS   500
#define DHT11_PERIOD_MS     2500   // 说明书要求两次读取间隔 >= 2s

// SOS 摩斯序列表：{是否鸣叫, 持续毫秒数}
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
    // Keil ARMCC 默认 C90，所有变量声明必须放在语句块最前面
    uint8_t traffic_enable = 1;          // 红绿灯自动转换开关，上电默认开
    uint8_t is_green = 0;                // 当前是否为绿灯（0=红灯）
    uint32_t last_switch_tick = 0;       // 上一次颜色转换的 SysTick 时间戳
    uint8_t beep_enable = 0;             // 蜂鸣器 SOS 开关
    uint8_t beep_manual = 0;              // 串口命令接管蜂鸣器，主循环不再改动它
    uint8_t step_index = 0;              // SOS 序列索引
    uint32_t step_start_tick = 0;        // 当前 SOS 步起始时间
    uint32_t last_dht_tick = 0;          // 上次 DHT11 采样时刻
    uint8_t hi, hd, ti, td;              // 湿度整数/小数，温度整数/小数
    uint8_t dht_ret;

    // 1. 初始化硬件
    Delay_Init();    // SysTick 1ms 中断时基
    BEEP_Init();     // PA8，高电平响
    LED_Init();
    KEY_EXTI_Init();  // EXTI 外部中断 + NVIC（K1/K2）
    USART1_Config(); // 115200 8-N-1，RXNE 中断
    DHT11_Init();    // PE6 单总线，空闲释放为高

    // 2. 上电提示 + 初始红灯
    printf("reset\r\n");
    printf("DHT11: PE6, sampling every 2.5s\r\n");
    LED_Red();
    printf("RED\r\n");
    last_switch_tick = Get_Tick();
    step_start_tick = last_switch_tick;

    while (1)
    {
        uint8_t key;      // 同样必须放在 while 块开头
        uint8_t cmd;
        uint32_t now;

        // ---------------- 串口命令 1/2/3/4 ----------------
        cmd = g_uart_cmd;
        if (cmd != 0)
        {
            g_uart_cmd = 0;   // 取走命令，避免重复执行

            switch (cmd)
            {
            case '1':        // 红灯亮
                traffic_enable = 0;   // 暂停自动转换，红灯状态保持
                LED_Red();
                printf("\r\nCMD1: RED LED ON\r\n");
                break;

            case '2':        // 红灯灭
                traffic_enable = 0;
                LED_Off();
                printf("\r\nCMD2: RED LED OFF\r\n");
                break;

            case '3':        // 蜂鸣器响（常响）
                beep_enable = 0;      // 停 SOS
                beep_manual = 1;
                BEEP_On();
                printf("\r\nCMD3: BEEP ON\r\n");
                break;

            case '4':        // 蜂鸣器不响
                beep_enable = 0;
                beep_manual = 1;
                BEEP_Off();
                printf("\r\nCMD4: BEEP OFF\r\n");
                break;

            default:
                break;
            }
        }

        // ---------------- 按键（EXTI 中断邮箱，主循环消费） ----------------
        key = g_key_cmd;
        if (key != 0) g_key_cmd = 0;   // 取走事件，避免重复执行

        if (key == 1) // K1: 暂停 / 继续红绿灯转换
        {
            traffic_enable = !traffic_enable;
            printf("TRAFFIC: %s\r\n", traffic_enable ? "ON" : "OFF");
            if (traffic_enable)
            {
                is_green = 0;
                LED_Red();
                last_switch_tick = Get_Tick();
            }
            else
            {
                LED_Off();
            }
        }
        else if (key == 2) // K2: 蜂鸣器 SOS
        {
            beep_manual = 0;   // 交还控制权给 SOS
            beep_enable = !beep_enable;
            printf("BEEP: %s\r\n", beep_enable ? "ON" : "OFF");
            step_start_tick = Get_Tick();
            if (!beep_enable)
            {
                BEEP_Off();
                step_index = 0;
            }
        }

        now = Get_Tick();

        // ---------------- DHT11 室内温湿度（>=2s 采样一次） ----------------
        if (now - last_dht_tick >= DHT11_PERIOD_MS)
        {
            last_dht_tick = now;
            dht_ret = DHT11_Read(&hi, &hd, &ti, &td);
            if (dht_ret == DHT11_OK)
            {
                printf("TEMP: %d.%d C, HUMI: %d.%d %%RH\r\n", ti, td, hi, hd);
            }
            else if (dht_ret == DHT11_ERR_NO_RESPONSE)
            {
                printf("DHT11: NO RESPONSE (check PE6 wiring)\r\n");
            }
            else
            {
                printf("DHT11: CHECKSUM ERROR\r\n");
            }
        }

        // ---------------- SysTick 500ms 红绿灯转换 ----------------
        if (traffic_enable && (now - last_switch_tick) >= TRAFFIC_PERIOD_MS)
        {
            last_switch_tick = now;   // 更新时间戳，保证每 500ms 一次
            is_green = !is_green;

            if (is_green)
            {
                LED_Green();
                printf("GREEN\r\n");
            }
            else
            {
                LED_Red();
                printf("RED\r\n");
            }
        }

        // ---------------- 蜂鸣器 SOS 非阻塞状态机 ----------------
        // beep_manual=1 时蜂鸣器由串口命令 3/4 独占，主循环不改动
        if (!beep_manual)
        {
            if (beep_enable)
            {
                if ((now - step_start_tick) >= sos_seq[step_index].duration)
                {
                    step_start_tick = now;
                    step_index++;
                    if (step_index >= SOS_STEPS) step_index = 0;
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
}
