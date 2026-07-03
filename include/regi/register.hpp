#pragma once

#include <concepts>
#include <cstdint>
#include <limits>
#include <tuple>
#include <utility>

#include "regi/bit_range.hpp"
#include "regi/concepts.hpp"
#include "regi/mputils.hpp"

namespace regi
{

// TODO: (general) is there some way to static assert with the format library ?
// it would be nicer to emit specific debug information, like which id did not
// belong to the register

// a collection of bit_range's with an address which describe a hardware
// register represented with type StorageType
// TODO: by marking the Address template param as unsigned_integral, we force
// the user to use unsigned literals, ie 10u instead of just 10, which might be
// annoying for a user. consider if we actually need this requirement
// TODO: allow the Address parameter to be a callable, which can compute the
// address at runtime. idk if this is possible, but it would make the interface
// more generic. for now, i dont need that kind of functionality. if we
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

    using bit_ranges = mputils::typelist<BitRanges...>;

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
        Typelist::size()
        == regi::mputils::make_unique_typelist_if<LabelComparator,
                                                  Typelist>::size()>;

    static_assert(TypesAreUniqueByLabel<bit_ranges>::value);

    //

    template <typename WrappedBitRangeLabel, typename BitRangeT>
    using HasLabelEqualTo
        = std::bool_constant<BitRangeT::label == WrappedBitRangeLabel::value>;
    // template <ConstexprString BitRangeLabel> struct HasLabelEqualTo
    // {
    //     template <typename BitRangeT>
    //     using fn = std::bool_constant<BitRangeT::label == BitRangeLabel>;
    // };

    // yields either the bit range type belonging to this register with label
    // equal to the target label, or void if no such bit range exists
    template <ConstexprString BitRangeLabel>
    using find_bit_range_by_label = decltype(
        []()
        {
            // // since this register is also a bit range, we must check if this label matches the requested label
            // if constexpr (BitRangeLabel == Label)
            // {
            //     return std::declval<register_description>();
            //     // return register_description{};
            // }
            // else
            // {
                // otherwise, search our sub ranges for any matches
                using WrappedBitRangeLabel = std::integral_constant<decltype(BitRangeLabel), BitRangeLabel>;
                using HasLabelEqualToTarget
                    = regi::mputils::bind_front<HasLabelEqualTo, WrappedBitRangeLabel>;
                // using FoundT
                //     = regi::mputils::find_type_if_q<HasLabelEqualTo<BitRangeLabel>, bit_ranges>;
                using FoundT
                    = regi::mputils::find_type_if<HasLabelEqualToTarget::template fn, bit_ranges>;

                if constexpr (std::is_same_v<FoundT, void>) {
                    return;
                }
                else
                {
                    return FoundT{};
                }
            // }
        }()
    );

#if 0
    template <ConstexprString BitRangeLabel>
    static consteval auto
    contains_bit_range()
    {
        // the requested bit range id might belong to this register (since
        // registers are also bit ranges)
        if constexpr (BitRangeLabel == Label)
        {
            return true;
        }
        else
        {
            // search fn potentially returns multiple bit ranges with the same
            // id, so the test reduces to checking this list is singular
            auto found = mputils::typelist<BitRanges...>::template get_by_id<
                BitRangeId>();
            using found_type = decltype(found);
            return std::tuple_size_v<found_type> == 1;
        }
    }

    template <concepts::IsIdentifier BitRangeId>
    static consteval auto
    get_bit_range_by_id()
    {
        auto found = mputils::typelist<BitRanges...>::template get_by_id<
            BitRangeId>();
        using found_type = decltype(found);
        static constexpr auto n_found = std::tuple_size_v<found_type>;

        static_assert(
            n_found == 1,
            "the requested bit range does not belong to this register, or the "
            "bit ranges in this register do not have unique ids");

        using bit_range_type = std::tuple_element_t<0, found_type>;
        return bit_range_type{};
    }
#endif
};

};  // namespace regi

// compiler explorer
#if 0

#include <concepts>
#include <expected>

