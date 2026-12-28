// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <cxx14/smart_ptr/smart_ptr.hpp>

#include <cstddef>
#include <exception>
#include <string>
#include <thread>
#include <type_traits>
#include <utility>

#include <gtest/gtest.h>

namespace
{

bool is_aligned(const void* p, std::size_t alignment)
{
  return reinterpret_cast<std::size_t>(p) % alignment == 0;
}

int g_deleted = 0;

struct Del64
{
  alignas(64) char pad[64];
  void operator()(int* p) const
  {
    delete p;
    ++g_deleted;
  }
};

struct Del64Final final
{
  alignas(64) char pad[64];
  void operator()(int* p) const
  {
    delete p;
    ++g_deleted;
  }
};

struct Del64EmptyFinal final
{
  alignas(64) char cxx14_align_pad_ = 0;
  void operator()(int* p) const
  {
    delete p;
    ++g_deleted;
  }
};

struct Del32
{
  alignas(32) char pad[32];
  void operator()(int* p) const
  {
    delete p;
    ++g_deleted;
  }
};

struct CountDel
{
  void operator()(int* p) const
  {
    delete p;
    ++g_deleted;
  }
};

struct A64
{
  alignas(64) int value;
  explicit A64(int v) : value(v) { }
};

struct A128
{
  alignas(128) int value;
  explicit A128(int v) : value(v) { }
};

struct A256
{
  alignas(256) int value;
  explicit A256(int v) : value(v) { }
};

struct Esft64 : cxx14::enable_shared_from_this<Esft64>
{
  char cxx14_pre_pad_[64 - sizeof(cxx14::enable_shared_from_this<Esft64>) % 64];
  alignas(64) int value;
  explicit Esft64(int v) : value(v) { }
};

struct Counter
{
  int value;
  explicit Counter(int v) : value(v) { }
};

struct ExitTracker
{
  int* alive;
  explicit ExitTracker(int* a) : alive(a) { ++*alive; }
  ~ExitTracker() { --*alive; }
};

struct Base
{
  virtual ~Base() { }
};

struct Derived : Base
{
  int value;
  Derived() : value(1) { }
};

thread_local cxx14::shared_ptr<Counter> g_tls_shared;
thread_local cxx14::weak_ptr<Counter> g_tls_weak;
thread_local cxx14::unique_ptr<int> g_tls_unique;
thread_local cxx14::shared_ptr<A64> g_tls_aligned;
thread_local cxx14::shared_ptr<ExitTracker> g_tls_exit;

cxx14::shared_ptr<int>& tls_slot()
{
  static thread_local cxx14::shared_ptr<int> slot;
  return slot;
}

}

