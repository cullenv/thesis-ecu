#include "stm32g474xx.h"
#include <stdint.h>

static volatile uint32_t s_systick_ms = 0U;

void MCAL_SysTick_Init(uint32_t sysclk_hz)
{
    // 1000 hz = 1ms,  as per my requirements
    (void)SysTick_Config(sysclk_hz / 1000U);
}

uint32_t MCAL_SysTick_GetTicks(void)
{
    return s_systick_ms;
}

extern void Scheduler_UpdateTick(void);

void SysTick_Handler(void)
{
    // 1 ms 
    Scheduler_UpdateTick(); 
}


// see if its gonna werk
void MCAL_DebugLED_Init(void)
{
    /* Enable GPIOA Clock */
    RCC->AHB2ENR |= RCC_AHB2ENR_GPIOAEN;
    
    /* Configure PA5 (NUCLEO User LED) as General Purpose Output */
    GPIOA->MODER &= ~GPIO_MODER_MODE5_Msk;
    GPIOA->MODER |= (1U << GPIO_MODER_MODE5_Pos);
    
    /* Ensure it starts off */
    GPIOA->ODR &= ~GPIO_ODR_OD5;
}

void MCAL_DebugLED_Toggle(void)
{
    /* Toggle PA5 */
    GPIOA->ODR ^= GPIO_ODR_OD5;
}