/**
  ******************************************************************************
  * @file    Project/STM32F10x_StdPeriph_Template/stm32f10x_it.c 
  * @author  MCD Application Team
  * @version V3.5.0
  * @date    08-April-2011
  * @brief   Main Interrupt Service Routines.
  *          This file provides template for all exceptions handler and 
  *          peripherals interrupt service routine.
  ******************************************************************************
  * @attention
  *
  * THE PRESENT FIRMWARE WHICH IS FOR GUIDANCE ONLY AIMS AT PROVIDING CUSTOMERS
  * WITH CODING INFORMATION REGARDING THEIR PRODUCTS IN ORDER FOR THEM TO SAVE
  * TIME. AS A RESULT, STMICROELECTRONICS SHALL NOT BE HELD LIABLE FOR ANY
  * DIRECT, INDIRECT OR CONSEQUENTI
  
  AL DAMAGES WITH RESPECT TO ANY CLAIMS ARISING
  * FROM THE CONTENT OF SUCH FIRMWARE AND/OR THE USE MADE BY CUSTOMERS OF THE
  * CODING INFORMATION CONTAINED HEREIN IN CONNECTION WITH THEIR PRODUCTS.
  *
  * <h2><center>&copy; COPYRIGHT 2011 STMicroelectronics</center></h2>
  ******************************************************************************
  */

/* Includes ------------------------------------------------------------------*/
#include "stm32f10x_it.h"
#include "bsp_usart.h"
#include "bsp_systick.h"
#include "bsp_key.h"

/* 中断版本：1ms 时基由 SysTick_Handler + SysTick_Increment() 维护 */
/* 按键改为 EXTI 外部中断：EXTI0_IRQHandler / EXTI15_10_IRQHandler */

/** @addtogroup STM32F10x_StdPeriph_Template
  * @{
  */

/* Private typedef -----------------------------------------------------------*/
/* Private define ------------------------------------------------------------*/
/* Private macro -------------------------------------------------------------*/
/* Private variables ---------------------------------------------------------*/
/* Private function prototypes -----------------------------------------------*/
/* Private functions ---------------------------------------------------------*/

/******************************************************************************/
/*            Cortex-M3 Processor Exceptions Handlers                         */
/******************************************************************************/

/**
  * @brief  This function handles NMI exception.
  * @param  None
  * @retval None
  */
void NMI_Handler(void)
{
}

/**
  * @brief  This function handles Hard Fault exception.
  * @param  None
  * @retval None
  */
void HardFault_Handler(void)
{
  /* Go to infinite loop when Hard Fault exception occurs */
  while (1)
  {
  }
}

/**
  * @brief  This function handles Memory Manage exception.
  * @param  None
  * @retval None
  */
void MemManage_Handler(void)
{
  /* Go to infinite loop when Memory Manage exception occurs */
  while (1)
  {
  }
}

/**
  * @brief  This function handles Bus Fault exception.
  * @param  None
  * @retval None
  */
void BusFault_Handler(void)
{
  /* Go to infinite loop when Bus Fault exception occurs */
  while (1)
  {
  }
}

/**
  * @brief  This function handles Usage Fault exception.
  * @param  None
  * @retval None
  */
void UsageFault_Handler(void)
{
  /* Go to infinite loop when Usage Fault exception occurs */
  while (1)
  {
  }
}

/**
  * @brief  This function handles SVCall exception.
  * @param  None
  * @retval None
  */
void SVC_Handler(void)
{
}

/**
  * @brief  This function handles Debug Monitor exception.
  * @param  None
  * @retval None
  */
void DebugMon_Handler(void)
{
}

/**
  * @brief  This function handles PendSVC exception.
  * @param  None
  * @retval None
  */
void PendSV_Handler(void)
{
}

/**
  * @brief  This function handles SysTick Handler.
  * @param  None
  * @retval None
  */
void SysTick_Handler(void)
{
    SysTick_Increment();  // 1ms 中断，毫秒计数 +1
}

/**
  * @brief  USART1 RXNE 中断：收到一个字符立即原样发回电脑
  */
void USART1_IRQHandler(void)
{
    uint8_t ch;
    static const char rst_cmd[] = "reset";
    static uint8_t rst_idx = 0;

    if (USART_GetITStatus(USART1, USART_IT_RXNE) != RESET)
    {
        ch = (uint8_t)USART_ReceiveData(USART1); // 读 DR 自动清除 RXNE 标志
        USART_SendChar(ch);                    // 原样回显

        // 串口命令：1 红灯亮 / 2 红灯灭 / 3 蜂鸣器响 / 4 蜂鸣器停
        if (ch >= 0x31 && ch <= 0x34) g_uart_cmd = ch;

        // 兼容"点击 reset 发送 reset"：PC 发来字符串 reset 时追加回复
        if (ch == rst_cmd[rst_idx])
        {
            rst_idx++;
            if (rst_idx >= sizeof(rst_cmd) - 1)
            {
                rst_idx = 0;
                USART_SendString("reset\r\n");
            }
        }
        else
        {
            rst_idx = (ch == rst_cmd[0]) ? 1 : 0;
        }
    }
}


/* 按键 EXTI 消抖时间戳：用 SysTick 1ms 时基，中断里非阻塞过滤机械抖动 */
static uint32_t s_k1_tick = 0;
static uint32_t s_k2_tick = 0;

/**
  * @brief  K1(PA0) -> EXTI_Line0 外部中断服务函数
  *         中断里只清标志 + 置事件邮箱，不做 printf / GPIO 等耗时操作
  */
void EXTI0_IRQHandler(void)
{
    uint32_t now;

    if (EXTI_GetITStatus(EXTI_Line0) != RESET)
    {
        EXTI_ClearITPendingBit(EXTI_Line0);   // 必须清挂起位，否则反复进中断
        now = Get_Tick();
        /* 双边沿触发：只有电平偏离松手常态才算「按下」，松开的边沿直接丢弃 */
        if ((uint8_t)GPIO_ReadInputDataBit(GPIOA, GPIO_Pin_0) != g_key_idle_level[0])
        {
            if (now - s_k1_tick >= 20)       // 20ms 软件消抖
            {
                s_k1_tick = now;
                g_key_cmd = 1;
            }
        }
    }
}

/**
  * @brief  K2(PC13) -> EXTI_Line13 外部中断服务函数（共用 EXTI15_10 通道）
  */
void EXTI15_10_IRQHandler(void)
{
    uint32_t now;

    if (EXTI_GetITStatus(EXTI_Line13) != RESET)
    {
        EXTI_ClearITPendingBit(EXTI_Line13);
        now = Get_Tick();
        if ((uint8_t)GPIO_ReadInputDataBit(GPIOC, GPIO_Pin_13) != g_key_idle_level[1])
        {
            if (now - s_k2_tick >= 20)
            {
                s_k2_tick = now;
                g_key_cmd = 2;
            }
        }
    }
}

/******************************************************************************/
/*                 STM32F10x Peripherals Interrupt Handlers                   */
/*  Add here the Interrupt Handler for the used peripheral(s) (PPP), for the  */
/*  available peripheral interrupt handler's name please refer to the startup */
/*  file (startup_stm32f10x_xx.s).                                            */
/******************************************************************************/

/**
  * @brief  This function handles PPP interrupt request.
  * @param  None
  * @retval None
  */
/*void PPP_IRQHandler(void)
{
}*/

/**
  * @}
  */ 


/******************* (C) COPYRIGHT 2011 STMicroelectronics *****END OF FILE****/
