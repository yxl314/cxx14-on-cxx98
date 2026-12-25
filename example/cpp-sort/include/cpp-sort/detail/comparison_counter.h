#ifndef CPPSORT_DETAIL_COMPARISON_COUNTER_H_
#define CPPSORT_DETAIL_COMPARISON_COUNTER_H_

#include <utility>
#include <cpp-sort/utility/as_function.h>
#include <cpp-sort/utility/branchless_traits.h>
#include <cxx14/cxx14.hpp>

namespace cppsort
{
    namespace detail
    {
        template<typename Compare, typename CountType>
        class comparison_counter
        {
            public:

                comparison_counter(Compare compare, CountType& count):
                    compare(static_cast<typename std::remove_reference<decltype((compare))>::type&&>(compare)),
                    count(count)
                {}

                template<typename T, typename U>
                auto operator()(T&& lhs, U&& rhs)
                    -> decltype(auto)
                {
                    ++count;
                    auto&& comp = utility::as_function(compare);
                    return comp(static_cast<T&&>(lhs), static_cast<U&&>(rhs));
                }

                Compare compare;

            private:

                CountType& count;
        };
    }

    namespace utility
    {
        template<typename Compare, typename CountType, typename T>
        struct is_probably_branchless_comparison<
            cppsort::detail::comparison_counter<Compare, CountType>,
            T
        >:
            is_probably_branchless_comparison<Compare, T>
        {};
    }
}

#endif
