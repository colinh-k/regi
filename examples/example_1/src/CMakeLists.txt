cmake_minimum_required(VERSION 4.1)

# the custom library for which this example is written
# find_package(mpu6050 REQUIRED)

# TODO: perhaps this variable should be set in some other configuration file ? maybe a preset ? idk the best place for it, since ideally, we want to allow the user to easily modify this path to point cmake at their stm32cubef3 installation
set(STM32_CUBE_FIRMWARE_PATH
    /Users/colinhk/STM32Cube/Repository/STM32Cube_FW_F3_V1.11.0
)

# TODO: use cmake file sets to deal with big lists of files ?

# both the main application target and the stm32 drivers target need to compile with these include directories and compile definitions
add_library(lib_stm32_hal_common INTERFACE)
target_include_directories(lib_stm32_hal_common
    INTERFACE
        ${CMAKE_SOURCE_DIR}/include
        ${STM32_CUBE_FIRMWARE_PATH}/Drivers/STM32F3xx_HAL_Driver/Inc
        ${STM32_CUBE_FIRMWARE_PATH}/Drivers/STM32F3xx_HAL_Driver/Inc/Legacy
        ${STM32_CUBE_FIRMWARE_PATH}/Drivers/CMSIS/Device/ST/STM32F3xx/Include
        ${STM32_CUBE_FIRMWARE_PATH}/Drivers/CMSIS/Include
)
target_compile_definitions(lib_stm32_hal_common
    INTERFACE
        USE_HAL_DRIVER
        STM32F303x8
        $<$<CONFIG:debug>:DEBUG>
)

# TODO: make sure to include all relevant hal source files required by any peripheral used in the main app
add_library(lib_stm32_hal OBJECT)
target_sources(lib_stm32_hal
    PRIVATE
        ${CMAKE_SOURCE_DIR}/src/system_stm32f3xx.c
        ${STM32_CUBE_FIRMWARE_PATH}/Drivers/STM32F3xx_HAL_Driver/Src/stm32f3xx_hal_tim.c
        ${STM32_CUBE_FIRMWARE_PATH}/Drivers/STM32F3xx_HAL_Driver/Src/stm32f3xx_hal_tim_ex.c
        ${STM32_CUBE_FIRMWARE_PATH}/Drivers/STM32F3xx_HAL_Driver/Src/stm32f3xx_hal_uart.c
        ${STM32_CUBE_FIRMWARE_PATH}/Drivers/STM32F3xx_HAL_Driver/Src/stm32f3xx_hal_uart_ex.c
        ${STM32_CUBE_FIRMWARE_PATH}/Drivers/STM32F3xx_HAL_Driver/Src/stm32f3xx_hal.c
        ${STM32_CUBE_FIRMWARE_PATH}/Drivers/STM32F3xx_HAL_Driver/Src/stm32f3xx_hal_rcc.c
        ${STM32_CUBE_FIRMWARE_PATH}/Drivers/STM32F3xx_HAL_Driver/Src/stm32f3xx_hal_rcc_ex.c
        ${STM32_CUBE_FIRMWARE_PATH}/Drivers/STM32F3xx_HAL_Driver/Src/stm32f3xx_hal_gpio.c
        ${STM32_CUBE_FIRMWARE_PATH}/Drivers/STM32F3xx_HAL_Driver/Src/stm32f3xx_hal_dma.c
        ${STM32_CUBE_FIRMWARE_PATH}/Drivers/STM32F3xx_HAL_Driver/Src/stm32f3xx_hal_cortex.c
        ${STM32_CUBE_FIRMWARE_PATH}/Drivers/STM32F3xx_HAL_Driver/Src/stm32f3xx_hal_pwr.c
        ${STM32_CUBE_FIRMWARE_PATH}/Drivers/STM32F3xx_HAL_Driver/Src/stm32f3xx_hal_pwr_ex.c
        ${STM32_CUBE_FIRMWARE_PATH}/Drivers/STM32F3xx_HAL_Driver/Src/stm32f3xx_hal_flash.c
        ${STM32_CUBE_FIRMWARE_PATH}/Drivers/STM32F3xx_HAL_Driver/Src/stm32f3xx_hal_flash_ex.c
        ${STM32_CUBE_FIRMWARE_PATH}/Drivers/STM32F3xx_HAL_Driver/Src/stm32f3xx_hal_i2c.c
        ${STM32_CUBE_FIRMWARE_PATH}/Drivers/STM32F3xx_HAL_Driver/Src/stm32f3xx_hal_i2c_ex.c
        ${STM32_CUBE_FIRMWARE_PATH}/Drivers/STM32F3xx_HAL_Driver/Src/stm32f3xx_hal_exti.c
)
target_link_libraries(lib_stm32_hal
    PUBLIC
        lib_stm32_hal_common
)

