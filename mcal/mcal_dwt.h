#ifndef MCAL_DWT_H
#define MCAL_DWT_H

#include <stdint.h>

void     MCAL_DWT_Init(void);
uint32_t MCAL_DWT_GetCycles(void);
uint32_t MCAL_EnterCritical(void);
void     MCAL_ExitCritical(uint32_t primask);

#endif /* MCAL_DWT_H */