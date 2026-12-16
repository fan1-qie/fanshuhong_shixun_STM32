#ifndef __BSP_DHT11_H
#define __BSP_DHT11_H

#include "stm32f10x.h"

#define DHT11_OK              0
#define DHT11_ERR_NO_RESPONSE 1
#define DHT11_ERR_CHECKSUM    2

void    DHT11_Init(void);
uint8_t DHT11_Read(uint8_t *humi_int, uint8_t *humi_dec,
                   uint8_t *temp_int, uint8_t *temp_dec);

#endif
