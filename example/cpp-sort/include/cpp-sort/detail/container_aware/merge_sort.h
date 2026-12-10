/*
 * Copyright (c) 2016-2021 Morwenn
 * SPDX-License-Identifier: MIT
 */
#ifndef CPPSORT_DETAIL_CONTAINER_AWARE_MERGE_SORT_H_
#define CPPSORT_DETAIL_CONTAINER_AWARE_MERGE_SORT_H_

////////////////////////////////////////////////////////////
// Headers
////////////////////////////////////////////////////////////
#include <forward_list>
#include <functional>
#include <iterator>
#include <list>
#include <type_traits>
#include <utility>
#include <cpp-sort/comparators/projection_compare.h>
#include <cpp-sort/fwd.h>
#include <cpp-sort/sorter_facade.h>
#include <cpp-sort/sorter_traits.h>
#include <cpp-sort/utility/functional.h>
#include <cpp-sort/utility/size.h>
#include "../type_traits.h"
#include <cxx14/cxx14.hpp>

namespace cppsort
{
    namespace detail
    {
        template<typename Compare, typename Projection, typename... Args>
        auto list_merge_sort(cxx14::list<Args...>& collection,
                             Compare compare, Projection projection)
            -> void
        {
            if (collection.size() < 2) return;

            // Extract left part
            auto first = collection.begin();
            auto middle = cxx14::next(first, collection.size() / 2);
            cxx14::list<Args...> left(collection.get_allocator());
            left.splice(left.begin(), collection, first, middle);

            // Recursively sort, then merge
            list_merge_sort(left, compare, projection);
            list_merge_sort(collection, compare, projection);
            collection.merge(cxx14::move(left), make_projection_compare(static_cast<typename std::remove_reference<decltype((compare))>::type&&>(compare),
                                                                      static_cast<typename std::remove_reference<decltype((projection))>::type&&>(projection)));
        }

        template<typename Compare, typename Projection,
                 typename Size, typename... Args>
        auto flist_merge_sort(cxx14::forward_list<Args...>& collection, Size size,
                              Compare compare, Projection projection)
            -> void
        {
            if (size < 2) return;

            // Extract left part
            auto first = collection.before_begin();
            auto middle = cxx14::next(first, size / 2 + 1);
            cxx14::forward_list<Args...> left(collection.get_allocator());
            left.splice_after(left.before_begin(), collection, first, middle);

            // Recursively sort, then merge
            flist_merge_sort(left, size / 2, compare, projection);
            flist_merge_sort(collection, size - size / 2, compare, projection);
            collection.merge(cxx14::move(left), make_projection_compare(static_cast<typename std::remove_reference<decltype((compare))>::type&&>(compare),
                                                                      static_cast<typename std::remove_reference<decltype((projection))>::type&&>(projection)));
        }
    }

    template<>
    struct container_aware_adapter<merge_sorter>:
        detail::container_aware_adapter_base<merge_sorter>,
        detail::sorter_facade_fptr<
            container_aware_adapter<merge_sorter>,
            cxx14::is_empty<merge_sorter>::value
        >
    {
        using detail::container_aware_adapter_base<merge_sorter>::operator();

        container_aware_adapter() = default;
        constexpr explicit container_aware_adapter(merge_sorter) noexcept {}

        ////////////////////////////////////////////////////////////
        // cxx14::list

        template<typename... Args>
        auto operator()(cxx14::list<Args...>& iterable) const
            -> void
        {
            detail::list_merge_sort(iterable, cxx14::less<>{}, utility::identity{});
        }

        template<typename Compare, typename... Args>
        auto operator()(cxx14::list<Args...>& iterable, Compare compare) const
            -> detail::enable_if_t<
                is_projection_v<utility::identity, cxx14::list<Args...>, Compare>
            >
        {
            detail::list_merge_sort(iterable, static_cast<typename std::remove_reference<decltype((compare))>::type&&>(compare), utility::identity{});
        }

        template<typename Projection, typename... Args>
        auto operator()(cxx14::list<Args...>& iterable, Projection projection) const
            -> detail::enable_if_t<
                is_projection_v<Projection, cxx14::list<Args...>>
            >
        {
            detail::list_merge_sort(iterable, cxx14::less<>{}, static_cast<typename std::remove_reference<decltype((projection))>::type&&>(projection));
        }

        template<
            typename Compare,
            typename Projection,
            typename... Args,
            typename = detail::enable_if_t<
                is_projection_v<Projection, cxx14::list<Args...>, Compare>
            >
        >
        auto operator()(cxx14::list<Args...>& iterable,
                        Compare compare, Projection projection) const
            -> void
        {
            detail::list_merge_sort(iterable, static_cast<typename std::remove_reference<decltype((compare))>::type&&>(compare), static_cast<typename std::remove_reference<decltype((projection))>::type&&>(projection));
        }

        ////////////////////////////////////////////////////////////
        // cxx14::forward_list

        template<typename... Args>
        auto operator()(cxx14::forward_list<Args...>& iterable) const
            -> void
        {
            detail::flist_merge_sort(iterable, utility::size(iterable),
                                     cxx14::less<>{}, utility::identity{});
        }

        template<typename Compare, typename... Args>
        auto operator()(cxx14::forward_list<Args...>& iterable, Compare compare) const
            -> detail::enable_if_t<
                is_projection_v<utility::identity, cxx14::forward_list<Args...>, Compare>
            >
        {
            detail::flist_merge_sort(iterable, utility::size(iterable),
                                     static_cast<typename std::remove_reference<decltype((compare))>::type&&>(compare), utility::identity{});
        }

        template<typename Projection, typename... Args>
        auto operator()(cxx14::forward_list<Args...>& iterable, Projection projection) const
            -> detail::enable_if_t<
                is_projection_v<Projection, cxx14::forward_list<Args...>>
            >
        {
            detail::flist_merge_sort(iterable, utility::size(iterable),
                                     cxx14::less<>{}, static_cast<typename std::remove_reference<decltype((projection))>::type&&>(projection));
        }

        template<
            typename Compare,
            typename Projection,
            typename... Args,
            typename = detail::enable_if_t<
                is_projection_v<Projection, cxx14::forward_list<Args...>, Compare>
            >
        >
        auto operator()(cxx14::forward_list<Args...>& iterable,
                        Compare compare, Projection projection) const
            -> void
        {
            detail::flist_merge_sort(iterable, utility::size(iterable),
                                     static_cast<typename std::remove_reference<decltype((compare))>::type&&>(compare), static_cast<typename std::remove_reference<decltype((projection))>::type&&>(projection));
        }
    };
}

#endif // CPPSORT_DETAIL_CONTAINER_AWARE_MERGE_SORT_H_
