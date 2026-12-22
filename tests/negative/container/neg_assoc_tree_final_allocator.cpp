// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GNU Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 1.1.7 B 类边界：有序关联容器（红黑树）不支持 final 分配器
// 与 GCC 6.4 基线（bits/stl_tree.h:594 `_Rb_tree_impl : public _Node_allocator`）及宿主 libstdc++ 15 一致：
// 树实现以分配器为基类做 EBO，未对 final 做排除。
// 该边界由 C++14 [class.derived]/1（final 类不可作基类）与现有 EBO 实现决定，
// 1.1.7 不修改（非差异项）；本用例在 C++14 档锁定其不可用，防止未来误把 final
// 分配器当作受支持输入。不引用任何内部名（CXX14_DETAIL_* / cxx14::detail::）。
// NEG-STD: c++14
// NEG-EXPECT: cannot derive from .final.|is marked .final.
#include <cxx14/container/container.hpp>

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
};

int main()
{
  typedef FinalAlloc<cxx14::pair<const int, int> > Alloc;
  struct NegLess
  {
    bool operator()(int __a, int __b) const { return __a < __b; }
  };
  cxx14::map<int, int, NegLess, Alloc> __m; // NEG-LINE: 从 final 分配器派生（EBO）触发硬错误
  return 0;
}
