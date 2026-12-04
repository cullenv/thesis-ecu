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

    if (duty_cycle_percent > 0.0f) {
        // forward: IN1 PWM, IN2 low ( i just probed this and it looking so cool on my multimeter and iwt workign as intended)
        MCAL_PWM_SetChannels((uint16_t)(duty_cycle_percent * 16.0f), 0U);
    } else if (duty_cycle_percent < 0.0f) {
        // reverse: IN1 low, IN2 PWM
        MCAL_PWM_SetChannels(0U, (uint16_t)(-duty_cycle_percent * 16.0f));
    } else {
        // zero -> both off (coast)
        MCAL_PWM_SetChannels(0U, 0U);
    }
}