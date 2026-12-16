/**
 * @file    app_task.c
 * @brief   主管理任务 Task_Main：创建 IPC、用 AppTaskCreate() 建立 5 个功能子任务，
 *          之后周期性监控各任务状态与中断计数，实现「FreeRTOS 管理任务」。
 */
#include "app_config.h"
#include <stdio.h>
#include "bsp_usart.h"

QueueHandle_t g_evt_queue = NULL;
TaskHandle_t  g_task[TASK_CNT];
volatile uint32_t g_cnt_usart = 0;
volatile uint32_t g_cnt_exti  = 0;

static SemaphoreHandle_t g_print_mux = NULL;
static const char *const g_task_name[TASK_CNT] = { "LED", "BEEP", "KEY", "IRQ", "DHT11" };

/* 多任务共用 USART1，打印必须串行化 */
void LOG(const char *s)
{
    if (g_print_mux != NULL) xSemaphoreTake(g_print_mux, portMAX_DELAY);
    USART_SendString((char *)s);
    if (g_print_mux != NULL) xSemaphoreGive(g_print_mux);
}

/* 给指定子任务发送覆盖式通知值 */
void Notify(uint8_t idx, uint32_t value)
{
    if ((idx < TASK_CNT) && (g_task[idx] != NULL))
    {
        xTaskNotify(g_task[idx], value, eSetValueWithOverwrite);
    }
}

/* 对应样例工程工具栏里的 AppTaskCreate：统一创建 5 个功能子任务 */
static void AppTaskCreate(void)
{
    BaseType_t ret;

    ret = xTaskCreate(LED_Task,   "LED",   128, NULL, 3, &g_task[IDX_LED]);
    configASSERT(ret == pdPASS);
    ret = xTaskCreate(BEEP_Task,  "BEEP",  128, NULL, 3, &g_task[IDX_BEEP]);
    configASSERT(ret == pdPASS);
    ret = xTaskCreate(KEY_Task,   "KEY",   128, NULL, 4, &g_task[IDX_KEY]);
    configASSERT(ret == pdPASS);
    ret = xTaskCreate(IRQ_Task,   "IRQ",   160, NULL, 4, &g_task[IDX_IRQ]);
    configASSERT(ret == pdPASS);
    ret = xTaskCreate(DHT11_Task, "DHT11", 192, NULL, 2, &g_task[IDX_DHT11]);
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
    LOG("\r\nFreeRTOS V10.4.6: MainMgr + 5 tasks (LED/BEEP/KEY/IRQ/DHT11)\r\n");

    for (;;)
    {
        vTaskDelay(pdMS_TO_TICKS(5000));
        /* 管理职责：上报 5 个子任务的状态、栈高水位、剩余堆和中断次数 */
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

/* FreeRTOS 钩子：栈溢出 / 堆分配失败时停机，便于定位 */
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
