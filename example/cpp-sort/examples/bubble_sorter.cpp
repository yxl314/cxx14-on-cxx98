#include <cstddef>
#include <functional>
#include <iterator>
#include <type_traits>
#include <cpp-sort/sorter_facade.h>
#include <cpp-sort/sorter_traits.h>
#include <cpp-sort/utility/as_function.h>
#include <cpp-sort/utility/iter_move.h>
#include <cpp-sort/utility/size.h>
#include <cpp-sort/utility/static_const.h>

namespace detail
{
    template<typename ForwardIterator, typename Compare>
    auto bubble_sort(ForwardIterator first, std::size_t size, Compare compare)
        -> void
    {
        if (size < 2) return;

        auto&& comp = cppsort::utility::as_function(compare);

        while (--size) {
            auto current = first;
            auto next = std::next(current);
            for (std::size_t i = 0; i < size; ++i) {
                if (comp(*next, *current)) {
                    using cppsort::utility::iter_swap;
                    iter_swap(current, next);
                }
                ++next;
                ++current;
            }
        }
    }

    struct bubble_sorter_impl
    {
        template<
            typename ForwardIterator,
            typename Compare = std::less<>,
            typename = std::enable_if_t<not cppsort::is_projection_iterator_v<
                Compare, ForwardIterator
            >>
        >
        auto operator()(ForwardIterator first, ForwardIterator last, Compare compare={}) const
            -> void
        {
            static_assert(
                std::is_base_of<
                    iterator_category,
                    typename std::iterator_traits<ForwardIterator>::iterator_category
                >::value,
                "bubble_sorter requires at least forward iterators"
            );

            bubble_sort(first, std::distance(first, last),
                        compare);
        }

        template<
            typename ForwardIterable,
            typename Compare = std::less<>,
            typename = std::enable_if_t<not cppsort::is_projection_v<
                Compare, ForwardIterable
            >>
        >
        auto operator()(ForwardIterable&& iterable, Compare compare={}) const
            -> void
        {
            static_assert(
                std::is_base_of<
                    iterator_category,
                    typename std::iterator_traits<decltype(std::begin(iterable))>::iterator_category
                >::value,
                "bubble_sorter requires at least forward iterators"
            );

            bubble_sort(std::begin(iterable), cppsort::utility::size(iterable),
                        compare);
        }

        using iterator_category = std::forward_iterator_tag;
        using is_always_stable = std::true_type;
    };
}

struct bubble_sorter:
    cppsort::sorter_facade<detail::bubble_sorter_impl>
{};

namespace
{
    constexpr auto&& bubble_sort
        = cppsort::utility::static_const<bubble_sorter>::value;
}

#include <algorithm>
#include <array>
#include <cassert>
#include <numeric>

int main()
{

    std::array<int, 8> collection;
    std::iota(collection.begin(), collection.end(), 0);

    auto projection = [](int n) { return -n; };

    do
    {
        auto to_sort = collection;
        bubble_sort(to_sort, projection);
        assert(std::is_sorted(to_sort.begin(), to_sort.end(), std::greater<>{}));
    } while (std::next_permutation(collection.begin(), collection.end()));
}
