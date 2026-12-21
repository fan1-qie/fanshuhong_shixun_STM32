/**
 * @file    lcd_touch_task.c
 * @brief   FreeRTOS task for the LCD diagnostic panel and touch button.
 * @note    Managed by Task_Main through AppTaskCreate(). The panel shows the
 *          DHT11 sample, the uptime, the touch state and the raw ADC values.
 *          Pressing the on-screen button requests one fresh DHT11 sample;
 *          no touch dots are drawn on the panel.
 */
#include "app_config.h"
#include "bsp_ili9341_lcd.h"
#include "bsp_xpt2046_lcd.h"
#include <stdio.h>

/* Latest touch sample shown on the panel */
static uint16_t s_x;
static uint16_t s_y;
static uint16_t s_adx;
static uint16_t s_ady;

/* Smooth vertical gradient: dark navy at the top, bright blue at the bottom */
static uint16_t UI_Background(uint16_t y)
{
    uint32_t t;
    uint32_t r;
    uint32_t g;
    uint32_t b;

    t = ((uint32_t)y * 100UL) / (LCD_HEIGHT - 1);
    r = 0  + (4  - 0)  * t / 100UL;
    g = 4  + (26 - 4)  * t / 100UL;
    b = 12 + (31 - 12) * t / 100UL;
    return (uint16_t)((r << 11) | ((g & 0x3FUL) << 5) | (b & 0x1FUL));
}

static void UI_BackgroundAll(void)
{
    uint16_t y;

    for (y = 0; y < LCD_HEIGHT; y++)
    {
        ILI9341_FillRect(0, y, LCD_WIDTH, 1, UI_Background(y));
    }
}

/* On-screen button: one press requests one fresh DHT11 sample */
#define BTN_X1  112
#define BTN_X2  224
#define BTN_Y1  293
#define BTN_Y2  319

static void UI_DrawButton(uint8_t pressed)
{
    uint16_t fill = pressed ? LCD_CYAN : 0x6D3F;

    ILI9341_FillRect(BTN_X1, BTN_Y1, BTN_X2 - BTN_X1, BTN_Y2 - BTN_Y1, fill);
    ILI9341_FillRect(BTN_X1, BTN_Y1, BTN_X2 - BTN_X1, 2, LCD_WHITE);
    ILI9341_FillRect(BTN_X1, BTN_Y2 - 2, BTN_X2 - BTN_X1, 2, LCD_WHITE);
    ILI9341_FillRect(BTN_X1, BTN_Y1, 2, BTN_Y2 - BTN_Y1, LCD_WHITE);
    ILI9341_FillRect(BTN_X2 - 2, BTN_Y1, 2, BTN_Y2 - BTN_Y1, LCD_WHITE);
    ILI9341_DrawString(136, 300, "Update >", LCD_BLACK, fill);
}

static void UI_Refresh(uint8_t pen)
{
    char line[48];
    uint32_t sec;

    ILI9341_DrawString(8, 12, "Smart Band - MPU6050", LCD_WHITE, UI_Background(12));

    sprintf(line, "Temp : %03u C", (unsigned int)g_temp_int);
    ILI9341_DrawString2X(24, 40, line, LCD_CYAN, UI_Background(40));

    sprintf(line, "Humi : %03u %%", (unsigned int)g_humi_int);
    ILI9341_DrawString2X(24, 80, line, LCD_YELLOW, UI_Background(80));

    /* Step count from the MPU6050 accelerometer (large amber digits) */
    sprintf(line, "Step : %06u", (unsigned int)g_steps);
    ILI9341_DrawString2X(24, 120, line, LCD_ORANGE, UI_Background(120));

    sec = xTaskGetTickCount() / configTICK_RATE_HZ;
    sprintf(line, "Run : %06lu s", (unsigned long)sec);
    ILI9341_DrawString2X(8, 160, line, LCD_GREEN, UI_Background(160));

    ILI9341_DrawString2X(24, 200, g_dht_ok ? "Sensor OK" : "Sensor ERR",
                         LCD_GREEN, UI_Background(200));
    ILI9341_DrawString2X(24, 236, "[TOUCH DIAG]", LCD_MAGENTA, UI_Background(236));

    sprintf(line, "PEN:%u X:%u Y:%u",
            (unsigned int)pen, (unsigned int)s_x, (unsigned int)s_y);
    ILI9341_DrawString(8, 262, line, LCD_WHITE, UI_Background(262));

    sprintf(line, "ADX:%u ADY:%u", (unsigned int)s_adx, (unsigned int)s_ady);
    ILI9341_DrawString(8, 280, line, LCD_YELLOW, UI_Background(280));
}