TEST(SmartPtrCxx14Align, UniquePtrOverAlignedDeleterStorage)
{
  g_deleted = 0;

  {
    typedef cxx14::unique_ptr<int, Del64> UpDel64;
    static_assert(alignof(UpDel64) >= alignof(Del64),
                  "unique_ptr stores its deleter in place, alignment must cover D");
    static_assert(sizeof(UpDel64) % alignof(Del64) == 0,
                  "sizeof of a type is a multiple of its alignment");
    UpDel64 up(new int(11), Del64());
    ASSERT_TRUE(up.get() != 0);
    EXPECT_EQ(*up, 11);
    EXPECT_TRUE(is_aligned(&up.get_deleter(), alignof(Del64)));
    EXPECT_TRUE(is_aligned(up.get(), alignof(int)));

    UpDel64 up2(cxx14::move(up));
    EXPECT_TRUE(up.get() == 0);
    EXPECT_EQ(*up2, 11);
    EXPECT_TRUE(is_aligned(&up2.get_deleter(), alignof(Del64)));

    UpDel64 up3(new int(12), Del64());
    up3 = cxx14::move(up2);
    EXPECT_EQ(g_deleted, 1);
    EXPECT_TRUE(up2.get() == 0);
    EXPECT_EQ(*up3, 11);
    EXPECT_TRUE(is_aligned(&up3.get_deleter(), alignof(Del64)));
    up3.swap(up2);
    EXPECT_EQ(*up2, 11);
    EXPECT_TRUE(up3.get() == 0);
    EXPECT_TRUE(is_aligned(&up2.get_deleter(), alignof(Del64)));

    up2.reset();
    EXPECT_EQ(g_deleted, 2);
    up3.reset();
    EXPECT_EQ(g_deleted, 2);
  }

  {
    typedef cxx14::unique_ptr<int, Del64Final> UpDel64Final;
    static_assert(alignof(UpDel64Final) >= alignof(Del64Final),
                  "unique_ptr must align a stored final deleter");
    UpDel64Final up(new int(21), Del64Final());
    ASSERT_TRUE(up.get() != 0);
    EXPECT_EQ(*up, 21);
    EXPECT_TRUE(is_aligned(&up.get_deleter(), alignof(Del64Final)));
    up.reset();
    EXPECT_EQ(g_deleted, 3);
  }

  {
    typedef cxx14::unique_ptr<int, Del64EmptyFinal> UpDel64EmptyFinal;
    static_assert(alignof(UpDel64EmptyFinal) >= alignof(Del64EmptyFinal),
                  "unique_ptr must align a stored empty final over-aligned deleter");
    UpDel64EmptyFinal up(new int(31), Del64EmptyFinal());
    ASSERT_TRUE(up.get() != 0);
    EXPECT_EQ(*up, 31);
    EXPECT_TRUE(is_aligned(&up.get_deleter(), alignof(Del64EmptyFinal)));
    up.reset();
    EXPECT_EQ(g_deleted, 4);
  }

  {
    typedef cxx14::unique_ptr<int, Del32> UpDel32;
    static_assert(alignof(UpDel32) >= alignof(Del32),
                  "unique_ptr must align a stored 32-byte-aligned deleter");
    UpDel32 up(new int(41), Del32());
    ASSERT_TRUE(up.get() != 0);
    EXPECT_EQ(*up, 41);
    EXPECT_TRUE(is_aligned(&up.get_deleter(), alignof(Del32)));
    up.reset();
    EXPECT_EQ(g_deleted, 5);
  }
}

TEST(SmartPtrCxx14Align, SharedPtrOverAlignedDeleterControlBlock)
{
  g_deleted = 0;

  {
    cxx14::shared_ptr<int> sp(new int(21), Del64());
    ASSERT_TRUE(sp.get() != 0);
    EXPECT_EQ(*sp, 21);
    EXPECT_EQ(sp.use_count(), 1L);
    Del64* d = cxx14::get_deleter<Del64>(sp);
    ASSERT_TRUE(d != 0);
    EXPECT_TRUE(is_aligned(d, alignof(Del64)));
    sp.reset();
    EXPECT_EQ(g_deleted, 1);
    EXPECT_EQ(sp.use_count(), 0L);
  }

  {
    cxx14::shared_ptr<int> sp(new int(22), Del64Final());
    ASSERT_TRUE(sp.get() != 0);
    EXPECT_EQ(*sp, 22);
    Del64Final* d = cxx14::get_deleter<Del64Final>(sp);
    ASSERT_TRUE(d != 0);
    EXPECT_TRUE(is_aligned(d, alignof(Del64Final)));
    sp.reset();
    EXPECT_EQ(g_deleted, 2);
  }

  {
    cxx14::shared_ptr<int> sp(new int(23), Del64EmptyFinal());
    ASSERT_TRUE(sp.get() != 0);
    EXPECT_EQ(*sp, 23);
    Del64EmptyFinal* d = cxx14::get_deleter<Del64EmptyFinal>(sp);
    ASSERT_TRUE(d != 0);
    EXPECT_TRUE(is_aligned(d, alignof(Del64EmptyFinal)));
    sp.reset();
    EXPECT_EQ(g_deleted, 3);
  }

  {
    cxx14::shared_ptr<int> sp(new int(24), Del64(), cxx14::allocator<int>());
    ASSERT_TRUE(sp.get() != 0);
    EXPECT_EQ(*sp, 24);
    Del64* d = cxx14::get_deleter<Del64>(sp);
    ASSERT_TRUE(d != 0);
    EXPECT_TRUE(is_aligned(d, alignof(Del64)));
    sp.reset();
    EXPECT_EQ(g_deleted, 4);
  }

  {
    cxx14::shared_ptr<int> sp(new int(25), Del32());
    ASSERT_TRUE(sp.get() != 0);
    Del32* d = cxx14::get_deleter<Del32>(sp);
    ASSERT_TRUE(d != 0);
    EXPECT_TRUE(is_aligned(d, alignof(Del32)));
    sp.reset();
    EXPECT_EQ(g_deleted, 5);
  }

  {
    cxx14::unique_ptr<int, Del64> up(new int(26), Del64());
    cxx14::shared_ptr<int> sp(cxx14::move(up));
    EXPECT_TRUE(up.get() == 0);
    ASSERT_TRUE(sp.get() != 0);
    EXPECT_EQ(*sp, 26);
    EXPECT_EQ(sp.use_count(), 1L);
    Del64* d = cxx14::get_deleter<Del64>(sp);
    ASSERT_TRUE(d != 0);
    EXPECT_TRUE(is_aligned(d, alignof(Del64)));
    sp.reset();
    EXPECT_EQ(g_deleted, 6);
  }

  {
    cxx14::shared_ptr<int> sp(new int(27), CountDel());
    CountDel* d = cxx14::get_deleter<CountDel>(sp);
    ASSERT_TRUE(d != 0);
    EXPECT_TRUE(is_aligned(d, alignof(CountDel)));
    sp.reset();
    EXPECT_EQ(g_deleted, 7);
  }
}

