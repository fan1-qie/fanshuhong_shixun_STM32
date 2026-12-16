/**
 * @file    led_task.c
 * @brief   LED 子任务：500ms 红绿自动转换（事件驱动 + tick 计时）
 * @note    由主任务 Task_Main 创建；K1/CMD1/CMD2 通过 xTaskNotify 送达。
 */
#include "app_config.h"
#include <stdio.h>
#include "bsp_led.h"

void LED_Task(void *arg)
{
    uint32_t val;
    uint8_t is_green = 0;
    uint8_t traffic_enable = 1;   /* 上电默认开 */
    uint8_t force = 0;            /* 0=自动 1=红灯常亮 2=全灭 */
    TickType_t last;
    TickType_t now;

    (void)arg;
    LED_Red();
    last = xTaskGetTickCount();

    for (;;)
    {
        /* 20ms 超时等通知：既能及时响应命令，又能用 tick 计时 */
        if (xTaskNotifyWait(0, 0xFFFFFFFFUL, &val, pdMS_TO_TICKS(20)) == pdTRUE)
        {
            switch (val)
            {
            case NOTIFY_TRAFFIC_TOGGLE:
                traffic_enable = !traffic_enable;
                force = 0;
                break;
            case NOTIFY_TRAFFIC_ON:
                traffic_enable = 1;
                force = 0;
                break;
            case NOTIFY_TRAFFIC_OFF:
                traffic_enable = 0;
                force = 0;
                break;
            case NOTIFY_CMD1:
                traffic_enable = 0;
                force = 1;
                LED_Red();
                break;
            case NOTIFY_CMD2:
                traffic_enable = 0;
                force = 2;
                LED_Off();
                break;
            default:
                break;
            }
        }

        now = xTaskGetTickCount();
        if (traffic_enable && (force == 0) && ((now - last) >= pdMS_TO_TICKS(500)))
        {
            last = now;
            is_green = !is_green;
            if (is_green) { LED_Green(); LOG("GREEN\r\n"); }
            else          { LED_Red();   LOG("RED\r\n"); }
        }
    }
}
