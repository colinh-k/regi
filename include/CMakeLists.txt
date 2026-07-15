# external dependencies
# NOTE: cmake docs say projects should have one FethContent_MakeAvailable() call if possible. try to see if this is possible in this project (we also use fetchcontent for googletest in a separate file)
include(FetchContent)
FetchContent_Declare(tmcpp
    GIT_REPOSITORY
        https://github.com/colinh-k/tmcpp
    GIT_TAG
        0e7a8da150a64d632e6cec414e655f3e1fd393b8
    GIT_SHALLOW
        true
    EXCLUDE_FROM_ALL
)
FetchContent_MakeAvailable(tmcpp)


add_library(regi.regi INTERFACE)
add_library(regi::regi ALIAS regi.regi)
target_sources(regi.regi
    PUBLIC
        FILE_SET
        HEADERS
        FILES
            regi/bit_range_proxy.hpp
            regi/bit_range.hpp
            regi/concepts.hpp
            regi/read_request.hpp
            regi/read.hpp
            regi/regi.hpp
            regi/register_block_proxy.hpp
            regi/register_block.hpp
            regi/register_proxy.hpp
            regi/register.hpp
            regi/write.hpp
            regi/write_request.hpp
            regi/identifier.hpp
        BASE_DIRS
)
target_link_libraries(regi.regi
    INTERFACE
        tmcpp::tmcpp
)
# NOTE: this enable headers to be verified with the compiler, even if they are not directly included in any part of the project
set_target_properties(regi.regi
    PROPERTIES
        VERIFY_INTERFACE_HEADER_SETS
            ON
)


# TODO: figure out a better way to install this library

if(no)
# TODO: for now, we make the targets from this project's build tree visible to other projects (ie the example projects). the preferred method is to properly install this library, but that is more effort than we need right now
# see this link for details: https://cmake.org/cmake/help/latest/guide/importing-exporting/index.html
#
# TODO: is it legal to call the file regi-targets.cmake ? just to be consistent with capitalization
export(
    TARGETS
        regi
    NAMESPACE
        regi::
    FILE
        "${CMAKE_CURRENT_BINARY_DIR}/cmake/regiTargets.cmake"
)

# configure this project as a package to assist find_package() in other projects
include(CMakePackageConfigHelpers)

# TODO: are all these paths correct ? we will probably need to update them if we change any of the export file locations
configure_package_config_file(
        "${CMAKE_SOURCE_DIR}/cmake/config.cmake.in"
        "${CMAKE_CURRENT_BINARY_DIR}/cmake/regi-config.cmake"
    INSTALL_DESTINATION
        ${CMAKE_CURRENT_SOURCE_DIR}/cmake/
)
endif()
