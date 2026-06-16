#include "stm32f10x.h"
#include <stdio.h>

/**
  * @brief  串口初始化整合版
  * @param  �?
  * @retval �?
  */
	
	
	extern unsigned char esp8266_buf[512];
extern unsigned short esp8266_cnt;


void UART_Init(void) 
{
	// 1. 开启时�?
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_USART1 | RCC_APB2Periph_GPIOA, ENABLE);
	RCC_APB1PeriphClockCmd(RCC_APB1Periph_USART2, ENABLE);

	GPIO_InitTypeDef GPIO_InitStructure;

	// --- USART1 端口配置 (TX=PA9, RX=PA10) ---
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_PP; // 复用推挽输出
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_9;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_Init(GPIOA, &GPIO_InitStructure);
	
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN_FLOATING; // 浮空输入
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_10;
	GPIO_Init(GPIOA, &GPIO_InitStructure);

	// --- USART2 端口配置 (TX=PA2, RX=PA3) ---
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_PP;
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_2;
	GPIO_Init(GPIOA, &GPIO_InitStructure);
	
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN_FLOATING;
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_3;
	GPIO_Init(GPIOA, &GPIO_InitStructure);

	// --- USART 参数共用�?---
	USART_InitTypeDef USART_InitStructure;
	USART_InitStructure.USART_BaudRate = 115200;
	USART_InitStructure.USART_WordLength = USART_WordLength_8b;
	USART_InitStructure.USART_StopBits = USART_StopBits_1;
	USART_InitStructure.USART_Parity = USART_Parity_No;
	USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
	USART_InitStructure.USART_Mode = USART_Mode_Rx | USART_Mode_Tx;

	// 初始�?USART1
	USART_Init(USART1, &USART_InitStructure);
	USART_Cmd(USART1, ENABLE);

	// 初始�?USART2
	USART_Init(USART2, &USART_InitStructure);
	// 开�?USART2 接收中断（为了监�?ESP8266 的回复）
	USART_ITConfig(USART2, USART_IT_RXNE, ENABLE); 
	USART_Cmd(USART2, ENABLE);

	// --- NVIC 中断优先级配�?---
	NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2);
	NVIC_InitTypeDef NVIC_InitStructure;
	NVIC_InitStructure.NVIC_IRQChannel = USART2_IRQn;
	NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 1;
	NVIC_InitStructure.NVIC_IRQChannelSubPriority = 1;
	NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
	NVIC_Init(&NVIC_InitStructure);
}

/**
  * @brief  重定�?printf �?USART1
  */
int fputc(int ch, FILE *f) 
{
	USART_SendData(USART1, (uint8_t)ch);
	while (USART_GetFlagStatus(USART1, USART_FLAG_TXE) == RESET);
	return ch;
}

/**
  * @brief  USART2 中断服务函数
  * @note   收到 ESP8266 的数据后，实时通过 USART1 发送给电脑查看
  */
//void USART2_IRQHandler(void)
//{
//	if(USART_GetITStatus(USART2, USART_IT_RXNE) != RESET) // 接收中断
//	{
//		if(esp8266_cnt >= 256) esp8266_cnt = 0; // 防止数组越界刷爆
//		esp8266_buf[esp8266_cnt++] = USART_ReceiveData(USART2);
//		
//		USART_ClearITPendingBit(USART2, USART_IT_RXNE);
//	}
//}