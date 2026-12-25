#ifndef CPPSORT_DETAIL_SLABSORT_H_
#define CPPSORT_DETAIL_SLABSORT_H_

#include <iterator>
#include <utility>
#include <vector>
#include <cpp-sort/comparators/flip.h>
#include <cpp-sort/adapters/stable_adapter.h>
#include <cpp-sort/utility/as_function.h>
#include <cpp-sort/utility/functional.h>
#include <cpp-sort/utility/iter_move.h>
#include "bitops.h"
#include "config.h"
#include "fixed_size_list.h"
#include "immovable_vector.h"
#include "insertion_sort.h"
#include "iterator_traits.h"
#include "lower_bound.h"
#include "melsort.h"
#include "memory.h"
#include "stable_partition.h"
#include "nth_element.h"
#include <cxx14/cxx14.hpp>

namespace cppsort
{
namespace detail
{

    template<typename Iterator>
    struct slabsort_list_node:
        list_node_base
    {
        using value_type = rvalue_type_t<Iterator>;

        using list_node_base::list_node_base;

        explicit slabsort_list_node(list_node_base* next) noexcept:
            list_node_base(next)
        {}

        slabsort_list_node(list_node_base* prev, list_node_base* next) noexcept:
            list_node_base(prev, next)
        {}

        ~slabsort_list_node() {}

        union {
            value_type value;
            Iterator it;
        };
    };

    template<typename BidirectionalIterator, typename Compare, typename Projection>
    auto slabsort_get_median(BidirectionalIterator first,
                             difference_type_t<BidirectionalIterator> size,
                             immovable_vector<BidirectionalIterator>& iterators_buffer,
                             Compare compare, Projection projection)
        -> BidirectionalIterator
    {
        using difference_type = difference_type_t<BidirectionalIterator>;

        iterators_buffer.clear();
        for (difference_type count = 0; count != size; ++count) {
            iterators_buffer.emplace_back(first);
            ++first;
        }

        return *nth_element(
            iterators_buffer.begin(), iterators_buffer.end(), size / 2, size,
            static_cast<typename std::remove_reference<decltype((compare))>::type&&>(compare), utility::indirect{} | static_cast<typename std::remove_reference<decltype((projection))>::type&&>(projection)
        );
    }

    template<typename BidirectionalIterator, typename Compare, typename Projection>
    auto slabsort_partition(BidirectionalIterator first, BidirectionalIterator last,
                            difference_type_t<BidirectionalIterator> size,
                            immovable_vector<BidirectionalIterator>& iterators_buffer,
                            Compare compare, Projection projection)
        -> BidirectionalIterator
    {
        using utility::iter_swap;
        auto&& comp = utility::as_function(compare);
        auto&& proj = utility::as_function(projection);

        auto median_it = slabsort_get_median(first, size, iterators_buffer, compare, projection);
        auto last_1 = cxx14::prev(last);

        iter_swap(median_it, last_1);
        auto&& pivot = proj(*last_1);
        auto middle = detail::stable_partition(
            first, last_1, size - 1,
            [&](auto&& elem) { return comp(proj(elem), pivot); }
        );
        iter_swap(middle, last_1);
        return middle;
    }

