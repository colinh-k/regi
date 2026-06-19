#pragma once

#include <concepts>
#include <cstdint>
#include <limits>
#include <span>

#include <expected>

#include <tuple>

// TODO: add funcionality to specify access policy of bit fields, ie readonly,
// writeonly, etc. currently, everything is read-write
// TODO: we could also model more complex access behavior, like write to clear
// (? actually idk if this is a reasonable idea...)
// TODO: see if we can replace some static_assert() calls with c++20 concepts
// for nicer error messages
//
// TODO: note: when building the agregate read request type, remember that
// a user may read an entire register, in which case the bit_range id field
// would be empty. be sure to allow for this case

// hardware register abstractions
namespace regi
{

namespace mputils
{

// TODO: since we typeically only want lists of bit ranges with unique ids,
// maybe just make a subclass that assumes it has unique ids. it can assert
// uniqueness at compile time, and simplify the interface for lookup by id
// (ie eliminate returning a tuple) since we know it either exists in the list
// or not (there can be no duplicates)
template <typename... Types> struct typelist
{
    consteval static auto
    is_empty()
    {
        return sizeof...(Types) == 0;
    }

    // TODO: idk if this is rlly needed
    template <typename T>
    consteval static auto
    contains()
    {
        return std::disjunction<std::is_same<T, Types>...>::value;
    }

    // returns a tuple of types in Types all of which have the given id
    // NOTE: this fn assumes each type T in Types has a member T::id
    // TODO: perhaps this should be in a subclass of typelist ? or maybe js a
    // freestanding function
    template <auto Id>
    consteval static auto
    get_by_id()
    {
        // helper that returns a tuple of the type if it matches the id
        const auto type_if_matches_id = [](auto type)
        {
            if constexpr (decltype(type)::id == Id)
            {
                return std::tuple<decltype(type)>{};
            }
            else
            {
                return std::tuple<>{};
            }
        };
        return std::tuple_cat(type_if_matches_id(Types{})...);
    }

    // returns true if this list contains a type with the given id
    // TODO: this could probably be rewritten for performance (?)
    template <auto Id>
    consteval static auto
    contains_id()
    {
        const auto found = get_by_id<Id>();
        using found_type = decltype(found);
        return std::tuple_size_v<found_type> > 0;
        // return std::disjunction<std::is_same<T, Types>...>::value;
    }

    consteval static auto
    contains_unique_ids()
    {
        auto foo = [](auto head, auto... tail)
        {
            if constexpr (sizeof...(tail) == 0)
            {
                return true;
            }
            else
            {
                const auto head_id = decltype(head)::id;

                using TailList = typelist<decltype(tail)...>;
                const auto tail_contains_head
                    = TailList::template contains_id<head_id>();
                const auto tail_contains_unique_ids
                    = typelist<decltype(tail)...>::contains_unique_ids();

                return (not tail_contains_head) and tail_contains_unique_ids;
            }
        };
        return foo(Types{}...);
    }
};

};  // namespace mputils

// error code type returned by the bus when it cannot complete the io operation
// TODO: add more generic error cases
// TODO: is there a way to let the user specify the bus error type (in the bus
// concept below) ? (maybe a template parameter). if so, it would allow the
// user to create their own types for their application, without having to rely
// on this type
enum class bus_error : std::uint8_t
{
    error,
    timeout,
};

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
template <typename T, typename RegisterDescription>
concept register_bus = requires(
    typename RegisterDescription::storage_type value,
    typename RegisterDescription::address_type address) {
    {
        T::template read<RegisterDescription::mask>(address)
    } -> std::same_as<
        std::expected<typename RegisterDescription::storage_type, bus_error>>;
    {
        T::template write<RegisterDescription::mask>(address, value)
    } -> std::same_as<std::expected<void, bus_error>>;
};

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
template <auto Id,
          std::unsigned_integral StorageType,
          std::size_t MSB,
          std::size_t LSB,
          typename... SubBitRanges>
struct bit_range
{
    static constexpr auto id = Id;

