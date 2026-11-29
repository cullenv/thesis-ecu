#include "stm32g474xx.h"
#include "hal_pwm.h"
#include "hal_encoder.h"
#include "adc.h"
#include "scheduler.h"
#include "diagnostics.h"
#include "motor_control.h"
#include <stdint.h>

extern void MCAL_SysTick_Init(uint32_t sysclk_hz);
extern void ADC_HardwareInit(void);
extern void MCAL_DebugLED_Init(void);
extern void MCAL_DebugLED_Toggle(void);

int main(void)
{
    MCAL_SysTick_Init(16000000U);
    Encoder_HardwareInit();
    PWM_HardwareInit();
    ADC_Init();
    MCAL_DebugLED_Init();

    Diagnostics_Init();
    App_MotorControl_Init();
    Scheduler_Init();

    // Start at 60 rpm -- mid-speed so nothing spins up too hard on the bench
    float target_rpm = 60.0f;
    App_MotorControl_SetTargetSpeed(target_rpm);

    uint16_t dir_cnt = 0;

    while (1)
    {
        if (Scheduler_Is10msTaskDue()) {
            App_MotorControl_Task();
        }

        if (Scheduler_Is100msTaskDue())
        {
            MCAL_DebugLED_Toggle();

            // Reverse every 4 s (40 ticks * 100 ms) so we can eyeball both directions
            if (++dir_cnt >= 40) {
                dir_cnt = 0;
                target_rpm = -target_rpm;
                App_MotorControl_SetTargetSpeed(target_rpm);
            }
        }
    }

    return 0;
}