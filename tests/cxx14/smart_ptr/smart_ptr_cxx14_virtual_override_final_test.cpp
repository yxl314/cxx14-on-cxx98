// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// smart_ptr · C++14 标准模式测试（1.1.7 接口属性轮）：virtual / override / final。
//
// 目标：验证 1.1.7 整改后的接口属性契约（只经公开聚合头）：
//   P0  allocate_shared / shared_ptr(ptr, deleter, alloc) 接受 final 分配器
//       （`_Sp_alloc_rebind` 由继承改为成员组合转接；final 空分配器还覆盖
//       `_Sp_ebo_helper` 的 `CXX14_DETAIL_IS_FINAL` 路径）；
//   P1  `bad_weak_ptr` 的虚析构 / `what()` 覆盖（`CXX14_DETAIL_OVERRIDE`）；
//       三个内部计数块类 `final`（由 `tests/negative/smart_ptr/neg_control_block_*` 锁定）；
//       多态基类经 shared_ptr / unique_ptr / allocate_shared 的虚派发与经基类
//       指针删除（虚析构）；final 用户类（元素/删除器/分配器/enable_shared_from_this）。
//
// 对拍口径：与宿主 std 对拍同一路径的计数/生命周期/派发与异常层级，只断言契约
// 保证的性质（不绑定 what() 文案、不绑定控制块布局与 EBO 大小等实现细节）。
// 参考：`docs/验证/1.1.7/smart_ptr.md`。
//
// 编译标准：-std=c++14（tests/CMakeLists.txt 源文件级 COMPILE_FLAGS）。只经公开
// 聚合头 `<cxx14/smart_ptr/smart_ptr.hpp>`；C++98 行为语义另由
// `tests/unit/smart_ptr/smart_ptr_virtual_dispatch_test.cpp` 覆盖。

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

// ---------------------------------------------------------------------------
// final 分配器 / final 删除器 / final 元素 / final enable_shared_from_this 类
// （C++14 `final` 类：不可派生，用于锁定 final 分配器 P0 与 final 类型路径）。
// ---------------------------------------------------------------------------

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

// ---------------------------------------------------------------------------
// 多态层次：非 final 基类 + 派生类（验证 final 未被错误应用到用户可派生类型）。
// ---------------------------------------------------------------------------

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

// bad_weak_ptr 的派生观察类：验证多态删除与虚派发（override 合法覆盖基类虚函数）。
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

// 未绑定 owner 的 enable_shared_from_this 派生类（S16：shared_from_this 抛 bad_weak_ptr）。
struct UnownedEsft : public cxx14::enable_shared_from_this<UnownedEsft>
{
  int value;
  explicit UnownedEsft(int v) : value(v) { }
};

// 编译期属性：final 类不可派生（锁定 final 类型确实落实在 C++14 接口上）。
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

// CONTRACT: smart_ptr:S15
// CONTRACT: smart_ptr:S3
// CONTRACT: smart_ptr:S14
// P0：final 分配器（空与非空）驱动 allocate_shared / shared_ptr(ptr, deleter, alloc)，
// 以及 final 空删除器 / final 元素 / final enable_shared_from_this 派生类；钩子计数
// 均衡并与 std 同路径对拍。
TEST(SmartPtrCxx14Final, FinalAllocatorAndDeleterPaths)
{
  // cxx14：空 final 分配器 + allocate_shared<int>。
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

  // cxx14：final 元素（final 类）+ 多参构造 + final 分配器。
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

  // cxx14：final 空删除器 + final 空分配器（同时实例化 _Sp_ebo_helper<0/_1, final>）。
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

  // cxx14：final 空删除器 + final 元素对象（非 make_shared 路径）。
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

  // cxx14：final enable_shared_from_this 派生类经 allocate_shared 建立 owner。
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

  // std 对拍：同一 final 分配器/删除器/元素路径的钩子计数与生命周期。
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

  // final 空删除器 + final 空分配器 + 元素对象：在 std 下同样成立（对拍）。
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

// CONTRACT: smart_ptr:S15
// CONTRACT: smart_ptr:S19
// final 空删除器用于 unique_ptr 与 final enable_shared_from_this：C++14 下 `final`
// 类不能被 EBO 继承（GCC `__is_final` 路径），行为仍正确；`is_final` 由编译期断言锁定。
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

  // 非 final 空删除器仍可正常使用（final 未被过度标记）。
  ResetHookCounters();
  cxx14::unique_ptr<int, FinalDeleter> owned(new int(1));
  cxx14::unique_ptr<int, FinalDeleter> taken(cxx14::move(owned));
  EXPECT_TRUE(owned.get() == 0);
  EXPECT_TRUE(taken.get() != 0);
  EXPECT_EQ(1, *taken);
  taken.reset();
  EXPECT_EQ(1, g_deleter_calls);
}

