#include "regi/regi.hpp"

auto
main() -> int
{
    using X = regi::bit_range<"X", std::uint16_t, 13, 9>;
    using XX = regi::bit_range<"X", std::uint16_t, 7, 0>;

    using R = regi::register_description<"R", std::uint16_t, 0x34u, X, XX>;
    [[maybe_unused]] constexpr auto r = R{};

    return 0;
}
