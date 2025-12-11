// leds.h
#ifndef INC_LEDS_H_
#define INC_LEDS_H_

#include "main.h"

/* Nucleo-144 on-board user LEDs:
 *  READY -> LD2  (PB7, blue)
 *  ERROR -> LD3  (PB14, red)
 */
#define READY_LED_GPIO_Port GPIOB
#define READY_LED_Pin       GPIO_PIN_7
#define ERROR_LED_GPIO_Port GPIOB
#define ERROR_LED_Pin       GPIO_PIN_14

void LED_Init(void);
void LED_AllOff(void);
void LED_SetState_ReadyNoError(void);
void LED_SetState_Error(void);
void LED_PowerOnTest(void);  // NEW: Power-on blink test

#endif /* INC_LEDS_H_ */
