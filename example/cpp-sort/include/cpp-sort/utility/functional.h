/*
 * Copyright (c) 2015-2022 Morwenn
 * SPDX-License-Identifier: MIT
 */
#ifndef CPPSORT_UTILITY_FUNCTIONAL_H_
#define CPPSORT_UTILITY_FUNCTIONAL_H_

////////////////////////////////////////////////////////////
// Headers
////////////////////////////////////////////////////////////
#include <cmath>
#include <type_traits>
#include <utility>
#include <cpp-sort/utility/as_function.h>
#include <cpp-sort/utility/branchless_traits.h>
#include "../detail/config.h"
#include "../detail/raw_checkers.h"
#include "../detail/type_traits.h"
#include <cxx14/cxx14.hpp>

#if CPPSORT_STD_IDENTITY_AVAILABLE
#    include <functional>
#endif

namespace cppsort
{
namespace utility
{
    ////////////////////////////////////////////////////////////
    // Base type to allow piping projections

    // Literally just to check that other classes
    // actually inherit from it
    struct projection_base {};

    namespace detail
    {
        template<typename T, typename U>
        struct projection_base_pipe_result:
            projection_base,
            cppsort::detail::raw_check_is_transparent<T, U>
        {
            T lhs;
            U rhs;

            projection_base_pipe_result(T lhs, U rhs):
                lhs(static_cast<typename std::remove_reference<decltype((lhs))>::type&&>(lhs)),
                rhs(static_cast<typename std::remove_reference<decltype((rhs))>::type&&>(rhs))
            {}

            template<typename Arg>
            constexpr auto operator()(Arg&& value)
                noexcept(noexcept(rhs(lhs(static_cast<Arg&&>(value)))))
                -> decltype(rhs(lhs(static_cast<Arg&&>(value))))
            {
                return rhs(lhs(static_cast<Arg&&>(value)));
            }

            template<typename Arg>
            constexpr auto operator()(Arg&& value) const
                noexcept(noexcept(rhs(lhs(static_cast<Arg&&>(value)))))
                -> decltype(rhs(lhs(static_cast<Arg&&>(value))))
            {
                return rhs(lhs(static_cast<Arg&&>(value)));
            }
        };
    }

    template<
        typename T,
        typename U,
        typename = cppsort::detail::enable_if_t<
            std::is_base_of<projection_base, cppsort::detail::remove_cvref_t<T>>::value ||
            std::is_base_of<projection_base, cppsort::detail::remove_cvref_t<U>>::value
        >
    >
    constexpr auto operator|(T&& lhs, U&& rhs)
        -> decltype(auto)
    {
        using lhs_t = cppsort::detail::remove_cvref_t<decltype(as_function(static_cast<T&&>(lhs)))>;
        using rhs_t = cppsort::detail::remove_cvref_t<decltype(as_function(static_cast<U&&>(rhs)))>;
        return detail::projection_base_pipe_result<lhs_t, rhs_t>(
            as_function(static_cast<T&&>(lhs)),
            as_function(static_cast<U&&>(rhs))
        );
    }

#if CPPSORT_STD_IDENTITY_AVAILABLE
    template<
        typename T,
        typename = cppsort::detail::enable_if_t<
            std::is_base_of<projection_base, cppsort::detail::remove_cvref_t<T>>::value
        >
    >
    constexpr auto operator|(T&& lhs, std::identity)
        -> decltype(static_cast<T&&>(lhs))
    {
        return static_cast<T&&>(lhs);
    }

    template<
        typename T,
        typename = cppsort::detail::enable_if_t<
            std::is_base_of<projection_base, cppsort::detail::remove_cvref_t<T>>::value
        >
    >
    constexpr auto operator|(std::identity, T&& rhs)
        -> decltype(static_cast<T&&>(rhs))
    {
        return static_cast<T&&>(rhs);
    }
#endif

    ////////////////////////////////////////////////////////////
    // Identity (mostly useful for projections)

    struct identity:
        projection_base
    {
        template<typename T>
        constexpr auto operator()(T&& value) const noexcept
            -> T&&
        {
            return static_cast<T&&>(value);
        }

        using is_transparent = void;
    };

    template<typename T>
    struct is_probably_branchless_projection<identity, T>:
        cxx14::true_type
    {};

    template<typename T>
    constexpr auto operator|(T&& lhs, utility::identity)
        -> decltype(static_cast<T&&>(lhs))
    {
        return static_cast<T&&>(lhs);
    }

    template<typename T>
    constexpr auto operator|(utility::identity, T&& rhs)
        -> decltype(static_cast<T&&>(rhs))
    {
        return static_cast<T&&>(rhs);
    }

    constexpr auto operator|(utility::identity, utility::identity)
        -> utility::identity
    {
        return {};
    }

    ////////////////////////////////////////////////////////////
    // indirect

