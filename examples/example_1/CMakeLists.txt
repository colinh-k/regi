cmake_minimum_required(VERSION 4.1)

# this file mainly configures the compiler, languages, and project name

project(example_1 # sets CMAKE_PROJECT_NAME to this name
    LANGUAGES
        C
        CXX
        ASM
)

if(NOT CMAKE_CROSSCOMPILING)
    message(FATAL_ERROR "this project is intended to use a cross-compiler toolchain. please invoke cmake with '--preset <preset-name>' to set the appropriate toolchain file.")
endif()

set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)
# TODO: is it ok to disable extensions ? or should i leave them enabled ?
set(CMAKE_C_EXTENSIONS ON)
# i upgraded to 23 since i want to use std::to_underlying()
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS ON)

# emit compiler_commands.json to assist language servers like clangd
set(CMAKE_EXPORT_COMPILE_COMMANDS TRUE)

# enable color output in the build system and compilers
set(CMAKE_COLOR_DIAGNOSTICS ON)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE "debug")
endif()
message(STATUS "Build type: " ${CMAKE_BUILD_TYPE})

add_subdirectory(src)

