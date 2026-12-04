#include "can.h"
#include "stm32g474xx.h"
#include <stddef.h>

#ifndef SRAMCAN_BASE
#define SRAMCAN_BASE        0x4000A400UL
#endif

#define FDCAN1_RAM_WORDS    212U
#define FDCAN1_RF0_OFFSET   0x0B0UL
#define FDCAN1_TFQ_OFFSET   0x278UL
#define FDCAN_ELEM_STRIDE   72UL   /* 18 words per RX/TX element */

void CAN_Init(void)
{
    /* 1. Enable GPIOA and FDCAN1 clocks; route PCLK1 (16 MHz) to FDCAN */
    RCC->AHB2ENR  |= RCC_AHB2ENR_GPIOAEN;
    RCC->CCIPR     = (RCC->CCIPR & ~RCC_CCIPR_FDCANSEL) | RCC_CCIPR_FDCANSEL_1;
    RCC->APB1ENR1 |= RCC_APB1ENR1_FDCANEN;
    (void)RCC->APB1ENR1; /* Ensure clock enable propagates */

    /* 2. Configure PA11 (FDCAN1_RX) and PA12 (FDCAN1_TX) as AF9 */
    GPIOA->MODER   &= ~((3U << (11U * 2U)) | (3U << (12U * 2U)));
    GPIOA->MODER   |=  ((2U << (11U * 2U)) | (2U << (12U * 2U)));
    GPIOA->OTYPER  &= ~((1U << 11U) | (1U << 12U));
    GPIOA->OSPEEDR |=  ((3U << (11U * 2U)) | (3U << (12U * 2U)));
    GPIOA->PUPDR   &= ~((3U << (11U * 2U)) | (3U << (12U * 2U)));
    GPIOA->PUPDR   |=   (1U << (11U * 2U)); /* Pull-up on RX */
    GPIOA->AFR[1]  &= ~((0xFU << 12U) | (0xFU << 16U));
    GPIOA->AFR[1]  |=  ((9U << 12U)   | (9U << 16U));

    /* 3. Enter Initialization + Configuration Change Enable mode */
    FDCAN1->CCCR &= ~FDCAN_CCCR_CSR;
    while ((FDCAN1->CCCR & FDCAN_CCCR_CSA) != 0U) {}

    FDCAN1->CCCR |= FDCAN_CCCR_INIT;
    while ((FDCAN1->CCCR & FDCAN_CCCR_INIT) == 0U) {}
    FDCAN1->CCCR |= FDCAN_CCCR_CCE;

    /* 4. Classic CAN, Normal mode, Auto-Retransmission enabled */
    FDCAN1->CCCR &= ~(FDCAN_CCCR_FDOE | FDCAN_CCCR_BRSE | FDCAN_CCCR_DAR |
                      FDCAN_CCCR_MON  | FDCAN_CCCR_TEST | FDCAN_CCCR_ASM);

    /* 5. 500 kbps @ 16 MHz PCLK1: BRP=2, TSEG1=12, TSEG2=3, SJW=3 (81.25% SP) */
    FDCAN1->NBTP = ((3U  - 1U) << FDCAN_NBTP_NSJW_Pos)   |
                   ((2U  - 1U) << FDCAN_NBTP_NBRP_Pos)   |
                   ((12U - 1U) << FDCAN_NBTP_NTSEG1_Pos) |
                   ((3U  - 1U) << FDCAN_NBTP_NTSEG2_Pos);

    /* 6. Zero FDCAN1 Message RAM (32-bit writes only) */
    volatile uint32_t *ram = (volatile uint32_t *)SRAMCAN_BASE;
    for (uint32_t i = 0U; i < FDCAN1_RAM_WORDS; i++) {
        ram[i] = 0U;
    }

    /* 7. Accept all Std/Ext data frames into RX FIFO 0; reject remote frames */
    FDCAN1->RXGFC = FDCAN_RXGFC_RRFS | FDCAN_RXGFC_RRFE;
    FDCAN1->TXBC  = 0U; /* TX FIFO mode */

    /* 8. Leave Init mode to join the CAN bus */
    FDCAN1->CCCR &= ~FDCAN_CCCR_INIT;
    while ((FDCAN1->CCCR & FDCAN_CCCR_INIT) != 0U) {}
}

