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
    #unittesting exe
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

    # Firmware Executable for --> (NUCLEO-G474RE) replace if youd want to use a different board
    # Added real cmsis headers, moving from sandbox mode to real board bring up mode
    list(APPEND ECU_INCLUDE_DIRS ${CMAKE_SOURCE_DIR}/mcal/device)

    add_executable(ecu_firmware
        #cubemx generated startup file
        startup_stm32g474xx.s
        #usually a cubemx starter file but wanted to mimic my own as I just wanna use the coreclock change 
        mcal/device/system_stm32g4xx.c
        app/main.c
        app/motor_control.c
        app/com_manager.c
        app/pid.c
        app/ramp.c
        app/com_manager.c
        app/diagnostics.c
        hal/hal_encoder.c
        hal/hal_pwm.c
        hal/hal_adc.c
        mcal/mcal_adc.c
        services/scheduler.c
        services/fault_manager.c
        mcal/mcal_pwm.c
        mcal/mcal_encoder.c
        mcal/mcal_systick.c
        mcal/mcal_adc.c
        mcal/can.c

    )

    target_include_directories(ecu_firmware PRIVATE ${ECU_INCLUDE_DIRS})
    target_link_options(ecu_firmware PRIVATE -T ${CMAKE_SOURCE_DIR}/STM32G474xx_FLASH.ld)
endif()