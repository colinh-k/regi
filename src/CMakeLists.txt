# TODO: should this be OBJECT ? or is there a better type of lib to specify here ? STATIC ?
add_library(mpu6050.mpu6050 OBJECT)
add_library(mpu6050::mpu6050 ALIAS mpu6050.mpu6050)
target_sources(mpu6050.mpu6050
    PUBLIC
        FILE_SET
        HEADERS
        FILES
            # ../include/mpu6050.hpp
            # ../include/regi/bit_range_proxy.hpp
            # ../include/regi/bit_range.hpp
            ../include/regi/concepts.hpp
            ../include/regi/constexpr_string.hpp
            ../include/regi/mputils.hpp
            # ../include/regi/read_request.hpp
            # ../include/regi/read.hpp
            # ../include/regi/regi.hpp
            # ../include/regi/register_block_proxy.hpp
            # ../include/regi/register_block.hpp
            # ../include/regi/register_proxy.hpp
            # ../include/regi/register.hpp
            # ../include/regi/write.hpp
            # ../include/regi/write_request.hpp
        BASE_DIRS
            "../include"

    PRIVATE
        mpu6050.cpp
)
# NOTE: this enable headers to be verified with the compiler, even if they are not directly included in any part of the project
set_target_properties(mpu6050.mpu6050
    PROPERTIES
        VERIFY_INTERFACE_HEADER_SETS
            ON
)
# target_include_directories(mpu6050
#     PUBLIC
#         ${CMAKE_SOURCE_DIR}/include
# )

# TODO: figure out a better way to install this library

if(no)
# TODO: for now, we make the targets from this project's build tree visible to other projects (ie the example projects). the preferred method is to properly install this library, but that is more effort than we need right now
# see this link for details: https://cmake.org/cmake/help/latest/guide/importing-exporting/index.html
#
# TODO: is it legal to call the file mpu6050-targets.cmake ? just to be consistent with capitalization
export(
    TARGETS
        mpu6050
    NAMESPACE
        mpu6050::
    FILE
        "${CMAKE_CURRENT_BINARY_DIR}/cmake/mpu6050Targets.cmake"
)

# configure this project as a package to assist find_package() in other projects
include(CMakePackageConfigHelpers)

# TODO: are all these paths correct ? we will probably need to update them if we change any of the export file locations
configure_package_config_file(
        "${CMAKE_SOURCE_DIR}/cmake/config.cmake.in"
        "${CMAKE_CURRENT_BINARY_DIR}/cmake/mpu6050-config.cmake"
    INSTALL_DESTINATION
        ${CMAKE_CURRENT_SOURCE_DIR}/cmake/
)
endif()
