#include "button.h"
#include "leds.h"
#include "servo.h"
#include <stdbool.h>

/* Global state flags - volatile because modified in ISR */
volatile bool emergency_stop_active = false;
volatile bool emergency_stop_triggered = false;

/* Debounce timing */
static uint32_t last_press_time = 0;
#define DEBOUNCE_DELAY_MS  50  // 50ms debounce

/**
 * @brief Initialize emergency stop button
 * @note GPIO configuration is done in MX_GPIO_Init()
 *       This function just sets up initial state
 */
void Button_Init(void)
{
    emergency_stop_active = false;
    emergency_stop_triggered = false;
    last_press_time = 0;

    /* Enable EXTI interrupt in NVIC */
    HAL_NVIC_SetPriority(ESTOP_BUTTON_EXTI_IRQn, 0, 0);  // Highest priority
    HAL_NVIC_EnableIRQ(ESTOP_BUTTON_EXTI_IRQn);
}

/**
 * @brief Check if emergency stop is currently active
 * @return true if E-Stop is active, false otherwise
 */
bool Button_IsEmergencyStopActive(void)
{
    return emergency_stop_active;
}

/**
 * @brief Clear emergency stop condition (manual reset)
 * @note This allows the system to resume operation after E-Stop
 */
void Button_ClearEmergencyStop(void)
{
    emergency_stop_active = false;
    emergency_stop_triggered = false;

    /* Restore normal LED state */
    LED_SetState_ReadyNoError();
}

/**
 * @brief Emergency stop interrupt service routine
 * @note Called from HAL_GPIO_EXTI_Callback() when button is pressed
 */
void Button_EmergencyStopISR(void)
{
    /* Get current time for debouncing */
    uint32_t current_time = HAL_GetTick();

    /* Debounce check - ignore if too soon after last press */
    if ((current_time - last_press_time) < DEBOUNCE_DELAY_MS) {
        return;
    }
    last_press_time = current_time;

    /* Set emergency stop flags */
    emergency_stop_active = true;
    emergency_stop_triggered = true;

    /* CRITICAL: Disable all servo motion immediately */
    Servo_EmergencyStop();

    /* Visual indication: Both LEDs ON (emergency state) */
    HAL_GPIO_WritePin(READY_LED_GPIO_Port, READY_LED_Pin, GPIO_PIN_SET);
    HAL_GPIO_WritePin(ERROR_LED_GPIO_Port, ERROR_LED_Pin, GPIO_PIN_SET);
}
