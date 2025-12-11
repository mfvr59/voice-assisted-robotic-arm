/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  *                   Using SO-ARM101 6-DOF Robotic Arm
  *                   Using Feetech STS3215 servos with OLED display
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2025 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "i2c.h"
#include "usart.h"
#include "tim.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <ctype.h>
#include <stdbool.h>
#include "ssd1306.h"
#include "fonts.h"
#include "servo.h"
#include "uart.h"
#include "leds.h"
#include "button.h"

/* Fallback definitions in case board header doesn't define the on-board LED macros */
#ifndef USER_LED_GPIO_Port
#define USER_LED_GPIO_Port GPIOA
#endif
#ifndef USER_LED_Pin
#define USER_LED_Pin GPIO_PIN_5
#endif
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */
extern TIM_HandleTypeDef htim4;
extern I2C_HandleTypeDef hi2c1;
/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
/* Scrolling message buffer for OLED display */
char message[128] = "SO-ARM101 Test Mode";
int16_t scroll_x = SSD1306_WIDTH;

/* Time to hold each position before moving to next (in ms) */
#define POSITION_HOLD_TIME_MS   5000 // 5 seconds per position
#define RESET_HOLD_TIME_MS      3000 // 3 seconds at reset between moves

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */
/* LED blink ticks (decremented in timer ISR) */
volatile uint16_t led_ticks = 0;

/* Command pending flags for servo control from UART */
volatile uint8_t command_pending = 0;
volatile uint8_t pending_position_id = 0;
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */
void RunTestSequence(void);
void DebugPrint(const char* msg);
void MoveToPosition(int pos_id);
/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

/**
 * @brief  Print debug message to LPUART1 (ST-Link VCP)
 */
void DebugPrint(const char* msg)
{
    HAL_UART_Transmit(&hlpuart1, (uint8_t*)msg, strlen(msg), 100);
}

/**
 * @brief Move arm to specified position, update display, and print debug info.
 * @param pos_id The ID of the position to move to.
 */
void MoveToPosition(int pos_id)
{
  char debug_buf[64];

  // Log the movement to the debug console
  snprintf(debug_buf, sizeof(debug_buf),
       "[MOVE] Executing Position %d: %s\r\n",
       pos_id, Servo_GetPositionName(pos_id));
  DebugPrint(debug_buf);

  // Update OLED display buffer
  if (pos_id == POS_RESET) {
    snprintf(message, sizeof(message), "Position: RESET");
  } else {
    snprintf(message, sizeof(message), "Position: %s", Servo_GetPositionName(pos_id));
  }
  
  // Manually update the screen now
  ssd1306_Fill(0x00);
  ssd1306_DrawStringAt(0, 0, message);
  ssd1306_UpdateScreen();

  // Execute the physical movement 
  Servo_ExecutePosition(pos_id);
}

/**
 * @brief  Run through all 6 positions with reset between each
 *         This tests each movement and verifies the position ID mapping
 */
void RunTestSequence(void)
{
    char debug_buf[64];

    HAL_TIM_Base_Stop_IT(&htim4); // Stop TIM4 during test - OLED updates block HAL_Delay

    DebugPrint("Starting test sequence\r\n");
    DebugPrint("===\r\n\r\n");
    DebugPrint("Position mapping:\r\n");
    DebugPrint("0 = RESET (home)\r\n");
    DebugPrint("1 = up\r\n");
    DebugPrint("2 = down\r\n");
    DebugPrint("3 = left\r\n");
    DebugPrint("4 = right\r\n");
    DebugPrint("5 = wave\r\n");
    DebugPrint("6 = grab\r\n");
    DebugPrint("7 = grab up\r\n");
    DebugPrint("===\r\n\r\n");

    // Test each position from 1 to 7
    for (uint8_t pos_id = 1; pos_id < POS_COUNT; pos_id++) {

        snprintf(debug_buf, sizeof(debug_buf),
                 "Executing position %d: %s\r\n",
                 pos_id, Servo_GetPositionName(pos_id));
        DebugPrint(debug_buf);

        snprintf(message, sizeof(message), "Pos %d: %s",
                 pos_id, Servo_GetPositionName(pos_id));
        ssd1306_Fill(0x00);
        ssd1306_DrawStringAt(0, 0, message);
        ssd1306_UpdateScreen();

        Servo_ExecutePosition(pos_id); // Execute
        DebugPrint("Holding position...\r\n");
        HAL_Delay(POSITION_HOLD_TIME_MS);

        snprintf(debug_buf, sizeof(debug_buf),
                 "Resetting to Position 0: %s\r\n\r\n",
                 Servo_GetPositionName(POS_RESET));
        DebugPrint(debug_buf);

        snprintf(message, sizeof(message), "RESET (Pos 0)");
        ssd1306_Fill(0x00);
        ssd1306_DrawStringAt(0, 0, message);
        ssd1306_UpdateScreen();

        Servo_ExecutePosition(POS_RESET); // Reset
        HAL_Delay(RESET_HOLD_TIME_MS);
    }

    // Update OLED with completion message
    snprintf(message, sizeof(message), "Test Complete!");
    ssd1306_Fill(0x00);
    ssd1306_DrawStringAt(0, 0, message);
    ssd1306_UpdateScreen();

    // Restart TIM4 for scrolling display
    HAL_TIM_Base_Start_IT(&htim4);
    scroll_x = SSD1306_WIDTH;
}

