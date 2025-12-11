/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    servo.h
  * @brief   Servo bus control for SO-ARM101 6-DOF robotic arm
  *          Using Feetech STS3215 serial bus servos via USART3
  ******************************************************************************
  * @note    STS3215 Specifications:
  *          - 12-bit magnetic encoder (4096 positions for 360°)
  *          - Position range: 0-4095, center at 2048
  *          - Default baud: 1,000,000 bps (configurable 38400-1Mbps)
  *          - Half-duplex TTL serial communication
  *          - Protocol: Feetech SCS/STS compatible
  ******************************************************************************
  */
/* USER CODE END Header */

#ifndef __SERVO_H__
#define __SERVO_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "main.h"
#include "stm32l4xx_hal.h"

/* -------------------------------------------------------------------------- */
/*                              Position IDs                                   */
/* -------------------------------------------------------------------------- */
/* These IDs are sent from the Bluetooth module to trigger movements */
typedef enum {
    POS_RESET = 0,   /* Return to home/neutral position */
    POS_UP    = 1,   /* Raise arm upward */
    POS_DOWN  = 2,   /* Lower arm downward */
    POS_LEFT  = 3,   /* Rotate base left */
    POS_RIGHT = 4,   /* Rotate base right */
    POS_WAVE  = 5,   /* Wave gesture sequence */
    POS_GRAB  = 6,   /* Reach forward and grab */
	POS_GRAB_UP = 7, /* Grab, lift up, release */
	POS_COUNT = 8    /* Total number of positions */
} ServoPosition_t;

/* -------------------------------------------------------------------------- */
/*                     Servo IDs (SO-ARM101 Configuration)                    */
/* -------------------------------------------------------------------------- */
/* Physical servo IDs on the bus for SO-ARM101 6-DOF arm
 * Adjust these if your servos have different IDs */
#define SERVO_ID_BASE       1   /* Base rotation (yaw) */
#define SERVO_ID_SHOULDER   2   /* Shoulder joint (pitch) */
#define SERVO_ID_ELBOW      3   /* Elbow joint (pitch) */
#define SERVO_ID_WRIST_P    4   /* Wrist pitch */
#define SERVO_ID_WRIST_R    5   /* Wrist roll */
#define SERVO_ID_GRIPPER    6   /* Gripper open/close */

#define SERVO_COUNT         6   /* Number of servos in the arm */

/* -------------------------------------------------------------------------- */
/*                   STS3215 Protocol Constants                               */
/* -------------------------------------------------------------------------- */
/* Feetech STS3215 serial bus servo protocol */
#define SERVO_HEADER        0xFF
#define SERVO_BROADCAST_ID  0xFE   /* ID 254 = broadcast (no response) */

/* Instruction set */
#define SERVO_INST_PING         0x01  /* Check if servo exists */
#define SERVO_INST_READ         0x02  /* Read data from servo */
#define SERVO_INST_WRITE        0x03  /* Write data to servo */
#define SERVO_INST_REG_WRITE    0x04  /* Buffered write (waits for ACTION) */
#define SERVO_INST_ACTION       0x05  /* Trigger buffered writes */
#define SERVO_INST_SYNC_WRITE   0x83  /* Sync write to multiple servos */

/* Memory addresses for STS3215 */
#define SERVO_ADDR_ID           0x05  /* Servo ID */
#define SERVO_ADDR_BAUD_RATE    0x06  /* Baud rate setting */
#define SERVO_ADDR_MIN_ANGLE_L  0x09  /* Minimum angle limit */
#define SERVO_ADDR_MAX_ANGLE_L  0x0B  /* Maximum angle limit */
#define SERVO_ADDR_TORQUE_EN    0x28  /* Torque enable (0=off, 1=on) */
#define SERVO_ADDR_GOAL_POS_L   0x2A  /* Goal position (2 bytes) */
#define SERVO_ADDR_GOAL_TIME_L  0x2C  /* Goal time in ms (2 bytes) */
#define SERVO_ADDR_GOAL_SPEED_L 0x2E  /* Goal speed (2 bytes) */
#define SERVO_ADDR_LOCK         0x30  /* EEPROM lock */
#define SERVO_ADDR_PRESENT_POS_L 0x38 /* Current position (2 bytes) */
#define SERVO_ADDR_PRESENT_SPEED_L 0x3A /* Current speed (2 bytes) */
#define SERVO_ADDR_PRESENT_LOAD_L 0x3C /* Current load (2 bytes) */
#define SERVO_ADDR_VOLTAGE      0x3E  /* Current voltage */
#define SERVO_ADDR_TEMPERATURE  0x3F  /* Current temperature */
#define SERVO_ADDR_MOVING       0x42  /* Moving flag (1=moving, 0=stopped) */

