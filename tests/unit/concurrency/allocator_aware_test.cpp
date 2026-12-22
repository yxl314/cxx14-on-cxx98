// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// concurrency 单元测试：promise / packaged_task 的 allocator-aware 构造与
// uses_allocator 偏特化（A 类）。
//
// 标准依据：C++14 [futures.promise]/[futures.task]/[allocator.uses] 与 LWG 2095
// （promise/packaged_task 的 uses-allocator 构造）；参考面 C++14 <future>。
// 契约行：docs/test-contract/concurrency.md #27 / #28 / #29。
//
// 证据口径：
//   * 计数分配器证明 allocator_arg 构造真实使用传入分配器（状态/结果存储）；
//   * allocator-extended 移动构造“a is not used”（标准注记）——不产生分配；
//   * uses_allocator<promise/packaged_task, Alloc>::value 为 true（偏特化生效）。
//
// 全部单线程同步执行；无 sleep、无调度依赖、无平台/标准分支。

#include <gtest/gtest.h>

#include <cxx14/concurrency/concurrency.hpp>
#include <cxx14/memory/memory.hpp>

#include <cstddef>
#include <new>

namespace
{

// 计数分配器：C++98 分配器最小面（value_type/allocate/deallocate/rebind/
// 转换构造/相等比较），记录 allocate/deallocate 次数。计数体通过指针共享，
// rebind 后的 CountingAlloc<U> 与原分配器指向同一组计数。
template <typename _Tp>
struct CountingAlloc
{
  typedef _Tp value_type;

  template <typename _Up>
  struct rebind
  {
    typedef CountingAlloc<_Up> other;
  };

  int *allocs;
  int *deallocs;

  CountingAlloc(int *__a, int *__d) : allocs(__a), deallocs(__d) { }

  template <typename _Up>
  CountingAlloc(const CountingAlloc<_Up> &__other)
      : allocs(__other.allocs), deallocs(__other.deallocs)
  {
  }

  _Tp *allocate(std::size_t __n)
  {
    ++*allocs;
    return static_cast<_Tp *>(::operator new(__n * sizeof(_Tp)));
  }

  void deallocate(_Tp *__p, std::size_t) throw()
  {
    ++*deallocs;
    ::operator delete(__p);
  }

  std::size_t max_size() const throw()
  {
    return static_cast<std::size_t>(-1) / sizeof(_Tp);
  }
};

template <typename _Tp, typename _Up>
bool operator==(const CountingAlloc<_Tp> &__x, const CountingAlloc<_Up> &__y)
{
  return __x.allocs == __y.allocs && __x.deallocs == __y.deallocs;
}

template <typename _Tp, typename _Up>
bool operator!=(const CountingAlloc<_Tp> &__x, const CountingAlloc<_Up> &__y)
{
  return !(__x == __y);
}

// 有状态可调用体（返回自增后的计数），用于验证 reset 重建状态后仍调用原任务。
struct Counter
{
  typedef int result_type;
  int n;
  Counter() : n(0) { }
  int operator()() { return ++n; }
};

// 无 result_type 依赖的最小可调用体（结果类型由签名给出）。
struct ReturnFive
{
  int operator()() const { return 5; }
};

struct AddOne
{
  int operator()(int __a) const { return __a + 1; }
};

// move-only 可调用体：只提供 tag 移动构造（C++98 无右值引用），
// 与 packaged_task 的 tag 载体构造路径匹配。
struct MoveOnlyCallable
{
  int *sink;

  explicit MoveOnlyCallable(int *__s) : sink(__s) { }
  MoveOnlyCallable(const cxx14::tag<MoveOnlyCallable> &__t)
      : sink(__t.get().sink)
  {
  }

  int operator()() { return ++*sink; }

private:
  MoveOnlyCallable(const MoveOnlyCallable &);
  MoveOnlyCallable &operator=(const MoveOnlyCallable &);
};

// 0~8 元可调用体：验证 packaged_task 各元数签名的 allocator 构造均可用。
struct ArityFunctor
{
  typedef int result_type;
  int operator()() const { return 0; }
  int operator()(int __a0) const { return __a0; }
  int operator()(int __a0, int __a1) const { return __a0 + __a1; }
  int operator()(int __a0, int __a1, int __a2) const
  {
    return __a0 + __a1 + __a2;
  }
  int operator()(int __a0, int __a1, int __a2, int __a3) const
  {
    return __a0 + __a1 + __a2 + __a3;
  }
  int operator()(int __a0, int __a1, int __a2, int __a3, int __a4) const
  {
    return __a0 + __a1 + __a2 + __a3 + __a4;
  }
  int operator()(int __a0, int __a1, int __a2, int __a3, int __a4,
                 int __a5) const
  {
    return __a0 + __a1 + __a2 + __a3 + __a4 + __a5;
  }
  int operator()(int __a0, int __a1, int __a2, int __a3, int __a4, int __a5,
                 int __a6) const
  {
    return __a0 + __a1 + __a2 + __a3 + __a4 + __a5 + __a6;
  }
  int operator()(int __a0, int __a1, int __a2, int __a3, int __a4, int __a5,
                 int __a6, int __a7) const
  {
    return __a0 + __a1 + __a2 + __a3 + __a4 + __a5 + __a6 + __a7;
  }
};

} // namespace

