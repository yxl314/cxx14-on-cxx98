#include <cxx14/cxx14.hpp>

#ifndef CPPSORT_DETAIL_SPREADSORT_DETAIL_CONSTANTS_H_
#define CPPSORT_DETAIL_SPREADSORT_DETAIL_CONSTANTS_H_

namespace cppsort
{
namespace detail
{
namespace spreadsort
{
namespace detail
{
    enum {
        max_splits = 11,
        max_finishing_splits = max_splits + 1,
        int_log_mean_bin_size = 2,
        int_log_min_split_count = 9,
        int_log_finishing_count = 31,
        float_log_mean_bin_size = 2,
        float_log_min_split_count = 8,
        float_log_finishing_count = 4,
        min_sort_size = 1000
    };
}}}}

#endif
