/**
 * @file    bsp_xpt2046_lcd.h
 * @brief   XPT2046 4-wire resistive touch controller driver.
 * @note    The chip lives on the LCD daughter board and is connected to the
 *          STM32 through GPIO[5:1] of the 32-pin LCD header (net "LCD_TP").
 *          It is NOT wired to a hardware SPI, so the driver bit-bangs SPI.
 */
#ifndef __BSP_XPT2046_LCD_H
#define __BSP_XPT2046_LCD_H

#include "stm32f10x.h"

/* ---- Software SPI pin assignment (from the board schematic) ----------------
 * PD13 -> TP_CS    (chip select, active low)
 * PE0  -> TP_DCLK  (clock)
 * PE2  -> TP_DIN   (MOSI, command into XPT2046)
 * PE3  -> TP_DOUT  (MISO, 12-bit ADC result out of XPT2046)
 * PE4  -> TP_PENIRQ(pen interrupt, active low, polled here)
 */
#define XPT2046_CS_PORT       GPIOD
#define XPT2046_CS_PIN        GPIO_Pin_13
#define XPT2046_CLK_PORT      GPIOE
#define XPT2046_CLK_PIN       GPIO_Pin_0
#define XPT2046_MOSI_PORT     GPIOE
#define XPT2046_MOSI_PIN      GPIO_Pin_2
#define XPT2046_MISO_PORT     GPIOE
#define XPT2046_MISO_PIN      GPIO_Pin_3
#define XPT2046_PENIRQ_PORT   GPIOE
#define XPT2046_PENIRQ_PIN    GPIO_Pin_4

#define XPT2046_GPIO_CLK      (RCC_APB2Periph_GPIOD | RCC_APB2Periph_GPIOE)
#define XPT2046_PENIRQ_ACTIVE 0

#define XPT2046_CS_LOW()      GPIO_ResetBits(XPT2046_CS_PORT, XPT2046_CS_PIN)
#define XPT2046_CS_HIGH()     GPIO_SetBits(XPT2046_CS_PORT, XPT2046_CS_PIN)
#define XPT2046_CLK_LOW()     GPIO_ResetBits(XPT2046_CLK_PORT, XPT2046_CLK_PIN)
#define XPT2046_CLK_HIGH()    GPIO_SetBits(XPT2046_CLK_PORT, XPT2046_CLK_PIN)
#define XPT2046_MOSI_LOW()    GPIO_ResetBits(XPT2046_MOSI_PORT, XPT2046_MOSI_PIN)
#define XPT2046_MOSI_HIGH()   GPIO_SetBits(XPT2046_MOSI_PORT, XPT2046_MOSI_PIN)
#define XPT2046_MISO_READ()   GPIO_ReadInputDataBit(XPT2046_MISO_PORT, XPT2046_MISO_PIN)
#define XPT2046_PENIRQ_READ() GPIO_ReadInputDataBit(XPT2046_PENIRQ_PORT, XPT2046_PENIRQ_PIN)

/* Raw ADC span -> LCD pixel mapping. These four limits were measured on the
 * ST7789V panel of the second board from 116 real touch samples:
 * adx 200..4000, ady 210..3890. */
#define XPT2046_AD_X_MIN   200
#define XPT2046_AD_X_MAX   4000
#define XPT2046_AD_Y_MIN   210
#define XPT2046_AD_Y_MAX   3890
#define XPT2046_FLIP_X     0
#define XPT2046_FLIP_Y     0

#define XPT2046_CMD_X      0x90
#define XPT2046_CMD_Y      0xD0

void    XPT2046_Init(void);
uint8_t XPT2046_IsPressed(void);
uint8_t XPT2046_ReadRaw(uint16_t *adx, uint16_t *ady);
uint8_t XPT2046_GetPoint(uint16_t *x, uint16_t *y, uint16_t *adx, uint16_t *ady);

/* Diagnostic access, does not require the panel to be pressed */
uint16_t XPT2046_ReadChannelRaw(uint8_t cmd);
uint8_t  XPT2046_MISO_Level(void);

#endif /* __BSP_XPT2046_LCD_H */
