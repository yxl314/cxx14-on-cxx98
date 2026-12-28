// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <cxx14/smart_ptr/smart_ptr.hpp>

#include <cstddef>
#include <cstring>
#include <exception>
#include <memory>
#include <new>
#include <type_traits>
#include <utility>

#include <gtest/gtest.h>

namespace
{

int g_allocs = 0;
int g_deallocs = 0;
int g_constructs = 0;
int g_destroys = 0;
int g_deleter_calls = 0;
int g_tracked_alive = 0;
int g_tracked_dtors = 0;

void ResetHookCounters()
{
  g_allocs = 0;
  g_deallocs = 0;
  g_constructs = 0;
  g_destroys = 0;
  g_deleter_calls = 0;
}

template <typename T>
struct FinalAlloc final
{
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
    typedef FinalAlloc<U> other;
  };

  FinalAlloc() { }
  template <typename U>
  FinalAlloc(const FinalAlloc<U>&) { }

  pointer allocate(size_type n)
  {
    ++g_allocs;
    return static_cast<pointer>(::operator new(n * sizeof(T)));
  }
  void deallocate(pointer p, size_type)
  {
    ++g_deallocs;
    ::operator delete(static_cast<void*>(p));
  }
  template <typename U, typename... Args>
  void construct(U* p, Args&&... args)
  {
    ++g_constructs;
    ::new (static_cast<void*>(p)) U(std::forward<Args>(args)...);
  }
  template <typename U>
  void destroy(U* p)
  {
    ++g_destroys;
    p->~U();
  }
};

template <typename T, typename U>
bool operator==(const FinalAlloc<T>&, const FinalAlloc<U>&)
{
  return true;
}
template <typename T, typename U>
bool operator!=(const FinalAlloc<T>&, const FinalAlloc<U>&)
{
  return false;
}

struct FinalDeleter final
{
  FinalDeleter() { }
  template <typename T>
  void operator()(T* p) const
  {
    ++g_deleter_calls;
    delete p;
  }
};

struct FinalTracked final
{
  int value;
  explicit FinalTracked(int v) : value(v) { ++g_tracked_alive; }
  FinalTracked(int a, int b) : value(a + b) { ++g_tracked_alive; }
  ~FinalTracked()
  {
    --g_tracked_alive;
    ++g_tracked_dtors;
  }
};

struct FinalEsft final : public cxx14::enable_shared_from_this<FinalEsft>
{
  int value;
  explicit FinalEsft(int v) : value(v) { }
};

int g_base_alive = 0;
int g_derived_alive = 0;
int g_derived_dtors = 0;

void ResetPolyCounters()
{
  g_base_alive = 0;
  g_derived_alive = 0;
  g_derived_dtors = 0;
}

struct PolyBase
{
  int id;
  explicit PolyBase(int v = 0) : id(v) { ++g_base_alive; }
  virtual ~PolyBase() { --g_base_alive; }
  virtual int kind() const { return 1; }
  int base_value() const { return id; }
};

struct PolyDerived : public PolyBase
{
  int extra;
  explicit PolyDerived(int v, int e = 0) : PolyBase(v), extra(e) { ++g_derived_alive; }
  ~PolyDerived() override
  {
    --g_derived_alive;
    ++g_derived_dtors;
  }
  int kind() const override { return 2; }
  int derived_value() const { return extra; }
};

struct TrackedBadWeak final : public cxx14::bad_weak_ptr
{
  static int alive;
  static int dtor_calls;
  TrackedBadWeak() { ++alive; }
  ~TrackedBadWeak() noexcept override
  {
    --alive;
    ++dtor_calls;
  }
  char const* what() const noexcept override { return "tracked_bad_weak"; }
};

int TrackedBadWeak::alive = 0;
int TrackedBadWeak::dtor_calls = 0;

struct UnownedEsft : public cxx14::enable_shared_from_this<UnownedEsft>
{
  int value;
  explicit UnownedEsft(int v) : value(v) { }
};

static_assert(std::is_final<FinalAlloc<int> >::value,
              "FinalAlloc<int> must be a final class");
static_assert(std::is_final<FinalDeleter>::value,
              "FinalDeleter must be a final class");
static_assert(std::is_final<FinalTracked>::value,
              "FinalTracked must be a final class");
static_assert(std::is_final<FinalEsft>::value,
              "FinalEsft must be a final class");
static_assert(!std::is_final<PolyBase>::value,
              "PolyBase must stay derivable");
static_assert(!std::is_final<PolyDerived>::value,
              "PolyDerived must stay derivable");
