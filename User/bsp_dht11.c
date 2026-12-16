#include "bsp_dht11.h"

/*
 * DHT11 (Aosong) 1-wire driver for Wildfire Guider (STM32F103VET6).
 *   DATA pin = PE6, board socket labelled DHT11 / DS18B20 (schematic p.3).
 *   Frame: 40 bits, MSB first
 *          humidity int, humidity dec, temp int, temp dec, checksum
 *          checksum = sum of the first four bytes
 *   Timing (Aosong DHT11 datasheet, 2022-12):
 *          host start low 18~30ms, release 10~35us
 *          sensor response low 78~88us, high 80~92us
 *          bit '0' = 50~58us low + 23~27us high
 *          bit '1' = 50~58us low + 68~74us high
 *          >= 2s between two reads
 *
 * SysTick is already used as the 1ms system time base, so microsecond
 * timing is derived by polling SysTick->VAL (72 counts per us at 72MHz)
 * without changing LOAD/CTRL. IRQ is disabled only during the 40-bit
 * transfer (~4ms) so the 1ms SysTick ISR cannot disturb the waveform.
 */

#define DHT11_PORT   GPIOE
#define DHT11_PIN    GPIO_Pin_6
#define DHT11_CLK    RCC_APB2Periph_GPIOE

#define DQ_IN()      GPIO_ReadInputDataBit(DHT11_PORT, DHT11_PIN)
#define DQ_LOW()     GPIO_ResetBits(DHT11_PORT, DHT11_PIN)
#define DQ_HIGH()    GPIO_SetBits(DHT11_PORT, DHT11_PIN)

static void DQ_Mode(uint8_t as_input)
{
    GPIO_InitTypeDef gpio;
    gpio.GPIO_Pin   = DHT11_PIN;
    gpio.GPIO_Speed = GPIO_Speed_50MHz;
    gpio.GPIO_Mode  = as_input ? GPIO_Mode_IPU : GPIO_Mode_Out_OD;
    GPIO_Init(DHT11_PORT, &gpio);
}

/* Busy-wait using the running SysTick down-counter (handles 1ms reloads). */
static void Delay_Us(uint32_t us)
{
    uint32_t need = us * (SystemCoreClock / 1000000UL);
    uint32_t load = SysTick->LOAD;
    uint32_t last = SysTick->VAL;
    uint32_t acc  = 0;
    while (acc < need)
    {
        uint32_t cur = SysTick->VAL;
        acc += (last >= cur) ? (last - cur) : (last + load + 1 - cur);
        last = cur;
    }
}

/* Wait until DQ reaches <level>; 0 = timeout (frame broken) */
static uint8_t Wait_Level(uint8_t level, uint32_t timeout_us)
{
    uint32_t need = timeout_us * (SystemCoreClock / 1000000UL);
    uint32_t load = SysTick->LOAD;
    uint32_t last = SysTick->VAL;
    uint32_t acc  = 0;
    while (acc < need)
    {
        uint32_t cur;
        if (DQ_IN() == level) return 1;
        cur = SysTick->VAL;
        acc += (last >= cur) ? (last - cur) : (last + load + 1 - cur);
        last = cur;
    }
    return 0;
}

/* Read one byte of the 40-bit frame; called with IRQ disabled. */
static uint8_t Read_Byte(uint8_t *out)
{
    uint8_t i;
    uint8_t val = 0;

    for (i = 0; i < 8; i++)
    {
        if (!Wait_Level(1, 80)) return 0;   /* wait for 50us low to end */
        Delay_Us(35);                       /* sample: '0' already low, '1' still high */
        val <<= 1;
        if (DQ_IN()) val |= 1;
        Wait_Level(0, 80);                  /* wait for current bit high to end */
    }
    *out = val;
    return 1;
}

void DHT11_Init(void)
{
    RCC_APB2PeriphClockCmd(DHT11_CLK, ENABLE);
    DQ_Mode(0);        /* open-drain output */
    DQ_HIGH();         /* release bus, pull-up keeps it high */
}

uint8_t DHT11_Read(uint8_t *humi_int, uint8_t *humi_dec,
                   uint8_t *temp_int, uint8_t *temp_dec)
{
    uint8_t buf[5];
    uint8_t i;
    uint8_t sum;

    /* Host start signal: 20ms low, then release the bus. */
    DQ_Mode(0);
    DQ_LOW();
    Delay_Us(20000);
    DQ_HIGH();
    DQ_Mode(1);
    Delay_Us(20);

    /* Sensor response: ~83us low, ~87us high, then first bit low. */
    if (!Wait_Level(0, 100)) return DHT11_ERR_NO_RESPONSE;
    if (!Wait_Level(1, 120)) return DHT11_ERR_NO_RESPONSE;
    if (!Wait_Level(0, 120)) return DHT11_ERR_NO_RESPONSE;

    /* 40-bit transfer needs accurate timing: block IRQ for about 4ms. */
    __disable_irq();
    for (i = 0; i < 5; i++)
    {
        if (!Read_Byte(&buf[i]))
        {
            __enable_irq();
            return DHT11_ERR_CHECKSUM;
        }
    }
    __enable_irq();

    sum = (uint8_t)(buf[0] + buf[1] + buf[2] + buf[3]);
    if (sum != buf[4]) return DHT11_ERR_CHECKSUM;

    *humi_int = buf[0];
    *humi_dec = buf[1];
    *temp_int = buf[2];
    *temp_dec = buf[3] & 0x7F;   /* bit7 = negative temperature flag */
    return DHT11_OK;
}
