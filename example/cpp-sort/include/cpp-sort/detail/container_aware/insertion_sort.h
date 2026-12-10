/*
 * Copyright (c) 2016-2021 Morwenn
 * SPDX-License-Identifier: MIT
 */
#ifndef CPPSORT_DETAIL_CONTAINER_AWARE_INSERTION_SORT_H_
#define CPPSORT_DETAIL_CONTAINER_AWARE_INSERTION_SORT_H_

////////////////////////////////////////////////////////////
// Headers
////////////////////////////////////////////////////////////
#include <forward_list>
#include <functional>
#include <iterator>
#include <list>
#include <type_traits>
#include <utility>
#include <cpp-sort/fwd.h>
#include <cpp-sort/sorter_facade.h>
#include <cpp-sort/sorter_traits.h>
#include <cpp-sort/utility/as_function.h>
#include <cpp-sort/utility/functional.h>
#include "../bitops.h"
#include "../type_traits.h"
#include "../upper_bound.h"
#include <cxx14/cxx14.hpp>

namespace cppsort
{
    namespace detail
    {
        template<typename Compare, typename Projection, typename... Args>
        auto list_insertion_sort(cxx14::list<Args...>& collection,
                                 Compare compare, Projection projection)
            -> void
        {
            auto&& proj = utility::as_function(projection);

            auto it = collection.begin();
            auto last = collection.end();
            if (it == last) return;

            // Size of the list where a value is inserted
            typename cxx14::list<Args...>::difference_type size = 1;

            ++it;
            while (it != last) {
                auto insertion_point = upper_bound_n(collection.begin(), size, proj(*it),
                                                     compare, projection);
                if (insertion_point == it) {
                    ++it;
                } else {
                    auto next = cxx14::next(it);
                    collection.splice(insertion_point, collection, it);
                    it = next;
                }
                ++size;
            }
        }

        template<typename Compare, typename Projection, typename... Args>
        auto flist_insertion_sort(cxx14::forward_list<Args...>& collection,
                                  Compare compare, Projection projection)
            -> void
        {
            auto&& comp = utility::as_function(compare);
            auto&& proj = utility::as_function(projection);

            auto it = collection.before_begin();
            auto last = collection.end();
            if (++it == last) return;

            // Size of the list where a value is inserted
            typename cxx14::forward_list<Args...>::difference_type size = 1;

            while (cxx14::next(it) != last) {
                // Binary search to find where to insert the value, we can't
                // use upper_bound because of the specificities of forward_list
                auto&& value = proj(*cxx14::next(it));
                auto insertion_point = collection.before_begin();
                for (auto search_size = size ; search_size > 0 ;) {
                    auto search_it = cxx14::next(insertion_point, half(search_size));
                    if (not comp(value, proj(*cxx14::next(search_it)))) {
                        insertion_point = ++search_it;
                        search_size -= half(search_size) + 1;
                    } else {
                        search_size = half(search_size);
                    }
                }

                if (insertion_point == it) {
                    ++it;
                } else {
                    // We splice the elements after it to some position before it,
                    // so this effectively advances the iterator towards last
                    collection.splice_after(insertion_point, collection, it);
                }
                ++size;
            }
        }
    }

    template<>
    struct container_aware_adapter<insertion_sorter>:
        detail::container_aware_adapter_base<insertion_sorter>,
        detail::sorter_facade_fptr<
            container_aware_adapter<insertion_sorter>,
            cxx14::is_empty<insertion_sorter>::value
        >
    {
        container_aware_adapter() = default;
        constexpr explicit container_aware_adapter(insertion_sorter) noexcept {}

        ////////////////////////////////////////////////////////////
        // cxx14::list

        template<typename... Args>
        auto operator()(cxx14::list<Args...>& iterable) const
            -> void
        {
            detail::list_insertion_sort(iterable, cxx14::less<>{}, utility::identity{});
        }

        template<typename Compare, typename... Args>
        auto operator()(cxx14::list<Args...>& iterable, Compare compare) const
            -> detail::enable_if_t<
                is_projection_v<utility::identity, cxx14::list<Args...>, Compare>
            >
        {
            detail::list_insertion_sort(iterable, static_cast<typename std::remove_reference<decltype((compare))>::type&&>(compare), utility::identity{});
        }

        template<typename Projection, typename... Args>
        auto operator()(cxx14::list<Args...>& iterable, Projection projection) const
            -> detail::enable_if_t<
                is_projection_v<Projection, cxx14::list<Args...>>
            >
        {
            detail::list_insertion_sort(iterable, cxx14::less<>{}, static_cast<typename std::remove_reference<decltype((projection))>::type&&>(projection));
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
            detail::list_insertion_sort(iterable, static_cast<typename std::remove_reference<decltype((compare))>::type&&>(compare), static_cast<typename std::remove_reference<decltype((projection))>::type&&>(projection));
        }

        ////////////////////////////////////////////////////////////
        // cxx14::forward_list

        template<typename... Args>
        auto operator()(cxx14::forward_list<Args...>& iterable) const
            -> void
        {
            detail::flist_insertion_sort(iterable, cxx14::less<>{}, utility::identity{});
        }

        template<typename Compare, typename... Args>
        auto operator()(cxx14::forward_list<Args...>& iterable, Compare compare) const
            -> detail::enable_if_t<
                is_projection_v<utility::identity, cxx14::forward_list<Args...>, Compare>
            >
        {
            detail::flist_insertion_sort(iterable, static_cast<typename std::remove_reference<decltype((compare))>::type&&>(compare), utility::identity{});
        }

        template<typename Projection, typename... Args>
        auto operator()(cxx14::forward_list<Args...>& iterable, Projection projection) const
            -> detail::enable_if_t<
                is_projection_v<Projection, cxx14::forward_list<Args...>>
            >
        {
            detail::flist_insertion_sort(iterable, cxx14::less<>{}, static_cast<typename std::remove_reference<decltype((projection))>::type&&>(projection));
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
            detail::flist_insertion_sort(iterable, static_cast<typename std::remove_reference<decltype((compare))>::type&&>(compare), static_cast<typename std::remove_reference<decltype((projection))>::type&&>(projection));
        }

        ////////////////////////////////////////////////////////////
        // Generic overload

        template<
            typename First, typename... Args,
            typename = detail::enable_if_t<
                not detail::is_specialization_of_v<detail::remove_cvref_t<First>, cxx14::list> &&
                not detail::is_specialization_of_v<detail::remove_cvref_t<First>, cxx14::forward_list>
            >
        >
        auto operator()(First&& first, Args&&... args) const
            -> decltype(detail::container_aware_adapter_base<insertion_sorter>::operator()(
                   static_cast<First&&>(first), static_cast<Args&&>(args)...
            ))
        {
            return detail::container_aware_adapter_base<insertion_sorter>::operator()(
                static_cast<First&&>(first), static_cast<Args&&>(args)...
            );
        }
    };
}

#endif // CPPSORT_DETAIL_CONTAINER_AWARE_INSERTION_SORT_H_
