#ifndef CPPSORT_DETAIL_MELSORT_H_
#define CPPSORT_DETAIL_MELSORT_H_

#include <cmath>
#include <iterator>
#include <vector>
#include <cpp-sort/comparators/flip.h>
#include <cpp-sort/utility/as_function.h>
#include <cpp-sort/utility/iter_move.h>
#include "fixed_size_list.h"
#include "iterator_traits.h"
#include "lower_bound.h"
#include "merge_move.h"
#include "move.h"
#include "type_traits.h"
#include <cxx14/cxx14.hpp>

namespace cppsort
{
namespace detail
{
    template<typename ForwardIterator, typename NodeType, typename Compare, typename Projection>
    auto merge_encroaching_lists(cxx14::vector<fixed_size_list<NodeType>>& lists,
                                 ForwardIterator first, bool extract_edges,
                                 Compare compare, Projection projection)
    {

        fixed_size_list<NodeType> edges(lists.front().node_pool());

        if (extract_edges) {
            list_node_base* insert_node = edges.end().base();
            for (auto& list : lists) {
                insert_node->next = list.extract_front();
                insert_node = insert_node->next;
            }
            if (lists.back().is_empty()) {
                lists.pop_back();
            }
            for (auto it = lists.rbegin() ; it != lists.rend() ; ++it) {
                auto& list = *it;
                insert_node->next = list.extract_back();
                insert_node = insert_node->next;
            }
            insert_node->next = edges.end().base();
            insert_node->next->prev = insert_node;

            lists.erase(cxx14::remove_if(lists.begin(), lists.end(), [](auto& list) {
                return list.is_empty();
            }), lists.end());
        }

        while (lists.size() > 2) {
            if (lists.size() % 2 != 0) {
                auto last_it = cxx14::prev(lists.end());
                auto last_1_it = cxx14::prev(last_it);
                last_1_it->merge(*last_it, compare, projection);
                lists.pop_back();
            }

            auto first_it = lists.begin();
            auto half_it = first_it + lists.size() / 2;
            while (half_it != lists.end()) {
                first_it->merge(*half_it, compare, projection);
                ++first_it;
                ++half_it;
            }

            lists.erase(lists.begin() + lists.size() / 2, lists.end());
        }

        if (extract_edges) {
            if (lists.empty()) {
                lists.push_back(cxx14::move(edges));
            } else {
                lists.back().merge_unsafe(edges, compare, projection);
            }
        }

        if (lists.size() == 2) {
            detail::merge_move(
                lists.front().begin(), lists.front().end(),
                lists.back().begin(), lists.back().end(),
                first, compare, projection, projection
            );
        } else if (lists.size() == 1) {
            detail::move(lists.front().begin(), lists.front().end(), first);
        }
    }

    template<typename ForwardIterator, typename Compare, typename Projection>
    auto melsort(ForwardIterator first, ForwardIterator last,
                 difference_type_t<ForwardIterator> size,
                 Compare compare, Projection projection)
        -> void
    {
        using utility::iter_move;
        auto&& comp = utility::as_function(compare);
        auto&& proj = utility::as_function(projection);

        if (first == last || cxx14::next(first) == last) {
            return;
        }

        using node_type = list_node<rvalue_type_t<ForwardIterator>>;
        fixed_size_list_node_pool<node_type> node_pool(size);
        cxx14::vector<fixed_size_list<node_type>> lists;
        { fixed_size_list<node_type> new_list(node_pool); lists.push_back(cxx14::move(new_list)); }
        lists.back().push_back(cppsort::detail::tag_of(iter_move(first)));

        for (auto it = cxx14::next(first) ; it != last ; ++it) {
            auto&& value = proj(*it);

            auto& last_list = lists.back();
            if (not comp(value, proj(last_list.back()))) {
                auto insertion_point = detail::lower_bound(
                    lists.begin(), cxx14::prev(lists.end()), value, cppsort::flip(compare),
                    [&proj](auto& list) -> decltype(auto) { return proj(list.back()); }
                );
                insertion_point->push_back(iter_move(it));
            } else if (not comp(proj(last_list.front()), value)) {
                auto insertion_point = detail::lower_bound(
                    lists.begin(), cxx14::prev(lists.end()), value, compare,
                    [&proj](auto& list) -> decltype(auto) { return proj(list.front()); }
                );
                insertion_point->push_front(iter_move(it));
            } else {
                { fixed_size_list<node_type> new_list(node_pool); lists.push_back(cxx14::move(new_list)); }
                lists.back().push_back(cppsort::detail::tag_of(iter_move(it)));
            }
        }

        bool bad_distribution = lists.size() > std::sqrt(size);
        merge_encroaching_lists(lists, first, bad_distribution,
                                static_cast<typename std::remove_reference<decltype((compare))>::type&&>(compare), static_cast<typename std::remove_reference<decltype((projection))>::type&&>(projection));
    }
}}

#endif
