//From STS3215 control protocol using Waveshare/Feetech documentation.

/* USER CODE BEGIN Header */
/**
    ******************************************************************************
    * @file    servo.c
    * @brief   Servo bus control for SO-ARM101 6-DOF robotic arm
    *          Uses Feetech STS3215 serial bus servos via USART3.
    ******************************************************************************
    * @note    This uses the STS3215 WritePosEx command format.
    *          - Address 0x2A: Position (2 bytes)
    *          - Address 0x2C: Time (2 bytes)
    *          - Address 0x2E: Speed (2 bytes)
    ******************************************************************************
    */
/* USER CODE END Header */

#include "servo.h"
#include "usart.h"
#include "main.h"
#include "ssd1306.h"
#include "fonts.h"
#include <string.h>
#include <stdio.h>

// Module-level state
static uint8_t current_position = POS_RESET;

// Position names for the OLED display
static const char* position_names[POS_COUNT] = {
        "RESET",
        "UP",
        "DOWN",
        "LEFT",
        "RIGHT",
        "WAVE",
        "GRAB",
        "GRAB_UP"
};


// --- Predefined Position Arrays for SO-ARM101 ---
// Each array: {base, shoulder, elbow, wrist_pitch, wrist_roll, gripper}
// Values are 0-4095, with 2048 being center (180 deg)
//
// NOTE: These values MUST be calibrated for your specific arm.
// Start with 2048 and adjust slowly.
//
// Position calc: pos = (degrees / 360.0) * 4096
//   90°  -> 1024
//   180° -> 2048 (center)
//   270° -> 3072

// Home/neutral position - all servos centered
static const uint16_t home_positions[6] = {
        2048,  // Base: center
        2048,  // Shoulder: center
        2048,  // Elbow: center
        2048,  // Wrist pitch: center
        2048,  // Wrist roll: center
        2048   // Gripper: center (half open)
};

// UP position
static const uint16_t pos_up[6] = {
        2048,  // Base: center
        1820,  // Shoulder: up
        1820,  // Elbow: up
        1934,  // Wrist pitch: slightly up
        2048,  // Wrist roll: center
        2048   // Gripper: unchanged
};

// DOWN position
static const uint16_t pos_down[6] = {
        2048,  // Base: center
        2048,  // Shoulder (ID2): NO MOVEMENT
        2548,  // Elbow (ID3): slight down
        2048,  // Wrist pitch: slight down
        2048,  // Wrist roll: center
        2048   // Gripper: unchanged
};

// LEFT position
static const uint16_t pos_left[6] = {
        1024,  // Base: rotated left (90°)
        2048,  // Shoulder: center
        2048,  // Elbow: center
        2048,  // Wrist pitch: center
        2048,  // Wrist roll: center
        2048   // Gripper: unchanged
};

// RIGHT position
static const uint16_t pos_right[6] = {
        3072,  // Base: rotated right (270°)
        2048,  // Shoulder: center
        2048,  // Elbow: center
        2048,  // Wrist pitch: center
        2048,  // Wrist roll: center
        2048   // Gripper: unchanged
};

// GRAB reach position - gripper OPEN
static const uint16_t pos_grab_reach[6] = {
        2048,  // Base: center
        2048,  // Shoulder: reach forward
        2548,  // Elbow: extended
        2048,  // Wrist pitch: down
        2048,  // Wrist roll: center
        2800   // Gripper: OPEN
};

// GRAB closed position - gripper CLOSED
static const uint16_t pos_grab_closed[6] = {
        2048,  // Base: center
        2048,  // Shoulder: same
        2548,  // Elbow: same
        2048,  // Wrist pitch: same
        2048,  // Wrist roll: center
        1200   // Gripper: CLOSED
};

// GRAB lifted position - gripper stays CLOSED
static const uint16_t pos_grab_lifted[6] = {
        2048,  // Base: center
        1820,  // Shoulder: raised
        2276,  // Elbow: up
        2048,  // Wrist pitch: level
        2048,  // Wrist roll: center
        1200   // Gripper: stay CLOSED
};


