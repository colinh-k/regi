#pragma once

#include <array>
#include <expected>

// useful for testing. impelenmts read/write to/from a static array with given
// fixed size
template <typename RegisterStorageType,
          typename ErrorType,
          std::size_t NRegisters>
struct mock_bus
{
    using error_type = ErrorType;

    inline static std::array<RegisterStorageType, NRegisters> data;

    template <RegisterStorageType Mask>
    static auto
    read(std::size_t address) -> std::expected<RegisterStorageType, error_type>
    {
        return data.at(address);
    }

    template <RegisterStorageType Mask>
    static auto
    write(std::size_t address, RegisterStorageType value)
        -> std::expected<void, error_type>
    {
        data.at(address) = value;

        return {};
    }
};
