#include "com_manager.h"
#include "fault_manager.h"
#include <string.h>

#define DTC_CAN_RX_TIMEOUT 0x0001U

static FaultMonitor_t rx_timeout_fault;
static float target_speed_rpm = 0.0f;
static bool bus_off_active = false;

static void pack_float_be(float val, uint8_t out[4]) {
    uint32_t raw = 0;
    memcpy(&raw, &val, sizeof(raw));
    out[0] = (uint8_t)((raw >> 24) & 0xFFU);
    out[1] = (uint8_t)((raw >> 16) & 0xFFU);
    out[2] = (uint8_t)((raw >> 8)  & 0xFFU);
    out[3] = (uint8_t)(raw & 0xFFU);
}

static float unpack_float_be(const uint8_t in[4]) {
    uint32_t raw = ((uint32_t)in[0] << 24) |
                   ((uint32_t)in[1] << 16) |
                   ((uint32_t)in[2] << 8)  |
                   ((uint32_t)in[3]);
    float val = 0.0f;
    memcpy(&val, &raw, sizeof(val));
    return val;
}

void COM_Init(uint16_t rx_timeout_ticks) {
    Fault_Init(&rx_timeout_fault, DTC_CAN_RX_TIMEOUT, rx_timeout_ticks);
    target_speed_rpm = 0.0f;
    bus_off_active = false;
}

// Call periodically from your existing 10 ms scheduler task.
// Example: COM_Init(50) => 50 * 10 ms = 500 ms RX timeout.
void COM_ProcessRx(void) {
    bus_off_active = CAN_CheckAndRecoverBusOff();

    CAN_Message_t rx_msg = {0};
    bool got_valid_cmd = false;

    if (CAN_Receive(&rx_msg)) {
        if ((rx_msg.id == COM_CAN_ID_TARGET_SPEED) && (rx_msg.dlc >= 4U)) {
            float cmd = unpack_float_be(rx_msg.data);
            if (cmd == cmd) { // Reject NaN without needing <math.h>
                target_speed_rpm = cmd;
                got_valid_cmd = true;
            }
        }
    }

    Fault_Update(&rx_timeout_fault, !got_valid_cmd);

    if (rx_timeout_fault.status == STATUS_ACTIVE) {
        target_speed_rpm = 0.0f; // Safe stop on RX timeout
    }
}

void COM_SendStatus(float actual_speed_rpm, uint8_t external_faults) {
    CAN_Message_t frame = {0};
    frame.id = COM_CAN_ID_ECU_STATUS;
    frame.dlc = 5U;

    pack_float_be(actual_speed_rpm, frame.data);

    uint8_t flags = external_faults;
    if (rx_timeout_fault.status == STATUS_ACTIVE) {
        flags |= COM_FAULT_BIT_RX_TIMEOUT;
    }
    if (bus_off_active) {
        flags |= COM_FAULT_BIT_BUS_OFF;
    }
    frame.data[4] = flags;

    CAN_Transmit(&frame);
}

void COM_SendMotorSpeed(float speed_rpm) {
    COM_SendStatus(speed_rpm, 0U);
}

float COM_GetTargetSpeed(void) {
    return target_speed_rpm;
}

bool COM_IsRxTimeoutActive(void) {
    return (rx_timeout_fault.status == STATUS_ACTIVE);
}