/**
 * @file    key_task.c
 * @brief   按键子任务：处理 K1/K2 事件，打印状态并通知 LED / BEEP 任务
 * @note    物理按键由 EXTI0 / EXTI15_10 中断投递事件队列，IRQ_Task 转发到本任务。
 */
#include "app_config.h"
#include <stdio.h>

void KEY_Task(void *arg)
{
    uint32_t val;
    uint8_t traffic_on = 1;
    uint8_t sos_on = 0;
    char buf[48];

    (void)arg;

    for (;;)
    {
        /* 阻塞等消息；无消息时本任务不运行，CPU 完全让给其它任务 */
        if (xTaskNotifyWait(0, 0xFFFFFFFFUL, &val, portMAX_DELAY) == pdTRUE)
        {
            if (val == NOTIFY_TRAFFIC_TOGGLE)
            {
                traffic_on = !traffic_on;
                sprintf(buf, "TRAFFIC: %s\r\n", traffic_on ? "ON" : "OFF");
                LOG(buf);
                Notify(IDX_LED, traffic_on ? NOTIFY_TRAFFIC_ON : NOTIFY_TRAFFIC_OFF);
            }
            else if (val == NOTIFY_BEEP_TOGGLE)
            {
                sos_on = !sos_on;
                sprintf(buf, "BEEP: %s\r\n", sos_on ? "ON" : "OFF");
                LOG(buf);
                Notify(IDX_BEEP, sos_on ? NOTIFY_SOS_ON : NOTIFY_SOS_OFF);
            }
        }
    }
}
