#ifndef CPPSORT_DETAIL_EMPTY_SORTER_H_
#define CPPSORT_DETAIL_EMPTY_SORTER_H_

#include <array>
#include <cstddef>
#include <functional>
#include <type_traits>
#include <cpp-sort/sorter_traits.h>
#include <cpp-sort/utility/functional.h>
#include <cpp-sort/utility/sorting_networks.h>
#include "attributes.h"
#include "type_traits.h"
#include <cxx14/cxx14.hpp>

namespace cppsort
{
namespace detail
{

    struct empty_sorter_impl
    {
        template<
            typename ForwardIterator,
            typename Compare = cxx14::less<>,
            typename Projection = utility::identity,
            typename = detail::enable_if_t<is_projection_iterator_v<
                Projection, ForwardIterator, Compare
            >>
        >
        constexpr auto operator()(ForwardIterator, ForwardIterator,
                                  Compare={}, Projection={}) const noexcept
            -> void
        {}
    };

    struct empty_network_sorter_impl:
        empty_sorter_impl
    {
        template<typename DifferenceType=std::ptrdiff_t>
        CPPSORT_ATTRIBUTE_NODISCARD
        static constexpr auto index_pairs() noexcept
            -> cxx14::array<utility::index_pair<DifferenceType>, 0>
        {
            return {};
        }
    };
}}

#endif
