#ifndef COM_MANAGER_H
#define COM_MANAGER_H

#include <stdint.h>
#include <stdbool.h>
#include "can.h"

#define COM_CAN_ID_TARGET_SPEED  0x100U
#define COM_CAN_ID_ECU_STATUS    0x101U

#define COM_FAULT_BIT_RX_TIMEOUT (1U << 0)
#define COM_FAULT_BIT_BUS_OFF    (1U << 1)

void  COM_Init(uint16_t rx_timeout_ticks);
void  COM_ProcessRx(void);
void  COM_SendStatus(float actual_speed_rpm, uint8_t external_faults);
void  COM_SendMotorSpeed(float speed_rpm); // Kept for backwards compatibility
float COM_GetTargetSpeed(void);
bool  COM_IsRxTimeoutActive(void);

#endif // COM_MANAGER_H