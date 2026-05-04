cmake_minimum_required(VERSION 4.1)
project(mpu6050
    LANGUAGES
        C
        CXX
)

set(CMAKE_EXPORT_COMPILE_COMMANDS TRUE)
set(CMAKE_COLOR_DIAGNOSTICS ON)

set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)
# TODO: is it ok to disable extensions ? or should i leave them enabled ?
set(CMAKE_C_EXTENSIONS OFF)
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_subdirectory(src)
# TODO: we should provide a macro via a preset that determines if the test targets get built
if (NOT CMAKE_CROSSCOMPILING)
    add_subdirectory(tests)
endif()