TEST(SmartPtrCxx14Align, FactoryAlignmentWithinAlignedStorageBuckets)
{
  {
    cxx14::shared_ptr<A64> p64(cxx14::make_shared<A64>(7));
    ASSERT_TRUE(p64.get() != 0);
    EXPECT_TRUE(is_aligned(p64.get(), alignof(A64)));
    EXPECT_EQ(p64->value, 7);
    EXPECT_EQ(p64.use_count(), 1L);

    cxx14::shared_ptr<A128> p128(cxx14::make_shared<A128>(8));
    ASSERT_TRUE(p128.get() != 0);
    EXPECT_TRUE(is_aligned(p128.get(), alignof(A128)));
    EXPECT_EQ(p128->value, 8);

    cxx14::shared_ptr<A256> p256(cxx14::make_shared<A256>(9));
    ASSERT_TRUE(p256.get() != 0);
    EXPECT_TRUE(is_aligned(p256.get(), alignof(A256)));
    EXPECT_EQ(p256->value, 9);
  }

  {
    cxx14::shared_ptr<A64> a64(
        cxx14::allocate_shared<A64>(cxx14::allocator<A64>(), 17));
    ASSERT_TRUE(a64.get() != 0);
    EXPECT_TRUE(is_aligned(a64.get(), alignof(A64)));
    EXPECT_EQ(a64->value, 17);
    EXPECT_EQ(a64.use_count(), 1L);

    cxx14::shared_ptr<A128> a128(
        cxx14::allocate_shared<A128>(cxx14::allocator<A128>(), 18));
    ASSERT_TRUE(a128.get() != 0);
    EXPECT_TRUE(is_aligned(a128.get(), alignof(A128)));
    EXPECT_EQ(a128->value, 18);

    cxx14::shared_ptr<A256> a256(
        cxx14::allocate_shared<A256>(cxx14::allocator<A256>(), 19));
    ASSERT_TRUE(a256.get() != 0);
    EXPECT_TRUE(is_aligned(a256.get(), alignof(A256)));
    EXPECT_EQ(a256->value, 19);
  }

  {
    cxx14::shared_ptr<Esft64> e(cxx14::make_shared<Esft64>(31));
    ASSERT_TRUE(e.get() != 0);
    EXPECT_TRUE(is_aligned(e.get(), alignof(Esft64)));
    EXPECT_EQ(e->value, 31);
    cxx14::shared_ptr<Esft64> e2(e->shared_from_this());
    EXPECT_EQ(e2.get(), e.get());
    EXPECT_EQ(e.use_count(), 2L);
    EXPECT_EQ(e2->value, 31);

    cxx14::shared_ptr<Esft64> ea(
        cxx14::allocate_shared<Esft64>(cxx14::allocator<Esft64>(), 33));
    ASSERT_TRUE(ea.get() != 0);
    EXPECT_TRUE(is_aligned(ea.get(), alignof(Esft64)));
    EXPECT_EQ(ea->value, 33);
    cxx14::shared_ptr<Esft64> ea2(ea->shared_from_this());
    EXPECT_EQ(ea2.get(), ea.get());
    EXPECT_EQ(ea.use_count(), 2L);
    EXPECT_EQ(ea2->value, 33);
  }

  {
    cxx14::unique_ptr<int> ui(cxx14::make_unique<int>(42));
    ASSERT_TRUE(ui.get() != 0);
    EXPECT_EQ(*ui, 42);

    cxx14::unique_ptr<int> u2(cxx14::make_unique<int>(43));
    ASSERT_TRUE(u2.get() != 0);
    EXPECT_EQ(*u2, 43);
  }
}

