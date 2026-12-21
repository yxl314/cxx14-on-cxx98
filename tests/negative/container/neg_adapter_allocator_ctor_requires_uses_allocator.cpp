// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 负向用例：适配器分配器扩展构造仅在 uses_allocator<Sequence, Alloc> 为真时
// 参与重载（C++14 [queue.defn]/[stack.defn] 的 `_Uses<_Alloc>` 约束）。
//
// 默认底层容器 cxx14::deque<int> 的 allocator_type 是 cxx14::allocator<int>；
// 传入无关的有状态分配器时，适配器的 allocator 构造被 SFINAE 从候选集移除——
// 与 C++14 标准行为一致（不能把任意分配器塞给非 allocator-aware 的底层容器）。
#include <cstddef>
#include <new>

#include <cxx14/container/container.hpp>

template <typename T>
class ForeignAlloc
{
public:
  typedef T value_type;
  typedef T* pointer;
  typedef const T* const_pointer;
  typedef T& reference;
  typedef const T& const_reference;
  typedef std::size_t size_type;
  typedef std::ptrdiff_t difference_type;

  template <typename U>
  struct rebind
  {
    typedef ForeignAlloc<U> other;
  };

  ForeignAlloc() { }
  template <typename U>
  ForeignAlloc(const ForeignAlloc<U>&) { }

  pointer allocate(size_type n, const void* = 0)
  {
    return static_cast<pointer>(::operator new(n * sizeof(T)));
  }
  void deallocate(pointer p, size_type)
  {
    ::operator delete(static_cast<void*>(p));
  }
  size_type max_size() const
  {
    return static_cast<size_type>(-1) / sizeof(T);
  }
};

int main()
{
  ForeignAlloc<int> foreign;
  // 默认 deque<int> 不接受无关分配器：allocator 构造约束不满足。
  cxx14::queue<int> q(foreign); // NEG-LINE: uses_allocator<deque<int>, ForeignAlloc> 为假
  (void)q;
  return 0;
}

// NEG-EXPECT: no matching function|no instance of constructor matches|no viable|no matching constructor
