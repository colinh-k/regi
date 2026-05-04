#pragma once

#include <algorithm>
#include <utility>

#include "mpu6050.hpp"

struct simulated_mpu6050_registers
{
    simulated_mpu6050_registers() { this->reset(); }

    auto
    reset() -> void
    {
        std::ranges::fill(registers, 0);
        // ensure the registers start in the expected state
        registers[std::to_underlying(mpu6050::register_address::who_am_i)]
            = mpu6050::register_reset_values::who_am_i;

        registers[std::to_underlying(
            mpu6050::register_address::power_management_1)]
            = mpu6050::register_reset_values::power_management_1;
    }

    auto
    begin()
    {
        return registers.begin();
    }

    auto
    operator[](mpu6050::register_address address)
    {
        return registers[std::to_underlying(address)];
    }

    // one entry for each internal register in the device +1 since the last
    // register has address 117
    std::array<mpu6050::register_value_type, 117 + 1> registers;
};

// TODO: it is probably bad design to have this global declared in this header,
// and included in all the test case files. but idk another option rn so im
// going with it
static auto g_simulated_registers = simulated_mpu6050_registers{};
