#include "stm32g474xx.h"
#include <stdint.h>

void MCAL_ADC_Init(void)
{
    /* 1. Enable Clocks for GPIOC and ADC12 */
    RCC->AHB2ENR |= RCC_AHB2ENR_GPIOCEN | RCC_AHB2ENR_ADC12EN;

    /* 2. Configure PC0 as Analog Mode (Mode 3) */
    GPIOC->MODER |= (3U << GPIO_MODER_MODE0_Pos);

    /* 3. Configure ADC Clock to use synchronous System Clock */
    RCC->CCIPR &= ~RCC_CCIPR_ADC12SEL_Msk;
    RCC->CCIPR |= (2U << RCC_CCIPR_ADC12SEL_Pos);

    /* 4. Exit Deep Power-Down and Enable Internal Regulator */
    ADC1->CR &= ~ADC_CR_DEEPPWD;
    ADC1->CR |= ADC_CR_ADVREGEN;
    
    /* Wait ~20us for regulator to stabilize (simple loop for 16MHz clock) */
    for(volatile uint32_t i = 0; i < 1000U; i++) { }

    /* 5. Calibrate ADC (Single-Ended) */
    ADC1->CR &= ~ADC_CR_ADCALDIF;
    ADC1->CR |= ADC_CR_ADCAL;
    while(ADC1->CR & ADC_CR_ADCAL) { } /* Wait for calibration to finish */

    /* 6. Enable ADC */
    ADC1->CR |= ADC_CR_ADEN;
    while(!(ADC1->ISR & ADC_ISR_ADRDY)) { } /* Wait until ADC is ready */

    /* 7. Configure Sequence: 1 conversion, Channel 6 (PC0) */
    ADC1->SQR1 &= ~ADC_SQR1_L_Msk;
    ADC1->SQR1 |= (6U << ADC_SQR1_SQ1_Pos); 
}

uint16_t MCAL_ADC_ReadRaw(void)
{
    ADC1->CR |= ADC_CR_ADSTART;               /* Start conversion */
    while(!(ADC1->ISR & ADC_ISR_EOC)) { }     /* Wait for End Of Conversion */
    return (uint16_t)ADC1->DR;                /* Return 12-bit data (0-4095) */
}