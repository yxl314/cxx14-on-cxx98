#ifndef CPPSORT_DETAIL_MERGE_INSERTION_SORT_H_
#define CPPSORT_DETAIL_MERGE_INSERTION_SORT_H_

#include <iterator>
#include <utility>
#include <cpp-sort/utility/as_function.h>
#include <cpp-sort/utility/functional.h>
#include <cpp-sort/utility/iter_move.h>
#include "attributes.h"
#include "fixed_size_list.h"
#include "immovable_vector.h"
#include "iterator_traits.h"
#include "move.h"
#include "scope_exit.h"
#include "swap_if.h"
#include "swap_ranges.h"
#include "upper_bound.h"
#include <cxx14/cxx14.hpp>

namespace cppsort
{
namespace detail
{

    template<typename Iterator>
    class group_iterator
    {
        public:

            using iterator_category = iterator_category_t<Iterator>;
            using iterator_type     = Iterator;
            using value_type        = value_type_t<Iterator>;
            using difference_type   = difference_type_t<Iterator>;
            using pointer           = pointer_t<Iterator>;
            using reference         = reference_t<Iterator>;

            group_iterator() = default;

            group_iterator(Iterator it, difference_type size):
                _it(static_cast<typename std::remove_reference<decltype((it))>::type&&>(it)),
                _size(size)
            {}

            CPPSORT_ATTRIBUTE_NODISCARD
            auto base() const
                -> iterator_type
            {
                return _it;
            }

            CPPSORT_ATTRIBUTE_NODISCARD
            auto size() const
                -> difference_type
            {
                return _size;
            }

            CPPSORT_ATTRIBUTE_NODISCARD
            auto operator*() const
                -> reference
            {
                return *cxx14::next(_it, _size - 1);
            }

            CPPSORT_ATTRIBUTE_NODISCARD
            auto operator->() const
                -> pointer
            {
                return &(operator*());
            }

            auto operator++()
                -> group_iterator&
            {
                cxx14::advance(_it, _size);
                return *this;
            }

            auto operator--()
                -> group_iterator&
            {
                cxx14::advance(_it, -_size);
                return *this;
            }

            auto operator+=(difference_type increment)
                -> group_iterator&
            {
                _it += _size * increment;
                return *this;
            }

            auto operator-=(difference_type increment)
                -> group_iterator&
            {
                _it -= _size * increment;
                return *this;
            }

            CPPSORT_ATTRIBUTE_NODISCARD
            friend auto operator==(const group_iterator& lhs, const group_iterator& rhs)
                -> bool
            {
                return lhs.base() == rhs.base();
            }

            CPPSORT_ATTRIBUTE_NODISCARD
            friend auto operator!=(const group_iterator& lhs, const group_iterator& rhs)
                -> bool
            {
                return lhs.base() != rhs.base();
            }

            CPPSORT_ATTRIBUTE_NODISCARD
            friend auto operator<(const group_iterator& lhs, const group_iterator& rhs)
                -> bool
            {
                return lhs.base() < rhs.base();
            }

            CPPSORT_ATTRIBUTE_NODISCARD
            friend auto operator<=(const group_iterator& lhs, const group_iterator& rhs)
                -> bool
            {
                return lhs.base() <= rhs.base();
            }

            CPPSORT_ATTRIBUTE_NODISCARD
            friend auto operator>(const group_iterator& lhs, const group_iterator& rhs)
                -> bool
            {
                return lhs.base() > rhs.base();
            }

            CPPSORT_ATTRIBUTE_NODISCARD
            friend auto operator>=(const group_iterator& lhs, const group_iterator& rhs)
                -> bool
            {
                return lhs.base() >= rhs.base();
            }

            CPPSORT_ATTRIBUTE_NODISCARD
            friend auto operator+(group_iterator it, difference_type size)
                -> group_iterator
            {
                it += size;
                return it;
            }

            CPPSORT_ATTRIBUTE_NODISCARD
            friend auto operator+(difference_type size, group_iterator it)
                -> group_iterator
            {
                it += size;
                return it;
            }

            CPPSORT_ATTRIBUTE_NODISCARD
            friend auto operator-(group_iterator it, difference_type size)
                -> group_iterator
            {
                it -= size;
                return it;
            }

            CPPSORT_ATTRIBUTE_NODISCARD
            friend auto operator-(const group_iterator& lhs, const group_iterator& rhs)
                -> difference_type
            {
                return (lhs.base() - rhs.base()) / lhs.size();
            }

            friend auto iter_swap(group_iterator lhs, group_iterator rhs)
                -> void
            {
                detail::swap_ranges_inner(lhs.base(), cxx14::next(lhs.base(), lhs.size()), rhs.base());
            }

