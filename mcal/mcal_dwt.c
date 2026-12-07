#include "mcal_dwt.h"
#include "stm32g474xx.h"

void MCAL_DWT_Init(void)
{
    CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
    DWT->CYCCNT = 0U;
    DWT->CTRL  |= DWT_CTRL_CYCCNTENA_Msk;
}

uint32_t MCAL_DWT_GetCycles(void)
{
    return DWT->CYCCNT;
}

uint32_t MCAL_EnterCritical(void)
{
    uint32_t primask = __get_PRIMASK();
    __disable_irq();
    return primask;
}

void MCAL_ExitCritical(uint32_t primask)
{
    __set_PRIMASK(primask);
}