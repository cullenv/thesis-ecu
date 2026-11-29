#include "stm32g474xx.h"
#include <stdint.h>

static uint16_t last_cnt = 0;

void MCAL_Encoder_Init(void)
{
    RCC->AHB2ENR  |= RCC_AHB2ENR_GPIOAEN;
    RCC->APB1ENR1 |= RCC_APB1ENR1_TIM2EN;

    // PA0/PA1 -> AF1 (TIM2_CH1/CH2)
    GPIOA->MODER  &= ~(GPIO_MODER_MODE0_Msk | GPIO_MODER_MODE1_Msk);
    GPIOA->MODER  |=  (2U << GPIO_MODER_MODE0_Pos) | (2U << GPIO_MODER_MODE1_Pos);
    GPIOA->AFR[0] &= ~(GPIO_AFRL_AFSEL0_Msk | GPIO_AFRL_AFSEL1_Msk);
    GPIOA->AFR[0] |=  (1U << GPIO_AFRL_AFSEL0_Pos) | (1U << GPIO_AFRL_AFSEL1_Pos);

    // encoder mode 3 = count on both edges of both channels (x4)
    TIM2->SMCR  &= ~TIM_SMCR_SMS_Msk;
    TIM2->SMCR  |=  (3U << TIM_SMCR_SMS_Pos);
    TIM2->CCMR1 &= ~(TIM_CCMR1_CC1S_Msk | TIM_CCMR1_CC2S_Msk);
    TIM2->CCMR1 |=  (1U << TIM_CCMR1_CC1S_Pos) | (1U << TIM_CCMR1_CC2S_Pos);

    TIM2->ARR = 0xFFFFU;
    TIM2->CNT = 0U;
    last_cnt  = 0U;
    TIM2->CR1 |= TIM_CR1_CEN;
}

int16_t MCAL_Encoder_GetDelta(void)
{
    uint16_t now = TIM2->CNT;
    int16_t  d   = (int16_t)(now - last_cnt);
    last_cnt = now;
    return d;
}