    // using register_description_type = RegisterDescription;
    using storage_type = StorageType;
    // TODO: assert that the sub ranges all fit within this range. make sure
    // that all the sub range's storage types also fit within this storage type
    using sub_bit_ranges = mputils::typelist<SubBitRanges...>;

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

// a collection of bit_range's with an address which describe a hardware
// register represented with type T
// TODO: by marking the Address template param as unsigned_integral, we force
// the user to use unsigned literals, ie 10u instead of just 10, which might be
// annoying for a user. consider if we actually need this requirement
// TODO: allow the Address parameter to be a callable, which can compute the
// address at runtime. idk if this is possible, but it would make the interface
// more generic. for now, i dont need that kind of functionality
template <auto Id,
          std::unsigned_integral StorageType,
          std::unsigned_integral auto Address,
          typename... BitRanges>
struct register_description
    : bit_range<Id,
                StorageType,
                std::numeric_limits<StorageType>::digits - 1,
                0,
                BitRanges...>
{
    using storage_type = StorageType;
    using address_type = decltype(Address);
    static constexpr auto address = Address;

    using bit_ranges_type = std::tuple<BitRanges...>;

    // TODO: in the fucntions below, there may be some redundancy, since we
    // assert at declaration that all ids are unique, so any id that is found
    // later via lookup is guaranteed to be unique. therefore, we cannot have
    // any id ambiguity. idk how to best organize these assertions for
    // performance

    // TODO: this check might be redudant if we also check later when reading
    // that the requested bit range exists in this register by id; that check
    // will also probably be able to determine if multiple ranges with the same
    // id exist in this register
    static_assert(mputils::typelist<BitRanges...>::contains_unique_ids(),
                  "the bit ranges in this register must all have unique ids");

    template <auto BitRangeId>
    static consteval auto
    contains_bit_range_by_id()
    {
        // search fn potentially returns multiple bit ranges with the same id,
        // so the test reduces to checking this list is singular
        auto found = mputils::typelist<BitRanges...>::template get_by_id<
            BitRangeId>();
        using found_type = decltype(found);
        return std::tuple_size_v<found_type> == 1;
    }

    template <auto BitRangeId>
    static consteval auto
    get_bit_range_by_id()
    {
        // TODO: is there some way to static assert with the format library ?
        // it
        // would be nicer to emit specific debug information, like which id did
        // not belong to the register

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
};

// a collection of registers all belonging to the same block, ie the same
// peripheral, accessible on the same bus interface
template <typename Bus, typename... RegisterDescriptions>
    requires(register_bus<Bus, RegisterDescriptions> and ...)
struct register_block
{
    using bus_type = Bus;
};

template <auto... BitRangeIds> struct read_request
{
    template <auto Id>
    consteval static auto
    contains()
    {
        return ((Id == BitRangeIds) or ... or false);
    }
};

// NOTE: an object which represents a single bit range in a single register.
// the underlying register value must exist for the lifetime of this object
template <typename RegisterStorageType, typename BitRange>
struct bit_range_proxy
{
    using storage_type = typename BitRange::storage_type;

    RegisterStorageType &register_value;

    constexpr explicit bit_range_proxy(RegisterStorageType &r)
        : register_value{ r }
    {
    }

    // TODO: determine if this is necessary; idk but i think by deleting this
    // ctor, we forbid users from constructing this object using a temporary,
    // which will go out of scope probably before we ever attempt to use this
    // object (right ?)
    constexpr bit_range_proxy(RegisterStorageType &&r) = delete;

    constexpr
    operator storage_type() const
    {
        return BitRange::get(register_value);
    }

    constexpr auto
    operator=(const storage_type bit_range_value)
    {
        BitRange::set(register_value, bit_range_value);
    }
};

// NOTE: models a concrete register. the values of its fields can be directly
// modified
template <typename RegisterDescription, typename ReadRequest>
struct register_proxy
{
    using storage_type = typename RegisterDescription::storage_type;
    storage_type register_value;

    template <auto Id>
    constexpr auto
    get()
    {
        // TODO: we should check that the given Id is in the read request for
        // this reg proxy
        // is there some way to do that at compile time ? there should be: we
        // know what id the user requested, and we know what valid ids there
        // are, so we just have to check Id exists in ReadRequest
        static_assert(ReadRequest::template contains<Id>(),
                      "requested bit_range id was not present in the read "
                      "request for this register proxy");

        using BitRange
            = decltype(RegisterDescription::template get_bit_range_by_id<
                       Id>());
        return bit_range_proxy<storage_type, BitRange>{ register_value };
    }

#if 0
    template <typename IdType>
    constexpr auto
    operator[](const IdType &)
    {
        // TODO: needs to be wrapped in decltype() like in get() above
        using BitRange = RegisterDescription::template get_bit_range_by_id<
            IdType::bit_range_id>();
        return bit_range_proxy<storage_type, BitRange>{ register_value };
    }
#endif
};

// returns the bits of BitRange from the given register, using the given bus
// interface
// TODO: shouldnt the return type be the same as the BitRange's storage type ?
// so it can be an enum ?
// NOTE: to support multiple reads, we return a tuple (inside the
// std::expected) of the bit ranges in order, so users should use structured
// bindings to unpack
// TODO: returning a tuple is error prone: the user must refer to values in the
// same order as provided in the template parameter pack. it would be better to
// return an object that can perform lookups by name or by id/tag (this would
// require bit ranges to have an id/tag)
template <typename RegisterDescription, typename Bus, auto... BitRangeIds>
auto
read(read_request<BitRangeIds...>)
// -> std::expected<
//     typename BitRanges::register_description_type::storage_type,
//     bus_error>
{
    static_assert(sizeof...(BitRangeIds) > 0,
                  "at least 1 bit range id is required to perform a read");

    // TODO: omg this looks so hacky..
    const auto bit_ranges = std::tuple_cat(
        std::tuple<decltype(RegisterDescription::template get_bit_range_by_id<
                            BitRangeIds>())>{}...);

    // note: we wrap this in an immediately-invoked lambda since we
    // want to use BitRanges as a parameter pack
    // TODO: since updating to return a proxy, we no longer actually need the
    // bit range ids (the caller needs them to read the ranges of interest from
    // the proxy). we can probably remove this lambda wrapper, and the
    // BitRangeIds param. UPDATE: actually we still need it to calculate the
    // bit mask
    // TODO: when we refactor to allow reg-id/range-id pairs, we might need the
    // bit range ids back but idk,,,,
    // TODO: perhaps a better interface would be: the caller asks for a certain
    // list of registers to be read, then we return a register proxy for each
    // register. then the caller can extract the ranges from their register...
    // but this goes against everything we have been building toward
    //
    // TODO: what happens when a caller asks for an id from the proxy that was
    // not specified in the read() call ? idk; it seems like it should be an
    // error, but currently, there is no way to prevent a user from doing that
    // TODO: (about above todo) it SHOULD be an error, since ranges which are
    // not specified in the read request will NOT be read via the bus, provided
    // the bus is implemented as expected by the user (ie only returning the
    // regsiter value after applying the mask)
    return []<typename... BitRanges>(std::tuple<BitRanges...>)
    {
        constexpr auto total_mask = (BitRanges::mask | ...);

        return Bus::template read<total_mask>(RegisterDescription::address)
            .transform(
                [](const auto reg_value)
                {
                    return register_proxy<RegisterDescription,
                                          read_request<BitRangeIds...>>{
                        reg_value
                    };
                });
    }(bit_ranges);

#if 0
    // TODO: add functionality to allow reading from multiple registers

    // TODO: if we make register_description inherit from bit_range, we should
    // add a note that register_descriptions are also accepted to perform a
    // read
    static_assert(sizeof...(BitRanges) > 0,
                  "at least 1 bit range is required to perform a read");

    using FirstBitRange = std::tuple_element_t<0, std::tuple<BitRanges...>>;
    // NOTE: for now, we assume register_descriptions with the same address are
    // equivalent.
    // TODO: is there a better test to check all the ranges belong to the same
    // register ?
    static_assert(((BitRanges::register_description_type::address
                    == FirstBitRange::register_description_type::address)
                   and ...),
                  "all bit ranges must belong to the same register for a read "
                  "operation");

    // TODO: do we have to set a default value for the mask expansion, ie
    // storage_type{} ? i think this is only necessary if we pass zero bit
    // ranges... remember to chagne this in write() if we change it here
    constexpr auto total_mask = (BitRanges::mask | ...);

    return Bus::template read<total_mask>(
               FirstBitRange::register_description_type::address)
        .transform(
            [](const auto reg_value)
            {
                // read each bit range from the register value
                return std::tuple{ BitRanges::get(reg_value)... };
            });
#endif
}

// NOTE: value is the value of the bit range that will be written (not shifted
// to the range's position in the register)
// TODO: decide if we want to use a requires() clause or static_assert() to
// assert the list of bitranges is nonempty. static assert lets us emit an
// error message, so that might be better, but requires is cooler imo
template <typename Bus, typename... BitRanges>
    requires(sizeof...(BitRanges) > 0)
auto
write(typename BitRanges::storage_type... values)
{
    using FirstBitRange = std::tuple_element_t<0, std::tuple<BitRanges...>>;
    static_assert(
        ((BitRanges::register_description_type::address
          == FirstBitRange::register_description_type::address)
         and ...),
        "all bit ranges must belong to the same register for a write "
        "operation");

    // TODO: when we implment access policies, check before writing that the
    // requested configuration does not result in a read-modify-write if the
    // register is write-only. a rmw happens when the mask does not extend to
    // the entire register, so the bus will see that we do not touch some bits,
    // which means the bus must first read the current register value so
    // unintended bits do not get overwritten
    // TODO: find out if it is guaranteed that all unsigned_integral types are
    // initialzed to 0 with {} initialization (i think they are)
    auto reg_value =
        typename FirstBitRange::register_description_type::storage_type{};
    (BitRanges::set(reg_value, values), ...);
    constexpr auto total_mask = (BitRanges::mask | ...);

    return Bus::template write<total_mask>(
        FirstBitRange::register_description_type::address, reg_value);
}

};  // namespace regi
