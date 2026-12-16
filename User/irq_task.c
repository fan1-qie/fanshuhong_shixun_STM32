/**
 * @file    irq_task.c
 * @brief   中断子任务：消费 g_evt_queue，把中断事件分发到 LED/BEEP/KEY 任务
 * @note    USART1 RXNE、EXTI0、EXTI15_10 三个中断只投递队列，本任务统一分发，
 *          中断服务函数里不做 GPIO / printf 等耗时操作。
 */
#include "app_config.h"

void IRQ_Task(void *arg)
{
    AppEvent_t evt;

    (void)arg;

    for (;;)
    {
        /* 阻塞等消息；无消息时本任务处于阻塞态，不占 CPU */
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
            default:
                break;
            }
        }
    }
}
