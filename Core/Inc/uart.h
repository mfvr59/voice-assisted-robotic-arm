/* USER CODE BEGIN Header */
/*
 * uart.h
 * Simple UART (USART2) interface for receiving text (BLE ZS-040 -> UART)
 */
#ifndef __UART_H__
#define __UART_H__

#include "main.h"

extern UART_HandleTypeDef huart2;
void MX_USART2_UART_Init(void);
void UART_StartReceive(void);

#endif /* __UART_H__ */