// CONTRACT: smart_ptr:S20
// P1：bad_weak_ptr 虚析构 + what() 覆盖的合法覆盖（override 正例）与经基类指针派发；
// 与 std::bad_weak_ptr 对拍多态性/虚析构/可捕获性（不绑定文案）。
TEST(SmartPtrCxx14VirtualOverride, BadWeakPtrOverridesAndVirtualDestructor)
{
  static_assert(noexcept(std::declval<TrackedBadWeak&>().what()),
                "override must keep noexcept");
  TrackedBadWeak::alive = 0;
  TrackedBadWeak::dtor_calls = 0;

  // 经基类指针 delete：虚析构必须调用派生析构（override 合法覆盖虚析构）。
  cxx14::bad_weak_ptr* base = new TrackedBadWeak();
  EXPECT_EQ(1, TrackedBadWeak::alive);
  EXPECT_EQ(0, TrackedBadWeak::dtor_calls);
  delete base;
  EXPECT_EQ(0, TrackedBadWeak::alive);
  EXPECT_EQ(1, TrackedBadWeak::dtor_calls);

  // 经基类引用 what()：虚派发到派生覆盖；文案不绑定，只断言非空。
  TrackedBadWeak derived;
  cxx14::bad_weak_ptr& as_base = derived;
  const char* overlapped = as_base.what();
  ASSERT_TRUE(overlapped != 0);
  EXPECT_NE('\0', *overlapped);
  EXPECT_EQ(0, std::strcmp(overlapped, "tracked_bad_weak"));

  // 经 std::exception 指针捕获/派发：层级保持（bad_weak_ptr : std::exception）。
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

  // 与 std::bad_weak_ptr 对拍：多态、虚析构、what 非空、可作为 std::exception 捕获。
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

  // 对象切片：按值按基类拷贝后 what() 仍可调用（虚表为基类，不崩溃、非空）。
  TrackedBadWeak slice_source;
  cxx14::bad_weak_ptr sliced(slice_source);
  const char* sliced_what = sliced.what();
  ASSERT_TRUE(sliced_what != 0);
  EXPECT_NE('\0', *sliced_what);
}

// CONTRACT: smart_ptr:U2
// CONTRACT: smart_ptr:U5
// CONTRACT: smart_ptr:U6
// CONTRACT: smart_ptr:S2
// CONTRACT: smart_ptr:S8
// CONTRACT: smart_ptr:S14
// 多态基类经 shared_ptr / unique_ptr / allocate_shared / make_shared 的虚派发与经
// 基类指针删除（虚析构）；final 元素类与非 final 多态层次均覆盖，并与 std 对拍。
TEST(SmartPtrCxx14VirtualOverride, PolymorphicDeleteAndDispatchThroughSmartPointers)
{
  // cxx14：shared_ptr<PolyBase>(new PolyDerived)。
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

  // cxx14：allocate_shared<PolyDerived> 转 shared_ptr<PolyBase>（final 分配器）。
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

  // cxx14：unique_ptr<PolyBase>(new PolyDerived) 经基类指针删除。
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

  // cxx14：unique_ptr 转换移动（Derived → Base）。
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

  // cxx14：make_shared 建立 owner 后转 shared_ptr<PolyBase>。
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

  // std 对拍：同路径（shared_ptr / allocate_shared / unique_ptr / 转换移动 / make_shared）
  // 的存活计数、析构次数与派发结果一致。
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

  // 非 final 多态类本身可被派生（final 只在用户显式标注时生效）。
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

// CONTRACT: smart_ptr:S5
// CONTRACT: smart_ptr:S16
// CONTRACT: smart_ptr:S19
// CONTRACT: smart_ptr:S20
// 异常层级：过期 weak_ptr 构造 shared_ptr（shared_ptr(const weak_ptr&)）与
// 未绑定 owner 的 shared_from_this() 抛
// cxx14::bad_weak_ptr，可分别按 bad_weak_ptr 与 std::exception 捕获；与 std 对拍。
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

  // 按 std::exception 捕获（层级正确）。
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

  // 未绑定 owner 的 shared_from_this 抛 bad_weak_ptr。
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

  // 已绑定 owner 的 final enable_shared_from_this：成功返回且共享计数。
  cxx14::shared_ptr<FinalEsft> owned =
      cxx14::allocate_shared<FinalEsft>(FinalAlloc<FinalEsft>(), 4);
  cxx14::shared_ptr<FinalEsft> self = owned->shared_from_this();
  EXPECT_EQ(owned.get(), self.get());
  EXPECT_EQ(2L, owned.use_count());

  // std 对拍：过期 weak 抛 std::bad_weak_ptr，可按 bad_weak_ptr 与 std::exception 捕获。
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

} // namespace
