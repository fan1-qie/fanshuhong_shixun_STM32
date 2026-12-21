#ifndef __APP_CONFIG_H
#define __APP_CONFIG_H

/* Common application configuration: events, notification values, task
 * handles and task entry points. Mirrors app_config.h of the sample project
 * Task09_FreeRTOSMulti. */

#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "semphr.h"
#include "stm32f10x.h"

/* ISRs only post events; the actual work runs in task context */
typedef struct {
    uint8_t type;
} AppEvent_t;

#define APP_EVT_KEY1        0x01   /* K1(PA0) pressed */
#define APP_EVT_KEY2        0x02   /* K2(PC13) pressed */
#define APP_EVT_CMD1        0x11   /* UART '1': red LED on */
#define APP_EVT_CMD2        0x12   /* UART '2': red LED off */
#define APP_EVT_CMD3        0x13   /* UART '3': buzzer on */
#define APP_EVT_CMD4        0x14   /* UART '4': buzzer off */
#define APP_EVT_CMD5        0x15   /* UART '5': LCD / touch self test */
#define APP_EVT_CMD6        0x16   /* UART '6': LCD / touch hardware diagnostic */

/* Notification values used with xTaskNotify(eSetValueWithOverwrite) */
#define NOTIFY_TRAFFIC_TOGGLE   0x01
#define NOTIFY_BEEP_TOGGLE      0x02
#define NOTIFY_CMD1             0x11
#define NOTIFY_CMD2             0x12
#define NOTIFY_CMD3             0x13
#define NOTIFY_CMD4             0x14
#define NOTIFY_SELFTEST         0x41
#define NOTIFY_DIAG             0x42
#define NOTIFY_DHT_SAMPLE       0x43
#define NOTIFY_TRAFFIC_ON       0x21
#define NOTIFY_TRAFFIC_OFF      0x22
#define NOTIFY_SOS_ON           0x31
#define NOTIFY_SOS_OFF          0x32

#define TASK_CNT    7
enum {
    IDX_LED = 0,
    IDX_BEEP,
    IDX_KEY,
    IDX_IRQ,
    IDX_DHT11,
    IDX_LCDTOUCH,
    IDX_MPU6050
};

/* Interrupt event queue (used by the ISRs in stm32f10x_it.c) */
extern QueueHandle_t g_evt_queue;
extern TaskHandle_t g_task[TASK_CNT];
extern volatile uint32_t g_cnt_usart;
extern volatile uint32_t g_cnt_exti;

/* Latest DHT11 sample, shared with the LCD diagnostic panel */
extern volatile uint8_t g_temp_int;
extern volatile uint8_t g_temp_dec;
extern volatile uint8_t g_humi_int;
extern volatile uint8_t g_humi_dec;
extern volatile uint8_t g_dht_ok;

/* Step counter produced by the MPU6050 task, shown on the LCD panel */
extern volatile uint32_t g_steps;

void LOG(const char *s);                     /* Mutex-protected UART print */
void Notify(uint8_t idx, uint32_t value);    /* Send a notification to a worker task */

/* 6 worker tasks + 1 main management task */
void LED_Task(void *arg);
void BEEP_Task(void *arg);
void KEY_Task(void *arg);
void IRQ_Task(void *arg);
void DHT11_Task(void *arg);
void LCD_Touch_Task(void *arg);
void MPU6050_Task(void *arg);
void Task_Main(void *arg);

#endif /* __APP_CONFIG_H */
