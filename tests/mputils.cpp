#include "regi/mputils.hpp"
#include "regi/constexpr_string.hpp"

#include <gtest/gtest.h>

#include <type_traits>

template <typename A, typename B> using Equivalent = std::is_same<A, B>;

TEST(mputils, bind)
{
    // using Types = std::tuple<float, double, bool, int, unsigned>;
    using EquivalentToInt = regi::mputils::bind_front<Equivalent, int>;

    static_assert(regi::mputils::invoke<EquivalentToInt, int>::value);
    static_assert(not regi::mputils::invoke<EquivalentToInt, float>::value);
}

TEST(mputils, find_type_if)
{
    using Types = std::tuple<float, bool, double, bool, int, unsigned, bool>;
    using EquivalentToInt = regi::mputils::bind_front<Equivalent, int>;
    using EquivalentToBool = regi::mputils::bind_front<Equivalent, bool>;
    using EquivalentToLong = regi::mputils::bind_front<Equivalent, long>;

    using FoundInt
        = regi::mputils::find_type_if<EquivalentToInt::template fn, Types>;
    static_assert(std::tuple_size_v<FoundInt> == 1);

    using FoundBool
        = regi::mputils::find_type_if<EquivalentToBool::template fn, Types>;
    static_assert(std::tuple_size_v<FoundBool> == 3);

    using FoundLong
        = regi::mputils::find_type_if<EquivalentToLong::template fn, Types>;
    static_assert(std::tuple_size_v<FoundLong> == 0);
}

//
template <typename WrappedLabel, typename LabeledT> struct HasLabelEqualTo
{
    static constexpr auto value = LabeledT::label == WrappedLabel::value;
};

// some arbitrary struct that has a label member
template <regi::ConstexprString Label> struct LabeledType
{
    static constexpr auto label = Label;
};

// this test represents how i intend to use these constructs in regi
TEST(mputils, find_type_if_using_constexpr_string_label)
{
    using namespace regi::literals;

    constexpr auto target_label = "target"_cs;
    using TargetT = regi::mputils::structural_constant<target_label>;
    using HasLabelEqualToTarget
        = regi::mputils::bind_front<HasLabelEqualTo, TargetT>;

    using List1T
        = std::tuple<LabeledType<"one"_cs>, LabeledType<"five"_cs>,
                     LabeledType<"target"_cs>, LabeledType<"peanut"_cs>>;
    using List2T
        = std::tuple<LabeledType<"one"_cs>, LabeledType<"five"_cs>,
                     LabeledType<"target"_cs>, LabeledType<"peanut"_cs>,
                     LabeledType<"target"_cs>>;

    using Found1T
        = regi::mputils::find_type_if<HasLabelEqualToTarget::template fn,
                                      List1T>;
    using Found2T
        = regi::mputils::find_type_if<HasLabelEqualToTarget::template fn,
                                      List2T>;

    static_assert(std::tuple_size_v<Found1T> == 1);
    static_assert(std::tuple_size_v<Found2T> == 2);
}

//
