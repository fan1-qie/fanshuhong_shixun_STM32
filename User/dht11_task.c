/**
 * @file    dht11_task.c
 * @brief   DHT11 task: sample once at power up, then on each button press
 * @note    PE6 single-wire bus. The scheduler is suspended during a read so this task owns the sensor;
 *          interrupts stay enabled (UART / key events still enqueue) but no task can preempt the waveform.
 */
#include "app_config.h"
#include <stdio.h>
#include "bsp_dht11.h"

volatile uint8_t g_temp_int;
volatile uint8_t g_temp_dec;
volatile uint8_t g_humi_int;
volatile uint8_t g_humi_dec;
volatile uint8_t g_dht_ok;

void DHT11_Task(void *arg)
{
    uint8_t hi, hd, ti, td;
    uint8_t ret;
    char buf[64];
    uint32_t note;
    uint32_t last_read_tick;
    uint8_t first_sample;
    uint32_t elapsed;

    (void)arg;
    last_read_tick = 0;
    first_sample   = 1;

    for (;;)
    {
        /* One sample at power up, then one per button press. The DHT11 datasheet
         * requires at least 2 s between reads, so throttle rapid repeated taps:
         * wait until the gap reaches 2.2 s before starting the next conversion. */
        if (!first_sample)
        {
            xTaskNotifyWait(0, 0, &note, portMAX_DELAY);
            elapsed = xTaskGetTickCount() - last_read_tick;
            if (elapsed < pdMS_TO_TICKS(2200UL))
            {
                vTaskDelay(pdMS_TO_TICKS(2200UL) - elapsed);
            }
        }
        first_sample = 0;

        /* The DHT11 single-wire timing uses SysTick->VAL polling: a 20 ms low start pulse,
              response detection and 40-bit transfer take about 25 ms. Under an RTOS, preemption
              would trip the 100 us Wait_Level timeout and report NO RESPONSE, so
              the scheduler is suspended first (interrupts stay on, EXTI/USART events still enqueue). */
        vTaskSuspendAll();
        ret = DHT11_Read(&hi, &hd, &ti, &td);
        xTaskResumeAll();
        last_read_tick = xTaskGetTickCount();

        if (ret == DHT11_OK)
        {
            g_temp_int = ti; g_temp_dec = td;
            g_humi_int = hi; g_humi_dec = hd;
            g_dht_ok   = 1;
            sprintf(buf, "TEMP: %d.%d C, HUMI: %d.%d %%RH\r\n", ti, td, hi, hd);
        }
        else
        {
            g_dht_ok = 0;
            if (ret == DHT11_ERR_NO_RESPONSE)
            {
                sprintf(buf, "DHT11: NO RESPONSE (check PE6 wiring)\r\n");
            }
            else
            {
                sprintf(buf, "DHT11: CHECKSUM ERROR\r\n");
            }
        }
        LOG(buf);
    }
}
