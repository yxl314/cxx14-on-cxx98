#ifndef CPPSORT_SORTERS_SPLIT_SORTER_H_
#define CPPSORT_SORTERS_SPLIT_SORTER_H_

#include <iterator>
#include <type_traits>
#include <cpp-sort/adapters/split_adapter.h>
#include <cpp-sort/sorters/pdq_sorter.h>
#include <cpp-sort/utility/static_const.h>
#include "../detail/config.h"
#include <cxx14/cxx14.hpp>

namespace cppsort
{
    namespace deprecated
    {
        struct split_sorter:
            split_adapter<pdq_sorter>
        {
            split_sorter() = default;
            using iterator_category = cxx14::random_access_iterator_tag;
        };
    }

    struct CPPSORT_DEPRECATED("split_sorter is deprecated and will be removed in version 2.0.0, use split_adapter(pdq_sort) instead")
    split_sorter:
        split_adapter<pdq_sorter>
    {

        split_sorter() = default;

        using iterator_category = cxx14::random_access_iterator_tag;
    };

    namespace
    {
        CPPSORT_DEPRECATED("split_sort is deprecated and will be removed in version 2.0.0, use split_adapter(pdq_sort) instead")
        constexpr auto&& split_sort
            = utility::static_const<deprecated::split_sorter>::value;
    }
}

#endif
