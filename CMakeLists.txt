cmake_minimum_required(VERSION 4.1)
project(mpu6050
    LANGUAGES
        C
        CXX
)

# TODO: notice that we allow the user to specify the c++ standard version. as such, we need to find some way to assert that the c++ standard features the library uses are present in the current build configuration.

add_subdirectory(src)
# TODO: we should provide a macro via a preset that determines if the test targets get built
if (NOT CMAKE_CROSSCOMPILING)
    enable_testing()
    add_subdirectory(tests)
endif()