    template<typename BidirectionalIterator, typename Compare, typename Projection>
    auto try_melsort(BidirectionalIterator first, BidirectionalIterator last,
                     difference_type_t<BidirectionalIterator> size,
                     difference_type_t<BidirectionalIterator> p,
                     fixed_size_list_node_pool<slabsort_list_node<BidirectionalIterator>>& node_pool,
                     Compare compare, Projection projection)
        -> bool
    {
        using rvalue_type = rvalue_type_t<BidirectionalIterator>;
        using node_type = slabsort_list_node<BidirectionalIterator>;
        using utility::iter_move;
        auto&& comp = utility::as_function(compare);
        auto&& proj = utility::as_function(projection);

        if (size < 32) {
            insertion_sort(first, last, static_cast<typename std::remove_reference<decltype((compare))>::type&&>(compare), static_cast<typename std::remove_reference<decltype((projection))>::type&&>(projection));
            return true;
        }

        cxx14::vector<fixed_size_list<node_type>> lists;
        { fixed_size_list<node_type> new_list(node_pool, destroy_node_contents<BidirectionalIterator, node_type, &node_type::it>); lists.push_back(cxx14::move(new_list)); }
        lists.back().push_back([&first](node_type* node) {
            ::new (&node->it) BidirectionalIterator(first);
        });

        for (auto it = cxx14::next(first) ; it != last ; ++it) {
            auto&& value = proj(*it);

            auto& last_list = lists.back();
            if (not comp(value, proj(*cxx14::prev(last_list.end()).base()->it))) {
                auto insertion_point = detail::lower_bound(
                    lists.begin(), cxx14::prev(lists.end()), value, cppsort::flip(compare),
                    [&proj](auto& list) -> decltype(auto) {
                        return proj(*cxx14::prev(list.end()).base()->it);
                    }
                );
                insertion_point->push_back([&it](node_type* node) {
                    ::new (&node->it) BidirectionalIterator(it);
                });
            } else if (not comp(proj(*last_list.begin().base()->it), value)) {
                auto insertion_point = detail::lower_bound(
                    lists.begin(), cxx14::prev(lists.end()), value, compare,
                    [&proj](auto& list) -> decltype(auto) {
                        return proj(*list.begin().base()->it);
                    }
                );
                insertion_point->push_front([&it](node_type* node) {
                    ::new (&node->it) BidirectionalIterator(it);
                });
            } else {
                { fixed_size_list<node_type> new_list(node_pool, destroy_node_contents<BidirectionalIterator, node_type, &node_type::it>); lists.push_back(cxx14::move(new_list)); }
                lists.back().push_back([&it](node_type* node) {
                    ::new (&node->it) BidirectionalIterator(it);
                });
            }

            using difference_type = difference_type_t<BidirectionalIterator>;
            if (difference_type(lists.size()) >= p) {
                return false;
            }
        }

        for (auto& list : lists) {
            for (auto it = list.begin(), end = list.end() ; it != end ; ++it) {
                auto node = it.base();
                auto value_it = node->it;
                detail::destroy_at(&node->it);
                ::new(&node->value) rvalue_type(iter_move(value_it));
            }
            list.set_node_destructor(destroy_node_contents<rvalue_type, node_type, &node_type::value>);
        }

        merge_encroaching_lists(lists, first, false, static_cast<typename std::remove_reference<decltype((compare))>::type&&>(compare), static_cast<typename std::remove_reference<decltype((projection))>::type&&>(projection));
        return true;
    }

    template<typename BidirectionalIterator, typename Compare, typename Projection>
    auto slabsort_impl(BidirectionalIterator first, BidirectionalIterator last,
                       difference_type_t<BidirectionalIterator> size,
                       difference_type_t<BidirectionalIterator> original_p,
                       difference_type_t<BidirectionalIterator> current_p,
                       immovable_vector<BidirectionalIterator>& iterators_buffer,
                       fixed_size_list_node_pool<slabsort_list_node<BidirectionalIterator>>& node_pool,
                       Compare compare, Projection projection)
        -> void
    {
        if (size < 2) {
            return;
        }

        auto middle = slabsort_partition(first, last, size, iterators_buffer, compare, projection);
        auto size_left = cxx14::distance(first, middle);
        auto size_right = size - size_left;
        CPPSORT_ASSERT(size_left <= size / 2);

        if (current_p > 2) {
            slabsort_impl(first, middle, size_left, original_p, current_p / 2,
                          iterators_buffer, node_pool, compare, projection);
            slabsort_impl(middle, last, size_right, original_p, current_p / 2,
                          iterators_buffer, node_pool, compare, projection);
        } else {
            bool done = try_melsort(first, middle, size_left, original_p, node_pool, compare, projection);
            if (not done) {
                slabsort_impl(first, middle, size_left,
                              original_p * original_p, original_p * original_p,
                              iterators_buffer, node_pool, compare, projection);
            }
            done = try_melsort(middle, last, size_right, original_p, node_pool, compare, projection);
            if (not done) {
                slabsort_impl(middle, last, size_right,
                              original_p * original_p, original_p * original_p,
                              iterators_buffer, node_pool, compare, projection);
            }
        }
    }

    template<typename BidirectionalIterator, typename Compare, typename Projection>
    auto slabsort(BidirectionalIterator first, BidirectionalIterator last,
                  difference_type_t<BidirectionalIterator> size,
                  Compare compare, Projection projection)
        -> void
    {
        if (size < 2) {
            return;
        }

        using node_type = slabsort_list_node<BidirectionalIterator>;
        fixed_size_list_node_pool<node_type> node_pool(size);

        bool done = try_melsort(first, last, size, 2 * detail::log2(size),
                                node_pool, compare, projection);
        if (done) {
            return;
        }

        immovable_vector<BidirectionalIterator> iterators_buffer(size);

        difference_type_t<BidirectionalIterator> original_p = 2;
        return slabsort_impl(
            first, last, size, original_p, original_p,
            iterators_buffer, node_pool,
            static_cast<typename std::remove_reference<decltype((compare))>::type&&>(compare), static_cast<typename std::remove_reference<decltype((projection))>::type&&>(projection)
        );
    }
}}

#endif
