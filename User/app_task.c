/**
 * @file    app_task.c
 * @brief   Main management task Task_Main: creates the IPC objects, calls
 *          AppTaskCreate() to spawn the worker tasks, then periodically
 *          reports task states and interrupt counters.
 */
#include "app_config.h"
#include <stdio.h>
#include "bsp_usart.h"

QueueHandle_t g_evt_queue = NULL;
TaskHandle_t  g_task[TASK_CNT];
volatile uint32_t g_cnt_usart = 0;
volatile uint32_t g_cnt_exti  = 0;

static SemaphoreHandle_t g_print_mux = NULL;
static const char *const g_task_name[TASK_CNT] = { "LED", "BEEP", "KEY", "IRQ", "DHT11", "LCDTOUCH", "MPU6050" };

/* USART1 is shared by all tasks, so printing must be serialized */
void LOG(const char *s)
{
    if (g_print_mux != NULL) xSemaphoreTake(g_print_mux, portMAX_DELAY);
    USART_SendString((char *)s);
    if (g_print_mux != NULL) xSemaphoreGive(g_print_mux);
}

/* Send an overwriting notification value to the given worker task */
void Notify(uint8_t idx, uint32_t value)
{
    if ((idx < TASK_CNT) && (g_task[idx] != NULL))
    {
        xTaskNotify(g_task[idx], value, eSetValueWithOverwrite);
    }
}

/* AppTaskCreate from the sample project: create all 6 worker tasks in one place */
static void AppTaskCreate(void)
{
    BaseType_t ret;

    ret = xTaskCreate(LED_Task,   "LED",   192, NULL, 3, &g_task[IDX_LED]);
    configASSERT(ret == pdPASS);
    ret = xTaskCreate(BEEP_Task,  "BEEP",  192, NULL, 3, &g_task[IDX_BEEP]);
    configASSERT(ret == pdPASS);
    ret = xTaskCreate(KEY_Task,   "KEY",   256, NULL, 4, &g_task[IDX_KEY]);
    configASSERT(ret == pdPASS);
    ret = xTaskCreate(IRQ_Task,   "IRQ",   256, NULL, 4, &g_task[IDX_IRQ]);
    configASSERT(ret == pdPASS);
    ret = xTaskCreate(DHT11_Task, "DHT11", 256, NULL, 2, &g_task[IDX_DHT11]);
    configASSERT(ret == pdPASS);
    ret = xTaskCreate(LCD_Touch_Task, "LCDTOUCH", 384, NULL, 3, &g_task[IDX_LCDTOUCH]);
    configASSERT(ret == pdPASS);
    ret = xTaskCreate(MPU6050_Task, "MPU6050", 256, NULL, 3, &g_task[IDX_MPU6050]);
    configASSERT(ret == pdPASS);
    (void)ret;
}

void Task_Main(void *arg)
{
    uint8_t i;
    char buf[80];

    (void)arg;

    g_evt_queue = xQueueCreate(8, sizeof(AppEvent_t));
    g_print_mux = xSemaphoreCreateMutex();
    configASSERT(g_evt_queue != NULL);
    configASSERT(g_print_mux != NULL);
    vQueueAddToRegistry(g_evt_queue, "EvtQueue");

    AppTaskCreate();
    LOG("\r\nFreeRTOS V10.4.6: MainMgr + 7 tasks (LED/BEEP/KEY/IRQ/DHT11/LCDTOUCH/MPU6050)\r\n");

    for (;;)
    {
        vTaskDelay(pdMS_TO_TICKS(5000));
        /* Management duty: report worker states, stack high water marks, free heap and IRQ counts */
        for (i = 0; i < TASK_CNT; i++)
        {
            sprintf(buf, "MGR: %s state=%d stack_left=%u words\r\n",
                    g_task_name[i], (int)eTaskGetState(g_task[i]),
                    (unsigned int)uxTaskGetStackHighWaterMark(g_task[i]));
            LOG(buf);
        }
        sprintf(buf, "MGR: IRQ usart=%u exti=%u heap_left=%u bytes\r\n",
                (unsigned int)g_cnt_usart, (unsigned int)g_cnt_exti,
                (unsigned int)xPortGetFreeHeapSize());
        LOG(buf);
    }
}

/* FreeRTOS hooks: halt on stack overflow / heap allocation failure for easy debugging */
void vApplicationStackOverflowHook(TaskHandle_t xTask, char *pcTaskName)
{
    (void)xTask;
    (void)pcTaskName;
    taskDISABLE_INTERRUPTS();
    for (;;);
}

void vApplicationMallocFailedHook(void)
{
    taskDISABLE_INTERRUPTS();
    for (;;);
}
