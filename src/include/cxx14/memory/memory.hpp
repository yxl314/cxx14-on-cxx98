#ifndef _CXX14_MEMORY_MEMORY_HPP
#define _CXX14_MEMORY_MEMORY_HPP 1

// ===========================================================================
// cxx14/memory/memory.hpp —— <memory> 公开模块聚合头
//
// 来源：GCC 6.4 libstdc++ `<memory>`（154 行顶层头）及其依赖的 C++14 分支：
//   bits/allocator.h、bits/alloc_traits.h、bits/ptr_traits.h、
//   bits/uses_allocator.h、bits/stl_construct.h、bits/stl_uninitialized.h、
//   bits/allocated_ptr.h、ext/new_allocator.h、bits/unique_ptr.h（default_delete/
//   make_unique 复用 smart_ptr）。
//
// 组成：
//   - allocator 族（allocator/allocator_traits/allocator_arg/uses_allocator/
//     __alloc_rebind/__alloc_traits）见 memory/allocator.hpp；
//   - pointer_traits（GCC bits/ptr_traits.h C++14 分支改造）；
//   - align（C++11 [ptr.align]，GCC <memory> 转发 std::__align）；
//   - addressof / uninitialized_copy/copy_n/fill/fill_n / destroy/destroy_n：
//     **直接复用** 容器支撑层（detail/container/memory.hpp 已在 GCC 原文上
//     改造并放在 cxx14 顶层），本头只 include，不重复定义；
//   - default_delete<T>/default_delete<T[]> 公开化：smart_ptr 已有同名实体，
//     见 smart_ptr/detail/default_delete.hpp 的转发/独立路径说明；
//   - make_unique：smart_ptr/unique_ptr.hpp 已有 → using 复用（依赖包含顺序，
//     见文档）；
//   - [util.dynamic.safety]（C++14 指针安全/最小 GC 钩子，GCC 6.4 <memory>
//     L120-147）：pointer_safety / get_pointer_safety / declare_reachable /
//     undeclare_reachable / declare_no_pointers / undeclare_no_pointers。
//     实体在 detail/memory/pointer_safety.hpp（本模块公开头只做 using 转发、
//     实体在 detail/** 的组织契约，同 align/pointer_traits）；GCC 6.4 权限内
//     为空操作（只支持 relaxed pointer safety）。C++98 用库内 enum-class 模拟
//     惯例承载 `pointer_safety::relaxed` 拼写（同 error/errc、concurrency/
//     cv_status）。C++23 起该组被弃用，本库按“移植 GCC 6.4 C++14 语义”定位
//     提供。
//
// 明确不做（C++17 废弃/移除）：get_temporary_buffer/return_temporary_buffer/
// raw_storage_iterator/auto_ptr/allocator<T>::address/construct/destroy 成员
// 的 C++17 移除、destroy_at/uninitialized_default_construct 等 C++17 新接口；
// C++20 to_address 不做。清单见 docs/cxx14差分-03-智能指针.md。
//
// 包含顺序（重要，lead 集成伞头时按此）：
//   <cxx14/smart_ptr/smart_ptr.hpp> 先于本头包含时，本头自动走 default_delete/
//   make_unique 的 using 转发，且 **不** 重复定义顶层 allocator（由 smart_ptr
//   兼容层提供）；若单独包含本头，则提供完整独立公开面。两模块不要交叉重定义，
//   详见报告“冲突处理”。
// ===========================================================================

#include <cstddef>
#include <new>

#include <cxx14/type_traits/type_traits.hpp>
#include <cxx14/move/move.hpp>
#include <cxx14/variadic/variadic.hpp>

#include <cxx14/container/container.hpp>   // addressof/destroy/uninitialized_*
#include <cxx14/detail/memory/pointer_traits.hpp>
#include <cxx14/smart_ptr/smart_ptr.hpp>   // default_delete/make_unique 唯一实体 owner=smart_ptr
#include <cxx14/detail/memory/align.hpp>
#include <cxx14/detail/memory/pointer_safety.hpp>

#include <cxx14/memory/allocator.hpp>

namespace cxx14
{

// ---------------------------------------------------------------------------
// 公开转发（同一实体，不重复定义）
// ---------------------------------------------------------------------------
using detail::memory::pointer_traits;
using detail::memory::__ptr_rebind;
using detail::memory::align;
using detail::memory::default_delete;

// addressof / destroy / destroy_n / uninitialized_* 已由
// detail/container/memory.hpp 定义在 cxx14 顶层（GCC bits/stl_construct.h 与
// bits/stl_uninitialized.h 改造），这里不再 using（避免自引用声明混乱）。

// make_unique 是 smart_ptr/unique_ptr.hpp 的实体；仅在该头已包含时提升到
// cxx14 顶层（unique_ptr.hpp 末尾同时把它转发进 cxx14::memory，故两个模块
// 任意顺序包含后 cxx14::make_unique / cxx14::memory::make_unique 都可用）。
#if defined(_CXX14_UNIQUE_PTR_H)
using ::cxx14::make_unique;
#endif

// ---------------------------------------------------------------------------
// [util.dynamic.safety]（C++14 20.6.4 [pointer.safety]；GCC 6.4 <memory>
// L120-147）：最小 GC / 指针安全钩子，公开 6 个名字——
//   pointer_safety（relaxed/preferred/strict）
//   get_pointer_safety()                    // 恒 relaxed
//   declare_reachable(void*)
//   undeclare_reachable(T*)                 // 返回原指针
//   declare_no_pointers(char*, size_t)
//   undeclare_no_pointers(char*, size_t)
// 实体在 detail/memory/pointer_safety.hpp（本模块组织契约：公开头只做
// using 转发，实体在 detail/**，与 align/pointer_traits 同模式）；C++98
// 用库内 enum-class 模拟惯例承载 `pointer_safety::relaxed` 拼写（同
// error/errc、concurrency/cv_status）。语义与 GCC 6.4 参考实现逐行一致：
// 只支持 relaxed pointer safety，4 个钩子均为空操作；载体差异（非真正
// scoped enum、可默认构造、C++98 无 noexcept）见 memory.md #45 与
// detail 头注释。
// ---------------------------------------------------------------------------
using detail::memory::pointer_safety;
using detail::memory::get_pointer_safety;
using detail::memory::declare_reachable;
using detail::memory::undeclare_reachable;
using detail::memory::declare_no_pointers;
using detail::memory::undeclare_no_pointers;

} // namespace cxx14

#endif // _CXX14_MEMORY_MEMORY_HPP
