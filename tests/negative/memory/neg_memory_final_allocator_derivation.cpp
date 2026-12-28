// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// NEG-EXPECT: cannot derive from .final.|is marked .final.|template declaration of
//   2.0.0 P5 老措辞矩阵：补 GCC 4.4.7（centos6 实测）诊断形态候选；行号关联由 NEG-ALLOW-LINE 或 NEG-LINE 窗口守护（非工具豁免）。
// NEG-ALLOW-LINE: 14  // GCC 4.4.7 指关键词/声明行（同源关联，非豁免）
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

typedef cxx14::allocator_traits<FinalAlloc<int> >::value_type ok_value_type;

struct DerivedFromFinalAlloc : FinalAlloc<int> {}; // NEG-LINE: final 分配器不可作基类

int main()
{
  ok_value_type __v = 0;
  (void)__v;
  return 0;
}

