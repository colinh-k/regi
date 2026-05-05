cmake_minimum_required(VERSION 4.1)

# we will use google test. these configuration steps are copied from the google test documentation, using the latest git hash at the time of writing
include(FetchContent)
FetchContent_Declare(
  googletest
  URL https://github.com/google/googletest/archive/d72f9c8aea6817cdf1ca0ac10887f328de7f3da2.zip
)
# For Windows: Prevent overriding the parent project's compiler/linker settings
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

enable_testing()

###########################
# host-specific flags
# TODO: find a better method to specify shared flags between here (the host-run tests) and the cross-compiled target version (the cross-compiled library). for now, we simply copy over the flags from the target toolchain file and modify them to work with clang on the host
# NOTE: i had to remove the -fanalyzer flag since clang does not support that
# NOTE: i compile the test cases with runtime optimization enabled, so change that if you want to use a debugger on the test code
###########################
add_compile_options(
    "$<$<COMPILE_LANGUAGE:C,CXX>:-fdata-sections>"
    "$<$<COMPILE_LANGUAGE:C,CXX>:-ffunction-sections>"
    "$<$<COMPILE_LANGUAGE:C,CXX>:-flto>"
    "$<$<COMPILE_LANGUAGE:C,CXX>:-Wall>"
    "$<$<COMPILE_LANGUAGE:C,CXX>:-Wextra>"
    "$<$<COMPILE_LANGUAGE:C,CXX>:-Wshadow>"
    "$<$<COMPILE_LANGUAGE:C,CXX>:-Wpedantic>"
    "$<$<COMPILE_LANGUAGE:C,CXX>:-Wconversion>"
    "$<$<COMPILE_LANGUAGE:C,CXX>:-Werror>"
    "$<$<COMPILE_LANGUAGE:C,CXX>:-O3>"

    # NOTE: these flags must also be passed to the linker
    # NOTE: It is not possible to combine more than one of the -fsanitize=address, -fsanitize=thread, and -fsanitize=memory checkers in the same program.
    # TODO: should we create different builds with different sanitizers enabled to get around this inconvenience ? i wish i could enable all of them at once...
    # desired sanitizers: memory, address, thread, undefined, safe-stack (actually this one isnt supported by my compiler apparently)
    "$<$<COMPILE_LANGUAGE:C,CXX>:-fsanitize=address,undefined>"

    "$<$<COMPILE_LANGUAGE:CXX>:-fno-rtti>"
    "$<$<COMPILE_LANGUAGE:CXX>:-fno-exceptions>"
    "$<$<COMPILE_LANGUAGE:CXX>:-fno-threadsafe-statics>"

    "$<$<COMPILE_LANGUAGE:ASM>:-x>"
    "$<$<COMPILE_LANGUAGE:ASM>:assembler-with-cpp>"
    "$<$<COMPILE_LANGUAGE:ASM>:-MMD>"
    "$<$<COMPILE_LANGUAGE:ASM>:-MP>"
)
# -Wl,--gc-sections
add_link_options(
    -flto
    -fsanitize=address,undefined
)
###########################

add_executable(main-test)
target_sources(main-test
    PRIVATE
        set_power_mode.cpp
        combine_bytes.cpp
        read_acceleration_raw.cpp
)
target_link_libraries(main-test
    mpu6050
    GTest::gtest_main
)
# using these options, we do not have to write a main() fn in the test code
include(GoogleTest)
gtest_discover_tests(main-test)

# when using auto-detected tests (ie with no custom main()), we have to force gtest to use colorful output with a flag
# this helpful target runs the main test target
add_custom_target(run
    COMMAND
        $<TARGET_FILE:main-test> --gtest_color=yes
)
add_dependencies(run
    main-test
)


