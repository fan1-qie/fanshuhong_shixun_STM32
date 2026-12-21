/**
 * @file    bsp_mpu6050.c
 * @brief   Bit-banged I2C (master) and accelerometer readout for the MPU6050.
 * @note    PB6 = SCL, PB7 = SDA. SDA is reconfigured as an input while the
 *          slave drives ACK / read data, and back to an open-drain output
 *          otherwise. A short software delay sets the bus near 100 kHz.
 */
#include "bsp_mpu6050.h"
#include "bsp_systick.h"

/* About 5 us per half bit at 72 MHz -> I2C bus near 100 kHz.
 * The former 20 iterations gave roughly 1 us (near 500 kHz), which is above
 * the MPU6050 limit and produced corrupted (all-zero / -32768) reads while
 * the board was moving. */
static void MPU6050_Delay(void)
{
    volatile uint8_t i;
    for (i = 0; i < 100; i++)
    {
        ;
    }
}

static void MPU6050_SDA_Input(void)
{
    GPIO_InitTypeDef gpio;
    gpio.GPIO_Pin   = MPU6050_SDA_PIN;
    gpio.GPIO_Mode  = GPIO_Mode_IPU;
    gpio.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(MPU6050_I2C_PORT, &gpio);
}

static void MPU6050_SDA_Output(void)
{
    GPIO_InitTypeDef gpio;
    gpio.GPIO_Pin   = MPU6050_SDA_PIN;
    gpio.GPIO_Mode  = GPIO_Mode_Out_OD;
    gpio.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(MPU6050_I2C_PORT, &gpio);
}

static void MPU6050_I2C_Init(void)
{
    GPIO_InitTypeDef gpio;

    RCC_APB2PeriphClockCmd(MPU6050_I2C_CLK, ENABLE);

    gpio.GPIO_Pin   = MPU6050_SCL_PIN | MPU6050_SDA_PIN;
    gpio.GPIO_Mode  = GPIO_Mode_Out_OD;
    gpio.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(MPU6050_I2C_PORT, &gpio);

    MPU6050_SCL_HIGH();
    MPU6050_SDA_HIGH();
}

static void MPU6050_I2C_Start(void)
{
    MPU6050_SDA_Output();
    MPU6050_SDA_HIGH();
    MPU6050_SCL_HIGH();
    MPU6050_Delay();
    MPU6050_SDA_LOW();
    MPU6050_Delay();
    MPU6050_SCL_LOW();
}

static void MPU6050_I2C_Stop(void)
{
    MPU6050_SDA_Output();
    MPU6050_SCL_LOW();
    MPU6050_SDA_LOW();
    MPU6050_Delay();
    MPU6050_SCL_HIGH();
    MPU6050_Delay();
    MPU6050_SDA_HIGH();
    MPU6050_Delay();
}

/* Return 0 on ACK, 1 on NACK (no device / timeout) */
static uint8_t MPU6050_I2C_WaitAck(void)
{
    uint8_t ack;

    MPU6050_SDA_Input();
    MPU6050_Delay();
    MPU6050_SCL_HIGH();
    MPU6050_Delay();
    ack = (uint8_t)MPU6050_SDA_READ();
    MPU6050_SCL_LOW();
    MPU6050_Delay();
    MPU6050_SDA_Output();
    return ack;
}

static void MPU6050_I2C_Ack(void)
{
    MPU6050_SDA_Output();
    MPU6050_SDA_LOW();
    MPU6050_Delay();
    MPU6050_SCL_HIGH();
    MPU6050_Delay();
    MPU6050_SCL_LOW();
    MPU6050_Delay();
}

static void MPU6050_I2C_NAck(void)
{
    MPU6050_SDA_Output();
    MPU6050_SDA_HIGH();
    MPU6050_Delay();
    MPU6050_SCL_HIGH();
    MPU6050_Delay();
    MPU6050_SCL_LOW();
    MPU6050_Delay();
}

static void MPU6050_I2C_SendByte(uint8_t byte)
{
    uint8_t i;

    MPU6050_SDA_Output();
    for (i = 0; i < 8; i++)
    {
        if (byte & 0x80)
        {
            MPU6050_SDA_HIGH();
        }
        else
        {
            MPU6050_SDA_LOW();
        }
        MPU6050_Delay();
        MPU6050_SCL_HIGH();
        MPU6050_Delay();
        MPU6050_SCL_LOW();
        byte <<= 1;
    }
}

static uint8_t MPU6050_I2C_ReadByte(void)
{
    uint8_t i;
    uint8_t byte = 0;

    MPU6050_SDA_Input();
    for (i = 0; i < 8; i++)
    {
        byte <<= 1;
        MPU6050_SCL_HIGH();
        MPU6050_Delay();
        if (MPU6050_SDA_READ())
        {
            byte |= 0x01;
        }
        MPU6050_SCL_LOW();
        MPU6050_Delay();
    }
    MPU6050_SDA_Output();
    return byte;
}

