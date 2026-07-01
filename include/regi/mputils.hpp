#pragma once

#include "regi/concepts.hpp"
#include <tuple>

// we have to forward declare the typelist struct since we have to declare the
// std::tuple_lemeent specialization outside any namespace (im pretty sure)
namespace regi
{
namespace mputils
{

template <typename... T> struct typelist;

// needed for tuple_element specialization below
// classic rename implementation
template <class A, template <class...> class B> struct rename_impl;

template <template <class...> class A, class... T, template <class...> class B>
struct rename_impl<A<T...>, B>
{
    using type = B<T...>;
};

template <class A, template <class...> class B>
using rename = typename rename_impl<A, B>::type;
//

};  // namespace mputils
};  // namespace regi

// TODO: for next time: we will need to rewrite all our code that operates on
// std::tuple<> types and replace it with typelist<>. we will need to rewrite
// make_unique_tuple<> to work on typelists, and implement a replacement for
// std::tuple_size_v<> to work with typelist. then replace all the code that
// uses the std primitives
//
// TODO: UPDATE: (to above todo): ok i specialized std::tuple_size below, so
// that we dont have to rewrite our other code that relies on using
// std::tuple<> for typelists
//
// TODO: UPDATE (to above todo): ok now i think its best we create own own
// versions of std::tuple*<> utilities to work on typelist. i just need to
// implement tuple_cat() for typelist

//
// custom specialization so typelist can work with std::tuple_element
// this should allow us to just work with typelist<> whenever we need to
// instantiate any types in our decltype(lambda()) hacks below. by avoiding
// std::tuple<>, we can instantiate typelists with void as one of its types
template <std::size_t I, typename... T>
struct std::tuple_element<I, regi::mputils::typelist<T...>>
{
    using typelist_as_tuple
        = regi::mputils::rename<regi::mputils::typelist<T...>, std::tuple>;
    using type = std::tuple_element_t<I, typelist_as_tuple>;
};

template <class... Types>
struct std::tuple_size<regi::mputils::typelist<Types...>>
    : std::integral_constant<std::size_t, sizeof...(Types)>
{
};
//

