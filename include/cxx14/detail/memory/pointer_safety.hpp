// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
//
#ifndef CXX14_DETAIL_MEMORY_POINTER_SAFETY_HPP
#define CXX14_DETAIL_MEMORY_POINTER_SAFETY_HPP 1


#include <cxx14/detail/platform/compiler/noexcept_spec.hpp>

// cxx14/detail/memory/pointer_safety.hpp —— [util.dynamic.safety]（公共
// <memory> 面，最小 GC / 指针安全钩子）
//
// 按 GCC 6.4 C++14 语义提供（C++11 引入、C++23 起弃用）；公开名字由
// memory/memory.hpp 用 using-declaration 提升到 cxx14 顶层。
//   - `enum class pointer_safety` → 库内 enum-class 模拟惯例
//     `struct pointer_safety { enum _enum { ... }; }`（同 error/errc、
//     concurrency/cv_status），保住 `pointer_safety::relaxed` 拼写与 0/1/2 取值；
//     额外提供内层 enum 的隐式转换与默认构造，C++14 写法原样可用。
//   - 已知载体差异（见 docs/test-contract/memory.md）：不是真正的 scoped enum
//     （可隐式转内层 `_enum`，故与 int 的比较比 C++14 宽松；且可默认构造 =
//     relaxed）；C++98 无 noexcept 语法，按本库惯例不声明（空函数不抛）。
//   - 1.1.6 constexpr：C++14 模式下构造与 `operator _enum()` 经
//     CXX14_DETAIL_CONSTEXPR 参与常量求值，literal 属性与 std scoped enum 对齐
//     （`is_trivial`/`is_pod`/`is_trivially_default_constructible` 仍因 C++98
//     用户声明构造而为 0，见报告 B 类登记）。
//   - 语义与 GCC 6.4 参考实现一致：只支持 relaxed pointer safety（无 GC 要求），
//     undeclare_reachable 返回传入指针，get_pointer_safety 恒返回 relaxed。

#include <cstddef>

namespace cxx14
{
namespace detail
{
namespace memory
{

/// Constants representing the different types of pointer safety.
struct pointer_safety
{
  enum _enum
  {
    relaxed = 0,
    preferred = 1,
    strict = 2
  };

  // 1.1.3 特殊成员/访问控制：默认构造补 CXX14_DETAIL_NOEXCEPT（GCC 6.4 scoped enum 的默认
  // 初始化不抛；等价 noexcept(true)，使 is_nothrow_default_constructible 对齐）。
  // 1.1.6 P0-2：C++14 下 std scoped enum 是 literal 类型且可常量初始化/转换/比较；
  // 本库 struct 载体补 CXX14_DETAIL_CONSTEXPR（C++98/11 宏空，行为不变），使
  // `constexpr pointer_safety p = pointer_safety::relaxed;`、`static_cast<int>(p)`、
  // `p == pointer_safety::relaxed` 可进常量表达式，is_literal_type 与 std 对齐。
  CXX14_DETAIL_CONSTEXPR pointer_safety(_enum __e = relaxed) CXX14_DETAIL_NOEXCEPT
    : _M_e(__e)
  {
  }
  // 1.1.5 P2：载体转枚举值的操作只读成员、恒不抛；C++14 scoped enum 的
  // 值转换/比较本就不抛，如实补 CXX14_DETAIL_NOEXCEPT 使 `noexcept(static_cast<int>(ps))`
  // 与 std 的 pointer_safety 对齐。
  // 1.1.6 P0-2：C++14 下常量求值链需 `operator _enum()` 同为 constexpr（否则
  // `constexpr bool b = (p == pointer_safety::relaxed);` 报 call to non-constexpr）。
  CXX14_DETAIL_CONSTEXPR operator _enum() const CXX14_DETAIL_NOEXCEPT { return _M_e; }

private:
  // 1.1.3 访问控制修复：载体状态私有化。C++14 scoped enum 没有公开数据成员，
  // 外部不得绕过构造/转换直接改写取值域（修前 `p._M_e = ...` 公开可写）。
  // `operator _enum()` 与枚举常量仍公开，C++14 写法（比较/static_cast<int>/
  // switch）不受影响；`_enum` 类型保留公开以承载 `pointer_safety::relaxed` 等
  // 枚举常量（C++98 下私有枚举会使枚举常量不可访问）。
  _enum _M_e;
};

/// Inform a garbage collector that an object is still in use.
inline void
declare_reachable(void*)
{
}

/// Unregister an object previously registered with declare_reachable.
template <typename _Tp>
inline _Tp*
undeclare_reachable(_Tp* __p)
{
  return __p;
}

/// Inform a garbage collector that a region of memory need not be traced.
inline void
declare_no_pointers(char*, std::size_t)
{
}

/// Unregister a range previously registered with declare_no_pointers.
inline void
undeclare_no_pointers(char*, std::size_t)
{
}

/// The type of pointer safety supported by the implementation.
// 1.1.5 P0：GCC 6.4 `<memory>:147` 声明 `get_pointer_safety() noexcept`；
// 函数体恒返回 relaxed（构造走 pointer_safety 的 CXX14_DETAIL_NOEXCEPT 构造），如实补 CXX14_DETAIL_NOEXCEPT。
inline pointer_safety
get_pointer_safety() CXX14_DETAIL_NOEXCEPT
{
  return pointer_safety::relaxed;
}

} // namespace memory
} // namespace detail
} // namespace cxx14

#endif // CXX14_DETAIL_MEMORY_POINTER_SAFETY_HPP
