#pragma once

#include <algorithm>

#include "simulated_mpu6050_registers.hpp"
#include "mpu6050.hpp"

struct simulated_i2c_bus
{
    auto
    read([[maybe_unused]] mpu6050::i2c_device_address d_addr,
         mpu6050::register_address r_addr,
         std::span<mpu6050::register_value_type> data)
    {
        auto first
            = std::begin(g_simulated_registers) + std::to_underlying(r_addr);
        auto last = std::begin(g_simulated_registers)
                    + std::to_underlying(r_addr) + data.size();
        std::copy(first, last, std::begin(data));
        return mpu6050::status_code::ok;
    }

    auto
    write([[maybe_unused]] mpu6050::i2c_device_address d_addr,
          mpu6050::register_address r_addr,
          std::span<const mpu6050::register_value_type> data)
    {
        std::ranges::copy(data, std::begin(g_simulated_registers)
                                    + static_cast<std::size_t>(r_addr));
        return mpu6050::status_code::ok;
    }
};
