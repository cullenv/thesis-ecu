#include "CppUTestExt/MockSupport.h"

extern "C" {
    #include "adc.h"
}

void ADC_Init(void) {
    mock().actualCall("ADC_Init");
}

uint16_t ADC_CurrentRead(uint16_t *value) {
    mock().actualCall("ADC_CurrentRead")
          .withOutputParameter("value", value);
}