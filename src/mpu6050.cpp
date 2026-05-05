#include "mpu6050.hpp"

auto
foo(void) -> int
{
    return 67;
}

namespace mpu6050
{

namespace utility
{

auto
concatenate_bytes(const std::uint8_t high, const std::uint8_t low)
    -> std::uint16_t
{
    return static_cast<std::uint16_t>((high << 8) | low);
};

};  // namespace utility

};  // namespace mpu6050
