/**
 * @file    dht11_task.c
 * @brief   DHT11 子任务：每 2.5s 采样室内温湿度并打印
 * @note    PE6 单总线，读取期间约 4ms 关中断，由本任务独占该传感器。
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
        ret = DHT11_Read(&hi, &hd, &ti, &td);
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
