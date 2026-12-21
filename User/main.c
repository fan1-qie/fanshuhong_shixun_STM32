/**
 * @file    main.c
 * @brief   Application entry point (FreeRTOS Kernel V10.4.6, STM32F103ZE).
 * @note    main() only initializes the hardware and starts the scheduler.
 *          Task_Main (MainMgr) creates and supervises the worker tasks:
 *          LED / BEEP / KEY / IRQ / DHT11 / LCDTOUCH / MPU6050.
 *          The ILI9341 panel is driven over FSMC; the XPT2046 resistive
 *          touch controller is read through a software SPI bus.
 *          SVC / PendSV are owned by FreeRTOS/port/port.c and SysTick_Handler
 *          keeps both the BSP 1 ms time base and the FreeRTOS 1 ms tick.
 */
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
#include "bsp_mpu6050.h"
#include "bsp_ili9341_lcd.h"
#include "bsp_xpt2046_lcd.h"
#include "app_config.h"

int main(void)
{
    BaseType_t ret;
    uint32_t lcd_id;

    Delay_Init();      /* SysTick 1 ms time base (DHT11 microsecond delays) */
    BEEP_Init();       /* PA8, active high */
    LED_Init();        /* PB5 / PB0 / PB1, active low */
    KEY_EXTI_Init();   /* EXTI both edges + NVIC */
    USART1_Config();   /* 115200 8-N-1 with RXNE interrupt */
    DHT11_Init();      /* PE6 single-wire bus */
    MPU6050_Init();    /* PB6/PB7 software I2C, step counting */

    ILI9341_Init();    /* FSMC 8080 16-bit panel + backlight */
    XPT2046_Init();    /* software SPI + PENIRQ input */

    lcd_id = ILI9341_ReadID();
    printf("LCD: ILI9341 ready, id=0x%04X\r\n", (unsigned int)lcd_id);
    printf("TOUCH: XPT2046 ready, touch the panel to update sensors\r\n");
    printf("MPU6050: WHO_AM_I=0x%02X, shake the board to count steps\r\n",
           (unsigned int)MPU6050_ReadID());

    /* English welcome screen */
    ILI9341_DrawString(8,  8, "ILI9341 LCD READY",   LCD_WHITE,  LCD_BLACK);
    ILI9341_DrawString(8, 32, "XPT2046 TOUCH READY", LCD_CYAN,   LCD_BLACK);
    ILI9341_DrawString(8, 56, "MPU6050 STEP READY",  LCD_YELLOW, LCD_BLACK);
    ILI9341_FillRect(8, 80, 224, 2, LCD_BLUE);

    printf("reset\r\n");

    ret = xTaskCreate(Task_Main, "MainMgr", 320, NULL, 5, NULL);
    configASSERT(ret == pdPASS);
    (void)ret;

    vTaskStartScheduler();   /* FreeRTOS takes over from here */

    for (;;)                 /* only reached if the scheduler fails to start */
    {
        ;
    }
}