    struct indirect:
        projection_base
    {
        template<typename T>
        constexpr auto operator()(T&& indirect_value)
            -> decltype(*static_cast<T&&>(indirect_value))
        {
            return *static_cast<T&&>(indirect_value);
        }

        template<typename T>
        constexpr auto operator()(T&& indirect_value) const
            -> decltype(*static_cast<T&&>(indirect_value))
        {
            return *static_cast<T&&>(indirect_value);
        }
    };

    ////////////////////////////////////////////////////////////
    // Transform overload in unary or binary function

    namespace detail
    {
        template<typename Function>
        struct as_projection_fn:
            projection_base,
            cppsort::detail::raw_check_is_transparent<Function>
        {
            private:

                Function _func;

            public:

                as_projection_fn() = default;
                as_projection_fn(const as_projection_fn&) = default;
                as_projection_fn(as_projection_fn&&) = default;

                template<
                    typename Func,
                    typename = cppsort::detail::enable_if_t<
                        not std::is_same<cppsort::detail::remove_cvref_t<Func>, as_projection_fn>::value
                    >
                >
                constexpr explicit as_projection_fn(Func&& func):
                    _func(static_cast<Func&&>(func))
                {}

                template<typename T>
                constexpr auto operator()(T&& arg) &
                    noexcept(noexcept(as_function(_func)(static_cast<T&&>(arg))))
                    -> decltype(as_function(_func)(static_cast<T&&>(arg)))
                {
                    return as_function(_func)(static_cast<T&&>(arg));
                }

                template<typename T>
                constexpr auto operator()(T&& arg) &&
                    noexcept(noexcept(static_cast<typename std::remove_reference<decltype((as_function(_func)))>::type&&>(as_function(_func))(static_cast<T&&>(arg))))
                    -> decltype(static_cast<typename std::remove_reference<decltype((as_function(_func)))>::type&&>(as_function(_func))(static_cast<T&&>(arg)))
                {
                    return static_cast<typename std::remove_reference<decltype((as_function(_func)))>::type&&>(as_function(_func))(static_cast<T&&>(arg));
                }

                template<typename T>
                constexpr auto operator()(T&& arg) const&
                    noexcept(noexcept(as_function(_func)(static_cast<T&&>(arg))))
                    -> decltype(as_function(_func)(static_cast<T&&>(arg)))
                {
                    return as_function(_func)(static_cast<T&&>(arg));
                }

                template<typename T>
                constexpr auto operator()(T&& arg) const&&
                    noexcept(noexcept(static_cast<typename std::remove_reference<decltype((as_function(_func)))>::type&&>(as_function(_func))(static_cast<T&&>(arg))))
                    -> decltype(static_cast<typename std::remove_reference<decltype((as_function(_func)))>::type&&>(as_function(_func))(static_cast<T&&>(arg)))
                {
                    return static_cast<typename std::remove_reference<decltype((as_function(_func)))>::type&&>(as_function(_func))(static_cast<T&&>(arg));
                }
        };

        template<typename Function>
        struct as_comparison_fn:
            cppsort::detail::raw_check_is_transparent<Function>
        {
            private:

                Function _func;

            public:

                as_comparison_fn() = default;
                as_comparison_fn(const as_comparison_fn&) = default;
                as_comparison_fn(as_comparison_fn&&) = default;

                template<
                    typename Func,
                    typename = cppsort::detail::enable_if_t<
                        not std::is_same<cppsort::detail::remove_cvref_t<Func>, as_comparison_fn>::value
                    >
                >
                constexpr explicit as_comparison_fn(Func&& func):
                    _func(static_cast<Func&&>(func))
                {}

                template<typename T, typename U>
                constexpr auto operator()(T&& lhs, U&& rhs) &
                    noexcept(noexcept(as_function(_func)(static_cast<T&&>(lhs), static_cast<U&&>(rhs))))
                    -> decltype(as_function(_func)(static_cast<T&&>(lhs), static_cast<U&&>(rhs)))
                {
                    return as_function(_func)(static_cast<T&&>(lhs), static_cast<U&&>(rhs));
                }

                template<typename T, typename U>
                constexpr auto operator()(T&& lhs, U&& rhs) &&
                    noexcept(noexcept(static_cast<typename std::remove_reference<decltype((as_function(_func)))>::type&&>(as_function(_func))(static_cast<T&&>(lhs), static_cast<U&&>(rhs))))
                    -> decltype(static_cast<typename std::remove_reference<decltype((as_function(_func)))>::type&&>(as_function(_func))(static_cast<T&&>(lhs), static_cast<U&&>(rhs)))
                {
                    return static_cast<typename std::remove_reference<decltype((as_function(_func)))>::type&&>(as_function(_func))(static_cast<T&&>(lhs), static_cast<U&&>(rhs));
                }

                template<typename T, typename U>
                constexpr auto operator()(T&& lhs, U&& rhs) const&
                    noexcept(noexcept(as_function(_func)(static_cast<T&&>(lhs), static_cast<U&&>(rhs))))
                    -> decltype(as_function(_func)(static_cast<T&&>(lhs), static_cast<U&&>(rhs)))
                {
                    return as_function(_func)(static_cast<T&&>(lhs), static_cast<U&&>(rhs));
                }

                template<typename T, typename U>
                constexpr auto operator()(T&& lhs, U&& rhs) const&&
                    noexcept(noexcept(static_cast<typename std::remove_reference<decltype((as_function(_func)))>::type&&>(as_function(_func))(static_cast<T&&>(lhs), static_cast<U&&>(rhs))))
                    -> decltype(static_cast<typename std::remove_reference<decltype((as_function(_func)))>::type&&>(as_function(_func))(static_cast<T&&>(lhs), static_cast<U&&>(rhs)))
                {
                    return static_cast<typename std::remove_reference<decltype((as_function(_func)))>::type&&>(as_function(_func))(static_cast<T&&>(lhs), static_cast<U&&>(rhs));
                }
        };
    }

