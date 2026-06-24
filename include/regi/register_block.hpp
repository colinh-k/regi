#pragma once

#include "regi/concepts.hpp"
#include "regi/mputils.hpp"

namespace regi
{

// a collection of registers all belonging to the same block, ie the same
// peripheral, accessible on the same bus interface
template <typename Bus, typename... RegisterDescriptions>
    requires(concepts::register_bus<Bus, RegisterDescriptions> and ...)
struct register_block
{
    using bus_type = Bus;

    // returns a register type to which the given bit range id belongs (note it may be the register itself, and thats ok)
    template <concepts::IsIdentifier Id>
    static consteval auto
    get_register_by_bit_range_id()
    {
        auto found = mputils::typelist<
            RegisterDescriptions...>::template get_by_id<Id>();
        using found_type = decltype(found);
        static constexpr auto n_found = std::tuple_size_v<found_type>;

        static_assert(
            n_found == 1,
            "the requested bit range does not belong to "
            "this register block, or the "
            "registers in this register block do not have unique ids");

        using register_description_type = std::tuple_element_t<0, found_type>;
        return register_description_type{};
    }
};

};  // namespace regi
