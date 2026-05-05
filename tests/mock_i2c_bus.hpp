#pragma once

#include <algorithm>

#include "mock_mpu6050_registers.hpp"
#include "mpu6050.hpp"

struct mock_i2c_bus
{
    auto
    read([[maybe_unused]] mpu6050::i2c_device_address d_addr,
         mpu6050::register_address r_addr,
         std::span<mpu6050::register_value_type> data)
        -> std::expected<void, mpu6050::error_code>
    {
        auto first = std::begin(registers) + std::to_underlying(r_addr);
        auto last
            = std::begin(registers) + std::to_underlying(r_addr) + data.size();
        std::copy(first, last, std::begin(data));
        return {};
    }

    auto
    write([[maybe_unused]] mpu6050::i2c_device_address d_addr,
          mpu6050::register_address r_addr,
          std::span<const mpu6050::register_value_type> data)
        -> std::expected<void, mpu6050::error_code>
    {
        std::ranges::copy(data, std::begin(registers)
                                    + static_cast<std::size_t>(r_addr));
        return {};
    }

    // NOTE: i chose to make this a static member of the bus struct since we
    // need the device driver to be able to default construct the bus object
    // without parameters, and we also need the test code to have access to
    // these registers. note these registers cant be class variables since then
    // the test code and driver code would be operating on different instances,
    // which is hard for the test code to verify. additionally, a static is
    // better than a global since we can #include this struct in multiple test
    // files without violating ODR
    inline static mock_mpu6050_registers registers = {};
};
