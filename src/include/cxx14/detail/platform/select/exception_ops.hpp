#ifndef _CXX14_DETAIL_PLATFORM_SELECT_EXCEPTION_OPS_HPP
#define _CXX14_DETAIL_PLATFORM_SELECT_EXCEPTION_OPS_HPP 1

// ===========================================================================
// cxx14/detail/platform/select/exception_ops.hpp —— exception_ptr_ops<id> 骨架
//
// 平台层差异优化方案 P1（方案 §4）：异常 ABI 的**操作**分发。P4b 会在
// detail/platform/abi/ 下按 ABI 收敛符号/入口，并在此把操作特化到
// exception_ptr_ops<id_posix> / <id_win32> / <id_single>。
//
// 边界（重要，方案 §4 注）：只分发操作，**不隐藏 exception_ptr 的公开布局**；
// ABI 结构仍由 abi/ 后端定义，公开类型 cxx14::exception_ptr 的布局/ABI 在 P4b
// 前后必须保持不变。P1 只建空特化骨架，不声明任何操作、不改变现有异常路径。
//
// 约束：select/ 不出现原始宏、系统头、裸属性；只消费 ID。
// ===========================================================================

#include <cxx14/detail/platform/select/platform_id.hpp>

namespace cxx14
{
namespace detail
{
namespace platform
{

/* 主模板不定义：未特化 ID 是编译期错误。 */
template<platform_id P>
struct exception_ptr_ops;

/* TODO(P4b)：static void rethrow(exception_ptr) / 引用计数原语 / 符号入口等
 * 操作特化。P1 保持空特化，现有 detail/exception/ 下各头逻辑不动。 */
template<>
struct exception_ptr_ops<id_posix>
{
};

template<>
struct exception_ptr_ops<id_win32>
{
};

template<>
struct exception_ptr_ops<id_single>
{
};

} // namespace platform
} // namespace detail
} // namespace cxx14

#endif // _CXX14_DETAIL_PLATFORM_SELECT_EXCEPTION_OPS_HPP
