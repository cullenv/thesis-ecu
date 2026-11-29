#include "stm32g474xx.h"
#include <stdint.h>

void MCAL_PWM_Init(void)
{
    /* 1. Enable Clocks for GPIOA and TIM1 */
    RCC->AHB2ENR |= RCC_AHB2ENR_GPIOAEN;
    RCC->APB2ENR |= RCC_APB2ENR_TIM1EN;

    /* 2. Configure PA8 (TIM1_CH1 -> IN1) and PA9 (TIM1_CH2 -> IN2) as AF6 */
    GPIOA->MODER &= ~(GPIO_MODER_MODE8_Msk | GPIO_MODER_MODE9_Msk);
    GPIOA->MODER |=  (2U << GPIO_MODER_MODE8_Pos) | (2U << GPIO_MODER_MODE9_Pos);

    GPIOA->AFR[1] &= ~(GPIO_AFRH_AFSEL8_Msk | GPIO_AFRH_AFSEL9_Msk);
    GPIOA->AFR[1] |=  (6U << GPIO_AFRH_AFSEL8_Pos) | (6U << GPIO_AFRH_AFSEL9_Pos);

    /* 3. Configure TIM1 for 10 kHz PWM on 16 MHz HSI16 clock (1600 ticks) */
    TIM1->PSC = 0U;
    TIM1->ARR = 1599U;

    /* 4. Configure PWM Mode 1 + Preload on both Channel 1 and Channel 2 */
    TIM1->CCMR1 &= ~(TIM_CCMR1_OC1M_Msk | TIM_CCMR1_OC2M_Msk);
    TIM1->CCMR1 |=  (6U << TIM_CCMR1_OC1M_Pos) | TIM_CCMR1_OC1PE
                 |  (6U << TIM_CCMR1_OC2M_Pos) | TIM_CCMR1_OC2PE;

    /* 5. Initialize both channels to 0 (DRV8871 Coast) and latch registers */
    TIM1->CCR1 = 0U;
    TIM1->CCR2 = 0U;
    TIM1->EGR |= TIM_EGR_UG;

    /* 6. Enable CH1, CH2, Main Output Enable (MOE), Auto-Reload Preload, and Counter */
    TIM1->CCER |= TIM_CCER_CC1E | TIM_CCER_CC2E;
    TIM1->BDTR |= TIM_BDTR_MOE;
    TIM1->CR1  |= TIM_CR1_ARPE | TIM_CR1_CEN;
}

void MCAL_PWM_SetChannels(uint16_t ch1_ccr, uint16_t ch2_ccr)
{
    TIM1->CCR1 = ch1_ccr;
    TIM1->CCR2 = ch2_ccr;
}