namespace regi
{

namespace concepts
{

// TODO: rename to bit_range_interface ?
template <typename T>
concept has_mask = requires {
    { T::mask };
};

// a concept for a type that can read and write registers of the given type.
// the register type contains within it information about the underlying
// register value type (ie uint8,uint16, etc) and address type which can be
// used to address a particular register on the bus
// TODO: write the bus concept to allow reading and writing multiple registers
// at once, ie allow 'burst' io operations. for now, we only allow single
// registers to be read/written
// TODO: rename to register_bus_interface ?
// NOTE: we now require that the bus type T has an error_type member which
// defines what type is returned when the bus encounters an error
template <typename T, typename RegisterDescription>
concept register_bus = requires(
    typename RegisterDescription::storage_type value,
    typename RegisterDescription::address_type address) {
    typename T::error_type;
    {
        T::template read<RegisterDescription::mask>(address)
    } -> std::same_as<std::expected<typename RegisterDescription::storage_type,
                                    typename T::error_type>>;
    {
        T::template write<RegisterDescription::mask>(address, value)
    } -> std::same_as<std::expected<void, typename T::error_type>>;
};

// represents a type with an id field
template <typename T>
concept IsIdentifier = requires() {
    { T::id } -> std::convertible_to<std::size_t>;
};

template <template <typename...> typename T, typename S>
concept metafunction_for = requires { typename T<S>::type; };

// a type which accepts a single template parameter and yields a bool. useful
// to pass as predicates to tmp algorithms
template <template <typename...> typename T, typename Arg>
concept predicate_metafunction_for = requires {
    { T<Arg>::value } -> std::convertible_to<bool>;
};

// L is a tuple of types which will be passed to the metafunction
// TODO: this concept is not very well-posed; we need a better way to check
// that every argument we intend to pass to the quoted function is valid. im
// not rlly sure there is a good way to determine a 'valid' result, since any
// type is technically valid. all we need to check is that fn is a template
// member of T, that yields a type. think about it some more bc this may be
// what we have now... idk
// TODO: i arbitrarily use 'int' as the fn<> parameter since this will make
// sure fn<> can accept exactly one parameter (i think). this will give strange
// error messages if user supplies a non-conforming type, which is bad for the
// user experience
template <typename T>
concept quoted_metafunction = requires { typename T::template fn<int>; };

// binary metafunction intended to check if two types are equal
template <template <typename...> typename T, typename Arg1, typename Arg2>
concept comparator_metafunction = requires {
    { T<Arg1, Arg2>::value } -> std::convertible_to<bool>;
};



};  // namespace concepts

};  // namespace regi


#include <tuple>

#include <algorithm>
#include <array>
#include <string>

namespace regi
{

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

// TODO: should literals namespace be in a separate file ?
namespace literals
{

// '_L' for 'Label', which is the intended use case
template <ConstexprString Str>
consteval auto
operator""_L()
{
    return Str;
}

};  // namespace literals

};  // namespace regi


// we have to forward declare the typelist struct since we have to declare the
// std::tuple_lemeent specialization outside any namespace (im pretty sure)
namespace regi
{
namespace mputils
{

template <typename... T> struct typelist;

// needed for tuple_element specialization below
// classic rename implementation
template <class A, template <class...> class B> struct rename_impl;

template <template <class...> class A, class... T, template <class...> class B>
struct rename_impl<A<T...>, B>
{
    using type = B<T...>;
};

template <class A, template <class...> class B>
using rename = typename rename_impl<A, B>::type;
//

};  // namespace mputils
};  // namespace regi

// TODO: for next time: we will need to rewrite all our code that operates on
// std::tuple<> types and replace it with typelist<>. we will need to rewrite
// make_unique_tuple<> to work on typelists, and implement a replacement for
// std::tuple_size_v<> to work with typelist. then replace all the code that
// uses the std primitives
//
// TODO: UPDATE: (to above todo): ok i specialized std::tuple_size below, so
// that we dont have to rewrite our other code that relies on using
// std::tuple<> for typelists
//
// TODO: UPDATE (to above todo): ok now i think its best we create own own
// versions of std::tuple*<> utilities to work on typelist. i just need to
// implement tuple_cat() for typelist

#if 0
//
// custom specialization so typelist can work with std::tuple_element
// this should allow us to just work with typelist<> whenever we need to
// instantiate any types in our decltype(lambda()) hacks below. by avoiding
// std::tuple<>, we can instantiate typelists with void as one of its types
template <std::size_t I, typename... T>
struct std::tuple_element<I, regi::mputils::typelist<T...>>
{
    using typelist_as_tuple
        = regi::mputils::rename<regi::mputils::typelist<T...>, std::tuple>;
    using type = std::tuple_element_t<I, typelist_as_tuple>;
};

template <class... Types>
struct std::tuple_size<regi::mputils::typelist<Types...>>
    : std::integral_constant<std::size_t, sizeof...(Types)>
{
};
//
#endif

