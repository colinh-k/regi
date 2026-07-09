#pragma once

#include <tuple>

#include "regi/bit_range_proxy.hpp"
#include "regi/concepts.hpp"

#include "tmcpp/tmcpp.hpp"

#if 0

namespace regi
{

// NOTE: models a concrete register. the values of its fields can be directly
// modified
// NOTE: i am going to update this to model multiple registers
template <typename RegisterBlock, typename ReadRequest> struct register_proxy
{
    // using storage_type = typename RegisterDescription::storage_type;
    // storage_type register_value;

#if 0
    // return a tuple where element i has type storage_type for one of the
    // register descriptions in the read request. each storage_type appears
    // exactly once for each reg desc in the request, but in unspecified order
    using storage_types = decltype([]<typename... IdGroups>(std::tuple<IdGroups...>)
        {
            // each IdGroup is a tuple of ids which all share the same register
            // id, but maybe different bit_range ids
            // NOTE: we assume each IdGroup is nonempty
            // < < {r1,b1}, {r2,b2} >, < {...}, {...} >, >
            //
            // this lambda returns a tuple of
            // RegisterDescription::storage_type, exactly one for each reg desc
            // in the request
            return std::tuple_cat(
                []<typename IdGroup>(std::tuple<IdGroup>)
                {
                    // just use the first type in this group to identify the
                    // register descirption; all types in this group should
                    // have the same reg desc id
                    using first_id_type = std::tuple_element_t<0, IdGroup>;
                    using register_description_type
                        = RegisterBlock::template get_bit_range_by_id<
                            first_id_type::id>();
                    return std::tuple<
                        typename register_description_type::storage_type>{};
                }(IdGroups{})...);
        }(ReadRequest::group_by_register()));
    storage_types register_values;

    using registers = int;
#endif

#if 0
    template <typename Id>
    constexpr auto
    get()
    {
        // TODO: we should check that the given Id is in the read request for
        // this reg proxy
        // is there some way to do that at compile time ? there should be: we
        // know what id the user requested, and we know what valid ids there
        // are, so we just have to check Id exists in ReadRequest
        static_assert(ReadRequest::template contains<Id>(),
                      "requested id was not present in the read "
                      "request for this register proxy");

        using BitRange
            = decltype(RegisterBlock::template get_bit_range_by_id<Id>());
        return bit_range_proxy<BitRange, int>{ register_values };
    }
#endif

    template <typename Id>
    consteval auto
    get_index_into_register_values()
    {
    }

    // template <auto Id>
    // consteval auto
    // get_bit_range_by_id()
    // {
    //     constexpr auto foo =
    // }

    template <typename IdT>
    using get_register_type
        = decltype(RegisterBlock::template get_register_by_bit_range_id<
                   IdT>());

    // returns a tuple where each element is a regi::Register type which
    // contains at least one BitRange in the request. each Register appears
    // exactly once, but in an unspecified order
    consteval static auto
    get_register_types()
    {
        // NOTE: since mutliple bit ranges may belong to the same register, we
        // might have multiple register types in this tuple, which is why we
        // remove duplicates below
        // NOTE: the return type is a tuple where each element is a Register
        using register_types
            = tmcpp::transform<get_register_type, typename ReadRequest::ids>;
        // TODO: perhaps we should change the tmcpp::make_unique_tuple() fn
        // to be a type alias, so we can pass it a type and return a type
        // without having to use decltype() here...
        // TODO: also the fn name might be changed to remove_duplicate_types
        // (since thats usually what we use it for i think) ?
        // TODO: (MAJOR): i just changed this to make_unique_tuple<> but i
        // think we should make them unique based on their internal id, which
        // would require make_unique_tuple_if<>
        using unique_register_types
            = tmcpp::make_unique_typelist<register_types>;
        return unique_register_types{};
#if 0
        using ids_tuple = typename ReadRequest::ids;
// iterate over each id in the request. return a tuple of bit ranges
        return std::apply(
            []<concepts::IsIdentifier... Ids>(const Ids... ids)
            {
                return std::tuple_cat(
                    []<concepts::IsIdentifier Id>(const Id id)
                    {
                        using br
                            = decltype(RegisterBlock::
                                           template get_register_by_bit_range_id<
                                               Id>());
                        return std::tuple<br>{};
                    }(ids)...);
            },
            ids_tuple{});
#endif
    }

    template <concepts::IsIdentifier Id>
    consteval static auto
    my_comparator()
    {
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

};  // namespace regi
#endif
