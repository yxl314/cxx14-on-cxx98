#ifndef _CXX14_MEMORY_ALLOCATOR_HPP
#define _CXX14_MEMORY_ALLOCATOR_HPP 1

// ===========================================================================
// cxx14/memory/allocator.hpp —— <memory>/<allocator> 公开面：allocator 族
//
// 来源：GCC 6.4 libstdc++ `bits/allocator.h`（852 行）、`bits/alloc_traits.h`
// （605 行）、`ext/new_allocator.h`、`bits/uses_allocator.h`，按 C++14 分支
// 改造。实现复用容器支撑层（task-22）已在 GCC 原文上改造好的
// `detail/container/allocator.hpp`（allocator/new_allocator/__alloc_rebind/
// __alloc_traits），本头**不重复定义**这些实体，只用 using 转发并补齐
// 公共 <memory> 需要的完整 allocator_traits / uses_allocator。
//
// 命名空间与转发方案：
//   - 实体仍定义在 cxx14::detail::container（容器源码继续用限定名，行为不变）；
//   - 公开面 `cxx14::allocator`/`new_allocator`/`__alloc_rebind`/`__alloc_traits`
//     用 using-declaration 暴露（同一实体，不是复制）；
//   - 完整版 `cxx14::allocator_traits` 定义在 detail/memory/allocator_traits.hpp
//     （容器继续用 detail 子集，二者互不替换，避免改变已验收容器行为）；
//   - `cxx14::uses_allocator`/`allocator_arg_t`/`allocator_arg` 来自
//     detail/memory/uses_allocator.hpp（GCC bits/uses_allocator.h C++14 改造）。
//
// C++14 `<memory>` 不含的 C++17 项（allocator 的 address/construct/destroy
// 成员移除、allocator<void> 废弃、scoped_allocator_adaptor）见文档矩阵；
// 本库按 C++11 形态保留 new_allocator 的 address/construct/destroy 成员
// （GCC C++98 分支原样），allocator<T> 通过 `__allocator_base` 继承它们。
// ===========================================================================

#include <cstddef>

#include <cxx14/type_traits/type_traits.hpp>
#include <cxx14/variadic/variadic.hpp>
#include <cxx14/detail/container/allocator.hpp>       // GCC await 改造：allocator/new_allocator
#include <cxx14/detail/memory/allocator_traits.hpp>    // 完整版 allocator_traits
#include <cxx14/detail/memory/uses_allocator.hpp>      // uses_allocator/allocator_arg

namespace cxx14
{

// ---------------------------------------------------------------------------
// 规范面（不受包含顺序影响）：cxx14::memory::allocator 等始终可用。
// ---------------------------------------------------------------------------
namespace memory
{
using detail::container::allocator;
using detail::container::__gnu_cxx::new_allocator;
using detail::container::__alloc_rebind;
using detail::container::__alloc_traits;
using detail::container::__alloc_rebind_traits;
using detail::memory::allocator_traits;
using detail::memory::allocator_arg_t;
using detail::memory::allocator_arg;
using detail::memory::uses_allocator;
} // namespace memory

// ---------------------------------------------------------------------------
// 顶层转发：GCC bits/allocator.h 的 allocator/allocator<void>/new_allocator 与
// bits/alloc_traits.h 的 __alloc_rebind/__alloc_traits（同一实体）。
//
// 与 smart_ptr 的兼容层（detail/ext_shim.hpp）同名：它也为智能指针源码提供
// cxx14::allocator/allocator_traits/__alloc_rebind 等顶层名字。若 smart_ptr
// 已先包含，这里跳过顶层转发以避免重定义；需要规范面时用 cxx14::memory::*。
// （lead 集成伞头时建议把 <cxx14/memory/memory.hpp> 放在 smart_ptr 之后，
// 即可无冲突使用；sm_prop_ptr 自有分配器语义不受影响。详见报告。）
// ---------------------------------------------------------------------------
#ifndef _CXX14_EXT_SHIM_HPP
using detail::container::allocator;
using detail::container::__gnu_cxx::new_allocator;
using detail::container::__alloc_rebind;
using detail::container::__alloc_traits;
using detail::container::__alloc_rebind_traits;
using detail::memory::allocator_traits;
using detail::memory::allocator_arg_t;
using detail::memory::allocator_arg;
using detail::memory::uses_allocator;
#endif

} // namespace cxx14

#endif // _CXX14_MEMORY_ALLOCATOR_HPP
