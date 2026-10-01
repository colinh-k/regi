#include "regi/regi.hpp"

auto
main() -> int
{
    using A = regi::Range<"A", std::uint16_t, 5>;

    auto target = std::uint8_t{ 0 };
    constexpr auto value = A::storage_type{ 0xFF };

    A::set(target, value);

    return 0;
}
