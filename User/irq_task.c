/**
 * @file    irq_task.c
 * @brief   IRQ task: consume g_evt_queue and dispatch events to the LED/BEEP/KEY tasks
 * @note    USART1 RXNE, EXTI0 and EXTI15_10 only post to the queue; this task dispatches them,
 *          so no slow GPIO or printf work is done inside an ISR.
 */
#include "app_config.h"

void IRQ_Task(void *arg)
{
    AppEvent_t evt;

    (void)arg;

    for (;;)
    {
        /* Block waiting for a message; the task consumes no CPU while idle */
        if (xQueueReceive(g_evt_queue, &evt, portMAX_DELAY) == pdTRUE)
        {
            switch (evt.type)
            {
            case APP_EVT_KEY1:
                g_cnt_exti++;
                Notify(IDX_KEY, NOTIFY_TRAFFIC_TOGGLE);
                break;
            case APP_EVT_KEY2:
                g_cnt_exti++;
                Notify(IDX_KEY, NOTIFY_BEEP_TOGGLE);
                break;
            case APP_EVT_CMD1:
                g_cnt_usart++;
                Notify(IDX_LED, NOTIFY_CMD1);
                LOG("\r\nCMD1: RED LED ON\r\n");
                break;
            case APP_EVT_CMD2:
                g_cnt_usart++;
                Notify(IDX_LED, NOTIFY_CMD2);
                LOG("\r\nCMD2: RED LED OFF\r\n");
                break;
            case APP_EVT_CMD3:
                g_cnt_usart++;
                Notify(IDX_BEEP, NOTIFY_CMD3);
                LOG("\r\nCMD3: BEEP ON\r\n");
                break;
            case APP_EVT_CMD4:
                g_cnt_usart++;
                Notify(IDX_BEEP, NOTIFY_CMD4);
                LOG("\r\nCMD4: BEEP OFF\r\n");
                break;
            case APP_EVT_CMD5:
                g_cnt_usart++;
                Notify(IDX_LCDTOUCH, NOTIFY_SELFTEST);
                LOG("\r\nCMD5: LCD / TOUCH SELF TEST\r\n");
                break;
            case APP_EVT_CMD6:
                g_cnt_usart++;
                Notify(IDX_LCDTOUCH, NOTIFY_DIAG);
                LOG("\r\nCMD6: LCD / TOUCH DIAGNOSTIC\r\n");
                break;
            default:
                break;
            }
        }
    }
}
