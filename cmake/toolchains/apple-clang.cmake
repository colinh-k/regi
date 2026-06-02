# sets the compiler environment to build the tests on a host machine. since this library is intended to be used on embedded targets, it should also be compiled using a cross compiler with appropriate flags, so we know the library can successfully cross compile with the strict target flags, eg -fno-exceptions, etc
# however, when testing, we can enable sanitizers for extra correctness checks

set(CMAKE_C_COMPILER cc)
set(CMAKE_CXX_COMPILER c++)

# these must be passed to both compiler and linker
set(TOOLCHAIN_SANITIZER_FLAGS -fsanitize=address,pointer-compare,pointer-subtract,undefined)

# define these in a variable so the target library can use them, but dont apply them to the engire build system since 3rd pary libraries might emit spurious warnings when compiled with these strict flags
set(TOOLCHAIN_WARNING_FLAGS -Wall -Wextra -Wshadow -Wpedantic -Wconversion -Werror)

add_compile_options(
    "$<$<COMPILE_LANGUAGE:C,CXX>:-flto>"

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
