#ifndef FREERTOS_CONFIG_H
#define FREERTOS_CONFIG_H

/*-----------------------------------------------------------
 * FreeRTOS Kernel V10.4.6 configuration (STM32F103ZE / Cortex-M3 / ARMCC5)
 * tick = 1 ms, configured by vPortSetupTimerInterrupt() in port.c
 *----------------------------------------------------------*/

#include "stm32f10x.h"

#define configUSE_PREEMPTION                    1
#define configUSE_IDLE_HOOK                     0
#define configUSE_TICK_HOOK                     0
#define configCPU_CLOCK_HZ                      ( ( unsigned long ) 72000000 )
/* Do NOT define configSYSTICK_CLOCK_HZ: port.c would clear portNVIC_SYSTICK_CLK_BIT,
 * clock SysTick from HCLK/8 (9 MHz) while still loading 72000 for 72 MHz, so the tick becomes 8 ms,
 * every vTaskDelay / pdMS_TO_TICKS period is stretched 8x and the DHT11 SysTick->VAL microsecond delay is wrong.
 * Leaving port.c on the 72 MHz core clock with CLKSOURCE set gives a true 1 ms tick. */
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

/* Software timers (not used here, standard configuration kept) */
#define configUSE_TIMERS                        0
#define configTIMER_TASK_PRIORITY               ( 5 )
#define configTIMER_QUEUE_LENGTH                5
#define configTIMER_TASK_STACK_DEPTH             configMINIMAL_STACK_SIZE

/* Enabled kernel APIs */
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

/* Cortex-M3 interrupt priority: only the upper 4 bits are implemented, so values are shifted left by 4.
 * Only peripheral IRQs with priority number >= 5 may call ...FromISR() APIs. */
#define configLIBRARY_KERNEL_INTERRUPT_PRIORITY         15
#define configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY    5
#define configKERNEL_INTERRUPT_PRIORITY                 ( configLIBRARY_KERNEL_INTERRUPT_PRIORITY << 4 )
#define configMAX_SYSCALL_INTERRUPT_PRIORITY            ( configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY << 4 )

/* Let the assembly exception handlers in port.c take over the SVC / PendSV vectors.
 * SysTick_Handler is not remapped: stm32f10x_it.c keeps both the BSP 1 ms counter and the FreeRTOS tick. */
#define vPortSVCHandler                         SVC_Handler
#define xPortPendSVHandler                      PendSV_Handler

#define configASSERT( x )                       if( ( x ) == 0 ) { taskDISABLE_INTERRUPTS(); for( ;; ); }

#endif /* FREERTOS_CONFIG_H */