namespace regi
{

namespace mputils
{

// TODO: sometimes, we want to pass predicates/metafns to metafunctions here
// which accept nttps and/or typenames. currently, the user must wrap an nttp
// in a std::integral_constant<> in order to use the algorithms here. find out
// if it is possible to allow passing metafunctions (to algorithms such as
// find_type_if<>) which accept nttp, which would simplify user code

// TODO: i should add requires clauses/concepts to each template parameter
// where appropriate for better error messages

// TODO: since we typeically only want lists of bit ranges with unique ids,
// maybe just make a subclass that assumes it has unique ids. it can assert
// uniqueness at compile time, and simplify the interface for lookup by id
// (ie eliminate returning a tuple) since we know it either exists in the list
// or not (there can be no duplicates)

template <typename... Types> struct typelist
{
    consteval static auto
    size()
    {
        return sizeof...(Types);
    }

    consteval static auto
    is_empty()
    {
        return size() == 0;
    }

    // TODO: idk if this is rlly needed
    template <typename T>
    consteval static auto
    contains()
    {
        return std::disjunction<std::is_same<T, Types>...>::value;
    }
};

// replacement for std::tuple_element_t<> for typelist<>
template <std::size_t I, typename Typelist>
using typelist_type_at = std::tuple_element_t<I, rename<Typelist, std::tuple>>;

// useful to succintly define fold expression in typelist_cat
template <typename... Ts, typename... Us>
consteval auto
operator+(typelist<Ts...>, typelist<Us...>)
{
    return typelist<Ts..., Us...>{};
}

// checks that a given template parameter is a typelist<> with any template
// args inside
// TODO: i would like to move this concept to concepts.hpp but we need the
// declaration of struct typelist<>, which occurs in this header. idk the best
// way to reconcile this...
template <typename T>
concept is_typelist
    = requires { []<typename... Us>(typelist<Us...>) {}(std::declval<T>()); };

// given multiple typelist<T...> arguments, yields an alias for a single
// typelist<T...> which contains every type argument from each given typelist<>
template <typename... Typelists>
    requires(is_typelist<Typelists> and ...)
using typelist_cat
    = decltype([]() { return (Typelists{} + ... + typelist<>{}); }());

// https://stackoverflow.com/questions/55941964/how-to-filter-duplicate-types-from-tuple-c
// only keeps the last remaining duplicate element of the tuple
template <template <typename...> typename Comparator,
          typename T,
          typename... Rest>
    requires(concepts::comparator_metafunction<Comparator, T, Rest> and ...)
consteval auto
make_unique_typelist_if_impl(typelist<T, Rest...>)
{
    if constexpr ((Comparator<T, Rest>::value or ...))
    {
        return make_unique_typelist_if_impl<Comparator>(typelist<Rest...>{});
    }
    else
    {
        if constexpr (sizeof...(Rest) > 0)
        {
            using remaining
                = decltype(make_unique_typelist_if_impl<Comparator>(
                    typelist<Rest...>{}));
            return typelist_cat<typelist<T>, remaining>{};
        }
        else
        {
            return typelist<T>{};
        }
    }
}

// same as make_unique_tuple but two types T, U in TupleT are considered equal
// if Comparator<T, U>::value is true
template <template <typename...> typename Comparator, typename Typelist>
using make_unique_typelist_if
    = decltype(make_unique_typelist_if_impl<Comparator>(Typelist{}));

// for convenience
template <typename Typelist>
using make_unique_typelist = make_unique_typelist_if<std::is_same, Typelist>;

// returns a tuple of tuples, where tuple_i contains all the types in
// TypesWithId pack with the same id value
// TODO: maybe it would be better to supply a predicate/comparator which can be
// used to tell if two types are the same by id; this way, we dont require the
// provided types to have an 'id' field, which means the user can use it on
// types with fields with other names
// TODO: add a concept/requires() clause to constrain the template param
template <typename... TypesWithId>
consteval static auto
group_by_id()
{
    // move all types with the same id into their own tuple. this may result in
    // duplicates, which are removed below
    constexpr auto grouped_with_duplicates = std::tuple(
        [](auto target)
        {
            using TargetType = decltype(target);
            return std::tuple_cat(
                [](auto current)
                {
                    using CurrentType = decltype(current);
                    if constexpr (CurrentType::id == TargetType::id)
                    {
                        return std::tuple<CurrentType>{};
                    }
                    else
                    {
                        return std::tuple<>{};
                    }
                }(TypesWithId{})...);
        }(TypesWithId{})...);

    return make_unique_typelist_if_impl(grouped_with_duplicates);
}

// returns the first type in given typelist that satisfies the given predicate,
// or returns void if none found
// NOTE: Typelist is a tuple of types NOTE: the
// predicate parameter expects to recieve type tempalte parameters (ie NOT
// non-type template parameters). to use a predicate that expects an nttp, use
// the structural_constant wrapper below (see test cases for example)
// TODO: is there some way we can overload this alias (using requires() clauses
// ?) so that we can accept usual predicates and also predicates which are
// quoted metafunctions ? (idk if its even legal to overload an alias). this
// would make it easier for the user to construct predicates (ie using
// bind_front<>())
template <template <typename...> typename Predicate, typename Typelist>
    requires(is_typelist<Typelist>)
            using find_type_if
            = decltype([]<typename... Types>(typelist<Types...>)
                           requires(
                               concepts::predicate_metafunction_for<Predicate,
                                                                    Types>
                               and ...)
            {
                // we use conditional_t<> for brevity to select if each type
                // should be added to the list of types satisfying the
                // predicate
                using found_list = typelist_cat<typename std::conditional_t<
                    Predicate<Types>::value, typelist<Types>, typelist<>>...>;
                if constexpr (found_list::size() == 0)
                {
                    // nothing found; return void
                    return;
                }
                else
                {
                    // found at least 1, so return the first one.
                    // return std::tuple_element_t<0, found_list>{};
                    return typelist_type_at<0, found_list>{};
                }
            }(Typelist{}));

// same as normal version, but accepts a quoted meta function as the predicate
template <concepts::quoted_metafunction QuotedPredicate, typename Typelist>
using find_type_if_q = find_type_if<QuotedPredicate::template fn, Typelist>;

// TODO: in most of these metafunctions, we instantiate a tuple like
// tuple<...>{}. in doing so, we implicitly require that none of the types in
// that tuple are void; if they are, a compiler error is generated. SOLUTION:
// to fix this issue, we instantiate typelist<...>{} which places no
// restriction on the type args when instantiated. then, we conver the typelist
// to a tuple without instantiating
// TODO: we probably dont need to rename<> to std::tuple anymore, since
// typelist<> can handle most lists of types the user expects
template <template <typename...> typename Fn, typename Typelist>
using transform
    = decltype([]<typename... Types>(typelist<Types...>)
                   requires(concepts::metafunction_for<Fn, Types> and ...)
               { return typelist<typename Fn<Types>::type...>{}; }(
                   Typelist{}));

// takes a template metafn that accepts multiple template arguments
// FnT and some of those arguments Args. the member fn is a new
// template which accepts the remaining arguments Remaining which are passed as
// the arguments to FnT after Args, ie as FnT<Args..., Remaining...>
// TODO: using the bound metafunction fn requires syntax like
// 'bind<P,U>::template fn'. instead, we could have an alias called 'invoke'
// which automatically converts a bound metafn to its inner fn member.... idk
// look at boost mp11 for inspo
template <template <typename...> typename FnT, typename... Args>
struct bind_front
{
    // NOTE: idk why the following does not work, but creating a nested struct
    // (as below) does work
    //
    // template <typename... Remaining> using fn = FnT<Args..., Remaining...>;

