set(CMAKE_SYSTEM_NAME Generic)
set(CMAKE_SYSTEM_PROCESSOR arm)
# do not attempt to perform a compiler check
set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)

# locate the cross compiler directory, eg /path/to/toolchain/bin/arm-none-eabi-gcc
# NOTE: this discovery process assumes arm-none-eabi-gcc is located in /path/to/toolchain/bin/arm-none-eabi-gcc, and /path/to/toolchain/ directory has a subdirectory called arm-none-eabi, which we use below as the sysroot for system headers
find_program(TOOLCHAIN_GCC
    NAMES
        arm-none-eabi-gcc
    REQUIRED
)
# extract /path/to/toolchain to get the base directory of the cross compiler
cmake_path(GET TOOLCHAIN_GCC PARENT_PATH TOOLCHAIN_BIN_DIR)
cmake_path(GET TOOLCHAIN_BIN_DIR PARENT_PATH TOOLCHAIN_ROOT_DIR)
set(TOOLCHAIN_PREFIX ${TOOLCHAIN_BIN_DIR}/arm-none-eabi)

# this tells cmake where to find system header files. without this, cmake would use the host's system headers, which are not used in cross compilation.
set(CMAKE_SYSROOT ${TOOLCHAIN_ROOT_DIR}/arm-none-eabi/)

set(CMAKE_C_COMPILER_ID   GNU)
set(CMAKE_CXX_COMPILER_ID GNU)

set(CMAKE_ASM_COMPILER ${TOOLCHAIN_PREFIX}-gcc)
set(CMAKE_C_COMPILER   ${TOOLCHAIN_PREFIX}-gcc)
set(CMAKE_CXX_COMPILER ${TOOLCHAIN_PREFIX}-g++)
set(CMAKE_LINKER       ${TOOLCHAIN_PREFIX}-g++)
set(CMAKE_OBJCOPY      ${TOOLCHAIN_PREFIX}-objcopy)
set(CMAKE_SIZE         ${TOOLCHAIN_PREFIX}-size)

set(CMAKE_EXECUTABLE_SUFFIX_ASM ".elf")
set(CMAKE_EXECUTABLE_SUFFIX_C   ".elf")
set(CMAKE_EXECUTABLE_SUFFIX_CXX ".elf")

# MCU specific flags
set(TARGET_FLAGS -mcpu=cortex-m4 -mfpu=fpv4-sp-d16 -mfloat-abi=hard)
# NOTE: this should be updated if we move the linker script
set(LINKER_SCRIPT ${CMAKE_SOURCE_DIR}/linker/STM32F303XX_FLASH.ld)

add_compile_options(
    "$<$<COMPILE_LANGUAGE:C,CXX,ASM>:${TARGET_FLAGS}>"

    "$<$<COMPILE_LANGUAGE:C,CXX>:-fdata-sections>"
    "$<$<COMPILE_LANGUAGE:C,CXX>:-ffunction-sections>"
    "$<$<COMPILE_LANGUAGE:C,CXX>:-fanalyzer>"
    "$<$<COMPILE_LANGUAGE:C,CXX>:-flto>"
    "$<$<COMPILE_LANGUAGE:C,CXX>:-Wall>"
    "$<$<COMPILE_LANGUAGE:C,CXX>:-Wextra>"
    "$<$<COMPILE_LANGUAGE:C,CXX>:-Wshadow>"
    "$<$<COMPILE_LANGUAGE:C,CXX>:-Wpedantic>"
    "$<$<COMPILE_LANGUAGE:C,CXX>:-Wconversion>"
    "$<$<COMPILE_LANGUAGE:C,CXX>:-Werror>"

    "$<$<COMPILE_LANGUAGE:CXX>:-fno-rtti>"
    "$<$<COMPILE_LANGUAGE:CXX>:-fno-exceptions>"
    "$<$<COMPILE_LANGUAGE:CXX>:-fno-threadsafe-statics>"

    "$<$<COMPILE_LANGUAGE:ASM>:-x>"
    "$<$<COMPILE_LANGUAGE:ASM>:assembler-with-cpp>"
    "$<$<COMPILE_LANGUAGE:ASM>:-MMD>"
    "$<$<COMPILE_LANGUAGE:ASM>:-MP>"
)
add_link_options(
    ${TARGET_FLAGS}
    -T ${LINKER_SCRIPT}
    --specs=nano.specs
    -Wl,-Map=${CMAKE_CURRENT_BINARY_DIR}/${CMAKE_PROJECT_NAME}.map
    -Wl,--gc-sections
    -Wl,--print-memory-usage
    -flto
)

# extra flags for our debug and release presets
set(CMAKE_C_FLAGS_DEBUG     "-O0 -g3")
set(CMAKE_C_FLAGS_RELEASE   "-Os -g0")
set(CMAKE_CXX_FLAGS_DEBUG   "-O0 -g3")
set(CMAKE_CXX_FLAGS_RELEASE "-Os -g0")
