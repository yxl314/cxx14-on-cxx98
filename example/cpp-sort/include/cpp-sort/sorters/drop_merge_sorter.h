#ifndef CPPSORT_SORTERS_DROP_MERGE_SORTER_H_
#define CPPSORT_SORTERS_DROP_MERGE_SORTER_H_

#include <cpp-sort/adapters/drop_merge_adapter.h>
#include <cpp-sort/sorters/pdq_sorter.h>
#include <cpp-sort/utility/static_const.h>

namespace cppsort
{
    namespace deprecated
    {
        struct drop_merge_sorter:
            drop_merge_adapter<pdq_sorter>
        {
            drop_merge_sorter() = default;
        };
    }

    struct CPPSORT_DEPRECATED("drop_merge_sorter is deprecated and will be removed in version 2.0.0, use drop_merge_adapter(pdq_sort) instead")
    drop_merge_sorter:
        drop_merge_adapter<pdq_sorter>
    {
        drop_merge_sorter() = default;
    };

    namespace
    {
        CPPSORT_DEPRECATED("drop_merge_sort is deprecated and will be removed in version 2.0.0, use drop_merge_adapter(pdq_sort) instead")
        constexpr auto&& drop_merge_sort
            = utility::static_const<deprecated::drop_merge_sorter>::value;
    }
}

#endif
