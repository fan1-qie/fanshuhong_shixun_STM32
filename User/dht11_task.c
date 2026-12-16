/**
 * @file    dht11_task.c
 * @brief   DHT11 子任务：每 2.5s 采样室内温湿度并打印
 * @note    PE6 单总线，读取前挂起调度器，保证本任务独占该传感器；
 *          读取期间中断仍可响应（串口 / 按键事件照常入队），不会被抢占打断波形。
 */
#include "app_config.h"
#include <stdio.h>
#include "bsp_dht11.h"

void DHT11_Task(void *arg)
{
    uint8_t hi, hd, ti, td;
    uint8_t ret;
    char buf[64];

    (void)arg;

    for (;;)
    {
        /* DHT11 单总线时序以 SysTick->VAL 轮询计时，起始 20ms 低电平 +
           响应检测 + 40bit 传输共约 25ms。RTOS 下若被其它任务抢占，
           Wait_Level 的 100us 超时会立刻失败并报 NO RESPONSE，因此
           先挂起调度器（不关中断，EXTI/USART 事件仍能入队）。 */
        vTaskSuspendAll();
        ret = DHT11_Read(&hi, &hd, &ti, &td);
        xTaskResumeAll();

        if (ret == DHT11_OK)
        {
            sprintf(buf, "TEMP: %d.%d C, HUMI: %d.%d %%RH\r\n", ti, td, hi, hd);
        }
        else if (ret == DHT11_ERR_NO_RESPONSE)
        {
            sprintf(buf, "DHT11: NO RESPONSE (check PE6 wiring)\r\n");
        }
        else
        {
            sprintf(buf, "DHT11: CHECKSUM ERROR\r\n");
        }
        LOG(buf);
        vTaskDelay(pdMS_TO_TICKS(2500));   /* 说明书要求两次读取间隔 >= 2s */
    }
}
