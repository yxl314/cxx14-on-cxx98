// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// concurrency · C++14 标准属性/对齐/TLS 审计（1.1.8 铁面整改）：
//   * [[noreturn]]：T0 在 C++14 把 CXX14_NORETURN 映射为标准属性；
//     __throw_future_error 声明点可抛语义（noexcept 交互）与无 return 路径的
//     严格档 -Wreturn-type 编译守卫；
//   * alignof / alignment_of / aligned_storage 对拍与公开类型对齐；
//   * 结果存储对齐：默认 new 路径保证 max_align_t 内对齐（promise/packaged_task）；
//     allocator-aware promise/packaged_task 经 aligned_storage 按 alignof(_Res)
//     对齐，支持 over-aligned 结果（alignas(64)）且 reset() 沿用原分配器重建
//     （C++14 无 over-aligned operator new，默认 new 路径受 max_align_t 限制，
//     见契约行 33/34 边界）；
//   * aligned_storage 对齐桶上限 256：对齐 >256 的结果类型编译期拒绝，由负向
//     用例 tests/negative/concurrency/neg_future_overaligned_result_512.cpp 固化。
//   TLS：concurrency 公开 API 无 thread_local 设施（C 类边界，契约行 35）；内部
//   TLS 载体为 notify_all_at_thread_exit 的线程退出链（native_key：POSIX
//   pthread_key / Win32 FLS），由本文件 ThreadExitNotifyChainsArePerThread 与
//   既有 unit NotifyAllAtThreadExit 用例覆盖。
//
// 编译标准：-std=c++14（tests/CMakeLists.txt 源文件级）；只经公开聚合头。

#include <cxx14/concurrency/concurrency.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <new>

namespace
{

typedef cxx14::mutex mutex_type;
typedef cxx14::shared_timed_mutex stm_type;

// 64 字节对齐的结果类型：超过 max_align_t（x86_64 为 16）的 over-aligned 类型。
struct Over64
{
  Over64() : value(0) { }
  explicit Over64(int v) : value(v) { }
  alignas(64) int value;
};

// 256 字节对齐：aligned_storage 对齐桶上限（契约行 34 边界内）。
struct Over256
{
  Over256() : value(0) { }
  explicit Over256(int v) : value(v) { }
  alignas(256) int value;
};

struct MakeOver64
{
  typedef Over64 result_type;
  Over64 operator()() const { return Over64(21); }
};

// max_align_t 对齐的结果类型：默认 new 路径（无 over-aligned operator new）能
// 承诺的最大对齐；验证 _Result::_M_storage 的 aligned_buffer 在默认路径正确对齐。
struct MaxAligned
{
  MaxAligned() : value(0) { }
  explicit MaxAligned(int v) : value(v) { }
  alignas(alignof(::std::max_align_t)) int value;
};

struct MakeMaxAligned
{
  typedef MaxAligned result_type;
  MaxAligned operator()() const { return MaxAligned(17); }
};

// notify_all_at_thread_exit 的线程体：等待主线程放行后，在本线程持锁注册退出
// 通知并立即返回；通知由线程退出阶段的 TLS 退出链回调发出。
struct ThreadExitRegistrar
{
  cxx14::mutex *m;
  cxx14::condition_variable *cv;
  cxx14::mutex *gate;
  cxx14::condition_variable *gate_cv;
  bool *go;

  void operator()() const
  {
    {
      cxx14::unique_lock<cxx14::mutex> g(*gate);
      while (!*go)
        gate_cv->wait(g);
    }
    cxx14::unique_lock<cxx14::mutex> lk(*m);
    cxx14::notify_all_at_thread_exit(*cv, cxx14::move(lk));
  }
};

// 64 对齐分配器：C++14 无 over-aligned operator new，自行在 operator new 返回
// 的内存里向上对齐到 64 并记录原始指针；allocate_shared 的控制块经此分配后，
// 其 aligned_storage 成员才能满足 alignof(_Res)（=64）的地址对齐。
template <typename _Tp>
struct AlignedAlloc
{
  typedef _Tp value_type;

