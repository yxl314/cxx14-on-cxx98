#ifndef CPPSORT_DETAIL_CONTAINER_AWARE_MEL_SORT_H_
#define CPPSORT_DETAIL_CONTAINER_AWARE_MEL_SORT_H_

#include <forward_list>
#include <functional>
#include <iterator>
#include <list>
#include <type_traits>
#include <utility>
#include <vector>
#include <cpp-sort/comparators/flip.h>
#include <cpp-sort/comparators/projection_compare.h>
#include <cpp-sort/fwd.h>
#include <cpp-sort/sorter_facade.h>
#include <cpp-sort/sorter_traits.h>
#include <cpp-sort/utility/as_function.h>
#include <cpp-sort/utility/functional.h>
#include "../lower_bound.h"
#include "../type_traits.h"
#include <cxx14/cxx14.hpp>

namespace cppsort
{
    namespace detail
    {
        template<typename Compare, typename Projection, typename... Args>
        auto list_mel_sort(cxx14::list<Args...>& collection, Compare compare, Projection projection)
            -> void
        {
            auto&& comp = utility::as_function(compare);
            auto&& proj = utility::as_function(projection);

            if (collection.size() < 2) return;

            cxx14::vector<cxx14::list<Args...>> lists;
            lists.emplace_back();
            lists.back().splice(lists.back().begin(), collection, collection.begin());

            while (not collection.empty()) {
                auto&& value = proj(collection.front());

                auto& last_list = lists.back();
                if (not comp(value, proj(last_list.back()))) {
                    auto insertion_point = detail::lower_bound(
                        lists.begin(), cxx14::prev(lists.end()), value, cppsort::flip(compare),
                        [&proj](auto& list) -> decltype(auto) { return proj(list.back()); }
                    );
                    insertion_point->splice(insertion_point->end(), collection, collection.begin());
                } else if (not comp(proj(last_list.front()), value)) {
                    auto insertion_point = detail::lower_bound(
                        lists.begin(), cxx14::prev(lists.end()), value, compare,
                        [&proj](auto& list) -> decltype(auto) { return proj(list.front()); }
                    );
                    insertion_point->splice(insertion_point->begin(), collection, collection.begin());
                } else {
                    lists.emplace_back();
                    lists.back().splice(lists.back().begin(), collection, collection.begin());
                }
            }

            while (lists.size() > 1) {
                if (lists.size() % 2 != 0) {
                    auto last_it = cxx14::prev(lists.end());
                    auto last_1_it = cxx14::prev(last_it);
                    last_1_it->merge(*last_it, make_projection_compare(comp, proj));
                    lists.pop_back();
                }

                auto first_it = lists.begin();
                auto half_it = first_it + lists.size() / 2;
                while (half_it != lists.end()) {
                    first_it->merge(*half_it, make_projection_compare(comp, proj));
                    ++first_it;
                    ++half_it;
                }

                lists.erase(lists.begin() + lists.size() / 2, lists.end());
            }

            collection.splice(collection.begin(), lists.front());
        }

