#ifndef _CXX14_CONTAINER_THROW_HELPERS_HPP
#define _CXX14_CONTAINER_THROW_HELPERS_HPP 1

// ===========================================================================
// cxx14/detail/container/throw_helpers.hpp —— GCC 内部名
// detail::container::__throw_* 的薄转发（P22 / D4）
//
// 唯一实现见 <detail/error/throw_helpers.hpp>。GCC 6.4 容器源码行里直接写
// `__throw_length_error` / `__throw_out_of_range` / `__throw_bad_alloc` 等
// （来自 bits/functexcept.h，位于 std 命名空间）；本移植把原文行放进
// cxx14::detail::container 后需要同名可见。本头把统一实现一次 using 到该
// 命名空间，容器细头（vector/array/deque/map/unordered_map/allocator…）只
// include 本头即可，避免每个头各写一份 using / 宏保护（旧
// _CXX14_CONTAINER_THROW_HELPERS 宏已删除）。
// ===========================================================================

#include <cxx14/detail/error/throw_helpers.hpp>

namespace cxx14
{
namespace detail
{
namespace container
{

using ::cxx14::detail::error::__throw_length_error;
using ::cxx14::detail::error::__throw_out_of_range;
using ::cxx14::detail::error::__throw_out_of_range_fmt;
using ::cxx14::detail::error::__throw_logic_error;
using ::cxx14::detail::error::__throw_invalid_argument;
using ::cxx14::detail::error::__throw_overflow_error;
using ::cxx14::detail::error::__throw_runtime_error;
using ::cxx14::detail::error::__throw_bad_alloc;

} // namespace container
} // namespace detail
} // namespace cxx14

#endif // _CXX14_CONTAINER_THROW_HELPERS_HPP