// --- Private Function Prototypes ---
/*
 * USART3 Pin Config (defined in usart.c):
 *   PD8 -> USART3_TX (Servo Bus TX)
 *   PD9 -> USART3_RX (Servo Bus RX)
 */
static void Servo_SendPacket(uint8_t id, uint8_t instruction,
                                                         uint8_t *params, uint8_t param_len);
static void Servo_WritePosEx(uint8_t servo_id, uint16_t position,
                                                            uint16_t speed, uint8_t acc);
static void Servo_WaveSequence(void);
static void Servo_GrabSequence(void);
static void Servo_GrabUpSequence(void);


// --- Public Functions ---

void Servo_Init(void)
{
        char dbg[64];

        snprintf(dbg, sizeof(dbg), "[SERVO] Init...\r\n");
        HAL_UART_Transmit(&hlpuart1, (uint8_t*)dbg, strlen(dbg), 50);

        HAL_Delay(500);  // Wait for servos to power up

        snprintf(dbg, sizeof(dbg), "[SERVO] Torque ON (all)\r\n");
        HAL_UART_Transmit(&hlpuart1, (uint8_t*)dbg, strlen(dbg), 50);

        // Enable torque on ALL servos
        Servo_SetTorque(SERVO_BROADCAST_ID, 1);

        snprintf(dbg, sizeof(dbg), "[SERVO] Moving to center\r\n");
        HAL_UART_Transmit(&hlpuart1, (uint8_t*)dbg, strlen(dbg), 50);

        // Move everything to center
        uint16_t center[6] = {2048, 2048, 2048, 2048, 2048, 2048};
        Servo_MoveAll(center, SERVO_DEFAULT_SPEED, SERVO_DEFAULT_ACC);

        snprintf(dbg, sizeof(dbg), "[SERVO] Init complete\r\n");
        HAL_UART_Transmit(&hlpuart1, (uint8_t*)dbg, strlen(dbg), 50);
}


void Servo_ExecutePosition(uint8_t pos_id)
{
        if (pos_id >= POS_COUNT) {
                pos_id = POS_RESET; // Default to a safe position
        }

        current_position = pos_id;

        // NOTE: Display is handled by the caller (main.c) to avoid conflicts.

        // Execute the movement
        switch (pos_id) {
                case POS_RESET:
                        Servo_MoveAll((uint16_t*)home_positions, SERVO_DEFAULT_SPEED, SERVO_DEFAULT_ACC);
                        break;

                case POS_UP:
                        Servo_MoveAll((uint16_t*)pos_up, SERVO_DEFAULT_SPEED, SERVO_DEFAULT_ACC);
                        break;

                case POS_DOWN:
                        Servo_MoveAll((uint16_t*)pos_down, SERVO_DEFAULT_SPEED, SERVO_DEFAULT_ACC);
                        break;

                case POS_LEFT:
                        Servo_MoveAll((uint16_t*)pos_left, SERVO_DEFAULT_SPEED, SERVO_DEFAULT_ACC);
                        break;

                case POS_RIGHT:
                        Servo_MoveAll((uint16_t*)pos_right, SERVO_DEFAULT_SPEED, SERVO_DEFAULT_ACC);
                        break;

                case POS_WAVE:
                        Servo_WaveSequence();
                        break;

                case POS_GRAB:
                        Servo_GrabSequence();
                        break;

             case POS_GRAB_UP:
                        Servo_GrabUpSequence();
                        break;

                default:
                        Servo_MoveAll((uint16_t*)home_positions, SERVO_DEFAULT_SPEED, SERVO_DEFAULT_ACC);
                        break;
        }
}

void Servo_MoveOne(uint8_t servo_id, uint16_t position, uint16_t speed, uint8_t acc)
{
        // Clamp position to valid range
        if (position > SERVO_POS_MAX) {
                position = SERVO_POS_MAX;
        }

        Servo_WritePosEx(servo_id, position, speed, acc);
}