namespace regi
{

namespace mputils
{

// TODO: sometimes, we want to pass predicates/metafns to metafunctions here
// which accept nttps and/or typenames. currently, the user must wrap an nttp
// in a std::integral_constant<> in order to use the algorithms here. find out
// if it is possible to allow passing metafunctions (to algorithms such as
// find_type_if<>) which accept nttp, which would simplify user code

// TODO: i should add requires clauses/concepts to each template parameter
// where appropriate for better error messages

// TODO: since we typeically only want lists of bit ranges with unique ids,
// maybe just make a subclass that assumes it has unique ids. it can assert
// uniqueness at compile time, and simplify the interface for lookup by id
// (ie eliminate returning a tuple) since we know it either exists in the list
// or not (there can be no duplicates)

template <typename... Types> struct typelist
{
    consteval static auto
    is_empty()
    {
        return sizeof...(Types) == 0;
    }

    // TODO: idk if this is rlly needed
    template <typename T>
    consteval static auto
    contains()
    {
        return std::disjunction<std::is_same<T, Types>...>::value;
    }

    // returns a tuple of types in Types all of which have the given id
    // NOTE: this fn assumes each type T in Types has a member T::id
    // TODO: perhaps this should be in a subclass of typelist ? or maybe js a
    // freestanding function
    template <concepts::IsIdentifier Id>
    consteval static auto
    get_by_id()
    {
        // helper that returns a tuple of the type if it matches the id
        const auto type_if_matches_id = [](concepts::IsIdentifier auto type)
        {
            if constexpr (decltype(type)::id == Id::id)
            {
                return std::tuple<decltype(type)>{};
            }
            else
            {
                return std::tuple<>{};
            }
        };
        return std::tuple_cat(type_if_matches_id(Types{})...);
    }

    // returns true if this list contains a type with the given id
    // TODO: this could probably be rewritten for performance (?)
    template <concepts::IsIdentifier Id>
    consteval static auto
    contains_id()
    {
        const auto found = get_by_id<Id>();
        using found_type = decltype(found);
        return std::tuple_size_v<found_type> > 0;
        // return std::disjunction<std::is_same<T, Types>...>::value;
    }

    consteval static auto
    contains_unique_ids()
    {
        auto foo = [](auto head, auto... tail)
        {
            if constexpr (sizeof...(tail) == 0)
            {
                return true;
            }
            else
            {
                using TailList = typelist<decltype(tail)...>;
                const auto tail_contains_head = TailList::template contains_id<
                    typename decltype(head)::id>();
                const auto tail_contains_unique_ids
                    = typelist<decltype(tail)...>::contains_unique_ids();

                return (not tail_contains_head) and tail_contains_unique_ids;
            }
        };
        return foo(Types{}...);
    }
};

// useful to succintly define fold expression in typelist_cat
template <typename... Ts, typename... Us>
consteval auto
operator+(typelist<Ts...>, typelist<Us...>)
{
    return typelist<Ts..., Us...>{};
}

template <typename... Typelists>
using typelist_cat = decltype([]() { return (Typelists{} + ...); }());

// https://stackoverflow.com/questions/55941964/how-to-filter-duplicate-types-from-tuple-c
// only keeps the last remaining duplicate element of the tuple
template <template <typename...> typename Comparator,
          typename T,
          typename... Rest>
consteval auto
make_unique_tuple_if_impl(std::tuple<T, Rest...>)
{
    if constexpr ((Comparator<T, Rest>::value or ...))
    {
        return make_unique_tuple_if_impl<Comparator>(std::tuple<Rest...>{});
    }
    else
    {
        if constexpr (sizeof...(Rest) > 0)
        {
            using remaining = decltype(make_unique_tuple_if_impl<Comparator>(
                std::tuple<Rest...>{}));
            return std::tuple_cat(std::tuple<T>{}, remaining{});
        }
        else
        {
            return std::tuple<T>{};
        }
    }
}

// same as make_unique_tuple but two types T, U in TupleT are considered equal
// if Comparator<T, U>::value is true
template <template <typename...> typename Comparator, typename TupleT>
using make_unique_tuple_if
    = decltype(make_unique_tuple_if_impl<Comparator>(TupleT{}));

// for convenience
template <typename TupleT>
using make_unique_tuple = make_unique_tuple_if<std::is_same, TupleT>;

// returns a tuple of tuples, where tuple_i contains all the types in
// TypesWithId pack with the same id value
// TODO: maybe it would be better to supply a predicate/comparator which can be
// used to tell if two types are the same by id; this way, we dont require the
// provided types to have an 'id' field, which means the user can use it on
// types with fields with other names
// TODO: add a concept/requires() clause to constrain the template param
template <typename... TypesWithId>
consteval static auto
group_by_id()
{
    // move all types with the same id into their own tuple. this may result in
    // duplicates, which are removed below
    constexpr auto grouped_with_duplicates = std::tuple(
        [](auto target)
        {
            using TargetType = decltype(target);
            return std::tuple_cat(
                [](auto current)
                {
                    using CurrentType = decltype(current);
                    if constexpr (CurrentType::id == TargetType::id)
                    {
                        return std::tuple<CurrentType>{};
                    }
                    else
                    {
                        return std::tuple<>{};
                    }
                }(TypesWithId{})...);
        }(TypesWithId{})...);

    return make_unique_tuple_if_impl(grouped_with_duplicates);
}

// checks if T has a templated member named 'value' which evaluates to a bool
// when provided a type Arg. this acts like a normal predicate function which
// accepts a single argument
template <template <typename...> typename T, typename Arg>
concept TemplatePredicate = requires() {
    { T<Arg>::value } -> std::convertible_to<bool>;
};

// returns the first type in given typelist that satisfies the given predicate,
// or returns void if none found
// NOTE: Typelist is a tuple of types NOTE: the
// predicate parameter expects to recieve type tempalte parameters (ie NOT
// non-type template parameters). to use a predicate that expects an nttp, use
// the structural_constant wrapper below (see test cases for example)
// TODO: is there some way we can overload this alias (using requires() clauses
// ?) so that we can accept usual predicates and also predicates which are
// quoted metafunctions ? (idk if its even legal to overload an alias). this
// would make it easier for the user to construct predicates (ie using
// bind_front<>())
template <template <typename...> typename Predicate, typename Typelist>
using find_type_if = decltype(
    []<typename... Types>(std::tuple<Types...>)
    // NOTE: this requires() cluase crashes clang in version 16, so i remove it for now
    //
    // requires (TemplatePredicate<Predicate, Types> and ...)
    {
        constexpr auto foo = []<typename Type>(Type type) {
            if constexpr (Predicate<Type>::value)
            {
                return std::tuple<Type>{};
            }
            else
            {
                return std::tuple<>{};
            }
        };
        constexpr auto found_tuple = std::tuple_cat(foo(Types{})...);
        if constexpr (std::tuple_size_v<decltype(found_tuple)> == 0) {
            // nothing found; return void
            return;
        } else {
            // found at least 1, so return the first one.
            return std::tuple_element_t<0, decltype(found_tuple)>{};
        }
        // return found_tuple;
        // static_assert(std::tuple_size_v<decltype(found_tuple)> > 0, "did not find type satisfying given predicate in given typelist (expected at least one)");
        // return std::tuple_element_t<0, decltype(found_tuple)>{};
    }(Typelist{})
);

// L is a tuple of types which will be passed to the metafunction
template <typename T, typename L>
concept IsQuotedMetafunctionForList = requires {
    []<typename... Types>(std::tuple<Types...>)
    { static_assert((requires { T::template fn<Types>; } and ...)); }(L{});
};

// same as normal version, but accepts a quoted meta function as the predicate
// template <typename QuotedPredicate, typename Typelist>
//     requires(IsQuotedMetafunctionForList<QuotedPredicate, Typelist>)
// using find_type_if_q = find_type_if<QuotedPredicate::template fn, Typelist>;
template <typename QuotedPredicate, typename Typelist>
using find_type_if_q = decltype(
    []<typename... Types>(std::tuple<Types...>)
    // NOTE: this requires() cluase crashes clang in version 16, so i remove it for now
    //
    // requires (TemplatePredicate<Predicate, Types> and ...)
    {
        constexpr auto foo = []<typename Type>(Type type) {
            if constexpr (QuotedPredicate::template fn<Type>::value)
            {
                return std::tuple<Type>{};
            }
            else
            {
                return std::tuple<>{};
            }
        };
        constexpr auto found_tuple = std::tuple_cat(foo(Types{})...);
        if constexpr (std::tuple_size_v<decltype(found_tuple)> == 0) {
            // nothing found; return void
            return;
        } else {
            // found at least 1, so return the first one.
            return std::tuple_element_t<0, decltype(found_tuple)>{};
        }
        // return found_tuple;
        // static_assert(std::tuple_size_v<decltype(found_tuple)> > 0, "did not find type satisfying given predicate in given typelist (expected at least one)");
        // return std::tuple_element_t<0, decltype(found_tuple)>{};
    }(Typelist{})
);

#if 0
// returns a tuple which contains for each element the type returned from
// FunctionT<Type>::type for each type Type in Types
template <template <typename> typename FunctionT, typename TypelistT>
using transform = decltype(
    []<typename... Types>(const Types...) {
        constexpr auto foo = [](const auto type) {
            return std::tuple<typename FunctionT<decltype(type)>::type>{};
        };
        constexpr auto x = std::tuple_cat(foo(Types{})...);
        return x;
    }(TypelistT{})
);
#endif

template <template <typename> typename T, typename S>
concept IsMetafunctionFor = requires() { typename T<S>::type; };

// TODO: in most of these metafunctions, we instantiate a tuple like
// tuple<...>{}. in doing so, we implicitly require that none of the types in
// that tuple are void; if they are, a compiler error is generated. SOLUTION:
// to fix this issue, we instantiate typelist<...>{} which places no
// restriction on the type args when instantiated. then, we conver the typelist
// to a tuple without instantiating
template <template <typename...> typename Fn, typename Typelist>
using transform = rename<
    decltype([]<typename... Types>(const std::tuple<Types...>)
             // NOTE: this requires() clause causes clang++ to crash :/
             // NOTE: this bug seems to have been patched in clang 19
             // requires(IsMetafunctionFor<Fn, Types> and ... and true)
             { return typelist<typename Fn<Types>::type...>{}; }(Typelist{})),
    std::tuple>;

// takes a template metafn that accepts multiple template arguments
// FnT and some of those arguments Args. the member fn is a new
// template which accepts the remaining arguments Remaining which are passed as
// the arguments to FnT after Args, ie as FnT<Args..., Remaining...>
// TODO: using the bound metafunction fn requires syntax like
// 'bind<P,U>::template fn'. instead, we could have an alias called 'invoke'
// which automatically converts a bound metafn to its inner fn member.... idk
// look at boost mp11 for inspo
template <template <typename...> typename FnT, typename... Args>
struct bind_front
{
    // NOTE: idk why the following does not work, but creating a nested struct
    // (as below) does work
    //
    // template <typename... Remaining> using fn = FnT<Args..., Remaining...>;

    template <typename... Remaining> struct apply
    {
        using type = FnT<Args..., Remaining...>;
    };

    template <typename... Remaining>
    using fn = typename apply<Remaining...>::type;
};

// call a quoted metafn Fn with arguments T
template <typename Fn, typename... T>
using invoke = typename Fn::template fn<T...>;

// turns a non-quoted metafunction into a quoted metafunction suitable to be
// passed to invoke<>. mainly for convenience
template <template <typename...> typename Fn> struct quote
{
    template <typename... ArgsT> using fn = Fn<ArgsT...>;
};

// NOTE: just use std::integral_constant<> with c++20
#if 0
// used to wrap an nttp so it can be passed as a type to a template
// similar to std::integral_constant, but for any structural type
template <auto Value> struct structural_constant
{
    static constexpr auto value = Value;
};
#endif

};  // namespace mputils

};  // namespace regi
