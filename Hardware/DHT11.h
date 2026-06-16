#ifndef __DHT11_H
#define __DHT11_H

#include "stm32f10x.h"

// 定义DHT11连接的引脚和端口
#define DHT11_GPIO_PORT     GPIOA
#define DHT11_GPIO_PIN      GPIO_Pin_11
#define DHT11_GPIO_CLK      RCC_APB2Periph_GPIOA

// 定义DHT11数据状态
typedef enum {
    DHT11_OK = 0,
    DHT11_ERROR
} DHT11_Status;

// 函数声明
void DHT11_Init(void);
DHT11_Status DHT11_Read_Data(uint8_t *temp, uint8_t *humi);

#endif