void Servo_MoveAll(uint16_t positions[6], uint16_t speed, uint8_t acc)
{
        // Use REG_WRITE to buffer all movements, then ACTION to execute simultaneously
        for (uint8_t i = 0; i < SERVO_COUNT; i++) {
                uint8_t servo_id = i + 1;  // Servo IDs are 1-6
                uint16_t pos = positions[i];

                if (pos > SERVO_POS_MAX) { // Clamp position
                        pos = SERVO_POS_MAX;
                }

                // Build WritePosEx parameter array:
                // Addr(1) + Pos(2) + Time(2) + Speed(2) + Acc(1) = 8 bytes
                uint8_t params[8];
                params[0] = SERVO_ADDR_GOAL_POS_L;  // Starting address
                params[1] = pos & 0xFF;              // Position low byte
                params[2] = (pos >> 8) & 0xFF;       // Position high byte
                params[3] = 0;                       // Time low (0 = use speed)
                params[4] = 0;                       // Time high
                params[5] = speed & 0xFF;            // Speed low byte
                params[6] = (speed >> 8) & 0xFF;     // Speed high byte
                params[7] = acc;                     // Acceleration

                Servo_SendPacket(servo_id, SERVO_INST_REG_WRITE, params, 8);
                HAL_Delay(1); // Small delay between sends
        }

        // Send ACTION command to broadcast address to trigger all servos at once
        Servo_SendPacket(SERVO_BROADCAST_ID, SERVO_INST_ACTION, NULL, 0);
}

void Servo_SetTorque(uint8_t servo_id, uint8_t enable)
{
        uint8_t params[2];
        params[0] = SERVO_ADDR_TORQUE_EN;
        params[1] = enable ? 1 : 0;

        Servo_SendPacket(servo_id, SERVO_INST_WRITE, params, 2);
}

void Servo_EmergencyStop(void)
{
        char dbg[64];
        snprintf(dbg, sizeof(dbg), "[SERVO] EMERGENCY STOP!\r\n");
        HAL_UART_Transmit(&hlpuart1, (uint8_t*)dbg, strlen(dbg), 50);

        // Disable torque on ALL servos. This is immediate.
        Servo_SetTorque(SERVO_BROADCAST_ID, 0);
}

const char* Servo_GetPositionName(uint8_t pos_id)
{
        if (pos_id < POS_COUNT) {
                return position_names[pos_id];
        }
        return "UNKNOWN";
}

uint8_t Servo_GetCurrentPosition(void)
{
        return current_position;
}


// --- Private Functions ---

/**
 * @brief  Send a command packet to a servo (STS3215 protocol).
 * @param  id: Servo ID (1-253, or 0xFE for broadcast)
 * @param  instruction: Instruction byte
 * @param  params: Parameter array
 * @param  param_len: Number of parameter bytes
 *
 * Packet: [0xFF][0xFF][ID][Length][Instruction][Params...][Checksum]
 * Length = param_len + 2
 * Checksum = ~(ID + Length + Instruction + Params)
 */
static void Servo_SendPacket(uint8_t id, uint8_t instruction,
                                                         uint8_t *params, uint8_t param_len)
{
        uint8_t packet[64];
        uint8_t length = param_len + 2;  // params + instruction + checksum
        uint8_t checksum = 0;

        // Build packet header
        packet[0] = SERVO_HEADER;    // 0xFF
        packet[1] = SERVO_HEADER;    // 0xFF
        packet[2] = id;
        packet[3] = length;
        packet[4] = instruction;

        // Copy params
        for (uint8_t i = 0; i < param_len; i++) {
                packet[5 + i] = params[i];
        }

        // Calculate checksum
        checksum = id + length + instruction;
        for (uint8_t i = 0; i < param_len; i++) {
                checksum += params[i];
        }
        checksum = ~checksum;  // Bitwise NOT

        packet[5 + param_len] = checksum;

        // Debug print
        char dbg[64];
        snprintf(dbg, sizeof(dbg), "[SRV] ID:%d Inst:0x%02X Len:%d\r\n", id, instruction, param_len);
        HAL_UART_Transmit(&hlpuart1, (uint8_t*)dbg, strlen(dbg), 50);

        // Send packet via USART3
        HAL_UART_Transmit(&huart3, packet, 6 + param_len, 10);

        HAL_Delay(1); // Give servo time to process
}

