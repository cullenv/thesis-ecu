#include "bench.h"
#include "mcal_dwt.h"
#include "can.h"
#include <string.h>

#define BENCH_CAN_ID_PERIOD      0x200U
#define BENCH_CAN_ID_TIMING      0x201U
#define BENCH_CAN_ID_STACK       0x202U

#define BENCH_NOMINAL_PERIOD_CYC 160000L /* 10 ms @ 16 MHz */
#define BENCH_WARMUP_SAMPLES     10U     /* Skip first 100 ms after boot */

static volatile uint32_t s_last_tick_cyc = 0U;

static uint32_t s_warmup_cnt    = 0U;
static uint32_t s_prev_start    = 0U;
static uint32_t s_task_start    = 0U;
static uint32_t s_sample_count  = 0U;
static uint32_t s_period_min    = 0xFFFFFFFFU;
static uint32_t s_period_max    = 0U;
static uint32_t s_wcet_max      = 0U;
static uint32_t s_latency_max   = 0U;
static int64_t  s_sum_err       = 0;
static uint64_t s_sum_sq_err    = 0U;
static uint8_t  s_tx_slot       = 0U;

static void pack_u32_be(uint32_t v, uint8_t out[4])
{
    out[0] = (uint8_t)((v >> 24) & 0xFFU);
    out[1] = (uint8_t)((v >> 16) & 0xFFU);
    out[2] = (uint8_t)((v >> 8)  & 0xFFU);
    out[3] = (uint8_t)(v & 0xFFU);
}

static void pack_u16_be(uint16_t v, uint8_t out[2])
{
    out[0] = (uint8_t)((v >> 8) & 0xFFU);
    out[1] = (uint8_t)(v & 0xFFU);
}

void Bench_Init(void)
{
    MCAL_DWT_Init();
    s_last_tick_cyc = 0U;
    s_warmup_cnt    = 0U;
    s_prev_start    = 0U;
    s_task_start    = 0U;
    s_sample_count  = 0U;
    s_period_min    = 0xFFFFFFFFU;
    s_period_max    = 0U;
    s_wcet_max      = 0U;
    s_latency_max   = 0U;
    s_sum_err       = 0;
    s_sum_sq_err    = 0U;
    s_tx_slot       = 0U;
}

/* Called from 1 ms SysTick ISR (mcal_systick.c on coop, vApplicationTickHook on FreeRTOS) */
void Bench_MarkTickRelease(void)
{
    s_last_tick_cyc = MCAL_DWT_GetCycles();
}

void Bench_EnterMotorTask(void)
{
    uint32_t now = MCAL_DWT_GetCycles();
    uint32_t lat = now - s_last_tick_cyc;

    if (s_warmup_cnt < BENCH_WARMUP_SAMPLES) {
        s_warmup_cnt++;
        s_prev_start = now;
        s_task_start = now;
        return;
    }

    uint32_t period = now - s_prev_start;
    s_prev_start = now;
    s_task_start = now;

    int64_t err = (int64_t)period - (int64_t)BENCH_NOMINAL_PERIOD_CYC;

    uint32_t primask = MCAL_EnterCritical();
    if (period < s_period_min) { s_period_min = period; }
    if (period > s_period_max) { s_period_max = period; }
    if (lat    > s_latency_max){ s_latency_max = lat; }
    s_sum_err    += err;
    s_sum_sq_err += (uint64_t)(err * err);
    s_sample_count++;
    MCAL_ExitCritical(primask);
}

void Bench_ExitMotorTask(void)
{
    uint32_t wcet = MCAL_DWT_GetCycles() - s_task_start;
    if (s_warmup_cnt < BENCH_WARMUP_SAMPLES) {
        return;
    }

    uint32_t primask = MCAL_EnterCritical();
    if (wcet > s_wcet_max) {
        s_wcet_max = wcet;
    }
    MCAL_ExitCritical(primask);
}

void Bench_SendTelemetryStep(uint16_t motor_hwm_words,
                             uint16_t comms_hwm_words,
                             uint16_t status_hwm_words,
                             uint16_t min_free_heap_bytes)
{
    uint32_t p_min, p_max, wcet, lat, n;
    int64_t  sum_err;
    uint64_t sum_sq_err;

    uint32_t primask = MCAL_EnterCritical();
    p_min      = s_period_min;
    p_max      = s_period_max;
    wcet       = s_wcet_max;
    lat        = s_latency_max;
    n          = s_sample_count;
    sum_err    = s_sum_err;
    sum_sq_err = s_sum_sq_err;
    MCAL_ExitCritical(primask);

    if (n == 0U) {
        return;
    }

    CAN_Message_t frame = {0};
    frame.dlc = 8U;

    if (s_tx_slot == 0U) {
        frame.id = BENCH_CAN_ID_PERIOD;
        pack_u32_be(p_min, &frame.data[0]);
        pack_u32_be(p_max, &frame.data[4]);
    } else if (s_tx_slot == 1U) {
        float fn   = (float)n;
        float mean = (float)sum_err / fn;
        float var  = ((float)sum_sq_err / fn) - (mean * mean);
        if (var < 0.0f) { var = 0.0f; }

        uint32_t var_bits = 0U;
        memcpy(&var_bits, &var, sizeof(var_bits));

        uint16_t wcet_clamped = (wcet > 0xFFFFU) ? 0xFFFFU : (uint16_t)wcet;
        uint16_t lat_clamped  = (lat  > 0xFFFFU) ? 0xFFFFU : (uint16_t)lat;

        frame.id = BENCH_CAN_ID_TIMING;
        pack_u16_be(wcet_clamped, &frame.data[0]);
        pack_u16_be(lat_clamped,  &frame.data[2]);
        pack_u32_be(var_bits,     &frame.data[4]);
    } else {
        frame.id = BENCH_CAN_ID_STACK;
        pack_u16_be(motor_hwm_words,     &frame.data[0]);
        pack_u16_be(comms_hwm_words,     &frame.data[2]);
        pack_u16_be(status_hwm_words,    &frame.data[4]);
        pack_u16_be(min_free_heap_bytes, &frame.data[6]);
    }

    CAN_Transmit(&frame);
    s_tx_slot = (uint8_t)((s_tx_slot + 1U) % 3U);
}