TEST(SmartPtrCxx14Attr, ExceptionSpecificationsMatchGCC64Reference)
{
  static_assert(std::is_base_of<std::exception, cxx14::bad_weak_ptr>::value,
                "bad_weak_ptr must derive from std::exception");
  static_assert(std::is_polymorphic<cxx14::bad_weak_ptr>::value,
                "bad_weak_ptr must be polymorphic");
  static_assert(noexcept(cxx14::bad_weak_ptr()),
                "bad_weak_ptr default ctor must be noexcept");
  static_assert(noexcept(std::declval<const cxx14::bad_weak_ptr&>().what()),
                "bad_weak_ptr::what() must be noexcept (GCC 6.4 shared_ptr_base.h)");
  static_assert(noexcept(std::declval<cxx14::bad_weak_ptr&>().~bad_weak_ptr()),
                "bad_weak_ptr destructor must be noexcept");

  static_assert(
      !noexcept(cxx14::shared_ptr<int>(
          std::declval<const cxx14::weak_ptr<int>&>())),
      "shared_ptr(const weak_ptr&) may throw bad_weak_ptr and must not be noexcept");
  static_assert(
      !noexcept(cxx14::shared_ptr<int>(std::declval<cxx14::weak_ptr<int> >())),
      "shared_ptr(weak_ptr&&) path may throw bad_weak_ptr");

  static_assert(!noexcept(cxx14::shared_ptr<int>(static_cast<int*>(0))),
                "shared_ptr(Y*) allocates a control block and must not be noexcept");
  static_assert(!noexcept(std::declval<cxx14::shared_ptr<int>&>()
                              .reset(static_cast<int*>(0))),
                "shared_ptr::reset(Y*) may allocate and must not be noexcept");
  static_assert(!noexcept(cxx14::make_shared<int>()),
                "make_shared may throw bad_alloc and must not be noexcept");
  static_assert(!noexcept(cxx14::make_unique<int>()),
                "make_unique may throw bad_alloc and must not be noexcept");
  static_assert(!noexcept(cxx14::allocate_shared<int>(
                    std::declval<cxx14::allocator<int>&>())),
                "allocate_shared may throw and must not be noexcept");

  static_assert(noexcept(cxx14::shared_ptr<int>()),
                "shared_ptr() must be noexcept");
  static_assert(noexcept(cxx14::shared_ptr<int>(
                    std::declval<const cxx14::shared_ptr<int>&>())),
                "shared_ptr copy ctor must be noexcept");
  static_assert(noexcept(cxx14::shared_ptr<int>(
                    cxx14::move(std::declval<cxx14::shared_ptr<int>&>()))),
                "shared_ptr tag move ctor must be noexcept");
  static_assert(noexcept(cxx14::unique_ptr<int>()),
                "unique_ptr() must be noexcept");
  static_assert(noexcept(cxx14::unique_ptr<int>(
                    cxx14::move(std::declval<cxx14::unique_ptr<int>&>()))),
                "unique_ptr tag move ctor must be noexcept");
  static_assert(
      noexcept(std::declval<cxx14::unique_ptr<int>&>() =
                   cxx14::move(std::declval<cxx14::unique_ptr<int>&>())),
      "unique_ptr tag move assignment must be noexcept");
  static_assert(noexcept(std::declval<cxx14::unique_ptr<int>&>()
                             .reset(static_cast<int*>(0))),
                "unique_ptr::reset(pointer) is noexcept (GCC 6.4 unique_ptr.h:337)");
  static_assert(noexcept(std::declval<cxx14::unique_ptr<int>&>().reset()),
                "unique_ptr::reset() must be noexcept");
  static_assert(noexcept(std::declval<cxx14::unique_ptr<int>&>().release()),
                "unique_ptr::release() must be noexcept");
  static_assert(!noexcept(*std::declval<cxx14::unique_ptr<int>&>()),
                "unique_ptr::operator* is not noexcept (GCC 6.4 unique_ptr.h:286)");

  cxx14::weak_ptr<int> expired;
  EXPECT_TRUE(expired.expired());
  EXPECT_EQ(expired.use_count(), 0L);

  bool caught_bad_weak = false;
  std::string message;
  try
    {
      cxx14::shared_ptr<int> p(expired);
      (void)p;
    }
  catch (const cxx14::bad_weak_ptr& e)
    {
      caught_bad_weak = true;
      message = e.what();
    }
  catch (...)
    {
    }
  EXPECT_TRUE(caught_bad_weak);
  EXPECT_FALSE(message.empty());

  bool caught_by_std_exception = false;
  try
    {
      cxx14::shared_ptr<int> p(expired);
      (void)p;
    }
  catch (const std::exception& e)
    {
      caught_by_std_exception = true;
      EXPECT_FALSE(std::string(e.what()).empty());
    }
  EXPECT_TRUE(caught_by_std_exception);

  cxx14::bad_weak_ptr object;
  std::exception& base_ref = object;
  EXPECT_TRUE(dynamic_cast<cxx14::bad_weak_ptr*>(&base_ref) != 0);
  EXPECT_FALSE(std::string(base_ref.what()).empty());

  cxx14::shared_ptr<int> owner(cxx14::make_shared<int>(61));
  cxx14::weak_ptr<int> weak(owner);
  EXPECT_FALSE(weak.expired());
  cxx14::shared_ptr<int> locked(weak.lock());
  EXPECT_EQ(locked.get(), owner.get());
  EXPECT_EQ(owner.use_count(), 2L);
  cxx14::shared_ptr<int> from_weak(weak);
  EXPECT_EQ(from_weak.get(), owner.get());
  EXPECT_EQ(owner.use_count(), 3L);
  from_weak.reset();
  locked.reset();
  owner.reset();
  EXPECT_TRUE(weak.expired());
  cxx14::shared_ptr<int> none(weak.lock());
  EXPECT_TRUE(none.get() == 0);
}

