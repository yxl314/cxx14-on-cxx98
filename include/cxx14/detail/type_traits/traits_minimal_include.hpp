#ifndef _CXX14_DETAIL_TYPE_TRAITS_TRAITS_MINIMAL_INCLUDE_HPP
#define _CXX14_DETAIL_TYPE_TRAITS_TRAITS_MINIMAL_INCLUDE_HPP 1

// type_traits 模块的 detail 转发头：公共聚合头只 include 本模块 detail，
// 由本头把平台层的唯一最小 traits 实现引入（module_guard 的 platform_detail
// 规则要求公共头不得直接 include detail/platform/**）。
#include <cxx14/detail/platform/support/traits_minimal.hpp>

#endif // _CXX14_DETAIL_TYPE_TRAITS_TRAITS_MINIMAL_INCLUDE_HPP
