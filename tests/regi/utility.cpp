#include "regi/utility.hpp"
#include "NullBus.hpp"
#include "regi/regi.hpp"

#include <gtest/gtest.h>

TEST(find_range_in_register_by_label, one_range)
{
    // check that we can extract bit range types from registers, and that
    // lookup fails for bit ranges that do not exist in those containers

    using A = regi::Range<"A", std::uint8_t, 7, 6>;
    using R = regi::Register<"R", std::uint32_t, 9u, A>;

    using actual = regi::find_range_in_register_by_label<R, "A">;
    using expected = A;

    static_assert(std::is_same_v<actual, expected>);
}

TEST(find_range_in_register_by_label, two_ranges)
{
    using A = regi::Range<"A", std::uint8_t, 7, 6>;
    using B = regi::Range<"B", std::uint8_t, 5, 1>;
    using R = regi::Register<"R", std::uint32_t, 9u, A, B>;

    static_assert(
        std::is_same_v<regi::find_range_in_register_by_label<R, "A">, A>);

    static_assert(
        std::is_same_v<regi::find_range_in_register_by_label<R, "B">, B>);
}

TEST(find_range_in_register_by_label, does_not_exist)
{
    using A = regi::Range<"A", std::uint8_t, 7, 6>;
    using B = regi::Range<"B", std::uint8_t, 5, 1>;
    using R = regi::Register<"R", std::uint32_t, 9u, A, B>;

    // "C" does not exist
    static_assert(std::is_same_v<regi::find_range_in_register_by_label<R, "C">,
                                 tmcpp::not_found>);
}

TEST(find_range_in_register_by_label, returns_self)
{
    using A = regi::Range<"A", std::uint8_t, 7, 6>;
    using B = regi::Range<"B", std::uint8_t, 5, 1>;
    using R = regi::Register<"R", std::uint32_t, 9u, A, B>;

    // since a register_description is also a bit_range, we can find R by
    // querying R
    static_assert(
        std::is_same_v<regi::find_range_in_register_by_label<R, "R">, R>);
}

// TODO: instead of implementing 'find_bit_range_by_label<>' on every relevant
// type, how about we create a global 'find_bit_range_by_label<>' that accepts
// a container type to search inside of ? this way, we can remove duplicate
// code for searching all of these containers

#if 0
TEST(find_range_in_register_by_label, finds_nested_bit_range)
{
    using B = regi::bit_range<"B", std::uint8_t, 31, 24>;
    using C = regi::bit_range<"C", std::uint8_t, 23, 16>;

    using A = regi::bit_range<"A", std::uint16_t, 31, 16, B, C>;
    using R = regi::register_description<"R", std::uint32_t, 9u, A>;

    using R_B = R::find_bit_range_by_label<"B">;
    static_assert(std::is_same_v<R_B, B>);

    using R_C = R::find_bit_range_by_label<"C">;
    static_assert(std::is_same_v<R_C, C>);
}
#endif

TEST(find_register_for_range_in_block_by_label,
     finds_register_by_register_label)
{
    using A = regi::Range<"A", std::uint8_t, 7, 6>;
    using R = regi::Register<"R", std::uint32_t, 9u, A>;
    using B = regi::Block<NullBus<R::storage_type, int>, R>;

    using expected = R;
    using actual = regi::find_register_for_range_in_block_by_label<B, "R">;
    static_assert(std::is_same_v<actual, expected>);
}

TEST(find_register_for_range_in_block_by_label, finds_register_by_range_label)
{
    using A = regi::Range<"A", std::uint8_t, 7, 6>;
    using R = regi::Register<"R", std::uint32_t, 9u, A>;
    using B = regi::Block<NullBus<R::storage_type, int>, R>;

    using expected = R;
    using actual = regi::find_register_for_range_in_block_by_label<B, "A">;
    static_assert(std::is_same_v<actual, expected>);
}