static_assert(std::is_polymorphic<PolyBase>::value,
              "PolyBase must be polymorphic");
static_assert(std::has_virtual_destructor<PolyBase>::value,
              "PolyBase must have a virtual destructor");
static_assert(std::is_polymorphic<cxx14::bad_weak_ptr>::value,
              "bad_weak_ptr must be polymorphic");
static_assert(std::has_virtual_destructor<cxx14::bad_weak_ptr>::value,
              "bad_weak_ptr must have a virtual destructor");
static_assert(std::is_base_of<std::exception, cxx14::bad_weak_ptr>::value,
              "bad_weak_ptr must derive from std::exception");
static_assert(!std::is_final<cxx14::bad_weak_ptr>::value,
              "bad_weak_ptr must stay derivable");
static_assert(noexcept(static_cast<cxx14::bad_weak_ptr*>(0)->what()),
              "bad_weak_ptr::what() must be noexcept");

TEST(SmartPtrCxx14Final, FinalAllocatorAndDeleterPaths)
{
  ResetHookCounters();
  {
    cxx14::shared_ptr<int> p =
        cxx14::allocate_shared<int>(FinalAlloc<int>(), 11);
    ASSERT_TRUE(p.get() != 0);
    EXPECT_EQ(11, *p);
    EXPECT_EQ(1L, p.use_count());
    EXPECT_EQ(1, g_allocs);
    EXPECT_EQ(1, g_constructs);
    EXPECT_EQ(0, g_deallocs);
    EXPECT_EQ(0, g_destroys);
  }
  EXPECT_EQ(1, g_deallocs);
  EXPECT_EQ(1, g_destroys);

  ResetHookCounters();
  g_tracked_alive = 0;
  g_tracked_dtors = 0;
  {
    cxx14::shared_ptr<FinalTracked> p =
        cxx14::allocate_shared<FinalTracked>(FinalAlloc<FinalTracked>(), 3, 4);
    ASSERT_TRUE(p.get() != 0);
    EXPECT_EQ(7, p->value);
    EXPECT_EQ(1, g_tracked_alive);
    EXPECT_EQ(1, g_allocs);
    EXPECT_EQ(1, g_constructs);
    EXPECT_EQ(0, g_tracked_dtors);
  }
  EXPECT_EQ(0, g_tracked_alive);
  EXPECT_EQ(1, g_tracked_dtors);
  EXPECT_EQ(1, g_deallocs);
  EXPECT_EQ(1, g_destroys);

  ResetHookCounters();
  {
    cxx14::shared_ptr<int> q(new int(5), FinalDeleter(), FinalAlloc<int>());
    ASSERT_TRUE(q.get() != 0);
    EXPECT_EQ(5, *q);
    EXPECT_EQ(1, g_allocs);
    EXPECT_EQ(0, g_deleter_calls);
    EXPECT_EQ(0, g_deallocs);
  }
  EXPECT_EQ(1, g_deallocs);
  EXPECT_EQ(1, g_deleter_calls);

  ResetHookCounters();
  g_tracked_alive = 0;
  g_tracked_dtors = 0;
  {
    cxx14::shared_ptr<FinalTracked> r(
        new FinalTracked(9), FinalDeleter(), FinalAlloc<FinalTracked>());
    ASSERT_TRUE(r.get() != 0);
    EXPECT_EQ(9, r->value);
    EXPECT_EQ(1, g_tracked_alive);
    EXPECT_EQ(1, g_allocs);
    EXPECT_EQ(0, g_tracked_dtors);
  }
  EXPECT_EQ(0, g_tracked_alive);
  EXPECT_EQ(1, g_tracked_dtors);
  EXPECT_EQ(1, g_deallocs);
  EXPECT_EQ(1, g_deleter_calls);

  ResetHookCounters();
  {
    cxx14::shared_ptr<FinalEsft> p =
        cxx14::allocate_shared<FinalEsft>(FinalAlloc<FinalEsft>(), 21);
    ASSERT_TRUE(p.get() != 0);
    EXPECT_EQ(21, p->value);
    cxx14::shared_ptr<FinalEsft> self = p->shared_from_this();
    EXPECT_EQ(p.get(), self.get());
    EXPECT_EQ(2L, p.use_count());
    EXPECT_EQ(1, g_allocs);
  }
  EXPECT_EQ(1, g_deallocs);

  ResetHookCounters();
  {
    std::shared_ptr<int> p = std::allocate_shared<int>(FinalAlloc<int>(), 11);
    ASSERT_TRUE(p.get() != 0);
    EXPECT_EQ(11, *p);
    EXPECT_EQ(1, g_allocs);
    EXPECT_EQ(1, g_constructs);
    EXPECT_EQ(0, g_deallocs);
    EXPECT_EQ(0, g_destroys);
  }
  EXPECT_EQ(1, g_deallocs);
  EXPECT_EQ(1, g_destroys);

  ResetHookCounters();
  {
    std::shared_ptr<int> q(new int(5), FinalDeleter(), FinalAlloc<int>());
    ASSERT_TRUE(q.get() != 0);
    EXPECT_EQ(1, g_allocs);
    EXPECT_EQ(0, g_deleter_calls);
  }
  EXPECT_EQ(1, g_deallocs);
  EXPECT_EQ(1, g_deleter_calls);

  ResetHookCounters();
  g_tracked_alive = 0;
  g_tracked_dtors = 0;
  {
    std::shared_ptr<FinalTracked> r(
        new FinalTracked(9), FinalDeleter(), FinalAlloc<FinalTracked>());
    ASSERT_TRUE(r.get() != 0);
    EXPECT_EQ(9, r->value);
    EXPECT_EQ(1, g_tracked_alive);
    EXPECT_EQ(1, g_allocs);
  }
  EXPECT_EQ(0, g_tracked_alive);
  EXPECT_EQ(1, g_tracked_dtors);
  EXPECT_EQ(1, g_deallocs);
  EXPECT_EQ(1, g_deleter_calls);
}

