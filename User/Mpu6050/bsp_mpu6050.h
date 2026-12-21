/**
 * @file    bsp_mpu6050.h
 * @brief   Software I2C driver for the MPU6050 6-axis IMU.
 * @note    The MPU6050 sits on I2C1 of the Wildfire "Zhinanzhe" board:
 *          PB6 = SCL, PB7 = SDA (with on-board pull-ups). The 7-bit slave
 *          address is 0x68 when AD0 is low. Only the accelerometer is used
 *          for step counting; the gyroscope is left at its default setting.
 *          All code and comments are written in English.
 */
#ifndef __BSP_MPU6050_H
#define __BSP_MPU6050_H

#include "stm32f10x.h"

/* ---- Software I2C pins (I2C1 on the board schematic) ---------------------- */
#define MPU6050_I2C_PORT      GPIOB
#define MPU6050_SCL_PIN       GPIO_Pin_6
#define MPU6050_SDA_PIN       GPIO_Pin_7
#define MPU6050_I2C_CLK       RCC_APB2Periph_GPIOB

#define MPU6050_SCL_HIGH()    GPIO_SetBits(MPU6050_I2C_PORT, MPU6050_SCL_PIN)
#define MPU6050_SCL_LOW()     GPIO_ResetBits(MPU6050_I2C_PORT, MPU6050_SCL_PIN)
#define MPU6050_SDA_HIGH()    GPIO_SetBits(MPU6050_I2C_PORT, MPU6050_SDA_PIN)
#define MPU6050_SDA_LOW()     GPIO_ResetBits(MPU6050_I2C_PORT, MPU6050_SDA_PIN)
#define MPU6050_SDA_READ()    GPIO_ReadInputDataBit(MPU6050_I2C_PORT, MPU6050_SDA_PIN)

/* 7-bit address shifted left by one for the R/W bit */
#define MPU6050_ADDR_WRITE    0xD0
#define MPU6050_ADDR_READ     0xD1

/* Registers used by this driver */
#define MPU6050_REG_SMPLRT_DIV  0x19
#define MPU6050_REG_CONFIG      0x1A
#define MPU6050_REG_GYRO_CONFIG 0x1B
#define MPU6050_REG_ACCEL_CONFIG 0x1C
#define MPU6050_REG_ACCEL_XOUT_H 0x3B
#define MPU6050_REG_PWR_MGMT_1  0x6B
#define MPU6050_REG_WHO_AM_I    0x75

void     MPU6050_Init(void);
void     MPU6050_Recover(void);
uint8_t  MPU6050_ReadID(void);
uint8_t  MPU6050_ReadAccel(int16_t *ax, int16_t *ay, int16_t *az);

#endif /* __BSP_MPU6050_H */
