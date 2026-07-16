#include "regi/regi.hpp"

// NOTE: 'st' in the file name refers to 'storage type'; when computing the
// mask, the register's storage type must be large enough to fit the [MSB,LSB]
// range of the bit range

auto
main() -> int
{
    using A = regi::bit_range<"A", std::uint16_t, 14, 5>;
    using R = regi::register_description<"R", std::uint8_t, 1u, A>;

    // the register's storage type must be bigger than the bit range's storage
    // type

    auto x = A::mask<R::storage_type>;

    return 0;
}