TEST(SmartPtrCxx14Final, FinalEmptyDeleterWithUniquePtrAndEsftOwnership)
{
  static_assert(std::is_empty<FinalDeleter>::value,
                "FinalDeleter must be an empty final deleter");
  static_assert(std::is_empty<FinalAlloc<int> >::value,
                "FinalAlloc must be an empty final allocator");
  static_assert(std::is_same<std::unique_ptr<int, FinalDeleter>::deleter_type,
                             FinalDeleter>::value,
                "unique_ptr deleter_type mismatch");

  ResetHookCounters();
  {
    cxx14::unique_ptr<int, FinalDeleter> p(new int(13));
    ASSERT_TRUE(p.get() != 0);
    EXPECT_EQ(13, *p);
    EXPECT_EQ(0, g_deleter_calls);
    EXPECT_TRUE(static_cast<bool>(p));
  }
  EXPECT_EQ(1, g_deleter_calls);

  ResetHookCounters();
  {
    std::unique_ptr<int, FinalDeleter> p(new int(13));
    ASSERT_TRUE(p.get() != 0);
    EXPECT_EQ(13, *p);
    EXPECT_EQ(0, g_deleter_calls);
  }
  EXPECT_EQ(1, g_deleter_calls);

  ResetHookCounters();
  cxx14::unique_ptr<int, FinalDeleter> owned(new int(1));
  cxx14::unique_ptr<int, FinalDeleter> taken(cxx14::move(owned));
  EXPECT_TRUE(owned.get() == 0);
  EXPECT_TRUE(taken.get() != 0);
  EXPECT_EQ(1, *taken);
  taken.reset();
  EXPECT_EQ(1, g_deleter_calls);
}

TEST(SmartPtrCxx14VirtualOverride, BadWeakPtrOverridesAndVirtualDestructor)
{
  static_assert(noexcept(std::declval<TrackedBadWeak&>().what()),
                "override must keep noexcept");
  TrackedBadWeak::alive = 0;
  TrackedBadWeak::dtor_calls = 0;

  cxx14::bad_weak_ptr* base = new TrackedBadWeak();
  EXPECT_EQ(1, TrackedBadWeak::alive);
  EXPECT_EQ(0, TrackedBadWeak::dtor_calls);
  delete base;
  EXPECT_EQ(0, TrackedBadWeak::alive);
  EXPECT_EQ(1, TrackedBadWeak::dtor_calls);

  TrackedBadWeak derived;
  cxx14::bad_weak_ptr& as_base = derived;
  const char* overlapped = as_base.what();
  ASSERT_TRUE(overlapped != 0);
  EXPECT_NE('\0', *overlapped);
  EXPECT_EQ(0, std::strcmp(overlapped, "tracked_bad_weak"));

  bool caught = false;
  try
    {
      throw TrackedBadWeak();
    }
  catch (const std::exception& exception)
    {
      caught = true;
      const char* via_std = exception.what();
      ASSERT_TRUE(via_std != 0);
      EXPECT_NE('\0', *via_std);
    }
  EXPECT_TRUE(caught);

  static_assert(std::has_virtual_destructor<std::bad_weak_ptr>::value,
                "std::bad_weak_ptr has virtual destructor");
  static_assert(std::is_base_of<std::exception, std::bad_weak_ptr>::value,
                "std::bad_weak_ptr derives from std::exception");
  bool std_caught = false;
  try
    {
      throw std::bad_weak_ptr();
    }
  catch (const std::exception& exception)
    {
      std_caught = true;
      ASSERT_TRUE(exception.what() != 0);
      EXPECT_NE('\0', *exception.what());
    }
  EXPECT_TRUE(std_caught);

  TrackedBadWeak slice_source;
  cxx14::bad_weak_ptr sliced(slice_source);
  const char* sliced_what = sliced.what();
  ASSERT_TRUE(sliced_what != 0);
  EXPECT_NE('\0', *sliced_what);
}