        private:

            Iterator _it;
            difference_type _size;
    };

    template<typename Iterator>
    CPPSORT_ATTRIBUTE_NODISCARD
    auto make_group_iterator(Iterator it, difference_type_t<Iterator> size)
        -> group_iterator<Iterator>
    {
        return { it, size };
    }

    template<typename Iterator>
    CPPSORT_ATTRIBUTE_NODISCARD
    auto make_group_iterator(group_iterator<Iterator> it, difference_type_t<Iterator> size)
        -> group_iterator<Iterator>
    {
        size *= it.size();
        return { it.base(), size };
    }

    template<typename RandomAccessIterator, typename NodeType, typename Compare, typename Projection>
    auto merge_insertion_sort_impl(group_iterator<RandomAccessIterator> first,
                                   group_iterator<RandomAccessIterator> last,
                                   fixed_size_list_node_pool<NodeType>& node_pool,
                                   Compare compare, Projection projection)
        -> void
    {
        auto size = last - first;
        if (size < 2) return;

        auto&& proj = utility::as_function(projection);

        bool has_stray = (size % 2 != 0);

        auto end = has_stray ? cxx14::prev(last) : last;
        for (auto it = first ; it != end ; it += 2) {
            iter_swap_if(it, cxx14::next(it), compare, projection);
        }

        merge_insertion_sort_impl(
            make_group_iterator(first, 2),
            make_group_iterator(end, 2),
            node_pool, compare, projection
        );

        using list_t = fixed_size_list<list_node<group_iterator<RandomAccessIterator>>>;

        auto node_pool_reset = make_scope_exit([&node_pool, size, group_size=first.size()] {
            if (group_size > 1) {
                node_pool.reset_nodes(size);
            }
        });
        node_pool_reset.deactivate();

        list_t chain(node_pool);
        chain.push_back(first);
        chain.push_back(cxx14::next(first));

        immovable_vector<typename list_t::iterator> pend((size + 1) / 2 - 1);

        for (auto it = first + 2 ; it != end ; it += 2) {
            auto tmp = chain.insert(chain.end(), cxx14::next(it));
            pend.emplace_back(tmp);
        }

        if (has_stray) {
            pend.emplace_back(chain.end());
        }

        auto current_it = first;
        auto current_pend = pend.begin();

        for (typename list_t::difference_type pow2 = 1, jn = 0, dist = 2;
             dist <= pend.end() - current_pend;
             pow2 *= 2, jn = pow2 - jn, dist = 2 * jn) {

            auto it = current_it + dist * 2;
            auto pe = current_pend + dist;

            while (true) {
                --pe;

                auto insertion_point = detail::upper_bound(
                    chain.begin(), *pe, proj(*it),
                    compare, utility::indirect{} | projection
                );
                chain.insert(insertion_point, it);

                if (pe == current_pend) break;
                it -= 2;
            }

            current_it += dist * 2;
            current_pend += dist;
        }

        while (current_pend != pend.end()) {
            current_it += 2;
            auto insertion_point = detail::upper_bound(
                chain.begin(), *current_pend, proj(*current_it),
                compare, utility::indirect{} | projection
            );
            chain.insert(insertion_point, current_it);
            ++current_pend;
        }

        auto full_size = size * first.size();

        immovable_vector<rvalue_type_t<RandomAccessIterator>> cache(full_size);
        for (auto&& it: chain) {
            auto begin = it.base();
            auto end = begin + it.size();
            cache.insert_back(begin, end);
        }
        detail::move(cache.begin(), cache.end(), first.base());

        node_pool_reset.activate();
    }

    template<
        typename RandomAccessIterator,
        typename Compare,
        typename Projection
    >
    auto merge_insertion_sort(RandomAccessIterator first, RandomAccessIterator last,
                              Compare compare, Projection projection)
        -> void
    {
        auto size = last - first;
        if (size < 2) {
            return;
        }

        using node_type = list_node<group_iterator<RandomAccessIterator>>;
        fixed_size_list_node_pool<node_type> node_pool(size);

        merge_insertion_sort_impl(
            make_group_iterator(static_cast<typename std::remove_reference<decltype((first))>::type&&>(first), 1),
            make_group_iterator(static_cast<typename std::remove_reference<decltype((last))>::type&&>(last), 1),
            node_pool,
            static_cast<typename std::remove_reference<decltype((compare))>::type&&>(compare), static_cast<typename std::remove_reference<decltype((projection))>::type&&>(projection)
        );
    }
}}

#endif