void CAN_Transmit(CAN_Message_t *msg)
{
    if ((msg == NULL) || ((FDCAN1->TXFQS & FDCAN_TXFQS_TFQF) != 0U)) {
        return;
    }

    uint32_t put_idx = (FDCAN1->TXFQS & FDCAN_TXFQS_TFQPI) >> FDCAN_TXFQS_TFQPI_Pos;
    if (put_idx >= 3U) {
        return;
    }

    uint8_t safe_dlc = (msg->dlc > 8U) ? 8U : msg->dlc;
    volatile uint32_t *tx_elem =
        (volatile uint32_t *)(SRAMCAN_BASE + FDCAN1_TFQ_OFFSET + (put_idx * FDCAN_ELEM_STRIDE));

    tx_elem[0] = (msg->id & 0x7FFU) << 18U;       /* Standard 11-bit Data Frame */
    tx_elem[1] = ((uint32_t)safe_dlc) << 16U;     /* Classic CAN DLC */
    tx_elem[2] = ((uint32_t)msg->data[0])         |
                 ((uint32_t)msg->data[1] << 8U)   |
                 ((uint32_t)msg->data[2] << 16U)  |
                 ((uint32_t)msg->data[3] << 24U);
    tx_elem[3] = ((uint32_t)msg->data[4])         |
                 ((uint32_t)msg->data[5] << 8U)   |
                 ((uint32_t)msg->data[6] << 16U)  |
                 ((uint32_t)msg->data[7] << 24U);

    FDCAN1->TXBAR = (1U << put_idx);
}

bool CAN_Receive(CAN_Message_t *msg)
{
    if ((msg == NULL) || ((FDCAN1->RXF0S & FDCAN_RXF0S_F0FL) == 0U)) {
        return false;
    }

    uint32_t get_idx = (FDCAN1->RXF0S & FDCAN_RXF0S_F0GI) >> FDCAN_RXF0S_F0GI_Pos;
    volatile uint32_t *rx_elem =
        (volatile uint32_t *)(SRAMCAN_BASE + FDCAN1_RF0_OFFSET + (get_idx * FDCAN_ELEM_STRIDE));

    uint32_t r0 = rx_elem[0];
    uint32_t r1 = rx_elem[1];
    uint32_t d0 = rx_elem[2];
    uint32_t d1 = rx_elem[3];

    FDCAN1->RXF0A = get_idx; /* Release FIFO 0 slot */

    msg->id = ((r0 & (1U << 30U)) == 0U) ? ((r0 >> 18U) & 0x7FFU) : (r0 & 0x1FFFFFFFU);
    uint8_t dlc = (uint8_t)((r1 >> 16U) & 0x0FU);
    msg->dlc = (dlc > 8U) ? 8U : dlc;

    msg->data[0] = (uint8_t)(d0 & 0xFFU);
    msg->data[1] = (uint8_t)((d0 >> 8U)  & 0xFFU);
    msg->data[2] = (uint8_t)((d0 >> 16U) & 0xFFU);
    msg->data[3] = (uint8_t)((d0 >> 24U) & 0xFFU);
    msg->data[4] = (uint8_t)(d1 & 0xFFU);
    msg->data[5] = (uint8_t)((d1 >> 8U)  & 0xFFU);
    msg->data[6] = (uint8_t)((d1 >> 16U) & 0xFFU);
    msg->data[7] = (uint8_t)((d1 >> 24U) & 0xFFU);

    return true;
}

bool CAN_CheckAndRecoverBusOff(void)
{
    if ((FDCAN1->PSR & FDCAN_PSR_BO) != 0U) {
        /* Non-blocking recovery: clearing INIT starts the 128x11 recessive-bit sequence */
        FDCAN1->CCCR &= ~FDCAN_CCCR_INIT;
        return true;
    }
    return false;
}