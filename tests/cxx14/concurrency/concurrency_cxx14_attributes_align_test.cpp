// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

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

struct Over64
{
  Over64() : value(0) { }
  explicit Over64(int v) : value(v) { }
  alignas(64) int value;
};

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

template <typename _Tp>
void check_public_alignment()
{
  static_assert(alignof(_Tp) == cxx14::alignment_of<_Tp>::value,
                "alignment_of must equal alignof in C++14 mode");
  EXPECT_EQ(alignof(_Tp), cxx14::alignment_of<_Tp>::value);
  EXPECT_LE(alignof(_Tp), alignof(::std::max_align_t));
}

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

int no_return_future_error()
{
  cxx14::__throw_future_error(static_cast<int>(cxx14::future_errc::no_state));
}

}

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