/**
 * @brief  Write position with speed and acceleration.
 * @param  servo_id: Servo ID
 * @param  position: Target position (0-4095)
 * @param  speed: Movement speed (0 = max)
 * @param  acc: Acceleration (0-254)
 */
static void Servo_WritePosEx(uint8_t servo_id, uint16_t position,
                                                            uint16_t speed, uint8_t acc)
{
        uint8_t params[8];
        params[0] = SERVO_ADDR_GOAL_POS_L;  // Start address: 0x2A
        params[1] = position & 0xFF;         // Position L
        params[2] = (position >> 8) & 0xFF;  // Position H
        params[3] = 0;                       // Time L (0 = use speed)
        params[4] = 0;                       // Time H
        params[5] = speed & 0xFF;            // Speed L
        params[6] = (speed >> 8) & 0xFF;     // Speed H
        params[7] = acc;                     // Acceleration

        Servo_SendPacket(servo_id, SERVO_INST_WRITE, params, 8);
}

/**
 * @brief  Execute a wave gesture.
 */
static void Servo_WaveSequence(void)
{
        uint16_t wave_start[6] = {2048, 1600, 1400, 2048, 2048, 2048};
        uint16_t wave_left[6]  = {2048, 1600, 1400, 1400, 2048, 2048};
        uint16_t wave_right[6] = {2048, 1600, 1400, 2700, 2048, 2048};

        // Move to starting position (arm raised)
        Servo_MoveAll(wave_start, 2000, 50);
        HAL_Delay(800);

        // Wave back and forth
        for (int i = 0; i < 3; i++) {
                Servo_MoveAll(wave_left, 2500, 30);
                HAL_Delay(500);
                Servo_MoveAll(wave_right, 2500, 30);
                HAL_Delay(500);
        }

        // Return to center of wave
        Servo_MoveAll(wave_start, 2000, 50);
        HAL_Delay(500);

        // Return home
        Servo_MoveAll((uint16_t*)home_positions, 1500, 50);
}

/**
 * @brief  Grab sequence: reach and close gripper.
 */
static void Servo_GrabSequence(void)
{
        // Reach forward with gripper open
        Servo_MoveAll((uint16_t*)pos_grab_reach, 1500, 50);
        HAL_Delay(1000);

        // Close gripper
        Servo_MoveAll((uint16_t*)pos_grab_closed, 1500, 50);
        HAL_Delay(800);
}

/**
 * @brief  Grab, lift, and release sequence.
 */
static void Servo_GrabUpSequence(void)
{
        // 1. Reach forward with gripper OPEN
        Servo_MoveAll((uint16_t*)pos_grab_reach, 1500, 50);
        HAL_Delay(1000);

        // 2. Close gripper
        Servo_MoveAll((uint16_t*)pos_grab_closed, 1500, 50);
        HAL_Delay(800);

        // 3. Lift up
        Servo_MoveAll((uint16_t*)pos_grab_lifted, 1200, 50);
        HAL_Delay(1500);

        // 4. Open gripper (release) at lifted pose
        uint16_t release_pos[6] = {
                2048,  // Base: center
                1820,  // Shoulder: up
                2276,  // Elbow: up
                2048,  // Wrist pitch: level
                2048,  // Wrist roll: center
                2800   // Gripper: OPEN
        };
        Servo_MoveAll(release_pos, 1500, 50);
        HAL_Delay(800);

        // 5. Return home
        Servo_MoveAll((uint16_t*)home_positions, 1500, 50);
}
