#ifndef SERVICES_RTOS_SCHEDULER_H
#define SERVICES_RTOS_SCHEDULER_H

#include <stdint.h>

void RTOS_Scheduler_Init(void);
void RTOS_Scheduler_Start(void);

/* Exposed for Milestone 5 stack high-water mark benchmarking (in words) */
uint32_t RTOS_GetMotorTaskStackHWM(void);
uint32_t RTOS_GetCommsTaskStackHWM(void);
uint32_t RTOS_GetStatusTaskStackHWM(void);

#endif /* SERVICES_RTOS_SCHEDULER_H */