static void MPU6050_WriteReg(uint8_t reg, uint8_t value)
{
    MPU6050_I2C_Start();
    MPU6050_I2C_SendByte(MPU6050_ADDR_WRITE);
    MPU6050_I2C_WaitAck();
    MPU6050_I2C_SendByte(reg);
    MPU6050_I2C_WaitAck();
    MPU6050_I2C_SendByte(value);
    MPU6050_I2C_WaitAck();
    MPU6050_I2C_Stop();
}

static uint8_t MPU6050_ReadReg(uint8_t reg)
{
    uint8_t value;

    MPU6050_I2C_Start();
    MPU6050_I2C_SendByte(MPU6050_ADDR_WRITE);
    MPU6050_I2C_WaitAck();
    MPU6050_I2C_SendByte(reg);
    MPU6050_I2C_WaitAck();
    MPU6050_I2C_Start();
    MPU6050_I2C_SendByte(MPU6050_ADDR_READ);
    MPU6050_I2C_WaitAck();
    value = MPU6050_I2C_ReadByte();
    MPU6050_I2C_NAck();
    MPU6050_I2C_Stop();
    return value;
}

/* Read six consecutive bytes starting at ACCEL_XOUT_H into buf */
static void MPU6050_ReadBytes(uint8_t reg, uint8_t *buf, uint8_t len)
{
    uint8_t i;

    MPU6050_I2C_Start();
    MPU6050_I2C_SendByte(MPU6050_ADDR_WRITE);
    MPU6050_I2C_WaitAck();
    MPU6050_I2C_SendByte(reg);
    MPU6050_I2C_WaitAck();
    MPU6050_I2C_Start();
    MPU6050_I2C_SendByte(MPU6050_ADDR_READ);
    MPU6050_I2C_WaitAck();
    for (i = 0; i < len; i++)
    {
        buf[i] = MPU6050_I2C_ReadByte();
        if (i == (uint8_t)(len - 1))
        {
            MPU6050_I2C_NAck();
        }
        else
        {
            MPU6050_I2C_Ack();
        }
    }
    MPU6050_I2C_Stop();
}

void MPU6050_Init(void)
{
    MPU6050_I2C_Init();

    /* Wake up: clear SLEEP bit, use internal oscillator */
    MPU6050_WriteReg(MPU6050_REG_PWR_MGMT_1, 0x00);
    {
        uint32_t start = Get_Tick();
        while ((Get_Tick() - start) < 30)
        {
            ;
        }
    }

    /* Sample rate divider: 1 kHz / (1 + 7) = 125 Hz */
    MPU6050_WriteReg(MPU6050_REG_SMPLRT_DIV, 0x07);
    /* DLPF config = 6 (5 Hz accel bandwidth) */
    MPU6050_WriteReg(MPU6050_REG_CONFIG, 0x06);
    /* Gyro config: default +/-250 deg/s */
    MPU6050_WriteReg(MPU6050_REG_GYRO_CONFIG, 0x00);
    /* Accel config: AFS_SEL=0 -> +/-2 g, sensitivity 16384 LSB/g */
    MPU6050_WriteReg(MPU6050_REG_ACCEL_CONFIG, 0x00);
}

/* Recover a stuck I2C bus: clock SCL manually so a slave holding SDA low
 * finishes its transfer, then re-initialize the device registers. */
void MPU6050_Recover(void)
{
    uint8_t i;

    MPU6050_SDA_Output();
    MPU6050_SDA_HIGH();
    for (i = 0; i < 9; i++)
    {
        MPU6050_SCL_LOW();
        MPU6050_Delay();
        MPU6050_SCL_HIGH();
        MPU6050_Delay();
    }
    MPU6050_I2C_Stop();
    MPU6050_Init();
}

uint8_t MPU6050_ReadID(void)
{
    return MPU6050_ReadReg(MPU6050_REG_WHO_AM_I);
}

uint8_t MPU6050_ReadAccel(int16_t *ax, int16_t *ay, int16_t *az)
{
    uint8_t buf[6];

    MPU6050_ReadBytes(MPU6050_REG_ACCEL_XOUT_H, buf, 6);

    *ax = (int16_t)((uint16_t)buf[0] << 8 | buf[1]);
    *ay = (int16_t)((uint16_t)buf[2] << 8 | buf[3]);
    *az = (int16_t)((uint16_t)buf[4] << 8 | buf[5]);

    /* If the sensor is absent the bus floats high, giving all 0xFF */
    if ((buf[0] == 0xFF) && (buf[1] == 0xFF) &&
        (buf[2] == 0xFF) && (buf[3] == 0xFF))
    {
        return 0;
    }
    return 1;
}
