/*
 * Copyright (c) 2015-2025 Morwenn
 * SPDX-License-Identifier: MIT
 */
#ifndef CPPSORT_ADAPTERS_INDIRECT_ADAPTER_H_
#define CPPSORT_ADAPTERS_INDIRECT_ADAPTER_H_

////////////////////////////////////////////////////////////
// Headers
////////////////////////////////////////////////////////////
#include <functional>
#include <iterator>
#include <type_traits>
#include <utility>
#include <cpp-sort/sorter_facade.h>
#include <cpp-sort/sorter_traits.h>
#include <cpp-sort/utility/adapter_storage.h>
#include <cpp-sort/utility/functional.h>
#include <cpp-sort/utility/iter_move.h>
#include <cpp-sort/utility/size.h>
#include "../detail/checkers.h"
#include "../detail/immovable_vector.h"
#include "../detail/indiesort.h"
#include "../detail/iterator_traits.h"
#include "../detail/scope_exit.h"
#include "../detail/type_traits.h"
#include <cxx14/cxx14.hpp>

namespace cppsort
{
    ////////////////////////////////////////////////////////////
    // Adapter

    namespace detail
    {
        template<typename ForwardIterator, typename Sorter, typename Compare, typename Projection>
        auto sort_indirectly(cxx14::forward_iterator_tag, Sorter&& sorter,
                             ForwardIterator first, ForwardIterator last,
                             difference_type_t<ForwardIterator> size,
                             Compare compare, Projection projection)
            -> decltype(cppsort::detail::indiesort(static_cast<Sorter&&>(sorter),
                                                   first, last, size,
                                                   static_cast<typename std::remove_reference<decltype((compare))>::type&&>(compare), static_cast<typename std::remove_reference<decltype((projection))>::type&&>(projection)))
        {
            return cppsort::detail::indiesort(static_cast<Sorter&&>(sorter),
                                              first, last, size,
                                              static_cast<typename std::remove_reference<decltype((compare))>::type&&>(compare), static_cast<typename std::remove_reference<decltype((projection))>::type&&>(projection));
        }

        template<typename RandomAccessIterator, typename Sorter, typename Compare, typename Projection>
        auto sort_indirectly(cxx14::random_access_iterator_tag, Sorter&& sorter,
                             RandomAccessIterator first, RandomAccessIterator last,
                             difference_type_t<RandomAccessIterator> size,
                             Compare compare, Projection projection)
#ifdef __cpp_lib_uncaught_exceptions
        -> decltype(static_cast<Sorter&&>(sorter)(
            (RandomAccessIterator*)0, (RandomAccessIterator*)0,
            static_cast<typename std::remove_reference<decltype((compare))>::type&&>(compare), utility::indirect{} | static_cast<typename std::remove_reference<decltype((projection))>::type&&>(projection)
        ))
#else
        -> typename cxx14::enable_if<
                has_comparison_projection_sort_iterator<
                    Sorter,
                    RandomAccessIterator*,
                    Compare,
                    decltype(utility::indirect{} | static_cast<typename std::remove_reference<decltype((projection))>::type&&>(projection))
                >::value
            >::type
#endif
        {
            using utility::iter_move;

            ////////////////////////////////////////////////////////////
            // Indirectly sort the iterators

            immovable_vector<RandomAccessIterator> iterators(size);
            for (auto it = first; it != last; ++it) {
                iterators.emplace_back(it);
            }

#ifndef __cpp_lib_uncaught_exceptions
            // Sort the iterators on pointed values
            static_cast<Sorter&&>(sorter)(
                iterators.begin(), iterators.end(),
                static_cast<typename std::remove_reference<decltype((compare))>::type&&>(compare),
                utility::indirect{} | static_cast<typename std::remove_reference<decltype((projection))>::type&&>(projection)
            );
#else
            // Work around the sorters that return void
            auto exit_function = make_scope_success([&] {
#endif
                ////////////////////////////////////////////////////////////
                // Move the values according the iterator's positions

                // Element where the current cycle starts
                auto start = first;

                while (start != last) {
                    // Find the element to put in current's place
                    auto current = start;
                    auto next_pos = current - first;
                    // We replace all "sorted" iterators with last to make it
                    // possible to find unsorted iterators between cycles
                    auto next = cxx14::exchange(iterators[next_pos], last);

                    // Process the current cycle
                    if (next != current) {
                        auto tmp = iter_move(current);
                        while (next != start) {
                            *current = iter_move(next);
                            current = next;
                            auto next_pos = next - first;
                            next = cxx14::exchange(iterators[next_pos], last);
                        }
                        *current = static_cast<typename std::remove_reference<decltype((tmp))>::type&&>(tmp);
                    }

                    // Find the next cycle
                    do {
                        ++start;
                    } while (start != last && iterators[start - first] == last);

                }
#ifdef __cpp_lib_uncaught_exceptions
            });

            if (size < 2) {
                exit_function.deactivate();
            }

            return static_cast<Sorter&&>(sorter)(
                iterators.begin(), iterators.end(),
                static_cast<typename std::remove_reference<decltype((compare))>::type&&>(compare),
                utility::indirect{} | static_cast<typename std::remove_reference<decltype((projection))>::type&&>(projection)
            );
#endif
        }

