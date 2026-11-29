#include "stm32g474xx.h"
#include <stdint.h>

uint32_t SystemCoreClock = 16000000U;

void SystemInit(void)
{
    /* Enable FPU (CP10 and CP11 full access) required for -mfloat-abi=hard */
    SCB->CPACR |= ((3UL << (10U * 2U)) | (3UL << (11U * 2U)));
}

void SystemCoreClockUpdate(void)
{
    SystemCoreClock = 16000000U;
}