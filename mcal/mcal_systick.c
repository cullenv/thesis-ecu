#include "stm32g474xx.h"
#include <stdint.h>
#include "bench.h"

static volatile uint32_t s_systick_ms = 0U;

void MCAL_SysTick_Init(uint32_t sysclk_hz)
{
    // 1000 hz = 1ms, as per my requirements
    (void)SysTick_Config(sysclk_hz / 1000U);
}

uint32_t MCAL_SysTick_GetTicks(void)
{
    return s_systick_ms;
}

extern void Scheduler_UpdateTick(void);

void SysTick_Handler(void)
{
    s_systick_ms++;
    Bench_MarkTickRelease();
    Scheduler_UpdateTick();
}