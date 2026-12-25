#ifndef CPPSORT_SORTERS_SPREAD_SORTER_H_
#define CPPSORT_SORTERS_SPREAD_SORTER_H_

#include <cpp-sort/adapters/hybrid_adapter.h>
#include <cpp-sort/sorters/spread_sorter/float_spread_sorter.h>
#include <cpp-sort/sorters/spread_sorter/integer_spread_sorter.h>
#include <cpp-sort/sorters/spread_sorter/string_spread_sorter.h>
#include <cpp-sort/utility/static_const.h>

namespace cppsort
{

    struct spread_sorter:
        hybrid_adapter<
            integer_spread_sorter,
            float_spread_sorter,
            string_spread_sorter
        >
    {};

    namespace
    {
        constexpr auto&& spread_sort
            = utility::static_const<spread_sorter>::value;
    }
}

#endif