set(MAIN_APP_NAME main)
add_executable(${MAIN_APP_NAME})
target_sources(${MAIN_APP_NAME}
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/main.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/gpio.c
        ${CMAKE_CURRENT_SOURCE_DIR}/usart.c
        ${CMAKE_CURRENT_SOURCE_DIR}/stm32f3xx_it.c
        ${CMAKE_CURRENT_SOURCE_DIR}/stm32f3xx_hal_msp.c
        ${CMAKE_CURRENT_SOURCE_DIR}/sysmem.c
        ${CMAKE_CURRENT_SOURCE_DIR}/startup_stm32f303x8.s
        ${CMAKE_CURRENT_SOURCE_DIR}/syscalls.c
)
target_include_directories(${MAIN_APP_NAME}
    PRIVATE
        ${CMAKE_SOURCE_DIR}/include
)
target_link_libraries(${MAIN_APP_NAME}
    PRIVATE
        lib_stm32_hal_common
        lib_stm32_hal
        # defined in toolchain-specific .cmake file
        ${TOOLCHAIN_LINK_LIBRARIES}
        # mpu6050::mpu6050
)
# produce a .bin file from the .elf file emitted by the linker after building the main executable
add_custom_command(
    TARGET
        ${MAIN_APP_NAME}
    POST_BUILD
    COMMAND
        ${CMAKE_OBJCOPY}
    ARGS
        -O binary $<TARGET_FILE:${MAIN_APP_NAME}> ${MAIN_APP_NAME}.bin
    VERBATIM
)

########################
# custom targets for convenience
########################

# TODO: it only makes sense to have the debugger/openocd commands when using the debug build, so perhaps we should wrap those definitions inside a block to check if we are in the debug build

# custom target to copy the final .bin to the mounted nucleo board, for convenience. if using a different board or different hadrware setup, DO NOT USE THIS
# invoke like: cmake --build build --target flash
# TODO: allow the user to specify the destination volume name (might be different on different platforms, or when targeting different hardware)
# TODO: perhspas this should be split between a custom target and custom command so that we can have the target depend on the main app binary existing. im pretty sure custom targets cant depend on other non-custom targets ? so well need to find a way to achieve this. ACTUALLY, i just realized, maybe it is useful to decouple building and uploading the code, since we might want to upload multiple times (ie when retrying) but not invoke the compiler every time, so in conclusion i want to leave this as-is for now....
add_custom_target(flash
    COMMAND
        ${CMAKE_COMMAND} -E copy $<TARGET_FILE_BASE_NAME:${MAIN_APP_NAME}>.bin /Volumes/NODE_F303K8/
    COMMENT
        "copy the main executable to the mounted nucleo board"
    VERBATIM
)
add_dependencies(flash
    ${MAIN_APP_NAME}
)

# NOTE: remember to stop the openocd instance when you are done (it is launched in the background)
# NOTE: if we need to run more lldb commands after loading in the file, use `--source <file>` flag to run the commands in the given file. `--one-line <cmd>` just runs one lldb command 
# NOTE: this command assumes the board already has the executable installed
# TODO: add variable to specify the openocd config file
# TODO: is there a better way to manage openocd as a background process ? ideally, once we close lldb from this cmake command, it should close openocd as well...
# NOTE: i have to separate these two steps into separate commands since we cannot run one command in the background before another easily using cmake
add_custom_target(start-openocd
    COMMAND
        openocd -f board/st_nucleo_f3.cfg
    COMMENT
        "start openocd. ensure the board is connected first"
    VERBATIM
    USES_TERMINAL
)

# using the commands passed to gdb, the debugger should start in the reset handler, for convenience
# $<$<BOOL:${SEMIHOSTING_ENABLED}>:"--eval-command \"monitor arm semihosting enable\"">
add_custom_target(start-debugger
    COMMAND
        EDITOR=nvim
        ${TOOLCHAIN_PREFIX}gdb
            -tui
            --eval-command "target extended-remote localhost:3333"
            --eval-command "monitor reset halt"
            --eval-command "n"
            $<TARGET_FILE:${MAIN_APP_NAME}>
    COMMENT
        "start toolchain gdb and connect to openocd. ensure openocd is running first"
    VERBATIM
    USES_TERMINAL
)

# ensure that the latest binary is uploaded to the board before starting openocd
# TODO: apparently, when openocd starts right away after uploading, it emits some error messages, so i have to manually upload then start openocd to avoid the errors. figure out why this doesnt work.
add_dependencies(start-openocd
    flash
)

# TODO: note that i added VERBATIM to the custom target/command(s). check if this is recommended. i think it is for the targets since it correctly passes the command arguments