TEST(find_register_for_range_in_block_by_label, multiple_registers_in_block)
{
    using R1_1 = regi::Range<"R1_1", std::uint8_t, 7, 6>;
    using R1_2 = regi::Range<"R1_2", std::uint8_t, 3, 1>;
    using R1 = regi::Register<"R1", std::uint32_t, 9u, R1_1, R1_2>;

    using R2 = regi::Register<"R2", std::uint32_t, 10u>;

    using R3_1 = regi::Range<"R3_1", std::uint8_t, 4, 0>;
    using R3 = regi::Register<"R3", std::uint32_t, 10u, R3_1>;

    using B = regi::Block<NullBus<R1::storage_type, int>, R1, R2, R3>;

    static_assert(
        std::is_same_v<
            regi::find_register_for_range_in_block_by_label<B, "R1_1">, R1>);
    static_assert(
        std::is_same_v<
            regi::find_register_for_range_in_block_by_label<B, "R1_2">, R1>);
    static_assert(
        std::is_same_v<
            regi::find_register_for_range_in_block_by_label<B, "R1">, R1>);
    static_assert(
        std::is_same_v<
            regi::find_register_for_range_in_block_by_label<B, "R2">, R2>);
    static_assert(
        std::is_same_v<
            regi::find_register_for_range_in_block_by_label<B, "R3_1">, R3>);
    static_assert(
        std::is_same_v<
            regi::find_register_for_range_in_block_by_label<B, "R3">, R3>);
}

TEST(find_register_for_range_in_block_by_label, does_not_exist)
{
    using A = regi::Range<"A", std::uint8_t, 7, 6>;
    using B = regi::Range<"B", std::uint8_t, 5, 1>;
    using R = regi::Register<"R", std::uint8_t, 9u, A, B>;
    using bus = NullBus<std::uint8_t, int>;
    using RB = regi::Block<bus, R>;

    // "C" does not exist in these containers
    static_assert(std::is_same_v<
                  regi::find_register_for_range_in_block_by_label<RB, "C">,
                  tmcpp::not_found>);
}

//

TEST(find_range_in_block_by_label, finds_register_as_range)
{
    // recall Registers are Ranges
    using A = regi::Range<"A", std::uint8_t, 7, 6>;
    using R = regi::Register<"R", std::uint32_t, 9u, A>;
    using B = regi::Block<NullBus<R::storage_type, int>, R>;

    static_assert(
        std::is_same_v<regi::find_range_in_block_by_label<B, "R">, R>);
}

TEST(find_range_in_block_by_label, one_non_register_range)
{
    using A = regi::Range<"A", std::uint8_t, 7, 6>;
    using R = regi::Register<"R", std::uint32_t, 9u, A>;
    using B = regi::Block<NullBus<R::storage_type, int>, R>;

    static_assert(
        std::is_same_v<regi::find_range_in_block_by_label<B, "A">, A>);
}

TEST(find_register_for_range_in_block_by_label, multiple_ranges)
{
    using R1_1 = regi::Range<"R1_1", std::uint8_t, 7, 6>;
    using R1_2 = regi::Range<"R1_2", std::uint8_t, 3, 1>;
    using R1 = regi::Register<"R1", std::uint32_t, 9u, R1_1, R1_2>;

    using R2 = regi::Register<"R2", std::uint32_t, 10u>;

    using R3_1 = regi::Range<"R3_1", std::uint8_t, 4, 0>;
    using R3 = regi::Register<"R3", std::uint32_t, 10u, R3_1>;

    using B = regi::Block<NullBus<R1::storage_type, int>, R1, R2, R3>;

    static_assert(
        std::is_same_v<regi::find_range_in_block_by_label<B, "R1_1">, R1_1>);
    static_assert(
        std::is_same_v<regi::find_range_in_block_by_label<B, "R1_2">, R1_2>);
    static_assert(
        std::is_same_v<regi::find_range_in_block_by_label<B, "R1">, R1>);
    static_assert(
        std::is_same_v<regi::find_range_in_block_by_label<B, "R2">, R2>);
    static_assert(
        std::is_same_v<regi::find_range_in_block_by_label<B, "R3_1">, R3_1>);
    static_assert(
        std::is_same_v<regi::find_range_in_block_by_label<B, "R3">, R3>);
}

TEST(find_range_in_block_by_label, does_not_exist)
{
    using A = regi::Range<"A", std::uint8_t, 7, 6>;
    using B = regi::Range<"B", std::uint8_t, 5, 1>;
    using R = regi::Register<"R", std::uint8_t, 9u, A, B>;
    using bus = NullBus<std::uint8_t, int>;
    using RB = regi::Block<bus, R>;

    // "C" does not exist in these containers
    static_assert(std::is_same_v<
                  regi::find_range_in_block_by_label<RB, "C">,
                  tmcpp::not_found>);
}
