cmake_minimum_required(VERSION 4.1)

# we will use google test
include(FetchContent)
FetchContent_Declare(
  googletest
  URL https://github.com/google/googletest/archive/d72f9c8aea6817cdf1ca0ac10887f328de7f3da2.zip
)
# For Windows: Prevent overriding the parent project's compiler/linker settings
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

enable_testing()

add_executable(main-test)
target_sources(main-test
    PRIVATE
        main.cpp
)
target_link_libraries(main-test
    mpu6050
    GTest::gtest_main
)
# using these options, we do not have to write a main() fn in the test code
include(GoogleTest)
gtest_discover_tests(main-test)

add_custom_target(run
    COMMAND
        $<TARGET_FILE:main-test> --gtest_color=yes
)
add_dependencies(run
    main-test
)


