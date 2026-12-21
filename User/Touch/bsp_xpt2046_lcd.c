/**
 * @file    bsp_xpt2046_lcd.c
 * @brief   Software SPI driver and coordinate conversion for XPT2046.
 * @note    XPT2046 is a 12-bit successive approximation ADC with a built-in
 *          switch matrix for a 4-wire resistive panel. Command 0x90 selects
 *          the Y+ input (gives the X position), 0xD0 selects X+ (Y position).
 */
#include "bsp_xpt2046_lcd.h"
#include "bsp_ili9341_lcd.h"

#define XPT2046_SAMPLES 8

static void XPT2046_DelayUS(volatile uint32_t us)
{
    volatile uint32_t i;

    while (us--)
    {
        i = 8;
        while (i--)
        {
            ;
        }
    }
}

void XPT2046_Init(void)
{
    GPIO_InitTypeDef gpio;

    RCC_APB2PeriphClockCmd(XPT2046_GPIO_CLK, ENABLE);

    gpio.GPIO_Speed = GPIO_Speed_50MHz;
    gpio.GPIO_Mode  = GPIO_Mode_Out_PP;
    gpio.GPIO_Pin   = XPT2046_CS_PIN;
    GPIO_Init(XPT2046_CS_PORT, &gpio);
    gpio.GPIO_Pin   = XPT2046_CLK_PIN;
    GPIO_Init(XPT2046_CLK_PORT, &gpio);
    gpio.GPIO_Pin   = XPT2046_MOSI_PIN;
    GPIO_Init(XPT2046_MOSI_PORT, &gpio);

    /* DOUT is driven by the touch chip, use a pull-up input */
    gpio.GPIO_Mode  = GPIO_Mode_IPU;
    gpio.GPIO_Pin   = XPT2046_MISO_PIN;
    GPIO_Init(XPT2046_MISO_PORT, &gpio);
    gpio.GPIO_Pin   = XPT2046_PENIRQ_PIN;
    GPIO_Init(XPT2046_PENIRQ_PORT, &gpio);

    XPT2046_CS_HIGH();
    XPT2046_CLK_LOW();
    XPT2046_MOSI_LOW();
}

uint8_t XPT2046_IsPressed(void)
{
    return (XPT2046_PENIRQ_READ() == XPT2046_PENIRQ_ACTIVE) ? 1 : 0;
}

/* Send the 8-bit control byte, MSB first, on the rising clock edge. */
static void XPT2046_WriteCmd(uint8_t cmd)
{
    uint8_t i;

    XPT2046_MOSI_LOW();
    XPT2046_CLK_LOW();
    for (i = 0; i < 8; i++)
    {
        if ((cmd >> (7 - i)) & 0x01)
        {
            XPT2046_MOSI_HIGH();
        }
        else
        {
            XPT2046_MOSI_LOW();
        }
        XPT2046_DelayUS(2);
        XPT2046_CLK_HIGH();
        XPT2046_DelayUS(2);
        XPT2046_CLK_LOW();
    }
}

/* Clock out the conversion result. The controller inserts one BUSY bit in
 * front of the 12 data bits and pads the tail with zeros, so 16 clocks are
 * issued and the value is recovered from bits [14:3]. Data changes on the
 * falling edge, hence DOUT is sampled while the clock is low. */
static uint16_t XPT2046_ReadData(void)
{
    uint8_t i;
    uint16_t value = 0;

    XPT2046_MOSI_LOW();
    XPT2046_DelayUS(2);
    XPT2046_CLK_HIGH();           /* 9th rising edge, conversion / BUSY bit */
    XPT2046_DelayUS(2);
    for (i = 0; i < 16; i++)
    {
        XPT2046_CLK_LOW();
        XPT2046_DelayUS(1);
        value <<= 1;
        if (XPT2046_MISO_READ())
        {
            value |= 1;
        }
        XPT2046_CLK_HIGH();
        XPT2046_DelayUS(1);
    }
    XPT2046_CLK_LOW();
    return (uint16_t)((value >> 3) & 0x0FFF);
}

static uint16_t XPT2046_ReadChannel(uint8_t cmd)
{
    uint16_t adc;

    XPT2046_CS_LOW();
    XPT2046_WriteCmd(cmd);
    XPT2046_DelayUS(2);
    adc = XPT2046_ReadData();
    XPT2046_CS_HIGH();
    XPT2046_DelayUS(2);
    return adc;
}

/* Take several samples, drop min/max and average the rest. */
static uint16_t XPT2046_Filter(uint8_t cmd)
{
    uint8_t i;
    uint16_t v;
    uint16_t vmin = 0xFFFF;
    uint16_t vmax = 0;
    uint32_t sum  = 0;

    for (i = 0; i < XPT2046_SAMPLES; i++)
    {
        v = XPT2046_ReadChannel(cmd);
        if (v < vmin) { vmin = v; }
        if (v > vmax) { vmax = v; }
        sum += v;
    }
    sum -= vmin;
    sum -= vmax;
    return (uint16_t)(sum / (XPT2046_SAMPLES - 2));
}

uint8_t XPT2046_ReadRaw(uint16_t *adx, uint16_t *ady)
{
    uint16_t x;
    uint16_t y;

    if (!XPT2046_IsPressed())
    {
        return 0;
    }
    x = XPT2046_Filter(XPT2046_CMD_X);
    y = XPT2046_Filter(XPT2046_CMD_Y);

    /* PENIRQ is the authoritative press detector. Earlier the raw span was
     * clamped to the calibrated min/max with a small margin, but a press near
     * a screen corner can read full scale (4095) and was rejected. Only reject
     * readings that are physically impossible for a 12-bit SAR while pressed. */
    if ((x == 0) && (y == 0))
    {
        return 0;
    }
    if (!XPT2046_IsPressed())
    {
        return 0;
    }
    *adx = x;
    *ady = y;
    return 1;
}

/* Diagnostic helpers: a stuck MISO line shows up as a constant 0x000 or
 * 0xFFF channel reading, which separates a wiring/SPI problem from a
 * calibration problem. */
uint16_t XPT2046_ReadChannelRaw(uint8_t cmd)
{
    return XPT2046_ReadChannel(cmd);
}

uint8_t XPT2046_MISO_Level(void)
{
    return (uint8_t)XPT2046_MISO_READ();
}

static uint16_t XPT2046_Scale(uint16_t ad, uint16_t ad_min, uint16_t ad_max,
                              uint16_t pixels, uint8_t flip)
{
    int32_t value;

    if (ad <= ad_min) { value = 0; }
    else if (ad >= ad_max) { value = pixels - 1; }
    else
    {
        value = ((int32_t)(ad - ad_min) * (int32_t)(pixels - 1)) /
                (int32_t)(ad_max - ad_min);
    }
    if (flip)
    {
        value = pixels - 1 - value;
    }
    return (uint16_t)value;
}

uint8_t XPT2046_GetPoint(uint16_t *x, uint16_t *y, uint16_t *adx, uint16_t *ady)
{
    uint16_t ax;
    uint16_t ay;

    if (!XPT2046_ReadRaw(&ax, &ay))
    {
        return 0;
    }
    *x    = XPT2046_Scale(ax, XPT2046_AD_X_MIN, XPT2046_AD_X_MAX, LCD_WIDTH,  XPT2046_FLIP_X);
    *y    = XPT2046_Scale(ay, XPT2046_AD_Y_MIN, XPT2046_AD_Y_MAX, LCD_HEIGHT, XPT2046_FLIP_Y);
    *adx  = ax;
    *ady  = ay;
    return 1;
}
