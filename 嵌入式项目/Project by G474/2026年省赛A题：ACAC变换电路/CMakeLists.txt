cmake_minimum_required(VERSION 3.20)

project(G474 LANGUAGES C ASM)

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS ON)
set(CMAKE_EXECUTABLE_SUFFIX ".elf")
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}")

set(MCU_FLAGS
    -mcpu=cortex-m4
    -mthumb
    -mfpu=fpv4-sp-d16
    -mfloat-abi=hard
)

set(COMMON_COMPILE_FLAGS
    -ffunction-sections
    -fdata-sections
    -fno-common
    -fmessage-length=0
    -Wall
)

set(LINKER_SCRIPT "${CMAKE_SOURCE_DIR}/STM32G474VETx_FLASH.ld")

set(PROJECT_SOURCES
    Drivers/CMSIS/Device/ST/STM32G4xx/Source/Templates/gcc/startup_stm32g474xx.s

    Core/Src/main.c
    Core/Src/i2c.c
    Core/Src/sys.c
    Core/Src/led.c
    Core/Src/key.c
    Core/Src/tim.c
    Core/Src/adc.c
    Core/Src/dma.c
    Core/Src/gpio.c
    Core/Src/usart.c
    Core/Src/cordic.c
    Core/Src/protect_hw.c
    Core/Src/meter_channel.c
    Core/Src/menu.c
    Core/Src/hrtim_spwm.c
    Core/Src/stm32g4xx_it.c
    Core/Src/stm32g4xx_hal_msp.c
    Core/Src/system_stm32g4xx.c

    Drivers/STM32G4xx_HAL_Driver/Src/stm32g4xx_hal_spi.c
    Drivers/STM32G4xx_HAL_Driver/Src/stm32g4xx_hal_spi_ex.c
    Drivers/STM32G4xx_HAL_Driver/Src/stm32g4xx_hal.c
    Drivers/STM32G4xx_HAL_Driver/Src/stm32g4xx_hal_rcc.c
    Drivers/STM32G4xx_HAL_Driver/Src/stm32g4xx_hal_rcc_ex.c
    Drivers/STM32G4xx_HAL_Driver/Src/stm32g4xx_hal_flash.c
    Drivers/STM32G4xx_HAL_Driver/Src/stm32g4xx_hal_flash_ex.c
    Drivers/STM32G4xx_HAL_Driver/Src/stm32g4xx_hal_flash_ramfunc.c
    Drivers/STM32G4xx_HAL_Driver/Src/stm32g4xx_hal_gpio.c
    Drivers/STM32G4xx_HAL_Driver/Src/stm32g4xx_hal_exti.c
    Drivers/STM32G4xx_HAL_Driver/Src/stm32g4xx_hal_dma.c
    Drivers/STM32G4xx_HAL_Driver/Src/stm32g4xx_hal_dma_ex.c
    Drivers/STM32G4xx_HAL_Driver/Src/stm32g4xx_hal_pwr.c
    Drivers/STM32G4xx_HAL_Driver/Src/stm32g4xx_hal_pwr_ex.c
    Drivers/STM32G4xx_HAL_Driver/Src/stm32g4xx_hal_cortex.c
    Drivers/STM32G4xx_HAL_Driver/Src/stm32g4xx_hal_tim.c
    Drivers/STM32G4xx_HAL_Driver/Src/stm32g4xx_hal_tim_ex.c
    Drivers/STM32G4xx_HAL_Driver/Src/stm32g4xx_hal_adc.c
    Drivers/STM32G4xx_HAL_Driver/Src/stm32g4xx_hal_adc_ex.c
    Drivers/STM32G4xx_HAL_Driver/Src/stm32g4xx_hal_hrtim.c
    Drivers/STM32G4xx_HAL_Driver/Src/stm32g4xx_hal_dac.c
    Drivers/STM32G4xx_HAL_Driver/Src/stm32g4xx_hal_dac_ex.c
    Drivers/STM32G4xx_HAL_Driver/Src/stm32g4xx_hal_uart.c
    Drivers/STM32G4xx_HAL_Driver/Src/stm32g4xx_hal_uart_ex.c
    Drivers/STM32G4xx_HAL_Driver/Src/stm32g4xx_hal_i2c.c
    Drivers/STM32G4xx_HAL_Driver/Src/stm32g4xx_hal_i2c_ex.c
    Drivers/STM32G4xx_HAL_Driver/Src/stm32g4xx_hal_i2s.c
    Drivers/STM32G4xx_HAL_Driver/Src/stm32g4xx_hal_cordic.c
    Drivers/STM32G4xx_HAL_Driver/Src/stm32g4xx_hal_comp.c

    Drivers/User/Src/lcd.c
    Drivers/User/Src/lcd_init.c
    Drivers/User/Src/MatrixKey.c

    MDK-ARM/Algorithm/IIR_filter/IIR.c
    MDK-ARM/Algorithm/rpt/rpt.c
    MDK-ARM/Algorithm/pfc/pfc.c
    MDK-ARM/Algorithm/pid/pid.c
    MDK-ARM/Algorithm/svpwm/svpwm.c
    MDK-ARM/Algorithm/dpwm_a/DPWMA.c
    MDK-ARM/Algorithm/pr/PR.c
    MDK-ARM/Algorithm/lpf/Simple_LP.c
    MDK-ARM/Algorithm/inv/inv.c
)

