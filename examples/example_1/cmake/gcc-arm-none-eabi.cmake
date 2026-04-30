# TODO: check out the new toolchain cmake file in the mpu6050 lib directory, and use that one instead of this one

set(CMAKE_SYSTEM_NAME      Generic)
set(CMAKE_SYSTEM_PROCESSOR arm)

# this tells cmake where to find system header files. without this, cmake would use the host's system headers, which are not used in cross compilation.
# TODO: allow the user to customize this location, since they may have the toolchain installed elsewhere
set(CMAKE_SYSROOT
    /Users/colinhk/code/stm32/arm-gnu-toolchain-15.2.rel1-darwin-arm64-arm-none-eabi/arm-none-eabi/
)
# arm-none-eabi/include/c++/15.2.1/

set(CMAKE_C_COMPILER_ID   GNU)
set(CMAKE_CXX_COMPILER_ID GNU)

# arm-none-eabi- must be part of path environment
# TODO: find some way to assert that the proper compiler is found
# TODO: perhaps we should make the user specify the absolute path to the compiler, and use that as part of the prefix. this way, the user doesnt have to keep the cross compiler on their path when working on this project
set(TOOLCHAIN_PREFIX   arm-none-eabi-)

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
set(TARGET_FLAGS    "-mcpu=cortex-m4 -mfpu=fpv4-sp-d16 -mfloat-abi=hard ")

# TODO: there might be cmake list operations that can concatenate variables which might make this look better... idk tho
set(CMAKE_C_FLAGS   "${CMAKE_C_FLAGS} ${TARGET_FLAGS}")
set(CMAKE_ASM_FLAGS "${CMAKE_C_FLAGS} -x assembler-with-cpp -MMD -MP")
set(CMAKE_C_FLAGS   "${CMAKE_C_FLAGS} -fdata-sections -ffunction-sections")
# some good flags to add to catch some extra errors and enable static analysis
set(CMAKE_C_FLAGS   "${CMAKE_C_FLAGS} -Wall -Wextra -Wshadow -fanalyzer")
# NOTE: only enable these if you really want to enable less useful warnings, towards the end of a project perhaps
# NOTE: the stm32 hal emits several warnings when compiled with these extra flags (usually conversion or unused parameter warnings). i modified my copy of the hal code to eliminate those warnings. you might want to do the same if your project fails to compile
set(CMAKE_C_FLAGS   "${CMAKE_C_FLAGS} -Wpedantic -Wconversion -Werror")

# NOTE: i added '-Wno-analyzer-infinite-loop' so gcc's static analyzer would ignore infinite loops, such as those found in error handlers.
# TODO: it would be better to only disable this warning for each explicit infinite loop we intend to write. this way, we can still catch other, unintended infinite loops
set(CMAKE_C_FLAGS_DEBUG     "-O0 -g3 -Wno-analyzer-infinite-loop")
set(CMAKE_C_FLAGS_RELEASE   "-Os -g0")
set(CMAKE_CXX_FLAGS_DEBUG   "-O0 -g3 -Wno-analyzer-infinite-loop")
set(CMAKE_CXX_FLAGS_RELEASE "-Os -g0")

set(CMAKE_CXX_FLAGS "${CMAKE_C_FLAGS} -fno-rtti -fno-exceptions -fno-threadsafe-statics")
# TODO: i think this flag will enable link-time optimization, but it made my binary bigger for some reason ??
# set(CMAKE_CXX_FLAGS "${CMAKE_C_FLAGS} -flto")

# these options only apply to C, so only specify them after we copied the C flags into the C++ flags above.
# strict prototypes: require function definitions to specify the types of all arguments (NOTE: you must explicity specify 'void' if it takes no args)
# TODO: idk why but enabling this line makes cmake emit a warning about how C++ doesnt have this flag, which is strange since this flag should only be added to the C compiler flags, not C++... figure out why this warning gets generated and then re-enable once its fixed
# set(CMAKE_C_FLAGS   "${CMAKE_C_FLAGS} -Wstrict-prototypes")

set(CMAKE_EXE_LINKER_FLAGS   "${TARGET_FLAGS}")
set(CMAKE_EXE_LINKER_FLAGS   "${CMAKE_EXE_LINKER_FLAGS} -T \"${CMAKE_SOURCE_DIR}/linker/STM32F303XX_FLASH.ld\"")
set(CMAKE_EXE_LINKER_FLAGS   "${CMAKE_EXE_LINKER_FLAGS} --specs=nano.specs")
set(CMAKE_EXE_LINKER_FLAGS   "${CMAKE_EXE_LINKER_FLAGS} -Wl,-Map=${CMAKE_CURRENT_BINARY_DIR}/${CMAKE_PROJECT_NAME}.map -Wl,--gc-sections")
set(CMAKE_EXE_LINKER_FLAGS   "${CMAKE_EXE_LINKER_FLAGS} -Wl,--print-memory-usage")
set(TOOLCHAIN_LINK_LIBRARIES "m")

# from template: 'remove wrong libob.a library dependency when using cpp files'
# NOTE: idk if this achieves the result we want. do we also need to set it for CXX as well ? why is this necessary ?? it doesnt seem to affect the build process...
set(CMAKE_C_IMPLICIT_LINK_LIBRARIES_EXCLUDE   ob)
