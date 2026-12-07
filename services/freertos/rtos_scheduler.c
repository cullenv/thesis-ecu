#include "rtos_scheduler.h"
#include "stm32g474xx.h"
#include "FreeRTOS.h"
#include "task.h"
#include "semphr.h"
#include "motor_control.h"
#include "com_manager.h"
#include "bench.h"

extern void MCAL_DebugLED_Toggle(void);

/* Stack sizes in 32-bit words (256 words = 1024 bytes, ample for FPU context frames) */
#define MOTOR_TASK_STACK_WORDS   256U
#define COMMS_TASK_STACK_WORDS   256U
#define STATUS_TASK_STACK_WORDS  256U

/* Strict priority ordering: Motor (highest) > Comms (medium) > Status (lowest) */
#define MOTOR_TASK_PRIORITY      (tskIDLE_PRIORITY + 3U)
#define COMMS_TASK_PRIORITY      (tskIDLE_PRIORITY + 2U)
#define STATUS_TASK_PRIORITY     (tskIDLE_PRIORITY + 1U)

static TaskHandle_t s_motor_task_handle  = NULL;
static TaskHandle_t s_comms_task_handle  = NULL;
static TaskHandle_t s_status_task_handle = NULL;

/* Non-nested priority-inheritance mutexes (never held simultaneously -> deadlock-free) */
static SemaphoreHandle_t s_motor_mutex = NULL; /* Protects motor_control.c shared state */
static SemaphoreHandle_t s_com_mutex   = NULL; /* Protects com_manager.c & FDCAN1 access */

static void vMotorControlTask(void *pvParameters)
{
    (void)pvParameters;
    TickType_t last_wake = xTaskGetTickCount();
    const TickType_t period = pdMS_TO_TICKS(10U);

    for (;;)
    {
        xSemaphoreTake(s_motor_mutex, portMAX_DELAY);
        Bench_EnterMotorTask();
        App_MotorControl_Task();
        Bench_ExitMotorTask();
        xSemaphoreGive(s_motor_mutex);

        vTaskDelayUntil(&last_wake, period);
    }
}

static void vCanCommsTask(void *pvParameters)
{
    (void)pvParameters;
    TickType_t last_wake = xTaskGetTickCount();
    const TickType_t period = pdMS_TO_TICKS(10U);

    for (;;)
    {
        /* 1. Process CAN RX & fault debounce atomically under s_com_mutex */
        xSemaphoreTake(s_com_mutex, portMAX_DELAY);
        COM_ProcessRx();
        float target_rpm = COM_GetTargetSpeed();
        xSemaphoreGive(s_com_mutex);

        /* 2. Hand off target setpoint under s_motor_mutex (< 1 us critical window) */
        xSemaphoreTake(s_motor_mutex, portMAX_DELAY);
        App_MotorControl_SetTargetSpeed(target_rpm);
        xSemaphoreGive(s_motor_mutex);

        vTaskDelayUntil(&last_wake, period);
    }
}

static void vStatusTask(void *pvParameters)
{
    (void)pvParameters;
    TickType_t last_wake = xTaskGetTickCount();
    const TickType_t period = pdMS_TO_TICKS(100U);

    for (;;)
    {
        MCAL_DebugLED_Toggle();

        /* 1. Snapshot latest measured speed under s_motor_mutex (< 0.5 us window) */
        xSemaphoreTake(s_motor_mutex, portMAX_DELAY);
        float measured_rpm = App_MotorControl_GetMeasuredSpeed();
        xSemaphoreGive(s_motor_mutex);

        /* 2. Pack consistent fault flags & transmit CAN 0x101 + bench frame under s_com_mutex */
        xSemaphoreTake(s_com_mutex, portMAX_DELAY);
        COM_SendStatus(measured_rpm, 0U);
        Bench_SendTelemetryStep(
            (uint16_t)RTOS_GetMotorTaskStackHWM(),
            (uint16_t)RTOS_GetCommsTaskStackHWM(),
            (uint16_t)RTOS_GetStatusTaskStackHWM(),
            (uint16_t)xPortGetMinimumEverFreeHeapSize());
        xSemaphoreGive(s_com_mutex);

        vTaskDelayUntil(&last_wake, period);
    }
}

void RTOS_Scheduler_Init(void)
{
    /* Assign all 4 NVIC priority bits to preemption priority (0 subpriority bits) */
    NVIC_SetPriorityGrouping(3U);

    s_motor_mutex = xSemaphoreCreateMutex();
    configASSERT(s_motor_mutex != NULL);

    s_com_mutex = xSemaphoreCreateMutex();
    configASSERT(s_com_mutex != NULL);

    BaseType_t ok;

    ok = xTaskCreate(vMotorControlTask, "MotorCtrl", MOTOR_TASK_STACK_WORDS,
                     NULL, MOTOR_TASK_PRIORITY, &s_motor_task_handle);
    configASSERT(ok == pdPASS);

    ok = xTaskCreate(vCanCommsTask, "CanComms", COMMS_TASK_STACK_WORDS,
                     NULL, COMMS_TASK_PRIORITY, &s_comms_task_handle);
    configASSERT(ok == pdPASS);

    ok = xTaskCreate(vStatusTask, "StatusLed", STATUS_TASK_STACK_WORDS,
                     NULL, STATUS_TASK_PRIORITY, &s_status_task_handle);
    configASSERT(ok == pdPASS);
}

void RTOS_Scheduler_Start(void)
{
    vTaskStartScheduler();

    /* Should never reach here unless heap is insufficient for Idle task */
    for (;;)
    {
    }
}

uint32_t RTOS_GetMotorTaskStackHWM(void)
{
    return (s_motor_task_handle != NULL)
               ? (uint32_t)uxTaskGetStackHighWaterMark(s_motor_task_handle)
               : 0U;
}

uint32_t RTOS_GetCommsTaskStackHWM(void)
{
    return (s_comms_task_handle != NULL)
               ? (uint32_t)uxTaskGetStackHighWaterMark(s_comms_task_handle)
               : 0U;
}

uint32_t RTOS_GetStatusTaskStackHWM(void)
{
    return (s_status_task_handle != NULL)
               ? (uint32_t)uxTaskGetStackHighWaterMark(s_status_task_handle)
               : 0U;
}

/* FreeRTOS safety hooks */
void vApplicationStackOverflowHook(TaskHandle_t xTask, char *pcTaskName)
{
    (void)xTask;
    (void)pcTaskName;
    taskDISABLE_INTERRUPTS();
    for (;;)
    {
    }
}

void vApplicationMallocFailedHook(void)
{
    taskDISABLE_INTERRUPTS();
    for (;;)
    {
    }
}

void vApplicationTickHook(void)
{
    Bench_MarkTickRelease();
}