/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{

  /* USER CODE BEGIN 1 */

  /* USER CODE END 1 */

  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_I2C1_Init();
  MX_TIM4_Init();
  MX_USART2_UART_Init();
  MX_LPUART1_UART_Init();
  MX_USART3_UART_Init();
  /* USER CODE BEGIN 2 */
  LED_Init();

  LED_PowerOnTest();
  DebugPrint("\r\nLED power-on test complete\r\n");

  Button_Init(); // Initialize emergency stop button
  DebugPrint("Emergency stop button initialized\r\n");

  ssd1306_Init(); // Initialize OLED display
  DebugPrint("\r\nOLED init done\r\n");

  HAL_TIM_Base_Start_IT(&htim4); // Start timer for display updates
  DebugPrint("TIM4 started\r\n");

  UART_StartReceive(); // Start USART2 UART for receiving HC-06 commands
  DebugPrint("UART started\r\n");

  DebugPrint("\r\n"); // Print startup message to debug port
  DebugPrint("!!! STM32 INITIALIZING !!!\r\n");

  char dbg[64];
  snprintf(dbg, sizeof(dbg),
           "HCLK = %lu Hz\r\n", HAL_RCC_GetHCLKFreq());
  DebugPrint(dbg);

  DebugPrint("About to init USART3...\r\n");

  MX_USART3_UART_Init(); // Initialize USART3 for servo communication (1Mbps)

  // Check if USART3 initialized correctly
  if (huart3.gState == HAL_UART_STATE_READY) {
      DebugPrint("USART3 init SUCCESS (1Mbps)\r\n");
  } else {
      DebugPrint("USART3 init FAILED! Check CubeMX config.\r\n");
      DebugPrint("Make sure USART3 is enabled with PC4/PC5 pins.\r\n");
      snprintf(message, sizeof(message), "USART3 FAILED!");
      scroll_x = 0; // Continue anyways...?
  }

  // Update OLED so we can see progress
  snprintf(message, sizeof(message), "USART3 OK");
  scroll_x = 0;

  // Test raw UART transmission with short timeout
  DebugPrint("Testing USART3 TX...\r\n");
  uint8_t test_byte = 0x55;
  HAL_StatusTypeDef status = HAL_UART_Transmit(&huart3, &test_byte, 1, 10);
  if (status == HAL_OK) {
      DebugPrint("USART3 TX: OK\r\n");
  } else if (status == HAL_TIMEOUT) {
      DebugPrint("USART3 TX: TIMEOUT\r\n");
  } else {
      DebugPrint("USART3 TX: ERROR\r\n");
  }

  snprintf(message, sizeof(message), "Init Servos...");
  ssd1306_Fill(0x00);
  ssd1306_DrawStringAt(0, 0, message);
  ssd1306_UpdateScreen();

  HAL_TIM_Base_Stop_IT(&htim4); // Stop TIM4 during servo init - OLED updates block HAL_Delay

  DebugPrint("TIM4 stopped\r\n");

  DebugPrint("Calling Servo_Init()...\r\n");

  Servo_Init(); // Init servo system

  DebugPrint("Servo_Init() done!\r\n"); 

  LED_SetState_ReadyNoError();
  snprintf(message, sizeof(message), "Waiting Command");
  ssd1306_Fill(0x00);
  ssd1306_DrawStringAt(0, 0, message);
  ssd1306_UpdateScreen();

  //DebugPrint("Starting test sequence in 3 seconds...\r\n");
  HAL_Delay(3000);

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
    if (Button_IsEmergencyStopActive()) {
        snprintf(message, sizeof(message), "E-STOP ACTIVE!");
        ssd1306_Fill(0x00);
        ssd1306_DrawStringAt(0, 0, message);
        ssd1306_UpdateScreen();
        HAL_Delay(500);
        continue;
	  }

    // Wait for RX callback to update command_pending (i.e., we are polling)
    if (command_pending) {
      command_pending = false; // Clear the flag
      HAL_TIM_Base_Stop_IT(&htim4); // Stop the automatic test timer
      MoveToPosition(pending_position_id); // Execute the requested arm movement
    }
  }
  /* USER CODE END 3 */
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  /** Configure the main internal regulator output voltage
  */
  if (HAL_PWREx_ControlVoltageScaling(PWR_REGULATOR_VOLTAGE_SCALE1) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_MSI;
  RCC_OscInitStruct.MSIState = RCC_MSI_ON;
  RCC_OscInitStruct.MSICalibrationValue = 0;
  RCC_OscInitStruct.MSIClockRange = RCC_MSIRANGE_6;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_MSI;
  RCC_OscInitStruct.PLL.PLLM = 1;
  RCC_OscInitStruct.PLL.PLLN = 40;
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV2;
  RCC_OscInitStruct.PLL.PLLQ = RCC_PLLQ_DIV2;
  RCC_OscInitStruct.PLL.PLLR = RCC_PLLR_DIV2;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_3) != HAL_OK)
  {
    Error_Handler();
  }
}

/* USER CODE BEGIN 4 */
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
  if (htim->Instance == TIM4) {
    ssd1306_Fill(0x00);
    ssd1306_DrawStringAt(0, 0, message); // Static draw
    ssd1306_UpdateScreen();
  }
}

// Dummy function to satisfy linker if uart.c is not included
__weak void ProcessServoCommand(const char* cmd)
{
    (void)cmd;
}

/* USER CODE END 4 */

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  /* User can add his own implementation to report the HAL error return state */
  /* Indicate fatal error: Ready OFF, Error ON */
  LED_SetState_Error();
  __disable_irq();
  while (1)
  {
  }
  /* USER CODE END Error_Handler_Debug */
}
#ifdef USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
