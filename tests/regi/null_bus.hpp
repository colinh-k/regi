#pragma once

#include <concepts>
#include <expected>

// implements the minimal interface for a regi bus concept. read/write both do
// nothing but return the default constructed values of the storage type
template <std::unsigned_integral RegisterStorageType, typename ErrorType>
struct null_bus
{
    using error_type = ErrorType;

    template <auto...>
    static auto
    read(auto...) -> std::expected<RegisterStorageType, error_type>
    {
        return {};
    }

    template <auto...>
    static auto
    write(auto...) -> std::expected<void, error_type>
    {
        return {};
    }
};
