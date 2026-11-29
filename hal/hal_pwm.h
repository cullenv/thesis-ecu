#ifndef APP_HAL_PWM_H
#define APP_HAL_PWM_H
#include <stdint.h>


void PWM_SetDutyCycle(int16_t duty_cycle_percent);

void PWM_HardwareInit(void);

#endif // APP_HAL_PWM_H