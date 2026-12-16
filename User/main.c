#include "stm32f10x.h"
#include "FreeRTOS.h"
#include "task.h"
#include <stdio.h>

#include "bsp_systick.h"
#include "bsp_beep.h"
#include "bsp_led.h"
#include "bsp_key.h"
#include "bsp_usart.h"
#include "bsp_dht11.h"
#include "app_config.h"

/*
 * FreeRTOS 多任务版入口（FreeRTOS Kernel V10.4.6，STM32F103ZE）
 *
 *   main() 只做硬件初始化，然后创建唯一的主任务 MainMgr 并启动调度器；
 *   MainMgr 通过 AppTaskCreate() 创建并周期性管理 5 个功能子任务：
 *     LED / BEEP / KEY / IRQ / DHT11
 *   USART1 RXNE、EXTI0、EXTI15_10 三个中断只往 g_evt_queue 投递事件，
 *   IRQ_Task 分发、KEY_Task 处理按键、LED/BEEP 任务执行动作，DHT11 独立采样。
 *
 *   SysTick_Handler 同时维护 BSP 的 1ms 时基和 FreeRTOS 的 1ms tick；
 *   SVC / PendSV 由 FreeRTOS/port/port.c 的汇编服务函数接管。
 */
int main(void)
{
    BaseType_t ret;

    Delay_Init();      // SysTick 1ms 时基（DHT11 us 延时/Get_Tick）
    BEEP_Init();       // PA8，高电平响
    LED_Init();
    KEY_EXTI_Init();   // EXTI 双边沿 + NVIC（优先级 >= 5，可调用 FromISR）
    USART1_Config();   // 115200 8-N-1，RXNE 中断
    DHT11_Init();      // PE6 单总线

    printf("reset\r\n");

    ret = xTaskCreate(Task_Main, "MainMgr", 320, NULL, 5, NULL);
    configASSERT(ret == pdPASS);
    (void)ret;

    vTaskStartScheduler();   // 之后由 FreeRTOS 管理全部任务

    for (;;);                // 调度器启动失败才会走到这里
}
