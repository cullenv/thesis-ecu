#include "adc.h" /* Your existing header */
#include <stdint.h>

extern void MCAL_ADC_Init(void);
extern uint16_t MCAL_ADC_ReadRaw(void);

void ADC_Init(void)
{
    MCAL_ADC_Init();
}

uint16_t ADC_CurrentRead(uint16_t *value)
{
    /* Returns the raw 12-bit ADC value (0-4095). 
     * Your app/motor_control.c or app/fault_manager.c will 
     * handle the conversion to real Amps if needed. */
    return MCAL_ADC_ReadRaw();
}