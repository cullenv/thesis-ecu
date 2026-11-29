#include "hal_pwm.h"
#include <stdint.h>

extern void MCAL_PWM_Init(void);
extern void MCAL_PWM_SetChannels(uint16_t ch1_ccr, uint16_t ch2_ccr);

void PWM_HardwareInit(void)
{
    MCAL_PWM_Init();
}

void PWM_SetDutyCycle(int16_t duty_cycle_percent)
{
    if (duty_cycle_percent > 100) {
        duty_cycle_percent = 100;
    } else if (duty_cycle_percent < -100) {
        duty_cycle_percent = -100;
    }

    if (duty_cycle_percent > 0) {
        /* Forward: PWM on PA8 (IN1), 0V on PA9 (IN2) */
        MCAL_PWM_SetChannels((uint16_t)(duty_cycle_percent * 16), 0U);
    } else if (duty_cycle_percent < 0) {
        /* Reverse: 0V on PA8 (IN1), PWM on PA9 (IN2) */
        MCAL_PWM_SetChannels(0U, (uint16_t)((-duty_cycle_percent) * 16));
    } else {
        /* Coast: Both channels off */
        MCAL_PWM_SetChannels(0U, 0U);
    }
}