    template<typename Function>
    constexpr auto as_projection(Function&& func)
        -> cppsort::detail::enable_if_t<
            not cppsort::detail::is_specialization_of_v<cppsort::detail::remove_cvref_t<Function>, detail::as_projection_fn>,
            detail::as_projection_fn<cppsort::detail::remove_cvref_t<Function>>
        >
    {
        return detail::as_projection_fn<cppsort::detail::remove_cvref_t<Function>>(static_cast<Function&&>(func));
    }

    template<typename Function>
    constexpr auto as_projection(Function&& func)
        -> cppsort::detail::enable_if_t<
            cppsort::detail::is_specialization_of_v<cppsort::detail::remove_cvref_t<Function>, detail::as_projection_fn>,
            decltype(static_cast<Function&&>(func))
        >
    {
        return static_cast<Function&&>(func);
    }

    template<typename Function>
    constexpr auto as_comparison(Function&& func)
        -> cppsort::detail::enable_if_t<
            not cppsort::detail::is_specialization_of_v<cppsort::detail::remove_cvref_t<Function>, detail::as_comparison_fn>,
            detail::as_comparison_fn<cppsort::detail::remove_cvref_t<Function>>
        >
    {
        return detail::as_comparison_fn<cppsort::detail::remove_cvref_t<Function>>(static_cast<Function&&>(func));
    }

    template<typename Function>
    constexpr auto as_comparison(Function&& func)
        -> cppsort::detail::enable_if_t<
            cppsort::detail::is_specialization_of_v<cppsort::detail::remove_cvref_t<Function>, detail::as_comparison_fn>,
            decltype(static_cast<Function&&>(func))
        >
    {
        return static_cast<Function&&>(func);
    }

    ////////////////////////////////////////////////////////////
    // Math functions (mostly useful for buffer providers)

    struct half:
        projection_base
    {
        template<typename T>
        constexpr auto operator()(T&& value) const
            -> decltype(static_cast<T&&>(value) / 2)
        {
            return static_cast<T&&>(value) / 2;
        }

        using is_transparent = void;
    };

    struct log:
        projection_base
    {
        template<typename T>
        constexpr auto operator()(T&& value) const
            -> decltype(auto)
        {
            using std::log;
            return log(static_cast<T&&>(value));
        }

        using is_transparent = void;
    };

    struct sqrt:
        projection_base
    {
        template<typename T>
        constexpr auto operator()(T&& value) const
            -> decltype(auto)
        {
            using std::sqrt;
            return sqrt(static_cast<T&&>(value));
        }

        using is_transparent = void;
    };

    ////////////////////////////////////////////////////////////
    // Function constant (micro-optimization)

#ifdef __cpp_nontype_template_parameter_auto
    template<auto Function>
    struct function_constant
    {
        using value_type = decltype(Function);

        static constexpr value_type value = Function;

        template<typename... Args>
        constexpr auto operator()(Args&&... args) const
            noexcept(noexcept(as_function(Function)(static_cast<Args&&>(args)...)))
            -> decltype(as_function(Function)(static_cast<Args&&>(args)...))
        {
            return as_function(Function)(static_cast<Args&&>(args)...);
        }

        constexpr operator value_type() const noexcept
        {
            return Function;
        }
    };

    template<auto Function, typename T>
    struct is_probably_branchless_comparison<function_constant<Function>, T>:
        is_probably_branchless_comparison<
            typename function_constant<Function>::value_type, T
        >
    {};

    template<auto Function, typename T>
    struct is_probably_branchless_projection<function_constant<Function>, T>:
        is_probably_branchless_projection<
            typename function_constant<Function>::value_type, T
        >
    {};
#endif
}}

#endif // CPPSORT_UTILITY_FUNCTIONAL_H_
