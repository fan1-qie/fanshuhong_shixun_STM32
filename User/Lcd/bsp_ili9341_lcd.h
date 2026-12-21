/**
 * @file    bsp_ili9341_lcd.h
 * @brief   ILI9341 240x320 TFT driver for the Wildfire "Zhinanzhe" board.
 * @note    The LCD is driven by FSMC Bank1 NOR/SRAM1 as a 16-bit 8080 bus.
 *          All code, comments and messages in this driver are written in English.
 */
#ifndef __BSP_ILI9341_LCD_H
#define __BSP_ILI9341_LCD_H

#include "stm32f10x.h"

/* ---- FSMC memory map (from the board schematic) ----------------------------
 * FSMC_NE1 (PD7)  -> LCD_CS   : selects Bank1 NOR/SRAM1, base 0x60000000
 * FSMC_A16 (PD11) -> LCD_RS   : command / data selector (D/CX)
 * FSMC_NOE (PD4)  -> LCD_RD
 * FSMC_NWE (PD5)  -> LCD_WR
 * LCD_RST  (PE1)              : reset, active low
 * LCD_BL   (PD12)             : backlight, active low
 * With a 16-bit data bus the FSMC shifts HADDR by one bit, so A16 becomes
 * HADDR[17] = 0x20000 offset from the bank base.
 */
#define LCD_CMD_ADDR   ((volatile uint16_t *)0x60000000UL)
#define LCD_DATA_ADDR  ((volatile uint16_t *)0x60020000UL)

#define LCD_WIDTH   240
#define LCD_HEIGHT  320

/* RGB565 colors */
#define LCD_BLACK    0x0000
#define LCD_WHITE    0xFFFF
#define LCD_RED      0xF800
#define LCD_GREEN    0x07E0
#define LCD_BLUE     0x001F
#define LCD_YELLOW   0xFFE0
#define LCD_CYAN     0x07FF
#define LCD_MAGENTA  0xF81F
#define LCD_ORANGE   0xFC00
#define LCD_DARKGRAY 0x4208

void     ILI9341_Init(void);
uint32_t ILI9341_ReadID(void);
void     ILI9341_ReadIDRaw(uint16_t raw[4]);
uint32_t ILI9341_ReadID04(void);
void     ILI9341_BacklightOn(void);
void     ILI9341_BacklightOff(void);
void     ILI9341_Clear(uint16_t color);
void     ILI9341_DrawPixel(uint16_t x, uint16_t y, uint16_t color);
void     ILI9341_FillRect(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color);
void     ILI9341_DrawChar(uint16_t x, uint16_t y, char ch, uint16_t fg, uint16_t bg);
void     ILI9341_DrawString(uint16_t x, uint16_t y, const char *str, uint16_t fg, uint16_t bg);
void     ILI9341_DrawString2X(uint16_t x, uint16_t y, const char *str, uint16_t fg, uint16_t bg);

#endif /* __BSP_ILI9341_LCD_H */
