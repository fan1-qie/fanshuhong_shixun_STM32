/**
 * @file    bsp_ili9341_lcd.c
 * @brief   FSMC based 8080 16-bit driver for the ILI9341 TFT panel.
 * @note    Pin assignment is taken from "Wildfire Zhinanzhe Schematic":
 *          PD14/PD15/PD0/PD1/PE7..PE15/PD8/PD9/PD10 = FSMC_D0..D15
 *          PD7 = NE1, PD11 = A16, PD4 = NOE, PD5 = NWE,
 *          PE1 = LCD_RST, PD12 = LCD_BL (both active low).
 */
#include "bsp_ili9341_lcd.h"
#include "font_ascii.h"

/* ---- GPIO / control pin macros -------------------------------------------- */
#define LCD_CLK_ALL      (RCC_APB2Periph_GPIOD | RCC_APB2Periph_GPIOE | \
                          RCC_APB2Periph_AFIO)

/* 16 data lines of the FSMC, grouped by port */
#define LCD_D_PINS_D     (GPIO_Pin_0  | GPIO_Pin_1  | GPIO_Pin_8  | GPIO_Pin_9  | \
                          GPIO_Pin_10 | GPIO_Pin_14 | GPIO_Pin_15)
#define LCD_D_PINS_E     (GPIO_Pin_7  | GPIO_Pin_8  | GPIO_Pin_9  | GPIO_Pin_10 | \
                          GPIO_Pin_11 | GPIO_Pin_12 | GPIO_Pin_13 | GPIO_Pin_14 | \
                          GPIO_Pin_15)
#define LCD_CTRL_PINS_D  (GPIO_Pin_4  | GPIO_Pin_5  | GPIO_Pin_7  | GPIO_Pin_11)

#define LCD_RST_PORT     GPIOE
#define LCD_RST_PIN      GPIO_Pin_1
#define LCD_BL_PORT      GPIOD
#define LCD_BL_PIN       GPIO_Pin_12

#define LCD_RST_LOW()    GPIO_ResetBits(LCD_RST_PORT, LCD_RST_PIN)
#define LCD_RST_HIGH()   GPIO_SetBits(LCD_RST_PORT, LCD_RST_PIN)
#define LCD_BL_ON()      GPIO_ResetBits(LCD_BL_PORT, LCD_BL_PIN)
#define LCD_BL_OFF()     GPIO_SetBits(LCD_BL_PORT, LCD_BL_PIN)

/* ---- Low level access ------------------------------------------------------ */
#define LCD_WRITE_CMD(c)   (*LCD_CMD_ADDR  = (uint16_t)(c))
#define LCD_WRITE_DATA(d)  (*LCD_DATA_ADDR = (uint16_t)(d))
#define LCD_READ_DATA()    (*LCD_DATA_ADDR)

static void LCD_Delay(volatile uint32_t count)
{
    while (count--)
    {
        ;
    }
}

static void LCD_GPIO_Config(void)
{
    GPIO_InitTypeDef gpio;

    RCC_AHBPeriphClockCmd(RCC_AHBPeriph_FSMC, ENABLE);
    RCC_APB2PeriphClockCmd(LCD_CLK_ALL, ENABLE);

    /* FSMC data lines: alternate function push-pull, 50 MHz */
    gpio.GPIO_Speed = GPIO_Speed_50MHz;
    gpio.GPIO_Mode  = GPIO_Mode_AF_PP;
    gpio.GPIO_Pin   = LCD_D_PINS_D;
    GPIO_Init(GPIOD, &gpio);
    gpio.GPIO_Pin   = LCD_D_PINS_E;
    GPIO_Init(GPIOE, &gpio);

    /* FSMC control lines NOE / NWE / NE1 / A16 */
    gpio.GPIO_Pin   = LCD_CTRL_PINS_D;
    GPIO_Init(GPIOD, &gpio);

    /* Reset and backlight as ordinary push-pull outputs */
    gpio.GPIO_Mode  = GPIO_Mode_Out_PP;
    gpio.GPIO_Pin   = LCD_RST_PIN;
    GPIO_Init(LCD_RST_PORT, &gpio);
    gpio.GPIO_Pin   = LCD_BL_PIN;
    GPIO_Init(LCD_BL_PORT, &gpio);
}