        template<typename Sorter>
        struct indirect_adapter_impl:
            utility::adapter_storage<Sorter>,
            check_is_always_stable<Sorter>
        {
            indirect_adapter_impl() = default;

            constexpr explicit indirect_adapter_impl(Sorter&& sorter):
                utility::adapter_storage<Sorter>(static_cast<typename std::remove_reference<decltype((sorter))>::type&&>(sorter))
            {}

            template<
                typename ForwardIterable,
                typename Compare = cxx14::less<>,
                typename Projection = utility::identity,
                typename = detail::enable_if_t<
                    is_projection_v<Projection, ForwardIterable, Compare>
                >
            >
            auto operator()(ForwardIterable&& iterable,
                            Compare compare={}, Projection projection={}) const
                -> decltype(sort_indirectly(iterator_category_t<remove_cvref_t<decltype(std::begin(iterable))>>{},
                                            this->get(),
                                            std::begin(iterable), std::end(iterable),
                                            cppsort::utility::size(iterable),
                                            static_cast<typename std::remove_reference<decltype((compare))>::type&&>(compare), static_cast<typename std::remove_reference<decltype((projection))>::type&&>(projection)))
            {
                auto size = cppsort::utility::size(iterable);
                return sort_indirectly(iterator_category_t<remove_cvref_t<decltype(std::begin(iterable))>>{},
                                       this->get(),
                                       std::begin(iterable), std::end(iterable), size,
                                       static_cast<typename std::remove_reference<decltype((compare))>::type&&>(compare), static_cast<typename std::remove_reference<decltype((projection))>::type&&>(projection));
            }

            template<
                typename ForwardIterator,
                typename Compare = cxx14::less<>,
                typename Projection = utility::identity,
                typename = detail::enable_if_t<is_projection_iterator_v<
                    Projection, ForwardIterator, Compare
                >>
            >
            auto operator()(ForwardIterator first, ForwardIterator last,
                            Compare compare={}, Projection projection={}) const
                -> decltype(sort_indirectly(iterator_category_t<ForwardIterator>{},
                                            this->get(), first, last,
                                            cxx14::distance(first, last),
                                            static_cast<typename std::remove_reference<decltype((compare))>::type&&>(compare), static_cast<typename std::remove_reference<decltype((projection))>::type&&>(projection)))
            {
                auto size = cxx14::distance(first, last);
                return sort_indirectly(iterator_category_t<ForwardIterator>{},
                                       this->get(), first, last, size,
                                       static_cast<typename std::remove_reference<decltype((compare))>::type&&>(compare), static_cast<typename std::remove_reference<decltype((projection))>::type&&>(projection));
            }

            ////////////////////////////////////////////////////////////
            // Sorter traits

            using iterator_category = cxx14::forward_iterator_tag;
        };
    }

    template<typename Sorter>
    struct indirect_adapter:
        sorter_facade<detail::indirect_adapter_impl<Sorter>>
    {
        indirect_adapter() = default;

        constexpr explicit indirect_adapter(Sorter sorter):
            sorter_facade<detail::indirect_adapter_impl<Sorter>>(static_cast<typename std::remove_reference<decltype((sorter))>::type&&>(sorter))
        {}
    };

    ////////////////////////////////////////////////////////////
    // is_stable specialization

    template<typename Sorter, typename... Args>
    struct is_stable<indirect_adapter<Sorter>(Args...)>:
        is_stable<Sorter(Args...)>
    {};
}

#endif // CPPSORT_ADAPTERS_INDIRECT_ADAPTER_H_
