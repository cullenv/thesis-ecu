cmake_minimum_required(VERSION 3.10)
project(ThesisECU C CXX ASM)

# Shared directories for both environments
set(ECU_INCLUDE_DIRS
    ${CMAKE_SOURCE_DIR}/app
    ${CMAKE_SOURCE_DIR}/services
    ${CMAKE_SOURCE_DIR}/hal
    ${CMAKE_SOURCE_DIR}/mcal
)

if(NOT CMAKE_CROSSCOMPILING)
    # Host unit testing executable (CppUTest)
    list(APPEND ECU_INCLUDE_DIRS ${CMAKE_SOURCE_DIR}/tests/mocks)

    add_executable(run_tests
        app/motor_control.c
        app/com_manager.c
        app/pid.c
        app/ramp.c
        services/scheduler.c
        services/fault_manager.c
        tests/mocks/MockADC.cpp
        tests/mocks/MockPWM.cpp
        tests/mocks/MockHalAndServices.cpp
        tests/test_dummy.cpp
        tests/test_scheduler.cpp
        tests/test_motor_control.cpp
        tests/test_com_manager.cpp
        tests/test_fault_manager.cpp
    )

    target_include_directories(run_tests PRIVATE ${ECU_INCLUDE_DIRS} ${CMAKE_SOURCE_DIR}/tests)
    target_compile_options(run_tests PRIVATE --coverage -Wall -Wextra)
    target_link_options(run_tests PRIVATE --coverage)
    target_link_libraries(run_tests CppUTest CppUTestExt)

else()
    # Cross-compiled firmware targets for NUCLEO-G474RE
    list(APPEND ECU_INCLUDE_DIRS ${CMAKE_SOURCE_DIR}/mcal/device)

    set(ECU_COMMON_FW_SOURCES
        startup_stm32g474xx.s
        mcal/device/system_stm32g4xx.c
        app/motor_control.c
        app/com_manager.c
        app/pid.c
        app/ramp.c
        app/diagnostics.c
        services/fault_manager.c
        services/bench.c
        hal/hal_encoder.c
        hal/hal_pwm.c
        hal/hal_adc.c
        mcal/mcal_pwm.c
        mcal/mcal_encoder.c
        mcal/mcal_adc.c
        mcal/mcal_led.c
        mcal/can.c
        mcal/mcal_dwt.c
    )

    function(configure_ecu_target TARGET_NAME)
        target_link_options(${TARGET_NAME} PRIVATE
            -T ${CMAKE_SOURCE_DIR}/STM32G474xx_FLASH.ld
            -Wl,-Map=${CMAKE_BINARY_DIR}/${TARGET_NAME}.map
        )
        add_custom_command(TARGET ${TARGET_NAME} POST_BUILD
            COMMAND ${CMAKE_SIZE} --format=berkeley $<TARGET_FILE:${TARGET_NAME}>
            COMMENT "Memory footprint for ${TARGET_NAME}"
        )
    endfunction()

    # --- Target 1: Cooperative Baseline ---
    add_executable(ecu_coop.elf
        ${ECU_COMMON_FW_SOURCES}
        app/main.c
        services/scheduler.c
        mcal/mcal_systick.c
    )
    target_include_directories(ecu_coop.elf PRIVATE ${ECU_INCLUDE_DIRS})
    configure_ecu_target(ecu_coop.elf)

    # --- Target 2: FreeRTOS Port (ARM_CM4F + heap_4) ---
    if(EXISTS "${CMAKE_SOURCE_DIR}/services/freertos/main_freertos.c")
        set(FREERTOS_KERNEL_DIR ${CMAKE_SOURCE_DIR}/third_party/FreeRTOS-Kernel)
        set(FREERTOS_PORT_DIR   ${FREERTOS_KERNEL_DIR}/portable/GCC/ARM_CM4F)

        set(FREERTOS_SOURCES
            ${FREERTOS_KERNEL_DIR}/tasks.c
            ${FREERTOS_KERNEL_DIR}/queue.c
            ${FREERTOS_KERNEL_DIR}/list.c
            ${FREERTOS_KERNEL_DIR}/timers.c
            ${FREERTOS_KERNEL_DIR}/portable/MemMang/heap_4.c
            ${FREERTOS_PORT_DIR}/port.c
        )

        add_executable(ecu_freertos.elf
            ${ECU_COMMON_FW_SOURCES}
            ${FREERTOS_SOURCES}
            services/freertos/main_freertos.c
            services/freertos/rtos_scheduler.c
        )
        target_include_directories(ecu_freertos.elf PRIVATE
            ${ECU_INCLUDE_DIRS}
            ${CMAKE_SOURCE_DIR}/services/freertos
            ${FREERTOS_KERNEL_DIR}/include
            ${FREERTOS_PORT_DIR}
        )
        configure_ecu_target(ecu_freertos.elf)
    endif()
endif()