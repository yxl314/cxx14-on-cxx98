#ifndef CPPSORT_UTILITY_STATIC_CONST_H_
#define CPPSORT_UTILITY_STATIC_CONST_H_

namespace cppsort
{
namespace utility
{
    template<typename T>
    struct static_const
    {
        static constexpr T value{};
    };

    template<typename T>
    constexpr T static_const<T>::value;
}}

#endif