static void LCD_FSMC_Config(void)
{
    FSMC_NORSRAMInitTypeDef        fsmc;
    FSMC_NORSRAMTimingInitTypeDef  read_timing;
    FSMC_NORSRAMTimingInitTypeDef  write_timing;

    /* Asynchronous NOR Flash mode B, the closest match to an 8080 write cycle */
    read_timing.FSMC_AddressSetupTime      = 0x01;
    read_timing.FSMC_AddressHoldTime       = 0x00;
    read_timing.FSMC_DataSetupTime         = 0x05;
    read_timing.FSMC_BusTurnAroundDuration = 0x00;
    read_timing.FSMC_CLKDivision           = 0x00;
    read_timing.FSMC_DataLatency           = 0x00;
    read_timing.FSMC_AccessMode            = FSMC_AccessMode_B;

    write_timing.FSMC_AddressSetupTime      = 0x00;
    write_timing.FSMC_AddressHoldTime       = 0x00;
    write_timing.FSMC_DataSetupTime         = 0x03;
    write_timing.FSMC_BusTurnAroundDuration = 0x00;
    write_timing.FSMC_CLKDivision           = 0x00;
    write_timing.FSMC_DataLatency           = 0x00;
    write_timing.FSMC_AccessMode            = FSMC_AccessMode_B;

    fsmc.FSMC_Bank                  = FSMC_Bank1_NORSRAM1;
    fsmc.FSMC_DataAddressMux        = FSMC_DataAddressMux_Disable;
    fsmc.FSMC_MemoryType            = FSMC_MemoryType_NOR;
    fsmc.FSMC_MemoryDataWidth       = FSMC_MemoryDataWidth_16b;
    fsmc.FSMC_BurstAccessMode       = FSMC_BurstAccessMode_Disable;
    fsmc.FSMC_AsynchronousWait      = FSMC_AsynchronousWait_Disable;
    fsmc.FSMC_WaitSignalPolarity    = FSMC_WaitSignalPolarity_Low;
    fsmc.FSMC_WrapMode              = FSMC_WrapMode_Disable;
    fsmc.FSMC_WaitSignalActive      = FSMC_WaitSignalActive_BeforeWaitState;
    fsmc.FSMC_WriteOperation        = FSMC_WriteOperation_Enable;
    fsmc.FSMC_WaitSignal            = FSMC_WaitSignal_Disable;
    fsmc.FSMC_ExtendedMode          = FSMC_ExtendedMode_Enable;
    fsmc.FSMC_WriteBurst            = FSMC_WriteBurst_Disable;
    fsmc.FSMC_ReadWriteTimingStruct = &read_timing;
    fsmc.FSMC_WriteTimingStruct     = &write_timing;

    FSMC_NORSRAMInit(&fsmc);
    FSMC_NORSRAMCmd(FSMC_Bank1_NORSRAM1, ENABLE);
}

static void LCD_WriteCmd(uint16_t cmd)
{
    LCD_WRITE_CMD(cmd);
}

static void LCD_WriteData(uint16_t data)
{
    LCD_WRITE_DATA(data);
}

