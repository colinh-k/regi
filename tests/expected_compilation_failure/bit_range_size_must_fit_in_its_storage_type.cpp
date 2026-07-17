#include "regi/regi.hpp"

auto
main() -> int
{
    using A = regi::bit_range<"A", std::uint8_t, 8, 0>;
    A{};

    return 0;
}
