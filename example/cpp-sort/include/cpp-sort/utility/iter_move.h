#ifndef CPPSORT_UTILITY_ITER_MOVE_H_
#define CPPSORT_UTILITY_ITER_MOVE_H_

#include <iterator>
#include <type_traits>
#include <utility>
#include "../detail/type_traits.h"
#include <cxx14/cxx14.hpp>

namespace cppsort
{
    namespace detail
    {

        struct call_iter_move
        {
            template<typename Iterator>
            auto operator()(Iterator it) const
                -> decltype(iter_move(it));

            template<typename Iterator>
            auto operator()(cxx14::move_iterator<Iterator> it) const
                -> decltype(iter_move(it.base()));

            template<typename Iterator>
            auto operator()(cxx14::reverse_iterator<Iterator> it) const
                -> decltype(iter_move(it.base()));
        };

        struct call_iter_swap
        {
            template<typename Iterator>
            auto operator()(Iterator it1, Iterator it2) const
                -> decltype(iter_swap(it1, it2));

            template<typename Iterator>
            auto operator()(cxx14::move_iterator<Iterator> it1, cxx14::move_iterator<Iterator> it2) const
                -> decltype(iter_swap(it1.base(), it2.base()));

            template<typename Iterator>
            auto operator()(cxx14::reverse_iterator<Iterator> it1, cxx14::reverse_iterator<Iterator> it2) const
                -> decltype(iter_swap(it1.base(), it2.base()));
        };

        template<typename Iterator>
        constexpr bool has_iter_move_v = detail::is_invocable_v<call_iter_move, Iterator>;

        template<typename Iterator>
        constexpr bool has_iter_swap_v = detail::is_invocable_v<call_iter_swap, Iterator, Iterator>;

        template<typename Iterator>
        using iter_move_t = cppsort::detail::conditional_t<
            std::is_reference<typename cxx14::iterator_traits<Iterator>::reference>::value,
            std::remove_reference_t<typename cxx14::iterator_traits<Iterator>::reference>&&,
            std::decay_t<typename cxx14::iterator_traits<Iterator>::reference>
        >;
    }

    namespace utility
    {
        template<typename T>
        auto swap_adl_or_std_test(T& a, T& b, int)
            -> decltype(swap(a, b))
        {
            return swap(a, b);
        }

        template<typename T>
        auto swap_adl_or_std_test(T& a, T& b, ...)
            -> void
        {
            std::swap(a, b);
        }

        template<typename T>
        auto swap_adl_or_std(T& a, T& b)
            -> void
        {
            swap_adl_or_std_test(a, b, 0);
        }

        template<typename Iterator>
        constexpr auto iter_move(Iterator it)
            noexcept(noexcept(cppsort::detail::iter_move_t<Iterator>(static_cast<typename std::remove_reference<decltype((*it))>::type&&>(*it))))
            -> cppsort::detail::iter_move_t<Iterator>
        {
            return static_cast<typename std::remove_reference<decltype((*it))>::type&&>(*it);
        }

        template<
            typename Iterator,
            typename = cppsort::detail::enable_if_t<
                not cppsort::detail::has_iter_swap_v<Iterator> &&
                cppsort::detail::has_iter_move_v<Iterator>
            >
        >
        constexpr auto iter_swap(Iterator lhs, Iterator rhs)
            -> void
        {
            auto tmp = iter_move(lhs);
            *lhs = iter_move(rhs);
            *rhs = static_cast<typename std::remove_reference<decltype((tmp))>::type&&>(tmp);
        }

        template<
            typename Iterator,
            typename = cppsort::detail::enable_if_t<
                not cppsort::detail::has_iter_swap_v<Iterator> &&
                not cppsort::detail::has_iter_move_v<Iterator>
            >,
            typename = void
        >
        constexpr auto iter_swap(Iterator lhs, Iterator rhs)
            -> void
        {
            cppsort::utility::swap_adl_or_std(*lhs, *rhs);
        }

        template<
            typename Iterator,
            typename = cppsort::detail::enable_if_t<
                not cppsort::detail::has_iter_move_v<cxx14::reverse_iterator<Iterator>>
            >
        >
        auto iter_move(const cxx14::reverse_iterator<Iterator>& it)
            -> decltype(iter_move(it.base()))
        {
            return iter_move(cxx14::prev(it.base()));
        }

        template<
            typename Iterator,
            typename = cppsort::detail::enable_if_t<
                not cppsort::detail::has_iter_swap_v<cxx14::reverse_iterator<Iterator>>
            >
        >
        auto iter_swap(cxx14::reverse_iterator<Iterator> lhs, cxx14::reverse_iterator<Iterator> rhs)
            -> void
        {
            iter_swap(cxx14::prev(lhs.base()), cxx14::prev(rhs.base()));
        }

        template<
            typename Iterator,
            typename = cppsort::detail::enable_if_t<
                not cppsort::detail::has_iter_move_v<cxx14::move_iterator<Iterator>>
            >
        >
        auto iter_move(const cxx14::move_iterator<Iterator>& it)
            -> decltype(iter_move(it.base()))
        {
            return iter_move(it.base());
        }

        template<
            typename Iterator,
            typename = cppsort::detail::enable_if_t<
                not cppsort::detail::has_iter_swap_v<cxx14::move_iterator<Iterator>>
            >
        >
        auto iter_swap(cxx14::move_iterator<Iterator> lhs, cxx14::move_iterator<Iterator> rhs)
            -> void
        {
            iter_swap(lhs.base(), rhs.base());
        }

        template<typename Iterator>
        using rvalue_reference_t = decltype(iter_move(cxx14::declval<Iterator>()));
    }
}

#endif
