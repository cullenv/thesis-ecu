#include "motor_control.h"
#include "pid.h"
#include "ramp.h"
#include "hal_pwm.h"
#include "hal_encoder.h"
#include "diagnostics.h"

// REQ-005: keep duty under 95% so the bootstrap cap has time to recharge
#define PWM_DUTY_MAX   95.0f
#define PWM_DUTY_MIN  (-95.0f)

#define CTRL_DT_S  0.01f   // 1 ms task, see REQ-001

static PI_Controller_t pid;
static Ramp_t ramp;
static float target_rpm = 0.0f;
static float last_measured_rpm = 0.0f;

void App_MotorControl_Init(void)
{
    // REQ-009: clamp integrator at 95% so it can't wind up past the duty limit
    PID_Init(&pid, 2.0f, 3.0f, PWM_DUTY_MAX);

    // REQ-008
    Ramp_Init(&ramp, 1.0f, 1.0f);
    target_rpm = 0.0f;
}

void App_MotorControl_SetTargetSpeed(float speed_rpm)
{
    // REQ-015: drop commands while encoder fault is latched
    if (Diagnostics_GetStatus(DTC_ENCODER_LOSS) == STATUS_ACTIVE) {
        target_rpm = 0.0f;
        return;
    }
    target_rpm = speed_rpm;
}

void App_MotorControl_Task(void)
{
    // REQ-015: encoder gone -> zero command, output off
    if (Diagnostics_GetStatus(DTC_ENCODER_LOSS) == STATUS_ACTIVE) {
        target_rpm = 0.0f;
        PWM_SetDutyCycle(0.0f);
        return;
    }

    float cmd  = Ramp_Update(&ramp, target_rpm);   // REQ-008
    float meas = Encoder_GetSpeed();               // REQ-006
    float u    = PID_Update(&pid, cmd, meas, CTRL_DT_S);  // REQ-001/007

    last_measured_rpm = meas;
    // REQ-005
    if (u > PWM_DUTY_MAX)      u = PWM_DUTY_MAX;
    else if (u < PWM_DUTY_MIN) u = PWM_DUTY_MIN;

    PWM_SetDutyCycle(u);

    
}


float App_MotorControl_GetMeasuredSpeed(void)
{
    return last_measured_rpm;
}