  template <typename _Up>
  struct rebind
  {
    typedef AlignedAlloc<_Up> other;
  };

  int *allocs;
  int *deallocs;

  AlignedAlloc(int *a, int *d) : allocs(a), deallocs(d) { }

  template <typename _Up>
  AlignedAlloc(const AlignedAlloc<_Up> &other)
      : allocs(other.allocs), deallocs(other.deallocs)
  {
  }

  _Tp *allocate(std::size_t n)
  {
    ++*allocs;
    const std::size_t extra = 64 + sizeof(void *);
    unsigned char *raw = static_cast<unsigned char *>(
        ::operator new(n * sizeof(_Tp) + extra));
    const std::uintptr_t base = reinterpret_cast<std::uintptr_t>(raw);
    const std::uintptr_t aligned =
        (base + sizeof(void *) + 63u) & ~static_cast<std::uintptr_t>(63u);
    reinterpret_cast<void **>(aligned)[-1] = raw;
    return reinterpret_cast<_Tp *>(aligned);
  }

  void deallocate(_Tp *p, std::size_t) noexcept
  {
    ++*deallocs;
    void *raw = reinterpret_cast<void **>(p)[-1];
    ::operator delete(raw);
  }

  std::size_t max_size() const noexcept
  {
    return static_cast<std::size_t>(-1) / sizeof(_Tp);
  }
};

template <typename _Tp, typename _Up>
bool operator==(const AlignedAlloc<_Tp> &x, const AlignedAlloc<_Up> &y)
{
  return x.allocs == y.allocs && x.deallocs == y.deallocs;
}

template <typename _Tp, typename _Up>
bool operator!=(const AlignedAlloc<_Tp> &x, const AlignedAlloc<_Up> &y)
{
  return !(x == y);
}

// 公开类型对齐：alignof 必须与 cxx14::alignment_of 一致（C++14 下 T0 的
// CXX14_ALIGNOF 映射标准 alignof），且不越过 max_align_t（无意外 over-aligned）。
template <typename _Tp>
void check_public_alignment()
{
  static_assert(alignof(_Tp) == cxx14::alignment_of<_Tp>::value,
                "alignment_of must equal alignof in C++14 mode");
  EXPECT_EQ(alignof(_Tp), cxx14::alignment_of<_Tp>::value);
  EXPECT_LE(alignof(_Tp), alignof(::std::max_align_t));
}

// aligned_storage 承载：大小/对齐满足要求，放置构造对象地址按 alignof(_Tp) 对齐。
template <typename _Tp>
void check_aligned_storage()
{
  typedef typename cxx14::aligned_storage<
      sizeof(_Tp), cxx14::alignment_of<_Tp>::value>::type storage_type;
  static_assert(alignof(storage_type) == alignof(_Tp),
                "aligned_storage alignment must equal alignof(T)");
  EXPECT_GE(sizeof(storage_type), sizeof(_Tp));
  EXPECT_EQ(static_cast<std::size_t>(alignof(storage_type)),
            static_cast<std::size_t>(alignof(_Tp)));
  storage_type storage;
  _Tp *p = ::new (static_cast<void *>(&storage)) _Tp();
  EXPECT_EQ(static_cast<std::uintptr_t>(0),
            reinterpret_cast<std::uintptr_t>(p) % alignof(_Tp));
  p->~_Tp();
}

// 非 void 函数只在末尾调用 __throw_future_error：若声明点缺 [[noreturn]]，
// 严格档（-Wall -Wextra -Werror）会报 -Wreturn-type，本 TU 即编译失败。
int no_return_future_error()
{
  cxx14::__throw_future_error(static_cast<int>(cxx14::future_errc::no_state));
}

} // namespace

