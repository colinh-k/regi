#include "regi/mputils.hpp"
#include "regi/regi.hpp"
#include "regi/register.hpp"
#include "regi/register_block.hpp"

#include <cstdint>
#include <gtest/gtest.h>

// does nothing but implement the read/write functionality for uint8_t
// registers
struct NullBus
{
    using error_type = int;

    template <auto...>
    static auto
    read(auto...) -> std::expected<std::uint8_t, error_type>
    {
        return {};
    }

    template <auto...>
    static auto
    write(auto...) -> std::expected<void, error_type>
    {
        return {};
    }
};

TEST(write_request, basic)
{
    using namespace regi::literals;

    using A = regi::bit_range<"A"_L, std::uint8_t, 7, 6>;
    using B = regi::bit_range<"B"_L, std::uint8_t, 5, 1>;
    using R = regi::register_description<"R"_L, std::uint8_t, 9u, A, B>;
    using RB = regi::register_block<NullBus, R>;

    using R_A = R::find_bit_range_by_label<"A"_L>;
    static_assert(std::is_same_v<R_A, A>);

    using RB_A = RB::find_bit_range_by_label<"A"_L>;
    static_assert(std::is_same_v<RB_A, A>);

    using R_B = R::find_bit_range_by_label<"B"_L>;
    static_assert(std::is_same_v<R_B, B>);

    using RB_B = RB::find_bit_range_by_label<"B"_L>;
    static_assert(std::is_same_v<RB_B, B>);

    using R_C = R::find_bit_range_by_label<"C"_L>;
    static_assert(std::is_same_v<R_C, void>);

    // using RB_C = RB::find_bit_range_by_label<"C"_L>;
    // static_assert(std::is_same_v<RB_C, void>);
}

TEST(mputils, typelist_cat)
{
    using L1 = regi::mputils::typelist<int, bool, double>;
    using L2 = regi::mputils::typelist<float, long>;
    using L3 = regi::mputils::typelist<unsigned, void>;

    using L = regi::mputils::typelist_cat<L1, L2, L3>;
    using Expected = regi::mputils::typelist<int, bool, double, float, long,
                                             unsigned, void>;

    static_assert(std::is_same_v<L, Expected>);
}

// for compiler explorer/investigatinv clang crash.
#if 0

#include <concepts>
#include <tuple>

#include <type_traits>

#include <algorithm>
#include <array>

#include <limits>

#include <cstdint>

template <std::size_t N> struct ConstexprString
{
    // TODO: would move semantics help when transferring the char buffer to
    // this object ?
    consteval ConstexprString(char const (&str)[N])
    {
        std::copy_n(std::begin(str), N, std::begin(data));
    }

    template <std::size_t M>
    consteval auto
    operator==(const ConstexprString<M> &other) const
    {
        // NOTE: we must use 'if constexpr' (instead of a single, compound
        // boolean expression) since operator== is not defined for std::array
        // with different sizes
        if constexpr (M == N)
        {
            return this->data == other.data;
        }
        else
        {
            return false;
        }
    }

    std::array<char, N> data{};
};

// '_L' for 'Label', which is the intended use case
template <ConstexprString Str>
consteval auto
operator""_L()
{
    return Str;
}

template <typename QuotedPredicate, typename Typelist>
using find_type_if_q = decltype(
    []<typename... Types>(std::tuple<Types...>)
    // NOTE: this requires() cluase crashes clang in version 16, so i remove it for now
    //
    // requires (TemplatePredicate<Predicate, Types> and ...)
    {
        constexpr auto foo = []<typename Type>(Type type) {
            if constexpr (QuotedPredicate::template fn<Type>::value)
            {
                return std::tuple<Type>{};
            }
            else
            {
                return std::tuple<>{};
            }
        };
        constexpr auto found_tuple = std::tuple_cat(foo(Types{})...);
        if constexpr (std::tuple_size_v<decltype(found_tuple)> == 0) {
            // nothing found; return void
            return;
        } else {
            // found at least 1, so return the first one.
            return std::tuple_element_t<0, decltype(found_tuple)>{};
        }
        // return found_tuple;
        // static_assert(std::tuple_size_v<decltype(found_tuple)> > 0, "did not find type satisfying given predicate in given typelist (expected at least one)");
        // return std::tuple_element_t<0, decltype(found_tuple)>{};
    }(Typelist{})
);

