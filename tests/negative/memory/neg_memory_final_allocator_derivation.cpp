// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// A 类约束（C++14 [class.derived]/1）：final 类不可作基类。
// 1.1.7 memory 口径：allocator_traits / pointer_traits / uses_allocator 对
// 用户 final 分配器/指针只做类型组合（allocator_traits<FinalAlloc<int>> 正常
// 实例化，见 tests/cxx14/memory/memory_cxx14_virtual_final_test.cpp），不得
// 直接继承它们；直接派生 final 分配器必须被拒绝。
// 不引用任何内部名（CXX14_DETAIL_* / cxx14::detail::）。
// 1.1.11 N1 依据：[class.derived]/1 禁止从 final 类派生；std C++14 对拍 p16 rc=1；契约 #16。
// NEG-STD: c++14
// NEG-EXPECT: cannot derive from .final.|is marked .final.
#include <cxx14/memory/memory.hpp>

#include <cstddef>
#include <new>

template <class _Tp>
struct FinalAlloc final
{
  typedef _Tp value_type;
  typedef _Tp* pointer;
  typedef const _Tp* const_pointer;
  typedef _Tp& reference;
  typedef const _Tp& const_reference;
  typedef ::std::size_t size_type;
  typedef ::std::ptrdiff_t difference_type;

  template <class _Up>
  struct rebind
  {
    typedef FinalAlloc<_Up> other;
  };

  FinalAlloc() {}

  template <class _Up>
  FinalAlloc(const FinalAlloc<_Up>&) {}

  pointer
  allocate(size_type __n, const void* = 0)
  {
    return static_cast<pointer>(::operator new(__n * sizeof(_Tp)));
  }

  void
  deallocate(pointer __p, size_type)
  {
    ::operator delete(static_cast<void*>(__p));
  }

  bool operator==(const FinalAlloc&) const { return true; }
  bool operator!=(const FinalAlloc&) const { return false; }
};

// 组合路径在 final 分配器上必须可用（编译期实例化）。
typedef cxx14::allocator_traits<FinalAlloc<int> >::value_type ok_value_type;

struct DerivedFromFinalAlloc : FinalAlloc<int> {}; // NEG-LINE: final 分配器不可作基类

int main()
{
  ok_value_type __v = 0;
  (void)__v;
  return 0;
}