// CONTRACT: concurrency:27
// promise<T>(allocator_arg, a)：用 a 分配共享状态与结果存储，用完归还分配器。
TEST(PromiseAllocator, UsesAllocatorForSharedStateAndStorage)
{
  int allocs = 0;
  int deallocs = 0;
  {
    CountingAlloc<int> alloc(&allocs, &deallocs);
    cxx14::promise<int> p(cxx14::allocator_arg, alloc);
    cxx14::future<int> f = p.get_future();
    p.set_value(17);
    EXPECT_EQ(17, f.get());
    EXPECT_GT(allocs, 0);
  }
  EXPECT_EQ(allocs, deallocs);
}

// CONTRACT: concurrency:27
// promise<T>(allocator_arg, a, promise&&)：转移共享状态与存储，a 不参与
// （标准注记 “a is not used”）；源对象失效。
TEST(PromiseAllocator, MoveConstructorTransfersStateAndIgnoresAllocator)
{
  int allocs1 = 0;
  int deallocs1 = 0;
  int allocs2 = 0;
  int deallocs2 = 0;
  {
    CountingAlloc<int> alloc1(&allocs1, &deallocs1);
    CountingAlloc<char> alloc2(&allocs2, &deallocs2);
    cxx14::promise<int> p1(cxx14::allocator_arg, alloc1);
    p1.set_value(23);
    EXPECT_GT(allocs1, 0);

    cxx14::promise<int> p2(cxx14::allocator_arg, alloc2, cxx14::move(p1));
    EXPECT_EQ(0, allocs2);
    // 源对象已无共享状态：get_future 抛 future_error(no_state)（std 语义）。
    bool no_state = false;
    try
      {
        cxx14::future<int> bad = p1.get_future();
        (void) bad;
      }
    catch (const cxx14::future_error &e)
      {
        no_state = e.code()
            == cxx14::make_error_code(cxx14::future_errc::no_state);
      }
    EXPECT_TRUE(no_state);

    cxx14::future<int> f = p2.get_future();
    EXPECT_EQ(23, f.get());
  }
  EXPECT_EQ(allocs1, deallocs1);
}

// CONTRACT: concurrency:27
// promise<T&> 与 promise<void> 的 allocator 构造 + allocator 移动构造同样可用。
TEST(PromiseAllocator, ReferenceAndVoidForms)
{
  int allocs = 0;
  int deallocs = 0;
  {
    CountingAlloc<int> alloc(&allocs, &deallocs);
    int value = 31;

    cxx14::promise<int &> pref(cxx14::allocator_arg, alloc);
    cxx14::promise<int &> pref2(cxx14::allocator_arg, alloc,
                                cxx14::move(pref));
    cxx14::future<int &> fref = pref2.get_future();
    pref2.set_value(value);
    EXPECT_EQ(&value, &fref.get());

    cxx14::promise<void> pvoid(cxx14::allocator_arg, alloc);
    cxx14::promise<void> pvoid2(cxx14::allocator_arg, alloc,
                                cxx14::move(pvoid));
    cxx14::future<void> fvoid = pvoid2.get_future();
    pvoid2.set_value();
    fvoid.get();
  }
  EXPECT_EQ(allocs, deallocs);
}

// CONTRACT: concurrency:29
// uses_allocator<promise<_Res>, Alloc> 偏特化：promise 三形态对任意分配器为 true
// （[allocator.uses]），非 allocator-aware 类型保持 false。
TEST(UsesAllocatorTrait, PromiseIsAllocatorAware)
{
  EXPECT_TRUE((cxx14::uses_allocator<cxx14::promise<int>,
                cxx14::allocator<int> >::value));
  EXPECT_TRUE((cxx14::uses_allocator<cxx14::promise<int &>,
                cxx14::allocator<char> >::value));
  EXPECT_TRUE((cxx14::uses_allocator<cxx14::promise<void>,
                cxx14::allocator<int> >::value));
  EXPECT_FALSE((cxx14::uses_allocator<cxx14::future<int>,
                 cxx14::allocator<int> >::value));
}

