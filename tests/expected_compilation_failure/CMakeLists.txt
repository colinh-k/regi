include(CTest)

# NOTE: doing tests this way is a lil spooky since the test will pass if the compilation failure includes at least the expected regex; but if it fails for some unrelated reason yet still matches the regex, then the test wont signal that anything is wrong. ig this is more of an issue if we dont use regex

# NOTE: compiles a given file (assumes singular source file) with the given libraries (compiled as private to the test target). the test passes if the target fails to compile AND the compiler output matches the given expected_error_regex regular expression
# TODO: im not exactly sure if passing multiple library names works as expected. read some more about how to pass multiple names in a single parameter (but im fairly confident you can pass multiple names in a single parameter using ';' delimiter or by setting a list variable... idk tho)
# TODO: we might expand this fn to pass include directories, if that ever becomes necessary
# NOTE: (for usage) any regex string with ANY special characters should be considered carefully; check how to write a regex in cmake for examples, but it seems we need to double escape parens like "\\(my text\\)"
function(add_expected_compilation_failure_test
    name
    expected_error_regex
    source_name
    library_names
)

    set(test_name ${name}_failure_test)

    add_executable(${name})
    target_sources(${name}
        PRIVATE
            ${source_name}
    )
    target_link_libraries(${name}
        PRIVATE
            ${library_names}
    )
    set_target_properties(${name}
        PROPERTIES
            EXCLUDE_FROM_ALL
                TRUE
            # docs say this is only relevant for visual studio generators
            EXCLUDE_FROM_DEFAULT_BUILD
                TRUE
    )

    add_test(
        NAME
            ${test_name}
        COMMAND
            ${CMAKE_COMMAND}
                --build ${CMAKE_BINARY_DIR}
                --target ${name}
    )
    set_tests_properties(${test_name}
        PROPERTIES
            PASS_REGULAR_EXPRESSION
                "${expected_error_regex}"
    )

endfunction()

# for convenience for this particular project since all tests follow the same naming pattern and only link with regi lib
function(add_regi_expected_compilation_failure_test
    name
    expected_error_regex
)

    add_expected_compilation_failure_test(
        ${name}
        ${expected_error_regex}
        ${name}.cpp
        regi::regi
    )

endfunction()

add_regi_expected_compilation_failure_test(
    register_requires_unique_labels
    "all bit ranges within this register must have unique labels"
)

add_regi_expected_compilation_failure_test(
    register_st_must_contain_bit_range_st
    "the leftmost bit index \\(MSB\\) must be less than the number of bits in the underlying storage type"
)

add_regi_expected_compilation_failure_test(
    bit_range_size_must_fit_in_its_storage_type
    "bit range size must fit inside its storage type"
)

# TODO: this regex might depend on the compiler; i just want to check that the failing concept is the reason the compilation fails
add_regi_expected_compilation_failure_test(
    bit_range_set_requires_non_narrowing_storage_types
    # NOTE: this is a VERY generic error, so this test does NOT guarantee that the expected error actually occured
    # TODO: find a better way to detect concept failures that works cross-platform/compiler
    "constraints not satisfied"
    # NOTE: this constraint regex only works on clang
    # "because \'\!concepts::narrows_to<[^>]*>\' evaluated to false"
)