TEST(SmartPtrCxx14Tls, ThreadLocalSmartPtrObjectsArePerThreadAndDestroyedOnExit)
{
  g_tls_shared = cxx14::shared_ptr<Counter>(cxx14::make_shared<Counter>(5));
  g_tls_weak = cxx14::weak_ptr<Counter>(g_tls_shared);
  g_tls_unique.reset(new int(6));
  g_tls_aligned = cxx14::shared_ptr<A64>(cxx14::make_shared<A64>(7));
  cxx14::shared_ptr<int>& main_slot = tls_slot();
  main_slot.reset(new int(41));

  ASSERT_TRUE(g_tls_shared.get() != 0);
  EXPECT_EQ(g_tls_shared->value, 5);
  EXPECT_EQ(g_tls_shared.use_count(), 1L);
  EXPECT_FALSE(g_tls_weak.expired());
  ASSERT_TRUE(g_tls_unique.get() != 0);
  EXPECT_EQ(*g_tls_unique, 6);
  ASSERT_TRUE(g_tls_aligned.get() != 0);
  EXPECT_EQ(g_tls_aligned->value, 7);
  EXPECT_TRUE(is_aligned(g_tls_aligned.get(), alignof(A64)));
  ASSERT_TRUE(main_slot.get() != 0);
  EXPECT_EQ(*main_slot, 41);

  int worker_alive = 0;
  cxx14::shared_ptr<int>* worker_slot_addr = 0;

  std::thread worker([&]() {
    EXPECT_EQ(g_tls_shared.use_count(), 0L);
    EXPECT_TRUE(g_tls_shared.get() == 0);
    EXPECT_TRUE(g_tls_weak.expired());
    EXPECT_EQ(g_tls_weak.use_count(), 0L);
    EXPECT_TRUE(g_tls_unique.get() == 0);
    EXPECT_TRUE(g_tls_aligned.get() == 0);

    cxx14::shared_ptr<int>& wslot = tls_slot();
    worker_slot_addr = &wslot;
    EXPECT_TRUE(wslot.get() == 0);
    wslot.reset(new int(42));
    ASSERT_TRUE(wslot.get() != 0);
    EXPECT_EQ(*wslot, 42);
    EXPECT_EQ(wslot.use_count(), 1L);

    g_tls_shared = cxx14::shared_ptr<Counter>(cxx14::make_shared<Counter>(15));
    g_tls_weak = cxx14::weak_ptr<Counter>(g_tls_shared);
    g_tls_unique.reset(new int(16));
    g_tls_aligned = cxx14::shared_ptr<A64>(cxx14::make_shared<A64>(17));
    ASSERT_TRUE(g_tls_shared.get() != 0);
    EXPECT_EQ(g_tls_shared->value, 15);
    EXPECT_EQ(g_tls_shared.use_count(), 1L);
    EXPECT_FALSE(g_tls_weak.expired());
    ASSERT_TRUE(g_tls_unique.get() != 0);
    EXPECT_EQ(*g_tls_unique, 16);
    ASSERT_TRUE(g_tls_aligned.get() != 0);
    EXPECT_EQ(g_tls_aligned->value, 17);
    EXPECT_TRUE(is_aligned(g_tls_aligned.get(), alignof(A64)));

    g_tls_exit = cxx14::shared_ptr<ExitTracker>(
        cxx14::make_shared<ExitTracker>(&worker_alive));
    EXPECT_EQ(worker_alive, 1);
  });
  worker.join();

  EXPECT_EQ(worker_alive, 0);

  ASSERT_TRUE(worker_slot_addr != 0);
  EXPECT_TRUE(static_cast<void*>(&main_slot) !=
              static_cast<void*>(worker_slot_addr));
  ASSERT_TRUE(main_slot.get() != 0);
  EXPECT_EQ(*main_slot, 41);
  ASSERT_TRUE(g_tls_shared.get() != 0);
  EXPECT_EQ(g_tls_shared->value, 5);
  EXPECT_EQ(g_tls_shared.use_count(), 1L);
  EXPECT_FALSE(g_tls_weak.expired());
  EXPECT_EQ(g_tls_weak.use_count(), 1L);
  ASSERT_TRUE(g_tls_unique.get() != 0);
  EXPECT_EQ(*g_tls_unique, 6);
  ASSERT_TRUE(g_tls_aligned.get() != 0);
  EXPECT_EQ(g_tls_aligned->value, 7);

  g_tls_shared.reset();
  g_tls_weak.reset();
  g_tls_unique.reset();
  g_tls_aligned.reset();
  main_slot.reset();
  EXPECT_TRUE(g_tls_shared.get() == 0);
  EXPECT_TRUE(g_tls_unique.get() == 0);
}

