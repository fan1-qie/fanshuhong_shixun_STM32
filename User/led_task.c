/**
 * @file    led_task.c
 * @brief   LED task: automatic red/green switching every 500 ms (event driven + tick timing)
 * @note    Created by Task_Main; K1/CMD1/CMD2 arrive through xTaskNotify.
 */
#include "app_config.h"
#include <stdio.h>
#include "bsp_led.h"

void LED_Task(void *arg)
{
    uint32_t val;
    uint8_t is_green = 0;
    uint8_t traffic_enable = 1;   /* Enabled by default at power-up */
    uint8_t force = 0;            /* 0=auto 1=red always on 2=all off */
    TickType_t last;
    TickType_t now;

    (void)arg;
    LED_Red();
    last = xTaskGetTickCount();

    for (;;)
    {
        /* Wait 20 ms for a notification: fast command response plus tick based timing */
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
