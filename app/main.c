#include "stm32g474xx.h"
#include "hal_pwm.h"
#include "hal_encoder.h"
#include "adc.h"
#include "can.h"
#include "com_manager.h"
#include "scheduler.h"
#include "diagnostics.h"
#include "motor_control.h"
#include "bench.h"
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
    CAN_Init();
    MCAL_DebugLED_Init();

    Diagnostics_Init();
    App_MotorControl_Init();
    COM_Init(50U); /* 50 * 10 ms = 500 ms RX timeout failsafe */
    Bench_Init();
    Scheduler_Init();

    while (1)
    {
        if (Scheduler_Is10msTaskDue()) {
            COM_ProcessRx();
            App_MotorControl_SetTargetSpeed(COM_GetTargetSpeed());
            Bench_EnterMotorTask();
            App_MotorControl_Task();
            Bench_ExitMotorTask();
        }

        if (Scheduler_Is100msTaskDue()) {
            MCAL_DebugLED_Toggle();
            COM_SendStatus(App_MotorControl_GetMeasuredSpeed(), 0U);
            Bench_SendTelemetryStep(0U, 0U, 0U, 0U);
        }
    }

    return 0;
}