add_executable(${PROJECT_NAME} ${PROJECT_SOURCES})

target_compile_definitions(${PROJECT_NAME} PRIVATE
    USE_HAL_DRIVER
    STM32G474xx
    ARM_MATH_CM4
    ARM_MATH_DSP
)

target_include_directories(${PROJECT_NAME} PRIVATE
    Core/Inc
    Drivers/STM32G4xx_HAL_Driver/Inc
    Drivers/STM32G4xx_HAL_Driver/Inc/Legacy
    Drivers/CMSIS/Device/ST/STM32G4xx/Include
    Drivers/CMSIS/Include
    Drivers/User/Inc
    Middlewares/ST/ARM/DSP/Inc
    MDK-ARM/Hardware/sys
    MDK-ARM/Hardware/adc
    MDK-ARM/Algorithm/pid
    MDK-ARM/Algorithm/pfc
    MDK-ARM/Algorithm/svpwm
    MDK-ARM/Algorithm/dpwm_a
    MDK-ARM/Algorithm/IIR_filter
    MDK-ARM/Algorithm/rpt
    MDK-ARM/Algorithm/pr
    MDK-ARM/Algorithm/pll
    MDK-ARM/Algorithm/other_pid
    MDK-ARM/Algorithm/lpf
    MDK-ARM/Algorithm/rpt_2
    MDK-ARM/Algorithm/inv
)

target_compile_options(${PROJECT_NAME} PRIVATE
    ${MCU_FLAGS}
    ${COMMON_COMPILE_FLAGS}
    $<$<COMPILE_LANGUAGE:C>:-std=gnu99>
    $<$<CONFIG:Debug>:-Og -g3>
    $<$<CONFIG:Release>:-O2 -g0>
)

target_link_options(${PROJECT_NAME} PRIVATE
    ${MCU_FLAGS}
    -T${LINKER_SCRIPT}
    --specs=nano.specs
    --specs=nosys.specs
    -Wl,-Map=${PROJECT_NAME}.map
    -Wl,--gc-sections
    -Wl,--print-memory-usage
    -u
    _printf_float
)

target_link_libraries(${PROJECT_NAME} PRIVATE
    -Wl,--start-group
    c
    m
    nosys
    -Wl,--end-group
)

set(HEX_FILE "${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/${PROJECT_NAME}.hex")
set(BIN_FILE "${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/${PROJECT_NAME}.bin")

add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
    COMMAND ${CMAKE_OBJCOPY} -O ihex $<TARGET_FILE:${PROJECT_NAME}> ${HEX_FILE}
    COMMAND ${CMAKE_OBJCOPY} -O binary $<TARGET_FILE:${PROJECT_NAME}> ${BIN_FILE}
    COMMAND ${CMAKE_SIZE} --format=berkeley $<TARGET_FILE:${PROJECT_NAME}>
    BYPRODUCTS ${HEX_FILE} ${BIN_FILE}
    COMMENT "Generating HEX/BIN images"
)
