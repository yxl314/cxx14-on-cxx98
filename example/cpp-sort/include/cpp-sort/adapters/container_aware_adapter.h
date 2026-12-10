/*
 * Copyright (c) 2016-2022 Morwenn
 * SPDX-License-Identifier: MIT
 */
#ifndef CPPSORT_ADAPTERS_CONTAINER_AWARE_ADAPTER_H_
#define CPPSORT_ADAPTERS_CONTAINER_AWARE_ADAPTER_H_

////////////////////////////////////////////////////////////
// Headers
////////////////////////////////////////////////////////////
#include <functional>
#include <type_traits>
#include <utility>
#include <cpp-sort/comparators/projection_compare.h>
#include <cpp-sort/sorter_facade.h>
#include <cpp-sort/sorter_traits.h>
#include <cpp-sort/utility/adapter_storage.h>
#include "../detail/type_traits.h"

namespace cppsort
{
    namespace detail
    {
        // Hide potential out-of-scope sort()
        struct nope_type {};
        template<typename... Args>
        auto sort(Args&&...)
            -> nope_type;

        struct adl_despair
        {
            template<typename Sorter, typename Iterable>
            auto operator()(Sorter sorter, Iterable& iterable) const
                -> decltype(sort(static_cast<typename std::remove_reference<decltype((sorter))>::type&&>(sorter), iterable))
            {
                return sort(static_cast<typename std::remove_reference<decltype((sorter))>::type&&>(sorter), iterable);
            }

            template<typename Sorter, typename Iterable, typename Function>
            auto operator()(Sorter sorter, Iterable& iterable, Function function) const
                -> decltype(sort(static_cast<typename std::remove_reference<decltype((sorter))>::type&&>(sorter), iterable, static_cast<typename std::remove_reference<decltype((function))>::type&&>(function)))
            {
                return sort(static_cast<typename std::remove_reference<decltype((sorter))>::type&&>(sorter), iterable, static_cast<typename std::remove_reference<decltype((function))>::type&&>(function));
            }

            template<typename Sorter, typename Iterable, typename Compare, typename Projection>
            auto operator()(Sorter sorter, Iterable& iterable, Compare compare, Projection projection) const
                -> decltype(sort(static_cast<typename std::remove_reference<decltype((sorter))>::type&&>(sorter), iterable,
                                 static_cast<typename std::remove_reference<decltype((compare))>::type&&>(compare), static_cast<typename std::remove_reference<decltype((projection))>::type&&>(projection)))
            {
                return sort(static_cast<typename std::remove_reference<decltype((sorter))>::type&&>(sorter), iterable,
                            static_cast<typename std::remove_reference<decltype((compare))>::type&&>(compare), static_cast<typename std::remove_reference<decltype((projection))>::type&&>(projection));
            }
        };

        template<typename Sorter, typename Iterable>
        struct can_sort:
            conjunction<
                is_invocable<adl_despair, Sorter, Iterable&>,
                negation<is_invocable_r<nope_type, adl_despair, Sorter, Iterable&>>
            >
        {};

        template<typename Sorter, typename Iterable, typename Compare>
        struct can_comparison_sort:
            conjunction<
                is_invocable<adl_despair, Sorter, Iterable&, Compare>,
                negation<is_invocable_r<nope_type, adl_despair, Sorter, Iterable&, Compare>>,
                is_projection<utility::identity, Iterable, Compare>
            >
        {};

        template<typename Sorter, typename Iterable, typename Projection>
        struct can_projection_sort:
            conjunction<
                is_invocable<adl_despair, Sorter, Iterable&, Projection>,
                negation<is_invocable_r<nope_type, adl_despair, Sorter, Iterable&, Projection>>,
                is_projection<Projection, Iterable>
            >
        {};

        template<typename Sorter, typename Iterable, typename Compare, typename Projection>
        struct can_comparison_projection_sort:
            conjunction<
                is_invocable<adl_despair, Sorter, Iterable&, Compare, Projection>,
                negation<is_invocable_r<nope_type, adl_despair, Sorter, Iterable&, Compare, Projection>>,
                is_projection<Projection, Iterable, Compare>
            >
        {};