template <template <typename...> typename Comparator,
          typename T,
          typename... Rest>
consteval auto
make_unique_tuple_if_impl(std::tuple<T, Rest...>)
{
    if constexpr ((Comparator<T, Rest>::value or ...))
    {
        return make_unique_tuple_if_impl<Comparator>(std::tuple<Rest...>{});
    }
    else
    {
        if constexpr (sizeof...(Rest) > 0)
        {
            using remaining = decltype(make_unique_tuple_if_impl<Comparator>(
                std::tuple<Rest...>{}));
            return std::tuple_cat(std::tuple<T>{}, remaining{});
        }
        else
        {
            return std::tuple<T>{};
        }
    }
}

// same as make_unique_tuple but two types T, U in TupleT are considered equal
// if Comparator<T, U>::value is true
template <template <typename...> typename Comparator, typename TupleT>
using make_unique_tuple_if
    = decltype(make_unique_tuple_if_impl<Comparator>(TupleT{}));

// for convenience
template <typename TupleT>
using make_unique_tuple = make_unique_tuple_if<std::is_same, TupleT>;


// creates a mask that fits in given storage type in which the range of bits
// between index MSB (most sig bit, ie leftmost) and index LSB (least sig bit,
// ie rightmost) are set to 1; all other bits are 0.
// NOTE: MSB, LSB are 0-based indices, and they are inclusive
template <std::unsigned_integral StorageType, std::size_t MSB, std::size_t LSB>
[[nodiscard]] consteval auto
make_contiguous_bit_mask() -> StorageType
{
    static_assert(std::numeric_limits<StorageType>::digits > MSB,
                  "the leftmost bit index (MSB) must be less than the number "
                  "of bits in the underlying storage type");
    static_assert(MSB >= LSB, "MSB and LSB must define a non-empty range");

    // algorithm explanation:
    // consider an invocation with T=uint8_t, MSB=3, LSB=1
    // (1) 0b1111'1111 [all bits mask]
    // (2) 0b0000'0111 [right shift by (8-3=5)]
    // (3) 0b0000'1110 [left shift by LSB=1]
    // done

    // TODO: i think this could be simplified to ((T{1} << (MSB - LSB)) - 1)

    const auto n_set_bits = MSB - LSB + 1;
    const auto n_unset_bits
        = std::numeric_limits<StorageType>::digits - n_set_bits;
    const auto all_bits_mask = std::numeric_limits<StorageType>::max();
    const auto lower_n_bits_mask = all_bits_mask >> n_unset_bits;
    const auto final_mask = lower_n_bits_mask << LSB;
    return final_mask;
}

template <ConstexprString Label,
          std::unsigned_integral StorageType,
          std::size_t MSB,
          std::size_t LSB,
          typename... SubBitRanges>
struct bit_range
{
    static constexpr auto label = Label;

    // using register_description_type = RegisterDescription;
    using storage_type = StorageType;
    // TODO: assert that the sub ranges all fit within this range. make sure
    // that all the sub range's storage types also fit within this storage type
    using sub_bit_ranges = std::tuple<SubBitRanges...>;

    // NOTE: StorageType must be at least big enough to fit the range
    // [MSB,LSB]
    // TODO: the mask calcualtion should probably be templated on the
    // register's storage type. the storage type for this bit range might be an
    // enum, so templating the mask allows it to be the same type as the
    // register, which is useful since the mask and register value will be
    // operated on bitwise
    static constexpr auto mask
        = make_contiguous_bit_mask<StorageType, MSB, LSB>();

    // read the bits of this range from the given value. bits of this range
    // are shifted to align with the LSB of the storage type
    [[nodiscard]] static constexpr auto
    get(StorageType value)
    {
        return static_cast<StorageType>((value & mask) >> LSB);
    }