/* ILI9341 power-on register sequence (RGB565, 240x320 portrait) */
static void LCD_RegConfig(void)
{
    LCD_WriteCmd(0xCF);
    LCD_WriteData(0x00); LCD_WriteData(0x81); LCD_WriteData(0x30);

    LCD_WriteCmd(0xED);
    LCD_WriteData(0x64); LCD_WriteData(0x03); LCD_WriteData(0x12); LCD_WriteData(0x81);

    LCD_WriteCmd(0xE8);
    LCD_WriteData(0x85); LCD_WriteData(0x10); LCD_WriteData(0x78);

    LCD_WriteCmd(0xCB);
    LCD_WriteData(0x39); LCD_WriteData(0x2C); LCD_WriteData(0x00);
    LCD_WriteData(0x34); LCD_WriteData(0x02);

    LCD_WriteCmd(0xF7);
    LCD_WriteData(0x20);

    LCD_WriteCmd(0xEA);
    LCD_WriteData(0x00); LCD_WriteData(0x00);

    LCD_WriteCmd(0xC0);   /* Power control 1 */
    LCD_WriteData(0x21);

    LCD_WriteCmd(0xC1);   /* Power control 2 */
    LCD_WriteData(0x11);

    LCD_WriteCmd(0xC5);   /* VCOM control 1 */
    LCD_WriteData(0x3C); LCD_WriteData(0x38);

    LCD_WriteCmd(0xC7);   /* VCOM control 2 */
    LCD_WriteData(0x92);

    LCD_WriteCmd(0x36);   /* Memory access control: portrait, BGR order */
    LCD_WriteData(0xC8);

    LCD_WriteCmd(0x3A);   /* Pixel format: 16 bits / pixel (RGB565) */
    LCD_WriteData(0x55);

    LCD_WriteCmd(0xB1);   /* Frame rate control */
    LCD_WriteData(0x00); LCD_WriteData(0x1B);

    LCD_WriteCmd(0xB6);   /* Display function control */
    LCD_WriteData(0x0A); LCD_WriteData(0xA2); LCD_WriteData(0x27); LCD_WriteData(0x00);

    LCD_WriteCmd(0xF2);   /* Enable 3G */
    LCD_WriteData(0x00);

    LCD_WriteCmd(0x26);   /* Gamma set */
    LCD_WriteData(0x01);

    LCD_WriteCmd(0xE0);   /* Positive gamma correction */
    LCD_WriteData(0x0F); LCD_WriteData(0x1F); LCD_WriteData(0x1C);
    LCD_WriteData(0x0B); LCD_WriteData(0x0F); LCD_WriteData(0x08);
    LCD_WriteData(0x48); LCD_WriteData(0x98); LCD_WriteData(0x37);
    LCD_WriteData(0x0A); LCD_WriteData(0x13); LCD_WriteData(0x04);
    LCD_WriteData(0x11); LCD_WriteData(0x0D); LCD_WriteData(0x00);

    LCD_WriteCmd(0xE1);   /* Negative gamma correction */
    LCD_WriteData(0x00); LCD_WriteData(0x20); LCD_WriteData(0x23);
    LCD_WriteData(0x04); LCD_WriteData(0x10); LCD_WriteData(0x06);
    LCD_WriteData(0x37); LCD_WriteData(0x56); LCD_WriteData(0x49);
    LCD_WriteData(0x04); LCD_WriteData(0x0C); LCD_WriteData(0x0A);
    LCD_WriteData(0x2E); LCD_WriteData(0x34); LCD_WriteData(0x0F);

    LCD_WriteCmd(0x11);   /* Sleep out */
    LCD_Delay(0x3FFFF);
    LCD_WriteCmd(0x29);   /* Display on */
}

static void LCD_OpenWindow(uint16_t x, uint16_t y, uint16_t w, uint16_t h)
{
    uint16_t xe;
    uint16_t ye;

    xe = x + w - 1;
    ye = y + h - 1;

    LCD_WriteCmd(0x2A);
    LCD_WriteData(x >> 8); LCD_WriteData(x & 0xFF);
    LCD_WriteData(xe >> 8); LCD_WriteData(xe & 0xFF);

    LCD_WriteCmd(0x2B);
    LCD_WriteData(y >> 8); LCD_WriteData(y & 0xFF);
    LCD_WriteData(ye >> 8); LCD_WriteData(ye & 0xFF);

    LCD_WriteCmd(0x2C);
}

void ILI9341_Init(void)
{
    LCD_GPIO_Config();
    LCD_FSMC_Config();

    LCD_BL_OFF();
    LCD_RST_HIGH();
    LCD_Delay(0x1FFFF);
    LCD_RST_LOW();
    LCD_Delay(0x1FFFF);
    LCD_RST_HIGH();
    LCD_Delay(0x3FFFF);

    LCD_RegConfig();
    ILI9341_BacklightOn();
    ILI9341_Clear(LCD_BLACK);
}

uint32_t ILI9341_ReadID(void)
{
    uint32_t id;

    LCD_WriteCmd(0xD3);
    (void)LCD_READ_DATA();            /* dummy read */
    (void)LCD_READ_DATA();            /* first ID byte, normally 0x00 */
    id  = ((uint32_t)LCD_READ_DATA() & 0xFF) << 8;
    id |= ((uint32_t)LCD_READ_DATA() & 0xFF);
    return id;                        /* ILI9341 -> 0x9341, ST7789V -> 0x8552 */
}

/* Raw diagnostic helpers: read the 0xD3 (Read ID4) and 0x04 (RDDIDIF)
 * responses word by word. All-zero or all-ones words mean the FSMC read path
 * is not being driven by a display controller. */
void ILI9341_ReadIDRaw(uint16_t raw[4])
{
    uint8_t i;

    LCD_WriteCmd(0xD3);
    for (i = 0; i < 4; i++)
    {
        raw[i] = LCD_READ_DATA();
    }
}