// CONTRACT: concurrency:33
// 公开类型的 alignof 与 alignment_of 对拍（C++14 标准 alignof 映射生效），
// 且公开句柄不越过 max_align_t。
TEST(ConcurrencyCxx14AttributesAlign, AlignofMatchesAlignmentOfForPublicTypes)
{
  check_public_alignment<mutex_type>();
  check_public_alignment<cxx14::recursive_mutex>();
  check_public_alignment<cxx14::timed_mutex>();
  check_public_alignment<cxx14::recursive_timed_mutex>();
  check_public_alignment<stm_type>();
  check_public_alignment<cxx14::once_flag>();
  check_public_alignment<cxx14::condition_variable>();
  check_public_alignment<cxx14::condition_variable_any>();
  check_public_alignment<cxx14::thread>();
  check_public_alignment<cxx14::thread::id>();
  check_public_alignment<cxx14::hash<cxx14::thread::id> >();
  check_public_alignment<cxx14::future<int> >();
  check_public_alignment<cxx14::future<int &> >();
  check_public_alignment<cxx14::future<void> >();
  check_public_alignment<cxx14::shared_future<int> >();
  check_public_alignment<cxx14::promise<int> >();
  check_public_alignment<cxx14::packaged_task<int()> >();
  check_public_alignment<cxx14::future_error>();
  check_public_alignment<cxx14::lock_guard<mutex_type> >();
  check_public_alignment<cxx14::unique_lock<mutex_type> >();
  check_public_alignment<cxx14::shared_lock<stm_type> >();
}

// CONTRACT: concurrency:33
// aligned_storage 承载公开类型：放置构造后对象地址满足 alignof(T)。
TEST(ConcurrencyCxx14AttributesAlign, AlignedStorageCarriesPublicTypes)
{
  check_aligned_storage<mutex_type>();
  check_aligned_storage<cxx14::recursive_mutex>();
  check_aligned_storage<cxx14::timed_mutex>();
  check_aligned_storage<cxx14::recursive_timed_mutex>();
  check_aligned_storage<stm_type>();
  check_aligned_storage<cxx14::once_flag>();
  check_aligned_storage<cxx14::condition_variable>();
  check_aligned_storage<cxx14::condition_variable_any>();
  check_aligned_storage<cxx14::thread>();
  check_aligned_storage<cxx14::thread::id>();
  check_aligned_storage<cxx14::future<int> >();
  check_aligned_storage<cxx14::future<int &> >();
  check_aligned_storage<cxx14::future<void> >();
  check_aligned_storage<cxx14::shared_future<int> >();
  check_aligned_storage<cxx14::promise<int> >();
  check_aligned_storage<cxx14::packaged_task<int()> >();
  check_aligned_storage<cxx14::unique_lock<mutex_type> >();
  check_aligned_storage<cxx14::shared_lock<stm_type> >();
}

// CONTRACT: concurrency:33
// 默认 new 路径（promise<MaxAligned>）：_Result::_M_storage 的 aligned_buffer 按
// alignof(_Res) 对齐；max_align_t 内对齐由 C++14 operator new 保证，shared_future
// ::get() 返回的结果地址必须满足 alignof(MaxAligned)。
TEST(ConcurrencyCxx14AttributesAlign, PromiseStoresMaxAlignedResultAligned)
{
  cxx14::promise<MaxAligned> p;
  cxx14::shared_future<MaxAligned> sf = p.get_future().share();
  MaxAligned value(7);
  p.set_value(value);
  const MaxAligned &stored = sf.get();
  EXPECT_EQ(7, stored.value);
  EXPECT_EQ(static_cast<std::uintptr_t>(0),
            reinterpret_cast<std::uintptr_t>(&stored) % alignof(MaxAligned));
}

