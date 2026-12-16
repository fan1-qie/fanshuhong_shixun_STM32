#ifndef FREERTOS_CONFIG_H
#define FREERTOS_CONFIG_H

/*-----------------------------------------------------------
 * FreeRTOS Kernel V10.4.6 配置（STM32F103ZE / Cortex-M3 / ARMCC5）
 * tick = 1ms，由 port.c 的 vPortSetupTimerInterrupt() 配置 SysTick
 *----------------------------------------------------------*/

#include "stm32f10x.h"

#define configUSE_PREEMPTION                    1
#define configUSE_IDLE_HOOK                     0
#define configUSE_TICK_HOOK                     0
#define configCPU_CLOCK_HZ                      ( ( unsigned long ) 72000000 )
/* 不要定义 configSYSTICK_CLOCK_HZ：一旦定义，port.c 会把 portNVIC_SYSTICK_CLK_BIT 置 0，
 * SysTick 改用 HCLK/8(9MHz)，但仍按 72MHz 装载 72000 计数，tick 变成 8ms，
 * 所有 vTaskDelay / pdMS_TO_TICKS 周期被放大 8 倍；DHT11 的 SysTick->VAL 微秒延时也会失准。
 * 让 port.c 使用内核 72MHz 并设置 CLKSOURCE 位，才是真正的 1ms tick。 */
#define configTICK_RATE_HZ                      ( ( TickType_t ) 1000 )
#define configMAX_PRIORITIES                    ( 8 )
#define configMINIMAL_STACK_SIZE                ( ( unsigned short ) 128 )
#define configTOTAL_HEAP_SIZE                   ( ( size_t ) ( 12 * 1024 ) )
#define configMAX_TASK_NAME_LEN                 ( 16 )
#define configUSE_TRACE_FACILITY                1
#define configUSE_16_BIT_TICKS                  0
#define configIDLE_SHOULD_YIELD                 1
#define configUSE_MUTEXES                       1
#define configUSE_RECURSIVE_MUTEXES             1
#define configUSE_COUNTING_SEMAPHORES           1
#define configQUEUE_REGISTRY_SIZE               8
#define configCHECK_FOR_STACK_OVERFLOW          2
#define configUSE_MALLOC_FAILED_HOOK            1
#define configUSE_APPLICATION_TASK_TAG          0
#define configGENERATE_RUN_TIME_STATS           0
#define configSUPPORT_STATIC_ALLOCATION         0
#define configSUPPORT_DYNAMIC_ALLOCATION        1
#define configUSE_CO_ROUTINES                   0
#define configMAX_CO_ROUTINE_PRIORITIES         ( 2 )

/* 软件定时器（本工程未用，保留标准配置） */
#define configUSE_TIMERS                        0
#define configTIMER_TASK_PRIORITY               ( 5 )
#define configTIMER_QUEUE_LENGTH                5
#define configTIMER_TASK_STACK_DEPTH             configMINIMAL_STACK_SIZE

/* 需要用到的 API */
#define INCLUDE_vTaskPrioritySet                1
#define INCLUDE_uxTaskPriorityGet               1
#define INCLUDE_vTaskDelete                     1
#define INCLUDE_vTaskSuspend                    1
#define INCLUDE_vTaskDelayUntil                 1
#define INCLUDE_vTaskDelay                      1
#define INCLUDE_xTaskGetSchedulerState          1
#define INCLUDE_xTaskGetCurrentTaskHandle       1
#define INCLUDE_uxTaskGetStackHighWaterMark     1
#define INCLUDE_xTaskGetTickCount               1
#define INCLUDE_pcTaskGetTaskName               1
#define INCLUDE_eTaskGetState                   1

/* Cortex-M3 中断优先级：只用高 4 位，故配置值须左移 4 位。
 * 中断优先级数值 >= 5 的外设中断才可调用 ...FromISR() API。 */
#define configLIBRARY_KERNEL_INTERRUPT_PRIORITY         15
#define configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY    5
#define configKERNEL_INTERRUPT_PRIORITY                 ( configLIBRARY_KERNEL_INTERRUPT_PRIORITY << 4 )
#define configMAX_SYSCALL_INTERRUPT_PRIORITY            ( configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY << 4 )

/* 让 port.c 的汇编异常服务函数接管启动文件里的 SVC / PendSV 向量。
 * SysTick_Handler 不映射：stm32f10x_it.c 里同时维护 BSP 的 1ms 计数与 FreeRTOS tick。 */
#define vPortSVCHandler                         SVC_Handler
#define xPortPendSVHandler                      PendSV_Handler

#define configASSERT( x )                       if( ( x ) == 0 ) { taskDISABLE_INTERRUPTS(); for( ;; ); }

#endif /* FREERTOS_CONFIG_H */
