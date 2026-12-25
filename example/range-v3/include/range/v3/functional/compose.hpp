#ifndef RANGES_V3_FUNCTIONAL_COMPOSE_HPP
#define RANGES_V3_FUNCTIONAL_COMPOSE_HPP

#include <range/v3/detail/cxx14_compat.hpp>

#include <type_traits>
#include <utility>

#include <concepts/concepts.hpp>

#include <range/v3/detail/config.hpp>
#include <range/v3/functional/invoke.hpp>
#include <range/v3/utility/static_const.hpp>

#include <range/v3/detail/prologue.hpp>

namespace ranges
{
    template<typename Second, typename First>
    struct composed
    {
    private:
        RANGES_NO_UNIQUE_ADDRESS
        First first_;
        RANGES_NO_UNIQUE_ADDRESS
        Second second_;

        template<typename A, typename B, typename... Ts>
        static constexpr auto
        CPP_auto_fun(do_)(A &&a, B &&b, ranges::cxx14_port::false_type, Ts &&... ts)
        (
            return invoke((B &&) b, invoke((A &&) a, (Ts &&) ts...))
        )
        template<typename A, typename B, typename... Ts>
        static constexpr auto CPP_auto_fun(do_)(A &&a, B &&b, ranges::cxx14_port::true_type, Ts &&... ts)
        (
            return (invoke((A &&) a, (Ts &&) ts...), invoke((B &&) b))
        )
    public:
        composed() = default;
        constexpr composed(Second second, First first)
          : first_(std::move(first))
          , second_(std::move(second))
        {}
        template<typename... Ts>
        constexpr auto CPP_auto_fun(operator())(Ts &&... ts)(mutable &)
        (
            return composed::do_(first_,
                                 second_,
                                 ranges::cxx14_port::is_void<invoke_result_t<First &, Ts...>>{},
                                 (Ts &&) ts...)
        )
        template<typename... Ts>
        constexpr auto CPP_auto_fun(operator())(Ts &&... ts)(const &)
        (
            return composed::do_((First const &)first_,
                                 (Second const &)second_,
                                 ranges::cxx14_port::is_void<invoke_result_t<First const &, Ts...>>{},
                                 (Ts &&) ts...)
        )
        template<typename... Ts>
        constexpr auto CPP_auto_fun(operator())(Ts &&... ts)(mutable &&)
        (
            return composed::do_((First &&)first_,
                                 (Second &&)second_,
                                 ranges::cxx14_port::is_void<invoke_result_t<First &&, Ts...>>{},
                                 (Ts &&) ts...)
        )
    };

    struct compose_fn
    {
        template<typename Second, typename First>
        constexpr composed<Second, First> operator()(Second second, First first) const
        {
            return {std::move(second), std::move(first)};
        }
    };

    RANGES_INLINE_VARIABLE(compose_fn, compose)
}

#include <range/v3/detail/epilogue.hpp>

#endif
