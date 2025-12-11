#ifndef INC_BUTTON_H_
#define INC_BUTTON_H_

#include "main.h"
#include <stdbool.h>

/* Emergency Stop Button Configuration
 * PC13 is the blue user button on Nucleo-144 boards
 * Active LOW (pressed = 0, released = 1)
 */
#define ESTOP_BUTTON_GPIO_Port  GPIOC
#define ESTOP_BUTTON_Pin        GPIO_PIN_13
#define ESTOP_BUTTON_EXTI_IRQn  EXTI15_10_IRQn

/* System state flags */
extern volatile bool emergency_stop_active;
extern volatile bool emergency_stop_triggered;

/* Function prototypes */
void Button_Init(void);
bool Button_IsEmergencyStopActive(void);
void Button_ClearEmergencyStop(void);
void Button_EmergencyStopISR(void);  // Called from EXTI interrupt

#endif /* INC_BUTTON_H_ */