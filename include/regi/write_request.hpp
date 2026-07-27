#pragma once

#include "regi/register_block_proxy.hpp"

#include "tmcpp/tmcpp.hpp"

namespace regi
{

// for semantic consistency, we define a write_request to be a
// register_block_proxy under-the-hood
template <typename RegisterBlock, tmcpp::consteval_string... Labels>
using write_request
    = register_block_proxy<read_request<RegisterBlock, Labels...>>;

};  // namespace regi

// NOTE: below are some old notes i thought might be useful for later, to make
// sure we considered some edge cases
//
// idea:
// 1. for each bit range label, get the register type to which it belongs
// 2. remove duplicate register types from above list
// 3. instantiate a tuple of RegisterValue, one for each unique register
// type found. this will hold the actual register value
//
// ACTUALLY, i believe the lookup step below needs to happen in the
// register_block_proxy... since the user will be calling get<label> to
// retrieve a bit range proxy
// 4. when a user asks for a reference to a bit range by label:
//      1. iterate over RegisterValue tuple and ask each register_type if
//      it contains the requested bit range by label
//      2. ALSO: make sure to check that the requested label exists in the
//      BitRangeLabels pack; if it does not, then it is a user error, since
//      the
//      3. if found, return a bit range proxy using the value stored with
//      that register_type. otherwise, assert an error has occurred
