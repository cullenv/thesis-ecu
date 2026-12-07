#include "hal_pwm.h"
#include "hal_encoder.h"
#include "adc.h"
#include "can.h"
#include "com_manager.h"
#include "diagnostics.h"
#include "motor_control.h"
#include "rtos_scheduler.h"
#include "bench.h"

extern void MCAL_DebugLED_Init(void);

int main(void)
{
    Encoder_HardwareInit();
    PWM_HardwareInit();
    ADC_Init();
    CAN_Init();
    MCAL_DebugLED_Init();

    Diagnostics_Init();
    App_MotorControl_Init();
    COM_Init(50U); /* 50 * 10 ms = 500 ms RX timeout failsafe */
    Bench_Init();
    RTOS_Scheduler_Init();
    RTOS_Scheduler_Start();

    return 0;
}