TEST(SmartPtrCxx14Attr, PublicSurfaceIsUsableWithoutAttributeConsumption)
{
  g_deleted = 0;

  {
    cxx14::unique_ptr<int> u0;
    EXPECT_TRUE(u0.get() == 0);
    cxx14::unique_ptr<int> u1(new int(1));
    ASSERT_TRUE(u1.get() != 0);
    EXPECT_EQ(*u1, 1);
    EXPECT_TRUE(u1.get() == u1.get());
    cxx14::unique_ptr<int> u2(cxx14::move(u1));
    EXPECT_TRUE(u1.get() == 0);
    EXPECT_EQ(*u2, 1);
    u2.reset(new int(2));
    EXPECT_EQ(*u2, 2);
    int* raw = u2.release();
    EXPECT_TRUE(u2.get() == 0);
    delete raw;
    u2.reset();
    EXPECT_TRUE(u2.get() == 0);

    cxx14::unique_ptr<int, CountDel> ud(new int(3));
    ASSERT_TRUE(ud.get() != 0);
    EXPECT_EQ(*ud, 3);
    int* p3 = ud.release();
    EXPECT_TRUE(ud.get() == 0);
    ud.get_deleter()(p3);
    EXPECT_EQ(g_deleted, 1);

    cxx14::unique_ptr<int, CountDel> ud2(new int(5));
    ud2.reset();
    EXPECT_EQ(g_deleted, 2);
    EXPECT_TRUE(ud2.get() == 0);

    cxx14::unique_ptr<int> a(new int(7));
    cxx14::unique_ptr<int> b(new int(8));
    a.swap(b);
    EXPECT_EQ(*a, 8);
    cxx14::swap(a, b);
    EXPECT_EQ(*a, 7);
    cxx14::unique_ptr<int>& a_ref = a;
    EXPECT_TRUE(a == a_ref);
    EXPECT_TRUE(a != b);
    EXPECT_TRUE(a != nullptr);
    EXPECT_TRUE(nullptr != a);
    EXPECT_TRUE(a < b || b < a || a == b);

    cxx14::unique_ptr<int[]> arr(new int[2]);
    arr[0] = 10;
    arr[1] = 11;
    EXPECT_EQ(arr[0], 10);
    EXPECT_EQ(arr[1], 11);
    arr.reset(new int[1]);
    EXPECT_TRUE(arr.get() != 0);

    cxx14::unique_ptr<int> made(cxx14::make_unique<int>(12));
    EXPECT_EQ(*made, 12);
    cxx14::unique_ptr<int[]> made_arr(cxx14::make_unique<int[]>(3));
    made_arr[2] = 13;
    EXPECT_EQ(made_arr[2], 13);
  }

  {
    cxx14::shared_ptr<int> empty;
    EXPECT_TRUE(empty.get() == 0);
    EXPECT_EQ(empty.use_count(), 0L);

    cxx14::shared_ptr<int> s1(cxx14::make_shared<int>(21));
    cxx14::shared_ptr<int> s2(s1);
    EXPECT_EQ(s1.use_count(), 2L);
    EXPECT_EQ(*s2, 21);
    cxx14::shared_ptr<int> s3(cxx14::move(s2));
    EXPECT_TRUE(s2.get() == 0);
    EXPECT_EQ(s3.get(), s1.get());
    s3.swap(s1);
    EXPECT_EQ(*s3, 21);
    cxx14::swap(s1, s3);
    EXPECT_EQ(*s1, 21);
    s3.reset();
    EXPECT_EQ(s1.use_count(), 1L);

    cxx14::shared_ptr<int> alias(s1, s1.get());
    EXPECT_EQ(alias.get(), s1.get());
    EXPECT_EQ(s1.use_count(), 2L);
    alias.reset();
    EXPECT_EQ(s1.use_count(), 1L);

    cxx14::shared_ptr<int> raw_sp(new int(22), CountDel());
    EXPECT_EQ(*raw_sp, 22);
    EXPECT_TRUE(cxx14::get_deleter<CountDel>(raw_sp) != 0);
    raw_sp.reset();
    EXPECT_EQ(g_deleted, 3);
    cxx14::shared_ptr<int> alloc_sp(
        new int(23), CountDel(), cxx14::allocator<int>());
    EXPECT_EQ(*alloc_sp, 23);
    alloc_sp.reset();
    EXPECT_EQ(g_deleted, 4);

    cxx14::shared_ptr<int> other(cxx14::make_shared<int>(24));
    EXPECT_TRUE(s1 != other);
    cxx14::shared_ptr<int>& s1_ref = s1;
    EXPECT_TRUE(s1 == s1_ref);
    EXPECT_TRUE(s1 != nullptr);
    EXPECT_TRUE(s1.owner_before(other) || other.owner_before(s1));
    cxx14::owner_less<cxx14::shared_ptr<int> > ol;
    EXPECT_TRUE(ol(s1, other) || ol(other, s1));
    cxx14::less<cxx14::shared_ptr<int> > less_cmp;
    EXPECT_FALSE(less_cmp(s1, s1_ref));
    cxx14::hash<cxx14::shared_ptr<int> > hash_fn;
    cxx14::size_t h = hash_fn(s1);
    EXPECT_TRUE(h == hash_fn(s1));

    cxx14::shared_ptr<Derived> d(cxx14::make_shared<Derived>());
    cxx14::shared_ptr<Base> b(cxx14::static_pointer_cast<Base>(d));
    EXPECT_EQ(b.get(), static_cast<Base*>(d.get()));
    cxx14::shared_ptr<Derived> d2(cxx14::dynamic_pointer_cast<Derived>(b));
    EXPECT_EQ(d2.get(), d.get());
    cxx14::shared_ptr<const int> ci(
        cxx14::const_pointer_cast<const int>(cxx14::shared_ptr<int>(
            cxx14::make_shared<int>(25))));
    EXPECT_EQ(*ci, 25);
  }

  {
    cxx14::shared_ptr<int> owner(cxx14::make_shared<int>(31));
    cxx14::weak_ptr<int> w1(owner);
    cxx14::weak_ptr<int> w2(w1);
    EXPECT_EQ(w1.use_count(), 1L);
    EXPECT_FALSE(w1.expired());
    cxx14::shared_ptr<int> locked(w1.lock());
    EXPECT_EQ(locked.get(), owner.get());
    EXPECT_EQ(locked.use_count(), 2L);
    locked.reset();
    EXPECT_FALSE(owner.owner_before(w2));
    EXPECT_FALSE(w2.owner_before(owner));
    cxx14::shared_ptr<int> other_owner(cxx14::make_shared<int>(32));
    cxx14::weak_ptr<int> w_other(other_owner);
    EXPECT_TRUE(owner.owner_before(w_other) || w_other.owner_before(owner));
    cxx14::owner_less<cxx14::weak_ptr<int> > wol;
    EXPECT_FALSE(wol(w1, w2));
    EXPECT_TRUE(wol(w1, w_other) || wol(w_other, w1));
    cxx14::weak_ptr<int> w3;
    w1.swap(w3);
    EXPECT_TRUE(w1.expired());
    EXPECT_FALSE(w3.expired());
    w3.reset();
    EXPECT_TRUE(w3.expired());
    owner.reset();
    EXPECT_TRUE(w3.expired());
    EXPECT_EQ(w3.use_count(), 0L);
  }

  {
    cxx14::shared_ptr<Esft64> e(cxx14::make_shared<Esft64>(41));
    cxx14::shared_ptr<Esft64> e2(e->shared_from_this());
    EXPECT_EQ(e2.get(), e.get());
    EXPECT_EQ(e.use_count(), 2L);
  }

  {
    cxx14::shared_ptr<int> sp(cxx14::make_shared<int>(51));
    cxx14::shared_ptr<int> loaded = cxx14::atomic_load(&sp);
    EXPECT_EQ(*loaded, 51);
    cxx14::shared_ptr<int> desired(cxx14::make_shared<int>(52));
    cxx14::atomic_store(&sp, desired);
    EXPECT_EQ(*sp, 52);
    cxx14::shared_ptr<int> expected(sp);
    cxx14::shared_ptr<int> desired2(cxx14::make_shared<int>(53));
    EXPECT_TRUE(cxx14::atomic_compare_exchange_strong(&sp, &expected, desired2));
    EXPECT_EQ(*sp, 53);
    cxx14::shared_ptr<int> ex = cxx14::atomic_exchange(&sp, cxx14::shared_ptr<int>());
    EXPECT_EQ(*ex, 53);
    EXPECT_TRUE(sp.get() == 0);
    EXPECT_FALSE(cxx14::atomic_is_lock_free(&sp));
  }
}