        template<typename Sorter>
        struct container_aware_adapter_base:
            utility::adapter_storage<Sorter>
        {
            container_aware_adapter_base() = default;

            constexpr explicit container_aware_adapter_base(Sorter&& sorter):
                utility::adapter_storage<Sorter>(static_cast<typename std::remove_reference<decltype((sorter))>::type&&>(sorter))
            {}

            template<
                bool Stability = false,
                typename Iterable
            >
            auto operator()(Iterable& iterable) const
                -> detail::enable_if_t<
                    detail::can_sort<Sorter, Iterable>::value,
                    conditional_t<
                        Stability,
                        cxx14::false_type,
                        decltype(detail::adl_despair{}(this->get(), iterable))
                    >
                >
            {
                return detail::adl_despair{}(this->get(), iterable);
            }

            template<
                bool Stability = false,
                typename Iterable
            >
            auto operator()(Iterable& iterable) const
                -> detail::enable_if_t<
                    not detail::can_sort<Sorter, Iterable>::value,
                    conditional_t<
                        Stability,
                        cppsort::is_stable<Sorter(Iterable&)>,
                        decltype(this->get()(iterable))
                    >
                >
            {
                return this->get()(iterable);
            }

            template<
                bool Stability = false,
                typename Iterable,
                typename Compare
            >
            auto operator()(Iterable& iterable, Compare compare) const
                -> detail::enable_if_t<
                    detail::can_comparison_sort<Sorter, Iterable, Compare>::value,
                    conditional_t<
                        Stability,
                        cxx14::false_type,
                        decltype(detail::adl_despair{}(this->get(), iterable, static_cast<typename std::remove_reference<decltype((compare))>::type&&>(compare)))
                    >
                >
            {
                return detail::adl_despair{}(this->get(), iterable, static_cast<typename std::remove_reference<decltype((compare))>::type&&>(compare));
            }

            template<
                bool Stability = false,
                typename Iterable,
                typename Compare
            >
            auto operator()(Iterable& iterable, Compare compare) const
                -> detail::enable_if_t<
                    not is_projection_v<Compare, Iterable> &&
                    not detail::can_comparison_sort<Sorter, Iterable, Compare>::value,
                    conditional_t<
                        Stability,
                        cppsort::is_stable<Sorter(Iterable&, Compare)>,
                        decltype(this->get()(iterable, static_cast<typename std::remove_reference<decltype((compare))>::type&&>(compare)))
                    >
                >
            {
                return this->get()(iterable, static_cast<typename std::remove_reference<decltype((compare))>::type&&>(compare));
            }

            template<
                bool Stability = false,
                typename Iterable,
                typename Projection
            >
            auto operator()(Iterable& iterable, Projection projection) const
                -> detail::enable_if_t<
                    not detail::can_comparison_sort<Sorter, Iterable, Projection>::value &&
                    detail::can_projection_sort<Sorter, Iterable, Projection>::value,
                    conditional_t<
                        Stability,
                        cxx14::false_type,
                        decltype(detail::adl_despair{}(this->get(), iterable, static_cast<typename std::remove_reference<decltype((projection))>::type&&>(projection)))
                    >
                >
            {
                return detail::adl_despair{}(this->get(), iterable, static_cast<typename std::remove_reference<decltype((projection))>::type&&>(projection));
            }

            template<
                bool Stability = false,
                typename Iterable,
                typename Projection
            >
            auto operator()(Iterable& iterable, Projection projection) const
                -> detail::enable_if_t<
                    not detail::can_projection_sort<Sorter, Iterable, Projection>::value &&
                    detail::can_comparison_projection_sort<Sorter, Iterable, cxx14::less<>, Projection>::value,
                    conditional_t<
                        Stability,
                        cxx14::false_type,
                        decltype(detail::adl_despair{}(this->get(), iterable,
                                                       cxx14::less<>{}, static_cast<typename std::remove_reference<decltype((projection))>::type&&>(projection)))
                    >
                >
            {
                return detail::adl_despair{}(this->get(), iterable,
                                             cxx14::less<>{}, static_cast<typename std::remove_reference<decltype((projection))>::type&&>(projection));
            }

            template<
                bool Stability = false,
                typename Iterable,
                typename Projection
            >
            auto operator()(Iterable& iterable, Projection projection) const
                -> detail::enable_if_t<
                    not detail::can_projection_sort<Sorter, Iterable, Projection>::value &&
                    not detail::can_comparison_projection_sort<Sorter, Iterable, cxx14::less<>, Projection>::value &&
                    detail::can_comparison_sort<
                        Sorter,
                        Iterable,
                        projection_compare<cxx14::less<>, Projection>
                    >::value,
                    conditional_t<
                        Stability,
                        cxx14::false_type,
                        decltype(detail::adl_despair{}(this->get(), iterable,
                                                       make_projection_compare(cxx14::less<>{}, static_cast<typename std::remove_reference<decltype((projection))>::type&&>(projection))))
                    >
                >
            {
                return detail::adl_despair{}(this->get(), iterable,
                                             make_projection_compare(cxx14::less<>{}, static_cast<typename std::remove_reference<decltype((projection))>::type&&>(projection)));
            }

            template<
                bool Stability = false,
                typename Iterable,
                typename Projection
            >
            auto operator()(Iterable& iterable, Projection projection) const
                -> detail::enable_if_t<
                    is_projection_v<Projection, Iterable> &&
                    not detail::can_projection_sort<Sorter, Iterable, Projection>::value &&
                    not detail::can_comparison_projection_sort<Sorter, Iterable, cxx14::less<>, Projection>::value &&
                    not detail::can_comparison_sort<
                        Sorter,
                        Iterable,
                        projection_compare<cxx14::less<>, Projection>
                    >::value,
                    conditional_t<
                        Stability,
                        cppsort::is_stable<Sorter(Iterable&, Projection)>,
                        decltype(this->get()(iterable, static_cast<typename std::remove_reference<decltype((projection))>::type&&>(projection)))
                    >
                >
            {
                return this->get()(iterable, static_cast<typename std::remove_reference<decltype((projection))>::type&&>(projection));
            }

            template<
                bool Stability = false,
                typename Iterable,
                typename Compare,
                typename Projection
            >
            auto operator()(Iterable& iterable, Compare compare, Projection projection) const
                -> detail::enable_if_t<
                    detail::can_comparison_projection_sort<Sorter, Iterable, Compare, Projection>::value,
                    conditional_t<
                        Stability,
                        cxx14::false_type,
                        decltype(detail::adl_despair{}(this->get(), iterable,
                                                       static_cast<typename std::remove_reference<decltype((compare))>::type&&>(compare), static_cast<typename std::remove_reference<decltype((projection))>::type&&>(projection)))
                    >
                >
            {
                return detail::adl_despair{}(this->get(), iterable,
                                             static_cast<typename std::remove_reference<decltype((compare))>::type&&>(compare), static_cast<typename std::remove_reference<decltype((projection))>::type&&>(projection));
            }

            template<
                bool Stability = false,
                typename Iterable,
                typename Compare,
                typename Projection
            >
            auto operator()(Iterable& iterable, Compare compare, Projection projection) const
                -> detail::enable_if_t<
                    not detail::can_comparison_projection_sort<Sorter, Iterable, Compare, Projection>::value &&
                    detail::can_comparison_sort<
                        Sorter,
                        Iterable,
                        projection_compare<Compare, Projection>
                    >::value,
                    conditional_t<
                        Stability,
                        cxx14::false_type,
                        decltype(detail::adl_despair{}(this->get(), iterable,
                                                       make_projection_compare(static_cast<typename std::remove_reference<decltype((compare))>::type&&>(compare), static_cast<typename std::remove_reference<decltype((projection))>::type&&>(projection))))
                    >
                >
            {
                return detail::adl_despair{}(this->get(), iterable,
                                             make_projection_compare(static_cast<typename std::remove_reference<decltype((compare))>::type&&>(compare), static_cast<typename std::remove_reference<decltype((projection))>::type&&>(projection)));
            }

            template<
                bool Stability = false,
                typename Iterable,
                typename Compare,
                typename Projection
            >
            auto operator()(Iterable& iterable, Compare compare, Projection projection) const
                -> detail::enable_if_t<
                    not detail::can_comparison_projection_sort<Sorter, Iterable, Compare, Projection>::value &&
                    not detail::can_comparison_sort<
                        Sorter,
                        Iterable,
                        projection_compare<Compare, Projection>
                    >::value,
                    conditional_t<
                        Stability,
                        cppsort::is_stable<Sorter(Iterable&, Compare, Projection)>,
                        decltype(this->get()(iterable, static_cast<typename std::remove_reference<decltype((compare))>::type&&>(compare), static_cast<typename std::remove_reference<decltype((projection))>::type&&>(projection)))
                    >
                >
            {
                return this->get()(iterable, static_cast<typename std::remove_reference<decltype((compare))>::type&&>(compare), static_cast<typename std::remove_reference<decltype((projection))>::type&&>(projection));
            }
        };
    }