// CONTRACT: concurrency:28
// packaged_task<R()>(allocator_arg, a, f)：用 a 分配共享状态/结果存储/存储任务。
TEST(PackagedTaskAllocator, UsesAllocatorForStateAndResult)
{
  int allocs = 0;
  int deallocs = 0;
  {
    CountingAlloc<int> alloc(&allocs, &deallocs);
    cxx14::packaged_task<int()> task(cxx14::allocator_arg, alloc,
                                     ReturnFive());
    cxx14::future<int> f = task.get_future();
    task();
    EXPECT_EQ(5, f.get());
    EXPECT_GT(allocs, 0);
  }
  EXPECT_EQ(allocs, deallocs);
}

// CONTRACT: concurrency:28
// packaged_task<R(Args...)> 的 allocator 构造覆盖 0~8 元签名（非变参固定签名）。
TEST(PackagedTaskAllocator, ZeroToEightArities)
{
  cxx14::allocator<int> alloc;
  cxx14::packaged_task<int()> t0(cxx14::allocator_arg, alloc, ArityFunctor());
  cxx14::packaged_task<int(int)> t1(cxx14::allocator_arg, alloc,
                                    ArityFunctor());
  cxx14::packaged_task<int(int, int)> t2(cxx14::allocator_arg, alloc,
                                         ArityFunctor());
  cxx14::packaged_task<int(int, int, int)> t3(cxx14::allocator_arg, alloc,
                                              ArityFunctor());
  cxx14::packaged_task<int(int, int, int, int)> t4(cxx14::allocator_arg, alloc,
                                                   ArityFunctor());
  cxx14::packaged_task<int(int, int, int, int, int)> t5(
      cxx14::allocator_arg, alloc, ArityFunctor());
  cxx14::packaged_task<int(int, int, int, int, int, int)> t6(
      cxx14::allocator_arg, alloc, ArityFunctor());
  cxx14::packaged_task<int(int, int, int, int, int, int, int)> t7(
      cxx14::allocator_arg, alloc, ArityFunctor());
  cxx14::packaged_task<int(int, int, int, int, int, int, int, int)> t8(
      cxx14::allocator_arg, alloc, ArityFunctor());

  EXPECT_TRUE(t0.valid());
  EXPECT_TRUE(t1.valid());
  EXPECT_TRUE(t2.valid());
  EXPECT_TRUE(t3.valid());
  EXPECT_TRUE(t4.valid());
  EXPECT_TRUE(t5.valid());
  EXPECT_TRUE(t6.valid());
  EXPECT_TRUE(t7.valid());
  EXPECT_TRUE(t8.valid());

  cxx14::future<int> f1 = t1.get_future();
  t1(41);
  EXPECT_EQ(41, f1.get());
  cxx14::future<int> f2 = t2.get_future();
  t2(1, 2);
  EXPECT_EQ(3, f2.get());

  // reset() 对 0~8 元 allocator-aware 任务均按原分配器重建共享状态并沿用原
  // 存储任务（1.1.8 _M_reset 经 _Task_state_reset 的 tag 载体重载；GCC 6.4
  // _Task_state::_M_reset() 同义）。逐元数验证 reset 后的调用结果。
  t0.reset();
  EXPECT_TRUE(t0.valid());
  cxx14::future<int> g0 = t0.get_future();
  t0();
  EXPECT_EQ(0, g0.get());
  t1.reset();
  EXPECT_TRUE(t1.valid());
  cxx14::future<int> g1 = t1.get_future();
  t1(7);
  EXPECT_EQ(7, g1.get());
  t2.reset();
  EXPECT_TRUE(t2.valid());
  cxx14::future<int> g2 = t2.get_future();
  t2(2, 3);
  EXPECT_EQ(5, g2.get());
  t3.reset();
  EXPECT_TRUE(t3.valid());
  cxx14::future<int> g3 = t3.get_future();
  t3(1, 2, 3);
  EXPECT_EQ(6, g3.get());
  t4.reset();
  EXPECT_TRUE(t4.valid());
  cxx14::future<int> g4 = t4.get_future();
  t4(1, 2, 3, 4);
  EXPECT_EQ(10, g4.get());
  t5.reset();
  EXPECT_TRUE(t5.valid());
  cxx14::future<int> g5 = t5.get_future();
  t5(1, 2, 3, 4, 5);
  EXPECT_EQ(15, g5.get());
  t6.reset();
  EXPECT_TRUE(t6.valid());
  cxx14::future<int> g6 = t6.get_future();
  t6(1, 2, 3, 4, 5, 6);
  EXPECT_EQ(21, g6.get());
  t7.reset();
  EXPECT_TRUE(t7.valid());
  cxx14::future<int> g7 = t7.get_future();
  t7(1, 2, 3, 4, 5, 6, 7);
  EXPECT_EQ(28, g7.get());
  t8.reset();
  EXPECT_TRUE(t8.valid());
  cxx14::future<int> g8 = t8.get_future();
  t8(1, 2, 3, 4, 5, 6, 7, 8);
  EXPECT_EQ(36, g8.get());
}