    template <typename... Remaining> struct apply
    {
        using type = FnT<Args..., Remaining...>;
    };

    template <typename... Remaining>
    using fn = typename apply<Remaining...>::type;
};

// call a quoted metafn Fn with arguments T
template <typename Fn, typename... T>
    requires(concepts::quoted_metafunction<Fn>)
using invoke = typename Fn::template fn<T...>;

// turns a non-quoted metafunction into a quoted metafunction suitable to be
// passed to invoke<>. mainly for convenience
template <template <typename...> typename Fn> struct quote
{
    template <typename... ArgsT> using fn = Fn<ArgsT...>;
};

};  // namespace mputils

};  // namespace regi




#include <concepts>
#include <cstdint>
#include <limits>

namespace regi
{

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

// T must be big enough to fit the range [MSB,LSB]. RegisterType must be big
// enough to fit the range as well, but it can be larger, which is conveneient
// for combining ranges of smaller sizes into a larger register size
// TODO: instead of MSB/LSB, maybe we should specify the range with LSB and
// size ?
// TODO: i think we actually need the storage type for bit ranges, so we can
// specify enum values. if an enum is provided, then reading or writing enum
// values should work better with user code
//
// TODO: the user interface would be better if instead of requiring the user to
// specify the register to which each bit range belongs, we require the user to
// specify which bit ranges belong to the register descipriton during the
// declaration of that register. this way we can avoid passing the register
// type to each bit range, and instead only pass each bit range type once to
// the register. the only issue is idk how to access the register descipriotn
// from the bit range, ie the user will call read() on a field type, and we
// must somehow determine which register to which the range belongs in order to
// call read() on the bus and ultimately read the bit range value
//
// TODO: somehow we need to constrain what types Id is allowed to be... it
// should be unique among ranges in a register, right ? it should not be types
// like int, double, etc; it should be a struct like 'struct MyBitRangeId1'
//
// TODO: i noticed that when MSB < LSB, the static assertion occurs when the
// register_description type gets used, which is a bit strange. i would prefere
// if it occurred when the bit_range type alias gets declared, but that might
// not be possible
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

};  // namespace regi