    template<typename Sorter>
    struct container_aware_adapter:
        detail::container_aware_adapter_base<Sorter>,
        detail::sorter_facade_fptr<
            container_aware_adapter<Sorter>,
            cxx14::is_empty<Sorter>::value
        >
    {
        container_aware_adapter() = default;

        constexpr explicit container_aware_adapter(Sorter sorter):
            detail::container_aware_adapter_base<Sorter>(static_cast<typename std::remove_reference<decltype((sorter))>::type&&>(sorter))
        {}
    };

    ////////////////////////////////////////////////////////////
    // is_stable specialization

    template<typename Sorter, typename... Args>
    struct is_stable<container_aware_adapter<Sorter>(Args...)>:
        decltype(container_aware_adapter<Sorter>{}.template operator()<true>(cxx14::declval<Args&>()...))
    {};
}

#ifdef CPPSORT_SORTERS_INSERTION_SORTER_DONE_
#include "../detail/container_aware/insertion_sort.h"
#endif

#ifdef CPPSORT_SORTERS_MEL_SORTER_DONE_
#include "../detail/container_aware/mel_sort.h"
#endif

#ifdef CPPSORT_SORTERS_MERGE_SORTER_DONE_
#include "../detail/container_aware/merge_sort.h"
#endif

#ifdef CPPSORT_SORTERS_SELECTION_SORTER_DONE_
#include "../detail/container_aware/selection_sort.h"
#include <cxx14/cxx14.hpp>
#endif

#define CPPSORT_ADAPTERS_CONTAINER_AWARE_ADAPTER_DONE_

#endif // CPPSORT_ADAPTERS_CONTAINER_AWARE_ADAPTER_H_
