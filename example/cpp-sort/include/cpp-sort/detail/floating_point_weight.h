#ifndef CPPSORT_DETAIL_FLOATING_POINT_WEIGHT_H_
#define CPPSORT_DETAIL_FLOATING_POINT_WEIGHT_H_

#include <cmath>

namespace cppsort
{
namespace detail
{

    template<typename FloatingPoint>
    auto weak_weight(FloatingPoint value)
        -> int
    {

        int res = std::signbit(value) ? -1 : 1;
        switch (std::fpclassify(value))
        {
            case FP_NAN:
                return res * 2;
            case FP_INFINITE:
                return res;
            default:
                return 0;
        }
    }

    template<typename FloatingPoint>
    auto total_weight(FloatingPoint value)
        -> int
    {

        int res = std::signbit(value) ? -1 : 1;
        switch (std::fpclassify(value))
        {
            case FP_NAN:
                return res * 2;
            case FP_INFINITE:
                return res;
            default:
                return 0;
        }
    }
}}

#endif
