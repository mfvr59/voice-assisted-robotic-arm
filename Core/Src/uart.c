// This video helped me become familar with HC-06: https://www.youtube.com/watch?v=gkTrc77Thlc
#include "uart.h"
#include "usart.h"
#include "button.h"
#include "main.h"
#include <string.h>
#include <stdlib.h>
#include <stdio.h>

#define UART_RX_BUF 128 // for receiving data
static uint8_t rx_byte;
static char line_buf[UART_RX_BUF];
static uint16_t line_pos = 0;

extern UART_HandleTypeDef huart2;

void UART_StartReceive(void)
{
    HAL_UART_Receive_IT(&huart2, &rx_byte, 1); // interrupt on receive
}

void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
    if (huart->Instance == USART2) {
        HAL_UART_Transmit(&huart2, &rx_byte, 1, 10); // echo to sender

        if (rx_byte == '\r' || rx_byte == '\n') {
            if (line_pos > 0) {
                line_buf[line_pos] = '\0';

                // This is for the E-estop button press
                if (strcmp(line_buf, "RESET") == 0) {
                    Button_ClearEmergencyStop();

                    const char *msg = "E-Stop cleared. System ready.\r\n";
                    HAL_UART_Transmit(&huart2, (uint8_t*)msg, strlen(msg), 100);

                    line_pos = 0;
                    HAL_UART_Receive_IT(&huart2, &rx_byte, 1);
                    return;
                }
                
                char *endptr;
                int32_t parsed_int = (int32_t)strtol(line_buf, &endptr, 10);
                
                // Check if conversion was successful
                if (endptr != line_buf && (*endptr == '\0' || *endptr == '\r' || *endptr == '\n')) {
                    int pos_id = (int)parsed_int;

                    if (pos_id >= 0 && pos_id < 8) { // Assuming number of positions is 7
                        pending_position_id = pos_id; // Set global position variable
                        command_pending = 1; // Set flag to indicate a command is being processed
                        SCB->ICSR |= SCB_ICSR_PENDSVSET_Msk;
                    }
                }
                
                line_pos = 0;
            }
        } else {
            if (line_pos < UART_RX_BUF - 1) {
                line_buf[line_pos++] = (char)rx_byte;
            }
        }
        HAL_UART_Receive_IT(&huart2, &rx_byte, 1); // Re-arm Rx listener 
    }
}