uint32_t ILI9341_ReadID04(void)
{
    uint8_t i;
    uint32_t id = 0;

    LCD_WriteCmd(0x04);
    for (i = 0; i < 4; i++)
    {
        id = (id << 8) | ((uint32_t)LCD_READ_DATA() & 0xFF);
    }
    return id;
}

void ILI9341_BacklightOn(void)
{
    LCD_BL_ON();
}

void ILI9341_BacklightOff(void)
{
    LCD_BL_OFF();
}

void ILI9341_FillRect(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color)
{
    uint32_t i;
    uint32_t total;

    if ((w == 0) || (h == 0) || (x >= LCD_WIDTH) || (y >= LCD_HEIGHT))
    {
        return;
    }
    if ((x + w) > LCD_WIDTH)  { w = LCD_WIDTH - x; }
    if ((y + h) > LCD_HEIGHT) { h = LCD_HEIGHT - y; }

    LCD_OpenWindow(x, y, w, h);
    total = (uint32_t)w * (uint32_t)h;
    for (i = 0; i < total; i++)
    {
        LCD_WRITE_DATA(color);
    }
}

void ILI9341_Clear(uint16_t color)
{
    ILI9341_FillRect(0, 0, LCD_WIDTH, LCD_HEIGHT, color);
}

void ILI9341_DrawPixel(uint16_t x, uint16_t y, uint16_t color)
{
    ILI9341_FillRect(x, y, 1, 1, color);
}

void ILI9341_DrawChar(uint16_t x, uint16_t y, char ch, uint16_t fg, uint16_t bg)
{
    uint8_t row;
    uint8_t col;
    uint8_t bits;
    const uint8_t *glyph;

    if ((ch < FONT_ASCII_FIRST) || (ch > FONT_ASCII_LAST))
    {
        ch = '?';
    }
    glyph = g_font_ascii[(uint8_t)ch - FONT_ASCII_FIRST];

    if ((x + FONT_ASCII_WIDTH > LCD_WIDTH) || (y + FONT_ASCII_HEIGHT > LCD_HEIGHT))
    {
        return;
    }
    LCD_OpenWindow(x, y, FONT_ASCII_WIDTH, FONT_ASCII_HEIGHT);
    for (row = 0; row < FONT_ASCII_HEIGHT; row++)
    {
        bits = glyph[row];
        for (col = 0; col < FONT_ASCII_WIDTH; col++)
        {
            LCD_WRITE_DATA((bits & (0x80 >> col)) ? fg : bg);
        }
    }
}

void ILI9341_DrawString(uint16_t x, uint16_t y, const char *str, uint16_t fg, uint16_t bg)
{
    uint16_t px;

    px = x;
    while ((*str != '\0') && (px + FONT_ASCII_WIDTH <= LCD_WIDTH))
    {
        ILI9341_DrawChar(px, y, *str, fg, bg);
        px += FONT_ASCII_WIDTH;
        str++;
    }
}

/* Double sized text (16x32) for the diagnostic panel headings. One GRAM
 * window is opened per character, so this is much faster than draw-pixel. */
void ILI9341_DrawString2X(uint16_t x, uint16_t y, const char *str, uint16_t fg, uint16_t bg)
{
    uint16_t px;

    if (y + (2 * FONT_ASCII_HEIGHT) > LCD_HEIGHT)
    {
        return;
    }
    px = x;
    while ((*str != '\0') && (px + (2 * FONT_ASCII_WIDTH) <= LCD_WIDTH))
    {
        uint8_t row;
        uint8_t col;
        uint8_t rep;
        uint8_t ch = (uint8_t)*str;
        const uint8_t *glyph;

        if ((ch < FONT_ASCII_FIRST) || (ch > FONT_ASCII_LAST))
        {
            ch = '?';
        }
        glyph = g_font_ascii[ch - FONT_ASCII_FIRST];
        LCD_OpenWindow(px, y, 2 * FONT_ASCII_WIDTH, 2 * FONT_ASCII_HEIGHT);
        for (row = 0; row < FONT_ASCII_HEIGHT; row++)
        {
            uint8_t bits = glyph[row];

            for (rep = 0; rep < 2; rep++)
            {
                for (col = 0; col < FONT_ASCII_WIDTH; col++)
                {
                    uint16_t color = (bits & (0x80 >> col)) ? fg : bg;

                    LCD_WRITE_DATA(color);
                    LCD_WRITE_DATA(color);
                }
            }
        }
        px += 2 * FONT_ASCII_WIDTH;
        str++;
    }
}
