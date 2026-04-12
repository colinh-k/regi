cmake_minimum_required(VERSION 4.1)
project(mpu6050
    LANGUAGES
        C
        CXX
)

set(CMAKE_EXPORT_COMPILE_COMMANDS TRUE)

# TODO: we should probably find a better method for including/linking with the stm32 hal. idk if its possible but can we create a handcrafted cmake module file for the stm32 cube firmware library ? that might make it easier to seamlessly include it in multiple cmake projects
set(STM32_CUBE_FIRMWARE_PATH
    /Users/colinhk/STM32Cube/Repository/STM32Cube_FW_F3_V1.11.0
)
add_library(lib_stm32_hal_common INTERFACE)
target_include_directories(lib_stm32_hal_common
    INTERFACE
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

# TODO: should this be OBJECT ? or is there a better type of lib to specify here ? STATIC ?
add_library(mpu6050 OBJECT)
target_sources(mpu6050
    PRIVATE
        "src/mpu6050.c"
)
set_target_properties(mpu6050
    PROPERTIES
        CMAKE_C_STANDARD 17
        CMAKE_C_STANDARD_REQUIRED ON
        CMAKE_C_EXTENSIONS OFF
        CMAKE_CXX_STANDARD 20
        CMAKE_CXX_STANDARD_REQUIRED ON
        CMAKE_CXX_EXTENSIONS OFF
)
target_include_directories(mpu6050
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
)
target_link_libraries(mpu6050
    PUBLIC
        lib_stm32_hal_common
)

# TODO: for now, we make the targets from this project's build tree visible to other projects (ie the example projects). the preferred method is to properly install this library, but that is more effort than we need right now
# see this link for details: https://cmake.org/cmake/help/latest/guide/importing-exporting/index.html
#
# TODO: is it legal to call the file mpu6050-targets.cmake ? just to be consistent with capitalization
export(
    TARGETS
        mpu6050
        lib_stm32_hal_common
    NAMESPACE
        mpu6050::
    FILE
        "${CMAKE_CURRENT_BINARY_DIR}/cmake/mpu6050Targets.cmake"
)

# configure this project as a package to assist find_package() in other projects
include(CMakePackageConfigHelpers)

# TODO: are all these paths correct ? we will probably need to update them if we change any of the export file locations
configure_package_config_file(
        "${CMAKE_CURRENT_SOURCE_DIR}/cmake/config.cmake.in"
        "${CMAKE_CURRENT_BINARY_DIR}/cmake/mpu6050-config.cmake"
    INSTALL_DESTINATION
        ${CMAKE_CURRENT_SOURCE_DIR}/cmake/
)
