/**
 * @file    key_task.c
 * @brief   Key task: handle K1/K2 events, print the state and notify the LED / BEEP tasks
 * @note    EXTI0 / EXTI15_10 post key events and IRQ_Task forwards them to this task.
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
        /* Block waiting for a message; the CPU is fully yielded to other tasks while idle */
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
