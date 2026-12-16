#ifndef __APP_CONFIG_H
#define __APP_CONFIG_H

/* FreeRTOS 多任务应用公共配置：事件、通知值、任务句柄与任务入口声明
 * 对应样例工程 Task09_FreeRTOSMulti 的 app_config.h */

#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "semphr.h"
#include "stm32f10x.h"

/* 中断只投递事件，具体动作在任务上下文执行 */
typedef struct {
    uint8_t type;
} AppEvent_t;

#define APP_EVT_KEY1        0x01   /* K1(PA0) 按下 */
#define APP_EVT_KEY2        0x02   /* K2(PC13) 按下 */
#define APP_EVT_CMD1        0x11   /* 串口 '1' 红灯亮 */
#define APP_EVT_CMD2        0x12   /* 串口 '2' 红灯灭 */
#define APP_EVT_CMD3        0x13   /* 串口 '3' 蜂鸣器响 */
#define APP_EVT_CMD4        0x14   /* 串口 '4' 蜂鸣器不响 */

/* xTaskNotify(eSetValueWithOverwrite) 使用的通知值 */
#define NOTIFY_TRAFFIC_TOGGLE   0x01
#define NOTIFY_BEEP_TOGGLE      0x02
#define NOTIFY_CMD1             0x11
#define NOTIFY_CMD2             0x12
#define NOTIFY_CMD3             0x13
#define NOTIFY_CMD4             0x14
#define NOTIFY_TRAFFIC_ON       0x21
#define NOTIFY_TRAFFIC_OFF      0x22
#define NOTIFY_SOS_ON           0x31
#define NOTIFY_SOS_OFF          0x32

#define TASK_CNT    5
enum {
    IDX_LED = 0,
    IDX_BEEP,
    IDX_KEY,
    IDX_IRQ,
    IDX_DHT11
};

/* 中断事件队列（stm32f10x_it.c 的 ISR 使用） */
extern QueueHandle_t g_evt_queue;
extern TaskHandle_t g_task[TASK_CNT];
extern volatile uint32_t g_cnt_usart;
extern volatile uint32_t g_cnt_exti;

void LOG(const char *s);                     /* 互斥量保护的串口打印 */
void Notify(uint8_t idx, uint32_t value);    /* 给子任务发通知 */

/* 5 个功能子任务 + 1 个主管理任务 */
void LED_Task(void *arg);
void BEEP_Task(void *arg);
void KEY_Task(void *arg);
void IRQ_Task(void *arg);
void DHT11_Task(void *arg);
void Task_Main(void *arg);

#endif /* __APP_CONFIG_H */