#include <concepts>
#include <cstdint>
#include <limits>
#include <tuple>
#include <utility>

 
namespace regi
{

// TODO: (general) is there some way to static assert with the format library ?
// it would be nicer to emit specific debug information, like which id did not
// belong to the register

// a collection of bit_range's with an address which describe a hardware
// register represented with type StorageType
// TODO: by marking the Address template param as unsigned_integral, we force
// the user to use unsigned literals, ie 10u instead of just 10, which might be
// annoying for a user. consider if we actually need this requirement
// TODO: allow the Address parameter to be a callable, which can compute the
// address at runtime. idk if this is possible, but it would make the interface
// more generic. for now, i dont need that kind of functionality. if we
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

    using bit_ranges = mputils::typelist<BitRanges...>;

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
        Typelist::size()
        == regi::mputils::make_unique_typelist_if<LabelComparator,
                                                  Typelist>::size()>;

    static_assert(TypesAreUniqueByLabel<bit_ranges>::value);

    //

    template <typename WrappedBitRangeLabel, typename BitRangeT>
    using HasLabelEqualTo
        = std::bool_constant<BitRangeT::label == WrappedBitRangeLabel::value>;
    // template <ConstexprString BitRangeLabel> struct HasLabelEqualTo
    // {
    //     template <typename BitRangeT>
    //     using fn = std::bool_constant<BitRangeT::label == BitRangeLabel>;
    // };

    // yields either the bit range type belonging to this register with label
    // equal to the target label, or void if no such bit range exists
    template <ConstexprString BitRangeLabel>
    using find_bit_range_by_label = decltype(
        []()
        {
            // // since this register is also a bit range, we must check if this label matches the requested label
            // if constexpr (BitRangeLabel == Label)
            // {
            //     return std::declval<register_description>();
            //     // return register_description{};
            // }
            // else
            // {
                // otherwise, search our sub ranges for any matches
                using WrappedBitRangeLabel = std::integral_constant<decltype(BitRangeLabel), BitRangeLabel>;
                using HasLabelEqualToTarget
                    = regi::mputils::bind_front<HasLabelEqualTo, WrappedBitRangeLabel>;
                // using FoundT
                //     = regi::mputils::find_type_if_q<HasLabelEqualTo<BitRangeLabel>, bit_ranges>;
                using FoundT
                    = regi::mputils::find_type_if<HasLabelEqualToTarget::template fn, bit_ranges>;

                if constexpr (std::is_same_v<FoundT, void>) {
                    return;
                }
                else
                {
                    return FoundT{};
                }
            // }
        }()
    );

#if 0
    template <ConstexprString BitRangeLabel>
    static consteval auto
    contains_bit_range()
    {
        // the requested bit range id might belong to this register (since
        // registers are also bit ranges)
        if constexpr (BitRangeLabel == Label)
        {
            return true;
        }
        else
        {
            // search fn potentially returns multiple bit ranges with the same
            // id, so the test reduces to checking this list is singular
            auto found = mputils::typelist<BitRanges...>::template get_by_id<
                BitRangeId>();
            using found_type = decltype(found);
            return std::tuple_size_v<found_type> == 1;
        }
    }

    template <concepts::IsIdentifier BitRangeId>
    static consteval auto
    get_bit_range_by_id()
    {
        auto found = mputils::typelist<BitRanges...>::template get_by_id<
            BitRangeId>();
        using found_type = decltype(found);
        static constexpr auto n_found = std::tuple_size_v<found_type>;

        static_assert(
            n_found == 1,
            "the requested bit range does not belong to this register, or the "
            "bit ranges in this register do not have unique ids");

        using bit_range_type = std::tuple_element_t<0, found_type>;
        return bit_range_type{};
    }
#endif
};

};  // namespace regi

auto main() -> int {
    return 0;
}
#endif
