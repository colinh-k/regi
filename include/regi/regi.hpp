#pragma once

#include <concepts>
#include <cstdint>
#include <limits>
#include <span>

#include <expected>

#include <tuple>

#include "regi/Range.hpp"
#include "regi/RangeProxy.hpp"
#include "regi/concepts.hpp"
#include "regi/identifier.hpp"
#include "regi/read.hpp"
#include "regi/ReadRequest.hpp"
#include "regi/Register.hpp"
#include "regi/Block.hpp"
#include "regi/write.hpp"
#include "regi/WriteRequest.hpp"
#include "regi/utility.hpp"

#include "tmcpp/consteval_string.hpp"
#include "tmcpp/tmcpp.hpp"

// TODO: add funcionality to specify access policy of bit fields, ie readonly,
// writeonly, etc. currently, everything is read-write
// TODO: we could also model more complex access behavior, like write to clear
// (? actually idk if this is a reasonable idea...)
// TODO: see if we can replace some static_assert() calls with c++20 concepts
// for nicer error messages
//
// TODO: note: when building the agregate read request type, remember that
// a user may read an entire register, in which case the bit_range id field
// would be empty. be sure to allow for this case
//
// TODO: look into using declval() and std::apply() in meta functions

// hardware register abstractions
