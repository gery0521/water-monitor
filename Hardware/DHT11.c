#include "dht11.h"
#include "delay.h"

// DHT11引脚初始化
void DHT11_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;

    // 使能GPIOA时钟
    RCC_APB2PeriphClockCmd(DHT11_GPIO_CLK, ENABLE);

    // 配置PA0为推挽输出
    GPIO_InitStructure.GPIO_Pin = DHT11_GPIO_PIN;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(DHT11_GPIO_PORT, &GPIO_InitStructure);
    
    GPIO_SetBits(DHT11_GPIO_PORT, DHT11_GPIO_PIN); // 初始高电平
}

// 从DHT11读取一个字节
static uint8_t DHT11_Read_Byte(void)
{
    uint8_t i, dat = 0;
    uint16_t retry = 0;

    for (i = 0; i < 8; i++)
    {
        // 等待低电平结束
        retry = 0;
        while (!GPIO_ReadInputDataBit(DHT11_GPIO_PORT, DHT11_GPIO_PIN) && retry < 200)
        {
            retry++;
            Delay_us(1);
        }
        if(retry >= 200) return 0;

        Delay_us(40); // 判决位

        if(GPIO_ReadInputDataBit(DHT11_GPIO_PORT, DHT11_GPIO_PIN))
        {
            dat |= 1 << (7 - i);
        }

        // 等待高电平结束
        retry = 0;
        while (GPIO_ReadInputDataBit(DHT11_GPIO_PORT, DHT11_GPIO_PIN) && retry < 200)
        {
            retry++;
            Delay_us(1);
        }
        if(retry >= 200) return 0;
    }
    return dat;
}

// 读取温湿度
DHT11_Status DHT11_Read_Data(uint8_t *temp, uint8_t *humi)
{
    uint8_t data_buf[5] = {0};
    uint8_t i;
    GPIO_InitTypeDef GPIO_InitStructure;

    // ---------- 发送起始信号 ----------
    // 输出模式
    GPIO_InitStructure.GPIO_Pin = DHT11_GPIO_PIN;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(DHT11_GPIO_PORT, &GPIO_InitStructure);

    GPIO_ResetBits(DHT11_GPIO_PORT, DHT11_GPIO_PIN);
    Delay_ms(18);      // 拉低18ms
    GPIO_SetBits(DHT11_GPIO_PORT, DHT11_GPIO_PIN);
    Delay_us(30);      // 拉高30us

    // ---------- 切换输入：浮空输入（重要！） ----------
    GPIO_InitStructure.GPIO_Pin = DHT11_GPIO_PIN;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN_FLOATING; // 这里改了！
    GPIO_Init(DHT11_GPIO_PORT, &GPIO_InitStructure);

    // 等待DHT11拉低响应
    uint16_t retry = 0;
    while (!GPIO_ReadInputDataBit(DHT11_GPIO_PORT, DHT11_GPIO_PIN) && retry < 200)
    {
        retry++;
        Delay_us(1);
    }
    if(retry >= 200) return DHT11_ERROR;

    // 等待DHT11拉高
    retry = 0;
    while (GPIO_ReadInputDataBit(DHT11_GPIO_PORT, DHT11_GPIO_PIN) && retry < 200)
    {
        retry++;
        Delay_us(1);
    }
    if(retry >= 200) return DHT11_ERROR;

    // 读取40位数据
    for(i = 0; i < 5; i++)
    {
        data_buf[i] = DHT11_Read_Byte();
    }

    // 校验
    if(data_buf[0] + data_buf[1] + data_buf[2] + data_buf[3] != data_buf[4])
    {
        return DHT11_ERROR;
    }

    *humi = data_buf[0];
    *temp = data_buf[2];

    return DHT11_OK;
}