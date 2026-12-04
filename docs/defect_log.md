# Defect and Learning Log

| Defect ID | Layer / Module | Detection Phase | Description | Root Cause & Resolution |
|---|---|---|---|---|
| BUG-001 | Application / `motor_control.c` | Unit Testing | PWM clamping logic incorrectly allowed 100.0f% duty cycle. | **Cause:** Hardcoded saturation bounds mismatched REQ-005.<br>**Fix:** Updated `MOTOR_PWM_MAX_DUTY` to 95.0f and updated CppUTest assertions to match. |
| BUG-002 | Application / `com_manager.c` | Unit Testing | CAN transmission sent via ID `0x105` instead of `0x101`. | **Cause:** Magic number typo in frame setup.<br>**Fix:** Corrected CAN ID to `0x101` in C implementation and test assertion per REQ-011. |
| BUG-003 | HAL / Mocks | Linker | `undefined reference to Encoder_GetSpeed` during host compilation. | **Cause:** Data type and naming mismatch; mock defined `Encoder_GetSpeedRPM` (float) while header defined `Encoder_GetSpeed` (int16_t).<br>**Fix:** Aligned mock signatures to match `hal_encoder.h`. |
| BUG-004 | MCAL / `mcal_pwm.c` | Compiler | Fatal error: `main.h: No such file or directory`. | **Cause:** STM32CubeIDE boilerplate heavily coupled MCAL to application headers.<br>**Fix:** Removed `main.h`, included `stm32g4xx.h`, and created mock register maps for x86 host compilation. |
| BUG-005 | Architecture / HAL | Static Analysis / IDE | Header collision and redundancy between `pwm.h` and `hal_pwm.h`. | **Cause:** Artifacts from legacy codebase migration.<br>**Fix:** Deleted redundant `pwm.h`, standardized all includes to `hal_pwm.h` to enforce strict 4-layer architecture. |
| BUG-006 | Application / `motor_control.c` | Unit Testing | `MockPWM_GetLastDutyCycle()` returned 0.0f during  testing. | **Cause:** Calculated `control_effort` was never actually  to the hardware **Fix:** Added `PWM_SetDutyCycle(control_effort);` to the end of the motor control task. |

Current Govcor is 70% NOT GOOD!!!!
Defect ID	File(s)	Root cause	Resolution & status
DEF-INT-001	mcal/mcal_encoder.c	Duplicate PWM_HardwareInit / PWM_SetDutyCycle defs — ARM linker collision	Replaced with TIM2 encoder mode 3 on PA0/PA1. Fixed
DEF-INT-002	mcal/mcal_pwm.c	ARR=16999 didn't match 8000-tick max (capped at 47%); PA8 AF6 and TIM1->BDTR.MOE never set	Set PA8/PA9 to AF6, OC1M/OC2M to PWM mode 1, enabled MOE. Fixed
DEF-INT-003	mcal/mcal_pwm.c	ARR=16999 assumed 170 MHz PLL, but chip was still on 16 MHz HSI16 — output was 941 Hz not 10 kHz	PSC=0, ARR=1599 for 10.0 kHz on 16 MHz HSI16. Fixed
DEF-INT-004	mcal/, hal/, CMakeLists.txt	MCAL touched HAL headers directly; mcal_adc.c missing entirely, so the 4-layer split was broken	Split register access into mcal/, scaling into hal/; added mcal_adc.c + hal_adc.c. Fixed
DEF-INT-005	hal/hal_pwm.h, app/motor_control.c	PWM_SetDutyCycle took uint16_t but motor_control was passing −95.0…+95.0, so reverse drive silently broke	Changed hal_pwm.h, hal_pwm.c, MockPWM.cpp to signed int16_t on PA8/PA9 for the DRV8871. Fixed
DEF-INT-006	app/diagnostics.c	Out-of-range branch returned FAULT_CLEAR, which doesn't exist (the real symbol is STATUS_INACTIVE)	Switched to STATUS_INACTIVE; linked diagnostics.c into ecu_firmware. Fixed