// CONTRACT: concurrency:28
// packaged_task<R()>(allocator_arg, a)：无共享状态/无存储任务（a 不参与）。
TEST(PackagedTaskAllocator, EmptyTaskHasNoSharedState)
{
  int allocs = 0;
  int deallocs = 0;
  CountingAlloc<int> alloc(&allocs, &deallocs);
  cxx14::packaged_task<int()> empty(cxx14::allocator_arg, alloc);
  EXPECT_FALSE(empty.valid());
  EXPECT_EQ(0, allocs);
}

// CONTRACT: concurrency:28
// packaged_task<R()>(allocator_arg, a, packaged_task&&)：转移共享状态与存储任务，
// a 不参与（标准注记 “a is not used”）；源对象失效。
TEST(PackagedTaskAllocator, MoveConstructorTransfersStateAndIgnoresAllocator)
{
  int allocs1 = 0;
  int deallocs1 = 0;
  int allocs2 = 0;
  int deallocs2 = 0;
  {
    CountingAlloc<int> alloc1(&allocs1, &deallocs1);
    CountingAlloc<char> alloc2(&allocs2, &deallocs2);
    cxx14::packaged_task<int()> task(cxx14::allocator_arg, alloc1,
                                     ReturnFive());
    cxx14::future<int> f = task.get_future();
    EXPECT_GT(allocs1, 0);

    cxx14::packaged_task<int()> moved(cxx14::allocator_arg, alloc2,
                                      cxx14::move(task));
    EXPECT_EQ(0, allocs2);
    EXPECT_FALSE(task.valid());
    EXPECT_TRUE(moved.valid());

    moved();
    EXPECT_EQ(5, f.get());
  }
  EXPECT_EQ(allocs1, deallocs1);
}

// CONTRACT: concurrency:28
// move-only 可调用体的 allocator 构造：tag 载体重载就地移动（不拷贝）。
TEST(PackagedTaskAllocator, MoveOnlyCallableTagCarrier)
{
  int sink = 0;
  int allocs = 0;
  int deallocs = 0;
  {
    CountingAlloc<int> alloc(&allocs, &deallocs);
    MoveOnlyCallable fn(&sink);
    cxx14::packaged_task<int()> task(cxx14::allocator_arg, alloc,
                                     cxx14::move(fn));
    cxx14::future<int> f = task.get_future();
    task();
    EXPECT_EQ(1, f.get());
  }
  EXPECT_EQ(allocs, deallocs);
}

// CONTRACT: concurrency:28
// allocator 构造后 reset()：按标准 “as if *this = packaged_task(std::move(f))”
// 重建共享状态，仍调用原存储任务；状态/结果存储分配最终全部归还。
TEST(PackagedTaskAllocator, ResetRebuildsState)
{
  int allocs = 0;
  int deallocs = 0;
  {
    CountingAlloc<int> alloc(&allocs, &deallocs);
    cxx14::packaged_task<int()> task(cxx14::allocator_arg, alloc, Counter());
    cxx14::future<int> f1 = task.get_future();
    task();
    EXPECT_EQ(1, f1.get());

    task.reset();
    EXPECT_TRUE(task.valid());
    cxx14::future<int> f2 = task.get_future();
    task();
    EXPECT_EQ(2, f2.get());
  }
  EXPECT_EQ(allocs, deallocs);
}

// CONTRACT: concurrency:29
// uses_allocator<packaged_task<_Res>, Alloc> 偏特化：任意结果签名对任意分配器为 true。
TEST(UsesAllocatorTrait, PackagedTaskIsAllocatorAware)
{
  EXPECT_TRUE((cxx14::uses_allocator<cxx14::packaged_task<int()>,
                cxx14::allocator<int> >::value));
  EXPECT_TRUE((cxx14::uses_allocator<cxx14::packaged_task<void(int, int)>,
                cxx14::allocator<char> >::value));
  EXPECT_TRUE((cxx14::uses_allocator<cxx14::packaged_task<int()>,
                CountingAlloc<int> >::value));
  EXPECT_FALSE((cxx14::uses_allocator<int, cxx14::allocator<int> >::value));
}
