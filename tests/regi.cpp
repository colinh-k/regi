#include "regi/regi.hpp"
#include "regi/mputils.hpp"
#include "regi/constexpr_string.hpp"

#include <cstdint>
#include <gtest/gtest.h>

#include <algorithm>
#include <numeric>

// TODO: make tests for every type of unsigned integral available just to be
// sure it works. it should be easy to write a big loop that checks a bunch of
// different mask ranges for each unsigned integral type
//
// TODO: make tests that check what happens when setting a value in a bit range
// where the value itself has bits that extend outside the bit range. the
// expected behavior is that those bits do not get set, but we really should
// check that
//
// TODO: write tests to verify making bit ranges with a single MSB parameter
// (which should make a range with length 1)

#if 0
TEST(regi_tests, make_contiguous_bit_mask_basic)
{
    const auto mask = regi::make_contiguous_bit_mask<std::uint8_t, 3, 1>();

    ASSERT_EQ(mask, 0b0000'1110);
}

TEST(regi_tests, make_contiguous_bit_mask_full_range)
{
    const auto mask = regi::make_contiguous_bit_mask<std::uint16_t, 15, 0>();

    ASSERT_EQ(mask, 0b1111'1111'1111'1111);
}

TEST(regi_tests, bit_range_mask)
{
    // test out some arbitrary combinations
    using R = regi::register_description<std::uint16_t, 0x00u>;
    using A = regi::bit_range<R, std::uint8_t, 5, 3>;
    using B = regi::bit_range<R, std::uint8_t, 7, 0>;
    using C = regi::bit_range<R, std::uint16_t, 15, 1>;

    ASSERT_EQ(A::mask, 0b0011'1000);
    ASSERT_EQ(B::mask, 0b1111'1111);
    ASSERT_EQ(C::mask, 0b1111'1111'1111'1110);
}

TEST(regi_tests, bit_range_read)
{
    using R = regi::register_description<std::uint16_t, 0x00u>;
    using A = regi::bit_range<R, std::uint8_t, 5, 3>;
    const auto value1 = std::uint8_t{ 0b1111'1111 };
    const auto value2 = std::uint8_t{ 0b0000'0000 };
    const auto value3 = std::uint8_t{ 0b0011'1000 };
    const auto value4 = std::uint8_t{ 0b0010'1000 };
    const auto value5 = std::uint8_t{ 0b0010'1010 };

    ASSERT_EQ(A::get(value1), 0b0000'0111);
    ASSERT_EQ(A::get(value2), 0b0000'0000);
    ASSERT_EQ(A::get(value3), 0b0000'0111);
    ASSERT_EQ(A::get(value4), 0b0000'0101);
    ASSERT_EQ(A::get(value5), 0b0000'0101);
}

// TODO: test for idempotency
TEST(regi_tests, bit_range_write)
{
    using R = regi::register_description<std::uint16_t, 0x00u>;
    using A = regi::bit_range<R, std::uint8_t, 6, 2>;
    auto target1 = std::uint8_t{ 0b1111'1111 };
    const auto value1 = std::uint8_t{ 0b0000'0000 };
    auto target2 = std::uint8_t{ 0b1111'1111 };
    const auto value2 = std::uint8_t{ 0b0000'1011 };
    auto target3 = std::uint8_t{ 0b1111'0000 };
    const auto value3 = std::uint8_t{ 0b0001'0100 };

    A::set(target1, value1);
    ASSERT_EQ(target1, 0b1000'0011);

    A::set(target2, value2);
    ASSERT_EQ(target2, 0b1010'1111);

    A::set(target3, value3);
    ASSERT_EQ(target3, 0b1101'0000);
}

struct MyBus
{
    static inline std::array<std::uint8_t, 10> my_registers;

    static auto
    reset()
    {
        // TODO: set my_registers to all 0s, or something
    }

    template <std::uint8_t Mask>
    static auto
    read(std::uint8_t address) -> std::expected<std::uint8_t, regi::bus_error>
    {
        return my_registers[address];
    }

    // if bit i of Mask is 0, then bit i of the register value at given address
    // should be cleared before returning.
    // TODO: what does the above comment mean ?
    // TODO: should we guarantee that (~Mask & value) == 0 ? ie, that the value
    // only has bits set that are also set in the mask ? if we guarantee this,
    // then the impleented of the bus doesnt have to perform that operation
    // again
    template <std::uint8_t Mask>
    static auto
    write(std::uint8_t address, auto value)
        -> std::expected<void, regi::bus_error>
    {
        // TODO: using the Mask information, we can check if we are asked to
        // write the entire register. if so, then we can skip doing a read
        // first since we are about to overwrite all bits in the register. if
        // the mask says we only need to write a strict subset of bits, then we
        // will have to do a full read-modify-write
        my_registers[address] = (my_registers[address] & ~Mask) | value;
        return {};
    }
};

// TEST(regi_tests, read_singular_field)
// {
//     constexpr auto address = 3u;
//     MyBus::my_registers[address] = 0b1001'1000;
//
//     using A = regi::bit_range<std::uint8_t, 4, 3>;
//     using B = regi::bit_range<std::uint8_t, 7, 5>;
//     using R = regi::register_description<std::uint8_t, address, A, B>;
//
//     const auto valueA = regi::read<R, MyBus, A>();
//     const auto valueB = regi::read<R, MyBus, B>();
//
//     ASSERT_TRUE(valueA.has_value());
//     ASSERT_EQ(*valueA, 0b0000'0011);
//
//     ASSERT_TRUE(valueB.has_value());
//     ASSERT_EQ(*valueB, 0b0000'0100);
// }

// TEST(regi_tests, read_singular_field_via_register_block)
// {
//     constexpr auto address1 = 3u;
//     constexpr auto address2 = 5u;
//     MyBus::my_registers[address1] = 0b1001'1000;
//     MyBus::my_registers[address2] = 0b0000'1110;
//
//     using A = regi::bit_range<std::uint8_t, 4, 3>;
//     using B = regi::bit_range<std::uint8_t, 7, 5>;
//     using C = regi::bit_range<std::uint8_t, 3, 1>;
//     using R1 = regi::register_description<std::uint8_t, address1, A, B>;
//     using R2 = regi::register_description<std::uint8_t, address2, C>;
//     using K = regi::register_block<MyBus, R1, R2>;
//
//     const auto valueA = regi::read<K, A>();
//     const auto valueB = regi::read<K, B>();
//     const auto valueC = regi::read<K, C>();
//
//     ASSERT_TRUE(valueA.has_value());
//     ASSERT_EQ(*valueA, 0b0000'0011);
//
//     ASSERT_TRUE(valueB.has_value());
//     ASSERT_EQ(*valueB, 0b0000'0100);
//
//     ASSERT_TRUE(valueC.has_value());
//     ASSERT_EQ(*valueC, 0b0000'0111);
// }

namespace TestRegs
{

using R1 = regi::register_description<std::uint8_t, 5u>;
using A1 = regi::bit_range<R1, std::uint8_t, 7>;
using B1 = regi::bit_range<R1, std::uint8_t, 6>;
using C1 = regi::bit_range<R1, std::uint8_t, 5>;
using D1 = regi::bit_range<R1, std::uint8_t, 4, 3>;

using R2 = regi::register_description<std::uint8_t, 7u>;
using A2 = regi::bit_range<R2, std::uint8_t, 7>;
using B2 = regi::bit_range<R2, std::uint8_t, 6>;
using C2 = regi::bit_range<R2, std::uint8_t, 5>;
using D2 = regi::bit_range<R2, std::uint8_t, 4, 3>;

};  // namespace TestRegs

TEST(regi, read_singular_bit_range)
{
    MyBus::my_registers[5] = 0b0001'1000;

    auto actual = regi::read<MyBus, TestRegs::D1>();
    ASSERT_TRUE(actual.has_value());
    auto [D_value] = *actual;
    ASSERT_EQ(D_value, 0b0000'0011);
}

TEST(regi, read_multiple_bit_ranges)
{
    MyBus::my_registers[5] = 0b1001'0000;

    auto actual1 = regi::read<MyBus, TestRegs::A1, TestRegs::B1, TestRegs::C1,
                              TestRegs::D1>();
    ASSERT_TRUE(actual1.has_value());
    auto [A1_value, B1_value, C1_value, D1_value] = *actual1;
    ASSERT_EQ(A1_value, 0b0000'0001);
    ASSERT_EQ(B1_value, 0b0000'0000);
    ASSERT_EQ(C1_value, 0b0000'0000);
    ASSERT_EQ(D1_value, 0b0000'0010);
}

TEST(regi, write_singular_bit_range)
{
    MyBus::my_registers[5] = 0b1111'1111;

    const auto actual = regi::write<MyBus, TestRegs::A1>(0);
    ASSERT_TRUE(actual.has_value());
    ASSERT_EQ(MyBus::my_registers[5], 0b0111'1111);

    MyBus::my_registers[5] = 0b1111'1111;

    const auto actual2 = regi::write<MyBus, TestRegs::D1>(0b01);
    ASSERT_TRUE(actual2.has_value());
    ASSERT_EQ(MyBus::my_registers[5], 0b1110'1111);
}

TEST(regi, write_multiple_bit_ranges)
{
    MyBus::my_registers[5] = 0b1111'1111;

    const auto actual = regi::write<MyBus, TestRegs::A1, TestRegs::B1,
                                    TestRegs::C1, TestRegs::D1>(0, 0, 0, 0);
    ASSERT_TRUE(actual.has_value());
    ASSERT_EQ(MyBus::my_registers[5], 0b0000'0111);
}

TEST(regi, write_multiple_bit_ranges_more_interesting_pattern)
{
    MyBus::my_registers[5] = 0b1010'1101;

    const auto actual = regi::write<MyBus, TestRegs::A1, TestRegs::B1,
                                    TestRegs::D1>(0, 1, 0b10);
    ASSERT_TRUE(actual.has_value());
    ASSERT_EQ(MyBus::my_registers[5], 0b0111'0101);
}
#endif

#if 0

using A = ValueHolder<0>;
using B = ValueHolder<1>;
using X = ValueHolderContainer<A, B>;

// later

std::cout << X::A::value << std::endl;

#endif

// a simple struct with an id field, and a T field so we can test structs which
// have the same id but different T values
template <auto Id, typename T> struct Bar
{
    static constexpr auto id = Id;
};
#if 0
// TODO: write more comprehensive tests for mputils
TEST(regi, mputils)
{
    using A = Bar<0, int>;
    using B = Bar<1, double>;
    using C = Bar<2, float>;
    using D = Bar<2, unsigned>;
    using L = regi::mputils::typelist<A, B, C, D>;

    auto found0 = L::get_by_id<0>();
    using Found0 = decltype(found0);
    ASSERT_EQ(std::tuple_size_v<Found0>, 1);

    auto found2 = L::get_by_id<2>();
    using Found2 = decltype(found2);
    ASSERT_EQ(std::tuple_size_v<Found2>, 2);

    // check we can extract the type from the returned tuple
    using A_prime = std::tuple_element_t<0, Found0>;
    static_assert(std::is_same_v<A_prime, A>);

    using C_prime = std::tuple_element_t<0, Found2>;
    static_assert(std::is_same_v<C_prime, C>);

    using D_prime = std::tuple_element_t<1, Found2>;
    static_assert(std::is_same_v<D_prime, D>);

    using L2 = regi::mputils::typelist<A, B>;
    static_assert(L2::contains_unique_ids());
    static_assert(not L::contains_unique_ids());
}
#endif

// template <typename T> struct P
// {
//     static constexpr auto value = T::id == 7;
// };
template <typename T> using P = std::bool_constant<T::id == 7>;

TEST(mputils, find_type_if)
{
    using A = Bar<0, int>;
    using B = Bar<1, int>;
    using C = Bar<7, int>;
    using D = Bar<5, int>;

    using X = regi::mputils::find_type_if<P, A, B, C, D>;
    static_assert(std::is_same_v<X, C>);
}

#if 0
template <typename T> using F = typename std::add_pointer<T>::type;
TEST(mputils, transform)
{
    using A = int;
    using B = double;
    using C = float;

    using X = regi::mputils::transform<F, A, B, C>;
    static_assert(std::is_same_v<X, C>);
}
#endif

struct MyBus
{
    static inline std::array<std::uint8_t, 10> my_registers;
    using error_type = int;

    static auto
    reset()
    {
        // TODO: set my_registers to all 0s, or something
    }

    template <std::uint8_t Mask>
    static auto
    read(std::uint8_t address) -> std::expected<std::uint8_t, error_type>
    {
        return my_registers[address];
    }

    // if bit i of Mask is 0, then bit i of the register value at given address
    // should be cleared before returning.
    // TODO: what does the above comment mean ?
    // TODO: should we guarantee that (~Mask & value) == 0 ? ie, that the value
    // only has bits set that are also set in the mask ? if we guarantee this,
    // then the impleented of the bus doesnt have to perform that operation
    // again
    template <std::uint8_t Mask>
    static auto
    write(std::uint8_t address, auto value) -> std::expected<void, error_type>
    {
        // TODO: using the Mask information, we can check if we are asked to
        // write the entire register. if so, then we can skip doing a read
        // first since we are about to overwrite all bits in the register. if
        // the mask says we only need to write a strict subset of bits, then we
        // will have to do a full read-modify-write
        my_registers[address] = (my_registers[address] & ~Mask) | value;
        return {};
    }
};

#if 0
TEST(regi, read_two_by_id)
{
    MyBus::my_registers[4] = 0b1011'1000;

    using A = regi::bit_range<0, std::uint8_t, 3, 2>;
    using B = regi::bit_range<1, std::uint8_t, 6, 6>;
    using R = regi::register_description<9, std::uint8_t, 4u, A, B>;

    auto request
        = regi::read_request<regi::id_pair<9, 0>, regi::id_pair<9, 1>>{};
    auto exp = regi::read<R, MyBus>(request);
    ASSERT_TRUE(exp.has_value());

    auto r = *exp;
    ASSERT_EQ(r.get<0>(), 0b0000'0010);
    ASSERT_EQ(r.get<1>(), 0b0000'0000);
}

TEST(regi, read_many_by_id)
{
    MyBus::my_registers[4] = 0b1011'0101;

    using A = regi::bit_range<0, std::uint8_t, 3, 2>;
    using B = regi::bit_range<1, std::uint8_t, 6, 6>;
    using C = regi::bit_range<2, std::uint8_t, 0, 0>;
    using D = regi::bit_range<3, std::uint8_t, 7, 2>;
    using E = regi::bit_range<4, std::uint8_t, 5, 1>;
    using R = regi::register_description<9, std::uint8_t, 4u, A, B, C, D, E>;

    auto request = regi::read_request<0, 1, 2, 3, 4>{};
    auto exp = regi::read<R, MyBus>(request);
    ASSERT_TRUE(exp.has_value());

    auto r = *exp;
    ASSERT_EQ(r.get<0>(), 0b0000'0001);
    ASSERT_EQ(r.get<1>(), 0b0000'0000);
    ASSERT_EQ(r.get<2>(), 0b0000'0001);
    ASSERT_EQ(r.get<3>(), 0b0010'1101);
    ASSERT_EQ(r.get<4>(), 0b0001'1010);
}

TEST(regi, proxies)
{
    MyBus::my_registers[4] = 0b1001'0101;

    using A = regi::bit_range<0, std::uint8_t, 3, 2>;
    using B = regi::bit_range<1, std::uint8_t, 6, 6>;
    using C = regi::bit_range<2, std::uint8_t, 0, 0>;
    using D = regi::bit_range<3, std::uint8_t, 6, 1>;
    using R = regi::register_description<0, std::uint8_t, 4u, A, B, C, D>;

    using request_type = regi::read_request<0, 1, 2, 3>;
    auto p = regi::register_proxy<R, request_type>{ MyBus::my_registers[4] };
    auto d = p.get<3>();
    ASSERT_EQ(d, 0b0000'1010);
}

TEST(regi, foo)
{
    MyBus::my_registers[4] = 0b1011'1000;

    using A = regi::bit_range<0, std::uint8_t, 3, 2>;
    using B = regi::bit_range<1, std::uint8_t, 6, 6>;
    using R = regi::register_description<9, std::uint8_t, 4u, A, B>;

    constexpr auto request
        = regi::read_request<regi::id_pair<9, 0>, regi::id_pair<9, 1>>{};
    auto exp = regi::read<R, MyBus>(request);
    ASSERT_TRUE(exp.has_value());

    // auto r = *exp;
    // ASSERT_EQ(r.get<0>(), 0b0000'0010);
    // ASSERT_EQ(r.get<1>(), 0b0000'0000);
}
#endif

// TODO: this test requires manual inspection, since i dont know how to
// assert if a type exists uniquely in a tuple. the provided print type fn
// only works on clang, so this test should be reworked to work on all
// platforms, if possible. for now, i just manually check that this works
// as expected
#if 0
#include <print>

template <typename T>
constexpr auto
print_type()
{
    std::println("print_type: {}", __PRETTY_FUNCTION__);
}

template <auto Id> struct MyTypeWithId
{
    static constexpr auto id = Id;
};

TEST(regi, group_by_id)
{
    using P1 = MyTypeWithId<0>;
    using P2 = MyTypeWithId<1>;
    using P3 = MyTypeWithId<0>;
    using P4 = MyTypeWithId<6>;

    constexpr auto groups
        = regi::mputils::group_by_id<P1, P2, P3, P4, P3, P2, P2>();

    print_type<decltype(groups)>();
    ASSERT_TRUE(false);
}
#endif

template <std::size_t Id> struct identifier
{
    static constexpr auto id = Id;
};

#if 0
TEST(regi, register_proxy)
{
    MyBus::my_registers[4] = 0b1011'1000;

    using Id0 = identifier<0>;
    using Id1 = identifier<1>;
    using Id9 = identifier<9>;

    using A = regi::bit_range<Id0, std::uint8_t, 3, 2>;
    using B = regi::bit_range<Id1, std::uint8_t, 6, 6>;
    using R = regi::register_description<Id9, std::uint8_t, 4u, A, B>;
    using Block = regi::register_block<MyBus, R>;

    using Request = regi::read_request<Id0, Id1>;
    using Proxy = regi::register_proxy<Block, Request>;

    using RegisterTypes = decltype(Proxy::get_register_types());

    // auto exp = regi::read<R, MyBus>(request);
    // ASSERT_TRUE(exp.has_value());
    //
    // auto r = *exp;
    // ASSERT_EQ(r.get<0>(), 0b0000'0010);
    // ASSERT_EQ(r.get<1>(), 0b0000'0000);
}
#endif

template <typename T> using add_pointer = std::add_pointer<T>::type;

TEST(mputils, transform)
{
    using Types = std::tuple<int, double, float, bool>;
    using X = regi::mputils::transform<std::add_pointer, Types>;
    static_assert(
        std::is_same_v<X, std::tuple<int *, double *, float *, bool *>>);
}
