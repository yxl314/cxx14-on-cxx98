#ifndef CPPSORT_DETAIL_ATTRIBUTES_H_
#define CPPSORT_DETAIL_ATTRIBUTES_H_

#include "config.h"

#if __has_cpp_attribute(fallthrough) && !(defined(__clang__) && __cplusplus < 201703L)
#   define CPPSORT_ATTRIBUTE_FALLTHROUGH [[fallthrough]]
#elif defined(__clang__)
#   define CPPSORT_ATTRIBUTE_FALLTHROUGH [[clang::fallthrough]]
#elif defined(__GNUC__)
#   if __GNUC__ >= 7
#       define CPPSORT_ATTRIBUTE_FALLTHROUGH [[gnu::fallthrough]]
#   else
#       define CPPSORT_ATTRIBUTE_FALLTHROUGH (void)0
#   endif
#else
#   define CPPSORT_ATTRIBUTE_FALLTHROUGH (void)0
#endif

#if __has_cpp_attribute(nodiscard) && !(defined(__clang__) && __cplusplus < 201703L)
#   define CPPSORT_ATTRIBUTE_NODISCARD [[nodiscard]]
#elif defined(__clang__)
#   define CPPSORT_ATTRIBUTE_NODISCARD [[clang::warn_unused_result]]
#elif defined(__GNUC__)
#   define CPPSORT_ATTRIBUTE_NODISCARD [[gnu::warn_unused_result]]
#else
#   define CPPSORT_ATTRIBUTE_NODISCARD
#endif

#endif