// CONTRACT: concurrency:33
// 默认 new 路径（packaged_task<MaxAligned()>)：_Task_state_base 的结果存储对齐
// 与 reset() 非 allocator 重建路径（_Alloc=void 空载体）均返回对齐结果。
TEST(ConcurrencyCxx14AttributesAlign,
     DefaultPackagedTaskStoresMaxAlignedResultAligned)
{
  cxx14::packaged_task<MaxAligned()> task((MakeMaxAligned()));
  {
    cxx14::shared_future<MaxAligned> sf = task.get_future().share();
    task();
    const MaxAligned &stored = sf.get();
    EXPECT_EQ(17, stored.value);
    EXPECT_EQ(static_cast<std::uintptr_t>(0),
              reinterpret_cast<std::uintptr_t>(&stored) % alignof(MaxAligned));
  }
  task.reset();
  {
    cxx14::shared_future<MaxAligned> sf = task.get_future().share();
    task();
    const MaxAligned &stored = sf.get();
    EXPECT_EQ(17, stored.value);
    EXPECT_EQ(static_cast<std::uintptr_t>(0),
              reinterpret_cast<std::uintptr_t>(&stored) % alignof(MaxAligned));
  }
}

// CONTRACT: concurrency:33
// allocator-aware promise：64 对齐分配器分配共享状态/结果存储，结果地址 64 对齐；
// 分配器计数配平（allocate/deallocate 都经传入分配器）。
TEST(ConcurrencyCxx14AttributesAlign, AllocatorAwarePromiseAlignsOverAlignedResult)
{
  int allocs = 0;
  int deallocs = 0;
  {
    AlignedAlloc<int> alloc(&allocs, &deallocs);
    cxx14::promise<Over64> p(cxx14::allocator_arg, alloc);
    cxx14::shared_future<Over64> sf = p.get_future().share();
    Over64 value(13);
    p.set_value(value);
    const Over64 &stored = sf.get();
    EXPECT_EQ(13, stored.value);
    EXPECT_EQ(static_cast<std::uintptr_t>(0),
              reinterpret_cast<std::uintptr_t>(&stored) % 64);
    EXPECT_GT(allocs, 0);
  }
  EXPECT_EQ(allocs, deallocs);
}

// CONTRACT: concurrency:33
// allocator-aware packaged_task：任务结果存储同样按 64 对齐；reset() 沿用原
// 分配器重建共享状态与结果存储（GCC 6.4 _Task_state::_M_reset 同义），重置后的
// 结果仍 64 对齐，分配/释放计数配平。
TEST(ConcurrencyCxx14AttributesAlign,
     AllocatorAwarePackagedTaskAlignsOverAlignedResult)
{
  int allocs = 0;
  int deallocs = 0;
  {
    AlignedAlloc<int> alloc(&allocs, &deallocs);
    cxx14::packaged_task<Over64()> task(cxx14::allocator_arg, alloc,
                                        MakeOver64());
    {
      cxx14::shared_future<Over64> sf = task.get_future().share();
      task();
      const Over64 &stored = sf.get();
      EXPECT_EQ(21, stored.value);
      EXPECT_EQ(static_cast<std::uintptr_t>(0),
                reinterpret_cast<std::uintptr_t>(&stored) % 64);
      EXPECT_GT(allocs, 0);
    }
    const int allocs_before_reset = allocs;
    const int deallocs_before_reset = deallocs;
    // reset 重建状态 + 结果存储都要走传入分配器（非默认 new，否则 over-aligned
    // 结果在 C++14 严格档下无法实例化）。
    task.reset();
    EXPECT_GT(allocs, allocs_before_reset + 1);
    EXPECT_GE(deallocs, deallocs_before_reset);
    {
      cxx14::shared_future<Over64> sf = task.get_future().share();
      task();
      const Over64 &stored = sf.get();
      EXPECT_EQ(21, stored.value);
      EXPECT_EQ(static_cast<std::uintptr_t>(0),
                reinterpret_cast<std::uintptr_t>(&stored) % 64);
    }
  }
  EXPECT_EQ(allocs, deallocs);
}