    // sets the bits of this range to the given value in the given storage type
    // instance.
    // NOTE: the bits in value are relative to the range, ie if the range is
    // [5,3] in an 8-bit integer, then value=0b0000'0101 will set this bit
    // pattern: 0bXX10'1XXX and leave the other bits (marked X) unchanged
    //             [54 3] <- bit range indices
    // it is probably an error if value has bits set outside this bit range
    // TODO: perhsps instead of taking a reference to the target, we should
    // take a copy, and return a new instance with the bits written into the
    // target. this would require users to assign the return value back to
    // their target variable
    static constexpr auto
    set(StorageType &target, StorageType value)
    {
        // TODO: we should do (mask & (value << LSB)) instead of just (value <<
        // LSB) so that the provided value is guaranteed to not affect other
        // bits outside this range
        target = static_cast<StorageType>(
            static_cast<StorageType>(target & ~mask)
            | static_cast<StorageType>(value << LSB));
    }
};

template <ConstexprString Label,
          std::unsigned_integral StorageType,
          std::unsigned_integral auto Address,
          typename... BitRanges>
struct register_description
    : bit_range<Label,
                StorageType,
                std::numeric_limits<StorageType>::digits - 1,
                0,
                BitRanges...>
{
    using storage_type = StorageType;
    using address_type = decltype(Address);
    static constexpr auto address = Address;

    using bit_ranges = std::tuple<BitRanges...>;

    // TODO: in the fucntions below, there may be some redundancy, since we
    // assert at declaration that all ids are unique, so any id that is found
    // later via lookup is guaranteed to be unique. therefore, we cannot have
    // any id ambiguity. idk how to best organize these assertions for
    // performance

    // TODO: this check might be redudant if we also check later when reading
    // that the requested bit range exists in this register by id; that check
    // will also probably be able to determine if multiple ranges with the same
    // id exist in this register
    // static_assert(mputils::typelist<BitRanges...>::contains_unique_ids(),
    // "the bit ranges in this register must all have unique ids");

    // with the updated mputils, it takes a lil more effort to check all bit
    // ranges are unique by label
    template <typename A, typename B>
    using LabelComparator = std::bool_constant<A::label == B::label>;

    // TODO: i kind of want to rename 'Typelist' to just 'List'. it is clear
    // List is a list of types since it is a typename template parameter
    template <typename Typelist>
    using TypesAreUniqueByLabel = std::bool_constant<
        std::tuple_size_v<Typelist>
        == std::tuple_size_v<
            make_unique_tuple_if<LabelComparator, Typelist>>>;

    static_assert(TypesAreUniqueByLabel<bit_ranges>::value);

    //

    // template <typename WrappedBitRangeLabel, typename BitRangeT>
    // using HasLabelEqualTo
    //     = std::bool_constant<BitRangeT::label == WrappedBitRangeLabel::value>;
    template <ConstexprString BitRangeLabel> struct HasLabelEqualTo
    {
        template <typename BitRangeT>
        using fn = std::bool_constant<BitRangeT::label == BitRangeLabel>;
    };

    // yields either the bit range type belonging to this register with label
    // equal to the target label, or void if no such bit range exists
    template <ConstexprString BitRangeLabel>
    using find_bit_range_by_label = decltype(
        []()
        {
                using FoundT
                    = find_type_if_q<HasLabelEqualTo<BitRangeLabel>, bit_ranges>;
                // using FoundT
                //     = regi::mputils::find_type_if<HasLabelEqualToTarget::template fn, bit_ranges>;

                if constexpr (std::is_same_v<FoundT, void>) {
                    return;
                }
                else
                {
                    return FoundT{};
                }
        }()
    );
};

int main() {
    
    using A = bit_range<"A"_L, std::uint8_t, 7, 6>;
    using B = bit_range<"B"_L, std::uint8_t, 5, 1>;
    using R = register_description<"R"_L, std::uint8_t, 9u, A, B>;

    using Result = R::find_bit_range_by_label<"A"_L>;
    static_assert(std::is_same_v<Result, A>);

    return 0;
}

#endif
