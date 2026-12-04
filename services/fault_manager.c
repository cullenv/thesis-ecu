#include "fault_manager.h"

#include <stdbool.h>

void Fault_Init(FaultMonitor_t *monitor, uint32_t dtc, uint16_t debounce_threshold) {
    monitor->dtc = dtc;
    monitor->status = STATUS_INACTIVE;
    monitor->error_counter = 0;
    monitor->debounce_threshold = debounce_threshold;
}

void Fault_Update(FaultMonitor_t *monitor, bool is_error_present) {
    if (is_error_present) {
        if (monitor->error_counter < monitor->debounce_threshold) {
            monitor->error_counter++;
        }
        if (monitor->error_counter >= monitor->debounce_threshold) {
            Fault_SetStatus(monitor, STATUS_ACTIVE);
        }
    } else {
        monitor->error_counter = 0;
        Fault_SetStatus(monitor, STATUS_INACTIVE);
    }
}
void Fault_SetStatus(FaultMonitor_t *monitor, FaultStatus_t new_status){
    monitor->status = new_status;  //update struct with new state
}