        template<typename Compare, typename Projection, typename... Args>
        auto flist_mel_sort(cxx14::forward_list<Args...>& collection, Compare compare, Projection projection)
            -> void
        {
            auto&& comp = utility::as_function(compare);
            auto&& proj = utility::as_function(projection);

            if (collection.begin() == collection.end() || cxx14::next(collection.begin()) == collection.end()) {
                return;
            }

            struct flist
            {
                flist():
                    list(),
                    last(list.begin())
                {}

                flist(const cxx14::tag<flist>& other):
                    list(cxx14::move(other.get().list)),
                    last(other.get().last)
                {}

                auto operator=(const cxx14::tag<flist>& other)
                    -> flist&
                {
                    list = cxx14::move(other.get().list);
                    last = other.get().last;
                    return *this;
                }

                cxx14::forward_list<Args...> list;
                typename cxx14::forward_list<Args...>::iterator last;
            };

            cxx14::vector<flist> lists;
            lists.emplace_back();
            lists.back().list.splice_after(lists.back().list.before_begin(),
                                           collection, collection.before_begin());
            lists.back().last = lists.back().list.begin();

            while (not collection.empty()) {
                auto&& value = proj(collection.front());

                auto& last_list = lists.back();
                if (not comp(value, proj(*last_list.last))) {
                    auto insertion_point = detail::lower_bound(
                        lists.begin(), cxx14::prev(lists.end()), value, cppsort::flip(compare),
                        [&proj](auto& list) -> decltype(auto) { return proj(*list.last); }
                    );
                    insertion_point->list.splice_after(insertion_point->last, collection,
                                                       collection.before_begin());
                    insertion_point->last = cxx14::next(insertion_point->last);
                } else if (not comp(proj(last_list.list.front()), value)) {
                    auto insertion_point = detail::lower_bound(
                        lists.begin(), cxx14::prev(lists.end()), value, compare,
                        [&proj](auto& list) -> decltype(auto) { return proj(list.list.front()); }
                    );
                    insertion_point->list.splice_after(insertion_point->list.before_begin(),
                                                       collection, collection.before_begin());
                } else {
                    lists.emplace_back();
                    lists.back().list.splice_after(lists.back().list.before_begin(),
                                                   collection, collection.before_begin());
                    lists.back().last = lists.back().list.begin();
                }
            }

            while (lists.size() > 1) {
                if (lists.size() % 2 != 0) {
                    auto last_it = cxx14::prev(lists.end());
                    auto last_1_it = cxx14::prev(last_it);
                    last_1_it->list.merge(last_it->list, make_projection_compare(comp, proj));
                    lists.pop_back();
                }

                auto first_it = lists.begin();
                auto half_it = first_it + lists.size() / 2;
                while (half_it != lists.end()) {
                    first_it->list.merge(half_it->list, make_projection_compare(comp, proj));
                    ++first_it;
                    ++half_it;
                }

                lists.erase(lists.begin() + lists.size() / 2, lists.end());
            }

            collection.splice_after(collection.before_begin(), lists.front().list);
        }
    }

    template<>
    struct container_aware_adapter<mel_sorter>:
        detail::container_aware_adapter_base<mel_sorter>,
        detail::sorter_facade_fptr<
            container_aware_adapter<mel_sorter>,
            cxx14::is_empty<mel_sorter>::value
        >
    {
        using detail::container_aware_adapter_base<mel_sorter>::operator();

        container_aware_adapter() = default;
        constexpr explicit container_aware_adapter(mel_sorter) noexcept {}

        template<typename... Args>
        auto operator()(cxx14::list<Args...>& iterable) const
            -> void
        {
            detail::list_mel_sort(iterable, cxx14::less<>{}, utility::identity{});
        }

        template<typename Compare, typename... Args>
        auto operator()(cxx14::list<Args...>& iterable, Compare compare) const
            -> detail::enable_if_t<
                is_projection_v<utility::identity, cxx14::list<Args...>, Compare>
            >
        {
            detail::list_mel_sort(iterable, static_cast<typename std::remove_reference<decltype((compare))>::type&&>(compare), utility::identity{});
        }

        template<typename Projection, typename... Args>
        auto operator()(cxx14::list<Args...>& iterable, Projection projection) const
            -> detail::enable_if_t<
                is_projection_v<Projection, cxx14::list<Args...>>
            >
        {
            detail::list_mel_sort(iterable, cxx14::less<>{}, static_cast<typename std::remove_reference<decltype((projection))>::type&&>(projection));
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
            detail::list_mel_sort(iterable, static_cast<typename std::remove_reference<decltype((compare))>::type&&>(compare), static_cast<typename std::remove_reference<decltype((projection))>::type&&>(projection));
        }

        template<typename... Args>
        auto operator()(cxx14::forward_list<Args...>& iterable) const
            -> void
        {
            detail::flist_mel_sort(iterable, cxx14::less<>{}, utility::identity{});
        }

        template<typename Compare, typename... Args>
        auto operator()(cxx14::forward_list<Args...>& iterable, Compare compare) const
            -> detail::enable_if_t<
                is_projection_v<utility::identity, cxx14::forward_list<Args...>, Compare>
            >
        {
            detail::flist_mel_sort(iterable, static_cast<typename std::remove_reference<decltype((compare))>::type&&>(compare), utility::identity{});
        }

        template<typename Projection, typename... Args>
        auto operator()(cxx14::forward_list<Args...>& iterable, Projection projection) const
            -> detail::enable_if_t<
                is_projection_v<Projection, cxx14::forward_list<Args...>>
            >
        {
            detail::flist_mel_sort(iterable, cxx14::less<>{}, static_cast<typename std::remove_reference<decltype((projection))>::type&&>(projection));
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
            detail::flist_mel_sort(iterable, static_cast<typename std::remove_reference<decltype((compare))>::type&&>(compare), static_cast<typename std::remove_reference<decltype((projection))>::type&&>(projection));
        }
    };
}

#endif
