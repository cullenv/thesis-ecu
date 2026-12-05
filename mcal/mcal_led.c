#include "stm32g474xx.h"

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