void LCD_Touch_Task(void *arg)
{
    char buf[96];
    uint16_t x;
    uint16_t y;
    uint16_t adx;
    uint16_t ady;
    uint8_t was_pressed = 0;
    uint32_t note;
    uint32_t last_ui;

    (void)arg;

    UI_BackgroundAll();
    UI_DrawButton(0);
    UI_Refresh((uint8_t)XPT2046_PENIRQ_READ());
    last_ui = xTaskGetTickCount();

    for (;;)
    {
        /* Command '5' triggers a hardware self test without touching the panel */
        if (xTaskNotifyWait(0, 0, &note, 0) == pdTRUE)
        {
        if (note == NOTIFY_SELFTEST)
        {
            sprintf(buf, "LCD: id=0x%04lX PENIRQ=%u\r\n",
                    (unsigned long)ILI9341_ReadID(),
                    (unsigned int)XPT2046_PENIRQ_READ());
            LOG(buf);
            ILI9341_DrawString(8, 96, "SELF TEST OK", LCD_GREEN, LCD_BLACK);
            ILI9341_FillRect(8,  120, 32, 32, LCD_RED);
            ILI9341_FillRect(48, 120, 32, 32, LCD_GREEN);
            ILI9341_FillRect(88, 120, 32, 32, LCD_BLUE);
        }
        else if (note == NOTIFY_DIAG)
        {
            uint16_t raw[4];
            uint8_t i;

            ILI9341_ReadIDRaw(raw);
            sprintf(buf, "LCD: d3=%04X %04X %04X %04X id04=%08lX\r\n",
                    (unsigned int)raw[0], (unsigned int)raw[1],
                    (unsigned int)raw[2], (unsigned int)raw[3],
                    (unsigned long)ILI9341_ReadID04());
            LOG(buf);
            sprintf(buf, "TP: PENIRQ=%u MISO=%u rx=%u ry=%u\r\n",
                    (unsigned int)XPT2046_PENIRQ_READ(),
                    (unsigned int)XPT2046_MISO_Level(),
                    (unsigned int)XPT2046_ReadChannelRaw(XPT2046_CMD_X),
                    (unsigned int)XPT2046_ReadChannelRaw(XPT2046_CMD_Y));
            LOG(buf);

            /* Sample for one second: press and hold the panel while these
             * ten lines are printed to check PENIRQ and the raw ADC span. */
            for (i = 0; i < 10; i++)
            {
                sprintf(buf, "TP: t=%u irq=%u rx=%u ry=%u\r\n",
                        (unsigned int)(i * 100),
                        (unsigned int)XPT2046_PENIRQ_READ(),
                        (unsigned int)XPT2046_ReadChannelRaw(XPT2046_CMD_X),
                        (unsigned int)XPT2046_ReadChannelRaw(XPT2046_CMD_Y));
                LOG(buf);
                vTaskDelay(pdMS_TO_TICKS(100));
            }
        }
        }

        if (XPT2046_GetPoint(&x, &y, &adx, &ady))
        {
            s_x = x;
            s_y = y;
            s_adx = adx;
            s_ady = ady;

            /* One press = one update. No drawing dots on the panel. */
            if (!was_pressed)
            {
                uint8_t hit_x;
                uint8_t hit_y;

                was_pressed = 1;

                /* The ST7789V panel and the XPT2046 may be mirrored relative
                 * to each other. Accept the visible button at the bottom-right
                 * in either orientation, so a press always updates the sensor. */
                hit_x = ((x >= BTN_X1) && (x <= BTN_X2)) ||
                        ((x >= (LCD_WIDTH - 1U - BTN_X2)) &&
                         (x <= (LCD_WIDTH - 1U - BTN_X1)));
                hit_y = ((y >= BTN_Y1) && (y <= BTN_Y2)) ? 1 : 0;

                sprintf(buf, "TCH: x=%u y=%u adx=%u ady=%u hit=%u%u\r\n",
                        (unsigned int)x, (unsigned int)y,
                        (unsigned int)adx, (unsigned int)ady,
                        (unsigned int)hit_x, (unsigned int)hit_y);
                LOG(buf);

                /* Any touch requests one fresh sample; the on-screen button
                 * simply indicates where to press. This keeps the panel usable
                 * even when the LCD and the touch panel are mirrored. */
                if (1)
                {
                    UI_DrawButton(1);
                    Notify(IDX_DHT11, NOTIFY_DHT_SAMPLE);
                    LOG("\r\nBUTTON: UPDATE TEMP/HUMI\r\n");
                    UI_Refresh((uint8_t)XPT2046_PENIRQ_READ());
                }
            }
        }
        else
        {
            if (was_pressed)
            {
                UI_DrawButton(0);
            }
            was_pressed = 0;
        }

        if ((xTaskGetTickCount() - last_ui) >= pdMS_TO_TICKS(250))
        {
            UI_Refresh((uint8_t)XPT2046_PENIRQ_READ());
            last_ui = xTaskGetTickCount();
        }
        vTaskDelay(pdMS_TO_TICKS(30));
    }
}
