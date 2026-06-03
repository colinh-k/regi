cmake_minimum_required(VERSION 3.31)
project(mpu6050
    LANGUAGES
        CXX
)

# TODO: notice that we allow the user to specify the c++ standard version. as such, we need to find some way to assert that the c++ standard features the library uses are present in the current build configuration.

add_subdirectory(src)

if (MPU6050_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()

