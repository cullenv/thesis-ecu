#ifndef SERVICES_BENCH_H
#define SERVICES_BENCH_H

#include <stdint.h>

void Bench_Init(void);
void Bench_MarkTickRelease(void);
void Bench_EnterMotorTask(void);
void Bench_ExitMotorTask(void);
void Bench_SendTelemetryStep(uint16_t motor_hwm_words,
                             uint16_t comms_hwm_words,
                             uint16_t status_hwm_words,
                             uint16_t min_free_heap_bytes);

#endif /* SERVICES_BENCH_H */