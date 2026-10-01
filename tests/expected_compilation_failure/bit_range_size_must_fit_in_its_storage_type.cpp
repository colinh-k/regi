#include "regi/regi.hpp"

auto
main() -> int
{
    using A = regi::Range<"A", std::uint8_t, 8, 0>;
    A{};

    return 0;
}
