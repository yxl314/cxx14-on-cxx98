#ifndef CPPSORT_METRICS_MOVES_H_
#define CPPSORT_METRICS_MOVES_H_

#include <functional>
#include <utility>
#include <cpp-sort/fwd.h>
#include <cpp-sort/sorter_facade.h>
#include <cpp-sort/sorter_traits.h>
#include <cpp-sort/utility/adapter_storage.h>
#include <cpp-sort/utility/functional.h>
#include <cpp-sort/utility/metrics_tools.h>
#include <cpp-sort/utility/size.h>
#include "../detail/checkers.h"
#include "../detail/fake_category_iterator.h"
#include "../detail/immovable_vector.h"
#include "../detail/iterator_traits.h"
#include "../detail/type_traits.h"
#include <cxx14/cxx14.hpp>

namespace cppsort
{
namespace metrics
{
    namespace detail
    {
        template<typename T, typename CountType>
        struct move_counting_wrapper
        {
            T value;
            CountType* count;

            move_counting_wrapper(T&& value, CountType& counter):
                value(static_cast<typename std::remove_reference<decltype((value))>::type&&>(value)),
                count(&counter)
            {
            }

            move_counting_wrapper(move_counting_wrapper&& other):
                value(static_cast<typename std::remove_reference<decltype((other.value))>::type&&>(other.value)),
                count(other.count)
            {
                ++(*count);
            }

            auto operator=(move_counting_wrapper&& other)
                -> move_counting_wrapper&
            {
                value = static_cast<typename std::remove_reference<decltype((other.value))>::type&&>(other.value);
                count = other.count;
                ++(*count);
                return *this;
            }

            move_counting_wrapper(const move_counting_wrapper&) = delete;
            move_counting_wrapper& operator=(const move_counting_wrapper&) = delete;
        };

        template<typename CountType, typename ForwardIterator, typename Size,
                 typename Compare, typename Projection, typename Sorter>
        auto count_moves(ForwardIterator first, ForwardIterator last, Size size,
                         Compare compare, Projection projection, Sorter&& sorter)
            -> CountType
        {
            using utility::iter_move;
            using wrapper_t = move_counting_wrapper<
                cppsort::detail::rvalue_type_t<ForwardIterator>,
                CountType
            >;
            using iterator_t = cppsort::detail::fake_category_iterator<
                wrapper_t*,
                cppsort::detail::iterator_category_t<ForwardIterator>
            >;

            CountType count(0);
            cppsort::detail::immovable_vector<wrapper_t> vec(size);
            for (auto it = first; it != last; ++it) {
                vec.emplace_back(iter_move(it), count);
            }

            static_cast<Sorter&&>(sorter)(
                iterator_t(vec.begin()), iterator_t(vec.end()), static_cast<typename std::remove_reference<decltype((compare))>::type&&>(compare),
                utility::as_projection(&wrapper_t::value) | static_cast<typename std::remove_reference<decltype((projection))>::type&&>(projection)
            );

            auto vec_it = vec.begin();
            for (auto it = first; it != last; ++it, ++vec_it) {
                *it = static_cast<typename std::remove_reference<decltype((vec_it->value))>::type&&>(vec_it->value);
            }

            return count;
        }
    }

    struct moves_tag {};

    namespace detail
    {
        template<typename Sorter, typename CountType>
        struct moves_impl:
            utility::adapter_storage<Sorter>,
            cppsort::detail::check_iterator_category<Sorter>,
            cppsort::detail::check_is_always_stable<Sorter>
        {
            using tag_t = moves_tag;
            using metric_t = utility::metric<CountType, tag_t>;

            moves_impl() = default;

            constexpr explicit moves_impl(Sorter&& sorter):
                utility::adapter_storage<Sorter>(static_cast<typename std::remove_reference<decltype((sorter))>::type&&>(sorter))
            {}

            template<
                typename ForwardIterator,
                typename Compare = cxx14::less<>,
                typename Projection = utility::identity,
                typename = cppsort::detail::enable_if_t<is_projection_iterator_v<
                    Projection, ForwardIterator, Compare
                >>
            >
            auto operator()(ForwardIterator first, ForwardIterator last,
                            Compare compare={}, Projection projection={}) const
                -> metric_t
            {
                auto count = detail::count_moves<CountType>(
                    first, last,
                    cxx14::distance(first, last),
                    static_cast<typename std::remove_reference<decltype((compare))>::type&&>(compare), static_cast<typename std::remove_reference<decltype((projection))>::type&&>(projection),
                    this->get()
                );
                return metric_t(count);
            }

            template<
                typename ForwardIterable,
                typename Compare = cxx14::less<>,
                typename Projection = utility::identity,
                typename = cppsort::detail::enable_if_t<
                    is_projection_v<Projection, ForwardIterable, Compare>
                >
            >
            auto operator()(ForwardIterable&& iterable,
                            Compare compare={}, Projection projection={}) const
            {
                auto count = detail::count_moves<CountType>(
                    std::begin(iterable), std::end(iterable),
                    utility::size(iterable),
                    static_cast<typename std::remove_reference<decltype((compare))>::type&&>(compare), static_cast<typename std::remove_reference<decltype((projection))>::type&&>(projection),
                    this->get()
                );
                return metric_t(count);
            }
        };
    }

    template<typename Sorter, typename CountType>
    struct moves:
        sorter_facade<detail::moves_impl<Sorter, CountType>>
    {
        moves() = default;

        constexpr explicit moves(Sorter sorter):
            sorter_facade<detail::moves_impl<Sorter, CountType>>(static_cast<typename std::remove_reference<decltype((sorter))>::type&&>(sorter))
        {}
    };
}}

namespace cppsort
{

    template<typename Sorter, typename CountType, typename... Args>
    struct is_stable<metrics::moves<Sorter, CountType>(Args...)>:
        is_stable<Sorter(Args...)>
    {};
}

#endif