/* -------------------------------------------------------------------------- */
/*                   STS3215 Position Constants                               */
/* -------------------------------------------------------------------------- */
/* STS3215 uses 12-bit resolution: 0-4095 for 360 degrees
 * Center position is 2048 (180 degrees) */
#define SERVO_POS_MIN       0       /* 0 degrees */
#define SERVO_POS_MAX       4095    /* ~360 degrees */
#define SERVO_POS_CENTER    2048    /* ~180 degrees (center) */

/* Degrees to position conversion:
 * position = (degrees / 360.0) * 4096
 * For example: 90° = 1024, 180° = 2048, 270° = 3072 */
#define SERVO_DEG_TO_POS(deg)  ((uint16_t)(((float)(deg) / 360.0f) * 4096.0f))
#define SERVO_POS_TO_DEG(pos)  ((float)(pos) * 360.0f / 4096.0f)

/* Default movement speed (0 = max speed, higher = faster)
 * Speed unit: approximately 0.0146 rpm per unit, or ~0.088°/sec per unit
 * Common values: 1500-3400 for normal movement */
#define SERVO_DEFAULT_SPEED  1500

/* Default movement time in ms (0 = use speed instead) */
#define SERVO_DEFAULT_TIME   0

/* Default acceleration (0-254, higher = smoother start/stop) */
#define SERVO_DEFAULT_ACC    50

/* -------------------------------------------------------------------------- */
/*                              Function Prototypes                           */
/* -------------------------------------------------------------------------- */

/**
 * @brief  Initialize servo bus UART and set arm to home position
 */
void Servo_Init(void);

/**
 * @brief  Execute a position/movement by ID
 * @param  pos_id: Position ID (see ServoPosition_t enum)
 */
void Servo_ExecutePosition(uint8_t pos_id);

/**
 * @brief  Move a single servo to a position
 * @param  servo_id: ID of the servo on the bus (1-6)
 * @param  position: Target position (0-4095, 2048 = center)
 * @param  speed: Movement speed (0 = max, 1500 typical)
 * @param  acc: Acceleration (0-254, 50 typical)
 */
void Servo_MoveOne(uint8_t servo_id, uint16_t position, uint16_t speed, uint8_t acc);

/**
 * @brief  Move all servos simultaneously (sync write)
 * @param  positions: Array of 6 positions for each servo (0-4095)
 * @param  speed: Movement speed for all servos
 * @param  acc: Acceleration for all servos
 */
void Servo_MoveAll(uint16_t positions[6], uint16_t speed, uint8_t acc);

/**
 * @brief  Enable or disable torque on a servo
 * @param  servo_id: Servo ID (1-6, or SERVO_BROADCAST_ID for all)
 * @param  enable: 1 to enable, 0 to disable
 */
void Servo_SetTorque(uint8_t servo_id, uint8_t enable);

void Servo_EmergencyStop(void);

/**
 * @brief  Get the name string for a position ID
 * @param  pos_id: Position ID
 * @return Pointer to position name string
 */
const char* Servo_GetPositionName(uint8_t pos_id);

/**
 * @brief  Get the current/last executed position ID
 * @return Current position ID
 */
uint8_t Servo_GetCurrentPosition(void);

/* -------------------------------------------------------------------------- */
/*                           USART3 Configuration                             */
/* -------------------------------------------------------------------------- */
/*
 * USART3 handle is declared in usart.h
 * Initialization is done via MX_USART3_UART_Init() in usart.c
 *
 * Pin Configuration (STM32L4R5ZI):
 *   PD8 -> USART3_TX (Servo Bus TX)
 *   PD9 -> USART3_RX (Servo Bus RX)
 *
 * IMPORTANT: STS3215 default baud rate is 1,000,000 bps
 * Your STM32 system clock must be high enough to support this.
 * At 4MHz MSI, max reliable UART is ~115200 bps.
 * For 1Mbps, enable PLL or use HSE for higher system clock (e.g., 80MHz).
 *
 * Alternative: Reconfigure your STS3215 servos to a lower baud rate
 * using the Feetech FD software tool.
 */

#ifdef __cplusplus
}
#endif

#endif /* __SERVO_H__ */