TEST(SmartPtrCxx14VirtualOverride, PolymorphicDeleteAndDispatchThroughSmartPointers)
{
  ResetPolyCounters();
  {
    cxx14::shared_ptr<PolyBase> p(new PolyDerived(5, 50));
    ASSERT_TRUE(p.get() != 0);
    EXPECT_EQ(2, p->kind());
    EXPECT_EQ(5, p->base_value());
    EXPECT_EQ(5, p->id);
    EXPECT_EQ(1, g_base_alive);
    EXPECT_EQ(1, g_derived_alive);
    EXPECT_EQ(0, g_derived_dtors);
    p.reset();
    EXPECT_EQ(0, g_base_alive);
    EXPECT_EQ(0, g_derived_alive);
    EXPECT_EQ(1, g_derived_dtors);
  }

  ResetPolyCounters();
  ResetHookCounters();
  {
    cxx14::shared_ptr<PolyDerived> d =
        cxx14::allocate_shared<PolyDerived>(FinalAlloc<PolyDerived>(), 7, 70);
    cxx14::shared_ptr<PolyBase> p(d);
    ASSERT_TRUE(p.get() != 0);
    EXPECT_EQ(2, p->kind());
    EXPECT_EQ(7, p->base_value());
    EXPECT_EQ(2L, p.use_count());
    EXPECT_EQ(1, g_allocs);
  }
  EXPECT_EQ(1, g_deallocs);
  EXPECT_EQ(0, g_base_alive);
  EXPECT_EQ(0, g_derived_alive);
  EXPECT_EQ(1, g_derived_dtors);

  ResetPolyCounters();
  {
    cxx14::unique_ptr<PolyBase> p(new PolyDerived(9, 90));
    ASSERT_TRUE(p.get() != 0);
    EXPECT_EQ(2, p->kind());
    EXPECT_EQ(9, p->base_value());
    EXPECT_EQ(1, g_base_alive);
    EXPECT_EQ(1, g_derived_alive);
    p.reset();
    EXPECT_EQ(0, g_base_alive);
    EXPECT_EQ(0, g_derived_alive);
    EXPECT_EQ(1, g_derived_dtors);
  }

  ResetPolyCounters();
  {
    cxx14::unique_ptr<PolyDerived> d(new PolyDerived(11, 110));
    cxx14::unique_ptr<PolyBase> p(cxx14::move(d));
    EXPECT_TRUE(d.get() == 0);
    ASSERT_TRUE(p.get() != 0);
    EXPECT_EQ(2, p->kind());
    EXPECT_EQ(11, p->base_value());
  }
  EXPECT_EQ(0, g_base_alive);
  EXPECT_EQ(0, g_derived_alive);
  EXPECT_EQ(1, g_derived_dtors);

  ResetPolyCounters();
  {
    cxx14::shared_ptr<PolyDerived> d = cxx14::make_shared<PolyDerived>(13, 130);
    cxx14::shared_ptr<PolyBase> p(d);
    EXPECT_EQ(2, p->kind());
    EXPECT_EQ(13, p->base_value());
    EXPECT_EQ(2L, p.use_count());
  }
  EXPECT_EQ(0, g_base_alive);
  EXPECT_EQ(0, g_derived_alive);
  EXPECT_EQ(1, g_derived_dtors);

  ResetPolyCounters();
  {
    std::shared_ptr<PolyBase> p(new PolyDerived(5, 50));
    EXPECT_EQ(2, p->kind());
    EXPECT_EQ(5, p->base_value());
    EXPECT_EQ(1, g_base_alive);
    EXPECT_EQ(1, g_derived_alive);
  }
  EXPECT_EQ(0, g_base_alive);
  EXPECT_EQ(0, g_derived_alive);
  EXPECT_EQ(1, g_derived_dtors);

  ResetPolyCounters();
  {
    std::shared_ptr<PolyDerived> d =
        std::allocate_shared<PolyDerived>(FinalAlloc<PolyDerived>(), 7, 70);
    std::shared_ptr<PolyBase> p(d);
    EXPECT_EQ(2, p->kind());
    EXPECT_EQ(7, p->base_value());
    EXPECT_EQ(2L, p.use_count());
  }
  EXPECT_EQ(0, g_base_alive);
  EXPECT_EQ(0, g_derived_alive);
  EXPECT_EQ(1, g_derived_dtors);

  ResetPolyCounters();
  {
    std::unique_ptr<PolyDerived> d(new PolyDerived(17, 170));
    std::unique_ptr<PolyBase> p(std::move(d));
    EXPECT_TRUE(d.get() == 0);
    EXPECT_EQ(2, p->kind());
    EXPECT_EQ(17, p->base_value());
  }
  EXPECT_EQ(0, g_base_alive);
  EXPECT_EQ(0, g_derived_alive);
  EXPECT_EQ(1, g_derived_dtors);

  ResetPolyCounters();
  {
    std::shared_ptr<PolyDerived> d = std::make_shared<PolyDerived>(13, 130);
    std::shared_ptr<PolyBase> p(d);
    EXPECT_EQ(2, p->kind());
    EXPECT_EQ(13, p->base_value());
    EXPECT_EQ(2L, p.use_count());
  }
  EXPECT_EQ(0, g_base_alive);
  EXPECT_EQ(0, g_derived_alive);
  EXPECT_EQ(1, g_derived_dtors);

  struct MoreDerived : public PolyDerived
  {
    explicit MoreDerived(int v) : PolyDerived(v, 1) { }
    int kind() const override { return 3; }
  };
  ResetPolyCounters();
  {
    cxx14::shared_ptr<PolyBase> p(new MoreDerived(2));
    EXPECT_EQ(3, p->kind());
    EXPECT_EQ(2, p->base_value());
  }
  EXPECT_EQ(0, g_base_alive);
  EXPECT_EQ(0, g_derived_alive);
  EXPECT_EQ(1, g_derived_dtors);
}

