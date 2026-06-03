set(CMAKE_SYSTEM_NAME      Generic)
set(CMAKE_SYSTEM_PROCESSOR arm)

# TODO: since this file is used when building a library, i think we could possibly pass different compiler flags, since the result is not an executable.

if (NOT DEFINED ENV{TOOLCHAIN_PATH})
    message(FATAL_ERROR "'TOOLCHAIN_PATH' must be set to proceed with cross-compilation")
endif()

# set(TOOLCHAIN_PATH "/Users/colinhk/code/stm32/arm-gnu-toolchain-15.2.rel1-darwin-arm64-arm-none-eabi")
set(TOOLCHAIN_PREFIX   $ENV{TOOLCHAIN_PATH}/bin/arm-none-eabi-)

# this tells cmake where to find system header files. without this, cmake would use the host's system headers, which are not used in cross compilation.
# TODO: allow the user to customize this location, since they may have the toolchain installed elsewhere
set(CMAKE_SYSROOT $ENV{TOOLCHAIN_PATH}/arm-none-eabi/)

set(CMAKE_C_COMPILER_ID   GNU)
set(CMAKE_CXX_COMPILER_ID GNU)

set(CMAKE_C_COMPILER   ${TOOLCHAIN_PREFIX}gcc)
set(CMAKE_ASM_COMPILER ${CMAKE_C_COMPILER})
set(CMAKE_CXX_COMPILER ${TOOLCHAIN_PREFIX}g++)
set(CMAKE_LINKER       ${TOOLCHAIN_PREFIX}g++)
set(CMAKE_OBJCOPY      ${TOOLCHAIN_PREFIX}objcopy)
set(CMAKE_SIZE         ${TOOLCHAIN_PREFIX}size)

set(CMAKE_EXECUTABLE_SUFFIX_ASM ".elf")
set(CMAKE_EXECUTABLE_SUFFIX_C   ".elf")
set(CMAKE_EXECUTABLE_SUFFIX_CXX ".elf")

set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)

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

set(TOOLCHAIN_LINK_LIBRARIES "m")

# from template: 'remove wrong libob.a library dependency when using cpp files'
# NOTE: idk if this achieves the result we want. do we also need to set it for CXX as well ? why is this necessary ?? it doesnt seem to affect the build process...
set(CMAKE_C_IMPLICIT_LINK_LIBRARIES_EXCLUDE   ob)

