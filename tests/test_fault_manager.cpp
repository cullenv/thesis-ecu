#include "CppUTest/TestHarness.h"

extern "C" {
#include "fault_manager.h"
}

TEST_GROUP(FaultManager)
{
    FaultMonitor_t monitor;

    void setup()
    {
        Fault_Init(&monitor, 0x9001U, 3U);
    }
};

TEST(FaultManager, InitSetsDefaultFields)
{
    LONGS_EQUAL(0x9001U, monitor.dtc);
    LONGS_EQUAL(STATUS_INACTIVE, monitor.status);
    LONGS_EQUAL(0U, monitor.error_counter);
    LONGS_EQUAL(3U, monitor.debounce_threshold);
}

TEST(FaultManager, SetStatusUpdatesFaultState)
{
    Fault_SetStatus(&monitor, STATUS_ACTIVE);
    LONGS_EQUAL(STATUS_ACTIVE, monitor.status);

    Fault_SetStatus(&monitor, STATUS_INACTIVE);
    LONGS_EQUAL(STATUS_INACTIVE, monitor.status);
}



TEST(FaultManager, UpdateClearsOrDecrementsWhenErrorAbsent)
{
    Fault_Update(&monitor, true);
    LONGS_EQUAL(1U, monitor.error_counter);

    Fault_Update(&monitor, false);
    LONGS_EQUAL(0U, monitor.error_counter);
    LONGS_EQUAL(STATUS_INACTIVE, monitor.status);

    /* Calling false at zero covers the zero-floor branch */
    Fault_Update(&monitor, false);
    LONGS_EQUAL(0U, monitor.error_counter);
}