TEST(SmartPtrCxx14VirtualOverride, ExpiredWeakThrowsAsExceptionHierarchy)
{
  cxx14::shared_ptr<PolyBase> owner(new PolyDerived(3, 30));
  cxx14::weak_ptr<PolyBase> weak(owner);
  owner.reset();
  EXPECT_TRUE(weak.expired());

  bool caught_bad_weak = false;
  try
    {
      cxx14::shared_ptr<PolyBase> expired(weak);
      (void)expired;
    }
  catch (const cxx14::bad_weak_ptr& exception)
    {
      caught_bad_weak = true;
      ASSERT_TRUE(exception.what() != 0);
      EXPECT_NE('\0', *exception.what());
    }
  EXPECT_TRUE(caught_bad_weak);

  bool caught_as_std = false;
  try
    {
      cxx14::shared_ptr<PolyBase> expired(weak);
      (void)expired;
    }
  catch (const std::exception& exception)
    {
      caught_as_std = true;
      ASSERT_TRUE(exception.what() != 0);
    }
  EXPECT_TRUE(caught_as_std);

  UnownedEsft unowned(8);
  bool caught_from_this = false;
  try
    {
      cxx14::shared_ptr<UnownedEsft> self = unowned.shared_from_this();
      (void)self;
    }
  catch (const cxx14::bad_weak_ptr&)
    {
      caught_from_this = true;
    }
  EXPECT_TRUE(caught_from_this);

  cxx14::shared_ptr<FinalEsft> owned =
      cxx14::allocate_shared<FinalEsft>(FinalAlloc<FinalEsft>(), 4);
  cxx14::shared_ptr<FinalEsft> self = owned->shared_from_this();
  EXPECT_EQ(owned.get(), self.get());
  EXPECT_EQ(2L, owned.use_count());

  std::shared_ptr<PolyBase> std_owner(new PolyDerived(3, 30));
  std::weak_ptr<PolyBase> std_weak(std_owner);
  std_owner.reset();
  EXPECT_TRUE(std_weak.expired());
  bool std_caught = false;
  try
    {
      std::shared_ptr<PolyBase> expired(std_weak);
      if (expired.get() != 0)
        {
          FAIL() << "std shared_ptr(weak) must throw for expired owner";
        }
    }
  catch (const std::bad_weak_ptr&)
    {
      std_caught = true;
    }
  catch (const std::exception&)
    {
      std_caught = true;
    }
  EXPECT_TRUE(std_caught);
}

}
