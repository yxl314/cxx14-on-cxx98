// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// A 类约束（[allocator.requirements] Note A）：allocator 是
// SomeAllocator<T, Args...> 且 Args 为**类型**时才有 rebind 默认；
// 第二模板形参是非类型且无嵌套 rebind 时不提供默认 → 必须硬错
// （不能悄悄产出错误类型/伪类型）。
// NEG-EXPECT: no type named .type.|no class template named .rebind.|invalid use of incomplete type|no member named
// 1.1.11 N1 依据：C++14 [allocator.traits.types] Note A：A 无嵌套 rebind 时仅当 A 为“全部类型形参”的类模板才按 A<U, Args...> 重绑定；第二形参为非类型模板形参时无默认（ill-formed）；std C++14 对拍 p11 rc=1；契约 #17/#24。
#include <cxx14/memory/memory.hpp>

template <typename T, int Bucket>
struct NonTypeAlloc
{
  typedef T value_type;
  T *allocate(std::size_t n)
  {
    return static_cast<T *>(::operator new(n * sizeof(T)));
  }
  void deallocate(T *p, std::size_t) { ::operator delete(p); }
};

typedef cxx14::allocator_traits<NonTypeAlloc<int, 3> >::rebind_traits<char>
    bad_rebind;
bad_rebind bad_instance; // NEG-LINE（实例化即要求完整类型，触发 Note A 无默认的硬错）