// CONTRACT: concurrency:34
// aligned_storage 对齐桶上限 256 内（64/256）可承载 over-aligned 类型；
// 超过 256 的对齐在实例化 aligned_storage 时被拒绝（负向用例固化该边界）。
TEST(ConcurrencyCxx14AttributesAlign, AlignedStorageBucketsUpTo256)
{
  check_aligned_storage<Over64>();
  check_aligned_storage<Over256>();
  static_assert(cxx14::alignment_of<Over64>::value == 64,
                "Over64 alignment");
  static_assert(cxx14::alignment_of<Over256>::value == 256,
                "Over256 alignment");
  EXPECT_EQ(static_cast<std::size_t>(64), alignof(Over64));
  EXPECT_EQ(static_cast<std::size_t>(256), alignof(Over256));
}

// CONTRACT: concurrency:32
// __throw_future_error 声明点带标准 [[noreturn]]（T0 映射）：可抛（noexcept 为
// false，不误标 noexcept），抛出 future_error 且 code 为传入 future_errc；
// no_return_future_error 无 return 语句在严格档下无 -Wreturn-type。
TEST(ConcurrencyCxx14AttributesAlign, NoreturnThrowFutureError)
{
  EXPECT_FALSE(noexcept(cxx14::__throw_future_error(0)));
  bool caught = false;
  try
  {
    no_return_future_error();
  }
  catch (const cxx14::future_error &e)
  {
    caught = true;
    EXPECT_EQ(cxx14::make_error_code(cxx14::future_errc::no_state), e.code());
    EXPECT_EQ(static_cast<int>(cxx14::future_errc::no_state),
              e.code().value());
  }
  EXPECT_TRUE(caught);
  EXPECT_THROW(cxx14::__throw_future_error(0), cxx14::future_error);
}

// 注：契约行 35 为 C 类（公开 API 不提供 TLS 设施），按门禁规则 C 行不挂 CONTRACT 标记；
// 本用例覆盖其内部 TLS 载体审计（退出链）。
// TLS 审计（C 类：公开 API 无 thread_local 设施）：内部 TLS 载体仅
// notify_all_at_thread_exit 的每线程退出链（native_key：POSIX pthread_key /
// Win32 FLS）。同一 TU 内先后两个线程各自持锁注册、各自退出：每个线程的退出
// 链必须独立建立并释放（前一线程的退出链不得残留或串到后一线程），通知由各自
// 线程的退出回调发出，且等待方被唤醒后重新持有互斥量。
TEST(ConcurrencyCxx14AttributesAlign, ThreadExitNotifyChainsArePerThread)
{
  cxx14::mutex m1;
  cxx14::mutex m2;
  cxx14::condition_variable cv1;
  cxx14::condition_variable cv2;
  cxx14::mutex gate1;
  cxx14::mutex gate2;
  cxx14::condition_variable gate_cv1;
  cxx14::condition_variable gate_cv2;
  bool go1 = false;
  bool go2 = false;
  ThreadExitRegistrar r1 = { &m1, &cv1, &gate1, &gate_cv1, &go1 };
  ThreadExitRegistrar r2 = { &m2, &cv2, &gate2, &gate_cv2, &go2 };

  // 第一阶段：线程 1 注册并退出，其退出回调解锁 m1 并通知 cv1。
  {
    cxx14::thread t1(r1);
    cxx14::unique_lock<cxx14::mutex> lk1(m1);
    {
      cxx14::unique_lock<cxx14::mutex> g(gate1);
      go1 = true;
    }
    gate_cv1.notify_all();
    cv1.wait(lk1);
    EXPECT_TRUE(lk1.owns_lock());
    t1.join();
  }

  // 第二阶段：前一线程退出链已收尾后，线程 2 使用新的互斥量/条件变量重复同一
  // 流程，验证每线程退出链彼此独立。
  {
    cxx14::thread t2(r2);
    cxx14::unique_lock<cxx14::mutex> lk2(m2);
    {
      cxx14::unique_lock<cxx14::mutex> g(gate2);
      go2 = true;
    }
    gate_cv2.notify_all();
    cv2.wait(lk2);
    EXPECT_TRUE(lk2.owns_lock());
    t2.join();
  }
}
