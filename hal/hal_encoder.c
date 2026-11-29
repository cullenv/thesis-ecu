#include "hal_encoder.h"
#include <stdint.h>

#define ENCODER_CPR_OUT_4X  (1980) // 11 PPR * 4 (quadrature) * 45 gear = CPR; swap 45->46.8 (i.e. 2059) if rev B 

extern void MCAL_Encoder_Init(void);
extern int16_t MCAL_Encoder_GetDelta(void);

void Encoder_HardwareInit(void)
{
    MCAL_Encoder_Init();
}

int16_t Encoder_GetSpeed(void)
{
    /* runs every 10 ms -- rpm = delta * 60 / (CPR * 0.01) */
    int32_t delta = (int32_t)MCAL_Encoder_GetDelta();
    return (int16_t)((delta * 6000) / ENCODER_CPR_OUT_4X);
}