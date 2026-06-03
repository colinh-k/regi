set(CMAKE_C_COMPILER gcc)
set(CMAKE_CXX_COMPILER g++)

# these must be passed to both compiler and linker
set(TOOLCHAIN_SANITIZER_FLAGS -fsanitize=address,pointer-compare,pointer-subtract,undefined)
set(TOOLCHAIN_WARNING_FLAGS -Wall -Wextra -Wshadow -Wpedantic -Wconversion -Werror)

add_compile_options(
    "$<$<COMPILE_LANGUAGE:C,CXX>:-flto>"
    "$<$<COMPILE_LANGUAGE:C,CXX>:-fanalyzer>"

    # "$<$<COMPILE_LANGUAGE:C,CXX>:-Wall>"
    # "$<$<COMPILE_LANGUAGE:C,CXX>:-Wextra>"
    # "$<$<COMPILE_LANGUAGE:C,CXX>:-Wshadow>"
    # "$<$<COMPILE_LANGUAGE:C,CXX>:-Wpedantic>"
    # "$<$<COMPILE_LANGUAGE:C,CXX>:-Wconversion>"
    # "$<$<COMPILE_LANGUAGE:C,CXX>:-Werror>"

    # NOTE: we can either enable "-fsanitize=thread" xor these sanitizers
    "$<$<COMPILE_LANGUAGE:C,CXX>:${TOOLCHAIN_SANITIZER_FLAGS}>"
)
add_link_options(
    "$<$<COMPILE_LANGUAGE:C,CXX>:-flto>"
    "$<$<COMPILE_LANGUAGE:C,CXX>:${TOOLCHAIN_SANITIZER_FLAGS}>"
)

set(CMAKE_C_FLAGS_DEBUG   "-O0 -g3")
set(CMAKE_C_FLAGS_RELEASE "-O3 -g0")
set(CMAKE_CXX_FLAGS_DEBUG   "-O0 -g3")
set(CMAKE_CXX_FLAGS_RELEASE "-O3 -g0")
