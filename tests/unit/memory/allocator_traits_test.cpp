// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// memory 单元测试：allocator_traits / rebind 载体 / GNU 兼容名（契约 docs/test-contract/memory.md）。
//
// 输入只有契约文档的 A/B 契约行与公开聚合头 <cxx14/memory/memory.hpp>；每个 TEST
// 上方用 `// CONTRACT` 标记（一行一个行号）标明它锁定的契约行。纯 C++98、只用 gtest
// 断言、无平台/编译器/标准分支。
//
// 覆盖行：#11 #12 #13 #14 #15 #16 #17 #19 #20 #21 #22 #23 #24 #25。

#include <gtest/gtest.h>

#include <cxx14/memory/memory.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include <cstddef>
#include <new>

namespace
{
  // 最小分配器：只有 value_type + allocate/deallocate，其余成员全靠 traits 回退。
  template <typename T>
  struct MinimalAlloc
  {
    typedef T value_type;
    T *allocate(std::size_t n)
    {
      return static_cast<T *>(::operator new(n * sizeof(T)));
    }
    void deallocate(T *p, std::size_t) { ::operator delete(p); }
  };

  // 非空分配器：is_empty=false，用于 is_always_equal 的 is_empty 回退分支。
  template <typename T>
  struct NonEmptyAlloc
  {
    typedef T value_type;
    int state;
    NonEmptyAlloc() : state(0) { }
    T *allocate(std::size_t n)
    {
      return static_cast<T *>(::operator new(n * sizeof(T)));
    }
    void deallocate(T *p, std::size_t) { ::operator delete(p); }
  };

  // 花式指针：全成员形态（element_type/difference_type/rebind/pointer_to）。
  template <typename T>
  struct FancyPtr
  {
    typedef T element_type;
    typedef short difference_type;
    T *raw;
    FancyPtr() : raw(0) { }
    explicit FancyPtr(T *p) : raw(p) { }
    template <typename U> struct rebind { typedef FancyPtr<U> other; };
    static FancyPtr pointer_to(T &value) { return FancyPtr(&value); }
  };

  // 花式指针分配器：只声明 pointer，其余指针类型由 traits 经 pointer_traits 派生。
  template <typename T>
  struct FancyAlloc
  {
    typedef T value_type;
    typedef FancyPtr<T> pointer;
    pointer allocate(std::size_t n)
    {
      return pointer(static_cast<T *>(::operator new(n * sizeof(T))));
    }
    void deallocate(pointer p, std::size_t) { ::operator delete(p.raw); }
  };

  // 覆写全部 propagate_on_container_* 的分配器。
  template <typename T>
  struct OverrideAlloc
  {
    typedef T value_type;
    typedef cxx14::true_type propagate_on_container_copy_assignment;
    typedef cxx14::true_type propagate_on_container_move_assignment;
    typedef cxx14::true_type propagate_on_container_swap;
    T *allocate(std::size_t n)
    {
      return static_cast<T *>(::operator new(n * sizeof(T)));
    }
    void deallocate(T *p, std::size_t) { ::operator delete(p); }
  };

  struct Counters
  {
    static int allocates;
    static int deallocates;
    static int hook0;
    static int hook1;
    static int hook2;
    static int hook3;
    static int destroys;
    static int soccc;
  };
  int Counters::allocates = 0;
  int Counters::deallocates = 0;
  int Counters::hook0 = 0;
  int Counters::hook1 = 0;
  int Counters::hook2 = 0;
  int Counters::hook3 = 0;
  int Counters::destroys = 0;
  int Counters::soccc = 0;

  // 带 0~3 元 construct/destroy 钩子的计数分配器（钩子优先路径）。
  template <typename T>
  struct HookingAlloc
  {
    typedef T value_type;
    T *allocate(std::size_t n)
    {
      ++Counters::allocates;
      return static_cast<T *>(::operator new(n * sizeof(T)));
    }
    void deallocate(T *p, std::size_t)
    {
      ++Counters::deallocates;
      ::operator delete(p);
    }
    template <typename U> void construct(U *p)
    {
      ++Counters::hook0;
      ::new(static_cast<void *>(p)) U();
    }
    template <typename U, typename A1> void construct(U *p, const A1 &a1)
    {
      ++Counters::hook1;
      ::new(static_cast<void *>(p)) U(a1);
    }
    template <typename U, typename A1, typename A2>
    void construct(U *p, const A1 &a1, const A2 &a2)
    {
      ++Counters::hook2;
      ::new(static_cast<void *>(p)) U(a1, a2);
    }
    template <typename U, typename A1, typename A2, typename A3>
    void construct(U *p, const A1 &a1, const A2 &a2, const A3 &a3)
    {
      ++Counters::hook3;
      ::new(static_cast<void *>(p)) U(a1, a2, a3);
    }
    template <typename U> void destroy(U *p)
    {
      ++Counters::destroys;
      p->~U();
    }
    HookingAlloc select_on_container_copy_construction() const
    {
      ++Counters::soccc;
      return *this;
    }
  };

  // 钩子本身抛异常的分配器：traits 必须透传构造/析构异常。
  template <typename T>
  struct ThrowingHookAlloc
  {
    typedef T value_type;
    T *allocate(std::size_t n)
    {
      return static_cast<T *>(::operator new(n * sizeof(T)));
    }
    void deallocate(T *p, std::size_t) { ::operator delete(p); }
    template <typename U> void construct(U *) { throw 4; }
    template <typename U> void destroy(U *) { throw 5; }
  };

  // 有状态、无钩子的分配器：select_on_container_copy_construction 回退为副本。
  struct StatefulAlloc
  {
    typedef int value_type;
    int id;
    StatefulAlloc() : id(-1) { }
    explicit StatefulAlloc(int value) : id(value) { }
    int *allocate(std::size_t n)
    {
      return static_cast<int *>(::operator new(n * sizeof(int)));
    }
    void deallocate(int *p, std::size_t) { ::operator delete(p); }
  };

  struct ThrowingSocccAlloc
  {
    typedef int value_type;
    ThrowingSocccAlloc select_on_container_copy_construction() const
    {
      throw 3;
    }
    int *allocate(std::size_t n)
    {
      return static_cast<int *>(::operator new(n * sizeof(int)));
    }
    void deallocate(int *p, std::size_t) { ::operator delete(p); }
  };

  struct MemberMaxSizeAlloc
  {
    typedef int value_type;
    std::size_t max_size() const { return 7; }
    int *allocate(std::size_t n)
    {
      return static_cast<int *>(::operator new(n * sizeof(int)));
    }
    void deallocate(int *p, std::size_t) { ::operator delete(p); }
  };

  // 记录 allocate(n, hint) 两参重载是否被调用、hint 是否原样转发。
  // 计数放函数局部静态对象里（每个实例化唯一）：不用命名空间/类静态可变量，
  // 语义一致且不触发“全局变量只写不读”类告警。
  template <typename T>
  struct HintAlloc
  {
    typedef T value_type;

    struct counters
    {
      int hint_calls;
      const void *last_hint;
      counters() : hint_calls(0), last_hint(0) { }
    };
    static counters &count()
    {
      static counters c;
      return c;
    }
    T *allocate(std::size_t n)
    {
      return static_cast<T *>(::operator new(n * sizeof(T)));
    }
    T *allocate(std::size_t n, const void *hint)
    {
      ++count().hint_calls;
      count().last_hint = hint;
      return static_cast<T *>(::operator new(n * sizeof(T)));
    }
    void deallocate(T *p, std::size_t) { ::operator delete(p); }
  };

  // 0~8 元构造的载体：记录收到的元数与和。
  struct ArgPack
  {
    int arity;
    int sum;
    ArgPack() : arity(0), sum(0) { }
    ArgPack(int a) : arity(1), sum(a) { }
    ArgPack(int a, int b) : arity(2), sum(a + b) { }
    ArgPack(int a, int b, int c) : arity(3), sum(a + b + c) { }
    ArgPack(int a, int b, int c, int d) : arity(4), sum(a + b + c + d) { }
    ArgPack(int a, int b, int c, int d, int e)
      : arity(5), sum(a + b + c + d + e) { }
    ArgPack(int a, int b, int c, int d, int e, int f)
      : arity(6), sum(a + b + c + d + e + f) { }
    ArgPack(int a, int b, int c, int d, int e, int f, int g)
      : arity(7), sum(a + b + c + d + e + f + g) { }
    ArgPack(int a, int b, int c, int d, int e, int f, int g, int h)
      : arity(8), sum(a + b + c + d + e + f + g + h) { }
  };

  // 只接受非 const 左值 / volatile 左值的类型（HUNT-MEMORY-REF-001 语义）。
  struct RefOnly
  {
    int kind;   // 1 = int&，2 = volatile int&
    explicit RefOnly(int &) : kind(1) { }
    explicit RefOnly(volatile int &) : kind(2) { }
  };

  struct ThrowingCtor
  {
    ThrowingCtor() { throw 9; }
  };

  struct Lifetime
  {
    static int constructed;
    static int destroyed;
    Lifetime() { ++constructed; }
    Lifetime(const Lifetime &) { ++constructed; }
    ~Lifetime() { ++destroyed; }
  };
  int Lifetime::constructed = 0;
  int Lifetime::destroyed = 0;

  // 移动载体路径：只提供从 cxx14::tag<T> 构造的入口。
  struct TagMovable
  {
    bool moved;
    TagMovable() : moved(false) { }
    TagMovable(const cxx14::tag<TagMovable> &) : moved(true) { }
  };

  // 嵌套 rebind 的重绑目标（与 Note A 推出的类型不同，用于证明“嵌套优先”）。
  template <typename T>
  struct OtherAlloc
  {
    typedef T value_type;
    T *allocate(std::size_t n)
    {
      return static_cast<T *>(::operator new(n * sizeof(T)));
    }
    void deallocate(T *p, std::size_t) { ::operator delete(p); }
    template <typename U> struct rebind { typedef OtherAlloc<U> other; };
  };

  // 第二模板形参为类型、带嵌套 rebind 的分配器（tracker 风格）。
  template <typename T, typename Tag>
  struct TrackerAlloc
  {
    typedef T value_type;
    template <typename U> struct rebind { typedef OtherAlloc<U> other; };
    T *allocate(std::size_t n)
    {
      return static_cast<T *>(::operator new(n * sizeof(T)));
    }
    void deallocate(T *p, std::size_t) { ::operator delete(p); }
  };

  // 第二模板形参为非类型、带嵌套 rebind 的分配器：Note A 无法处理，只能走嵌套。
  template <typename T, int Bucket>
  struct NonTypeNestedAlloc
  {
    typedef T value_type;
    template <typename U> struct rebind { typedef NonTypeNestedAlloc<U, Bucket> other; };
    T *allocate(std::size_t n)
    {
      return static_cast<T *>(::operator new(n * sizeof(T)));
    }
    void deallocate(T *p, std::size_t) { ::operator delete(p); }
  };

  // 单模板形参、无嵌套 rebind：Note A 兜底。
  template <typename T>
  struct SingleAlloc
  {
    typedef T value_type;
    T *allocate(std::size_t n)
    {
      return static_cast<T *>(::operator new(n * sizeof(T)));
    }
    void deallocate(T *p, std::size_t) { ::operator delete(p); }
  };

  struct DualTag { };

  // 双类型形参、无嵌套 rebind：Note A 兜底（保留其余类型实参）。
  template <typename T, typename A1>
  struct DualAlloc
  {
    typedef T value_type;
    T *allocate(std::size_t n)
    {
      return static_cast<T *>(::operator new(n * sizeof(T)));
    }
    void deallocate(T *p, std::size_t) { ::operator delete(p); }
  };
}

// CONTRACT: memory:11
// CONTRACT: memory:12
// CONTRACT: memory:13
// CONTRACT: memory:14
TEST(MemoryAllocatorTraits, StdAllocatorFullTable)
{
  typedef cxx14::allocator_traits<cxx14::allocator<int> > Traits;
  EXPECT_TRUE((cxx14::is_same<Traits::allocator_type,
                              cxx14::allocator<int> >::value));
  EXPECT_TRUE((cxx14::is_same<Traits::value_type, int>::value));
  EXPECT_TRUE((cxx14::is_same<Traits::pointer, int *>::value));
  EXPECT_TRUE((cxx14::is_same<Traits::const_pointer, const int *>::value));
  EXPECT_TRUE((cxx14::is_same<Traits::void_pointer, void *>::value));
  EXPECT_TRUE((cxx14::is_same<Traits::const_void_pointer, const void *>::value));
  EXPECT_TRUE((cxx14::is_same<Traits::difference_type, std::ptrdiff_t>::value));
  EXPECT_TRUE((cxx14::is_same<Traits::size_type, std::size_t>::value));
}

// CONTRACT: memory:11
// CONTRACT: memory:12
// CONTRACT: memory:13
// CONTRACT: memory:14
// CONTRACT: memory:15
// CONTRACT: memory:16
TEST(MemoryAllocatorTraits, MinimalAllocatorFallbacks)
{
  typedef cxx14::allocator_traits<MinimalAlloc<int> > Traits;
  EXPECT_TRUE((cxx14::is_same<Traits::allocator_type, MinimalAlloc<int> >::value));
  EXPECT_TRUE((cxx14::is_same<Traits::value_type, int>::value));

  // 缺失指针成员：pointer=value_type*，其余经 pointer_traits 派生为裸指针。
  EXPECT_TRUE((cxx14::is_same<Traits::pointer, int *>::value));
  EXPECT_TRUE((cxx14::is_same<Traits::const_pointer, const int *>::value));
  EXPECT_TRUE((cxx14::is_same<Traits::void_pointer, void *>::value));
  EXPECT_TRUE((cxx14::is_same<Traits::const_void_pointer, const void *>::value));

  // 缺失 difference_type：回退 pointer_traits<pointer>::difference_type = ptrdiff_t；
  // 缺失 size_type：回退 make_unsigned<difference_type> = size_t。
  EXPECT_TRUE((cxx14::is_same<Traits::difference_type, std::ptrdiff_t>::value));
  EXPECT_TRUE((cxx14::is_same<Traits::size_type, std::size_t>::value));

  // 缺失 propagate 成员：回退 false_type。
  EXPECT_FALSE(Traits::propagate_on_container_copy_assignment::value);
  EXPECT_FALSE(Traits::propagate_on_container_move_assignment::value);
  EXPECT_FALSE(Traits::propagate_on_container_swap::value);

  // 空最小分配器：is_always_equal 回退 is_empty<A> = true。
  EXPECT_TRUE(Traits::is_always_equal::value);

  // 非空分配器：is_empty=false → is_always_equal=false。
  typedef cxx14::allocator_traits<NonEmptyAlloc<int> > NonEmptyTraits;
  EXPECT_FALSE(NonEmptyTraits::is_always_equal::value);
}

// CONTRACT: memory:12
// CONTRACT: memory:13
// CONTRACT: memory:14
TEST(MemoryAllocatorTraits, FancyPointerFallbackDerivation)
{
  typedef cxx14::allocator_traits<FancyAlloc<int> > Traits;
  EXPECT_TRUE((cxx14::is_same<Traits::pointer, FancyPtr<int> >::value));
  // const_pointer/void_pointer/const_void_pointer 必须经 pointer_traits 派生为
  // 花式指针本身（BUG-MEMORY-002 回归：修前为裸指针）。
  EXPECT_TRUE((cxx14::is_same<Traits::const_pointer, FancyPtr<const int> >::value));
  EXPECT_TRUE((cxx14::is_same<Traits::void_pointer, FancyPtr<void> >::value));
  EXPECT_TRUE((cxx14::is_same<Traits::const_void_pointer,
                              FancyPtr<const void> >::value));

  // difference_type 回退 pointer_traits<pointer>::difference_type = short；
  // size_type 回退 make_unsigned<short> = unsigned short。
  EXPECT_TRUE((cxx14::is_same<Traits::difference_type, short>::value));
  EXPECT_TRUE((cxx14::is_same<Traits::size_type, unsigned short>::value));

  // 花式指针经 traits 分配/释放可用。
  FancyAlloc<int> alloc;
  Traits::pointer p = Traits::allocate(alloc, 2);
  EXPECT_TRUE(p.raw != 0);
  p.raw[0] = 3;
  p.raw[1] = 5;
  EXPECT_EQ(8, p.raw[0] + p.raw[1]);
  Traits::deallocate(alloc, p, 2);
}

// CONTRACT: memory:15
TEST(MemoryAllocatorTraits, PropagateOverrides)
{
  typedef cxx14::allocator_traits<OverrideAlloc<int> > Traits;
  EXPECT_TRUE(Traits::propagate_on_container_copy_assignment::value);
  EXPECT_TRUE(Traits::propagate_on_container_move_assignment::value);
  EXPECT_TRUE(Traits::propagate_on_container_swap::value);

  // 成员存在即透传（true 而非回退 false）。
  EXPECT_TRUE((cxx14::is_same<Traits::propagate_on_container_copy_assignment,
                              cxx14::true_type>::value));
  EXPECT_TRUE((cxx14::is_same<Traits::propagate_on_container_move_assignment,
                              cxx14::true_type>::value));
  EXPECT_TRUE((cxx14::is_same<Traits::propagate_on_container_swap,
                              cxx14::true_type>::value));
}

// CONTRACT: memory:16
TEST(MemoryAllocatorTraits, IsAlwaysEqualFallback)
{
  // 空最小分配器 → true；非空 → false；allocator<T> 有成员 → true。
  EXPECT_TRUE(cxx14::allocator_traits<MinimalAlloc<int> >::is_always_equal::value);
  EXPECT_FALSE(cxx14::allocator_traits<NonEmptyAlloc<int> >::is_always_equal::value);
  EXPECT_TRUE(cxx14::allocator_traits<cxx14::allocator<int> >::is_always_equal::value);

  // 另一个空最小分配器（不同 value_type）同样回退为 true。
  EXPECT_TRUE(cxx14::allocator_traits<MinimalAlloc<char> >::is_always_equal::value);
}

// CONTRACT: memory:17
// CONTRACT: memory:24
TEST(MemoryAllocatorTraits, RebindPrefersNestedMemberTemplate)
{
  // 第二形参为类型 + 嵌套 rebind：必须用嵌套重绑（OtherAlloc），不是 Note A 的
  // TrackerAlloc<U, Tag>。
  typedef cxx14::allocator_traits<TrackerAlloc<int, DualTag> > Traits;
  typedef Traits::rebind_traits<char> Rebound;
  EXPECT_TRUE((cxx14::is_same<Rebound::allocator_type, OtherAlloc<char> >::value));
  EXPECT_TRUE((cxx14::is_same<Rebound::value_type, char>::value));
  EXPECT_FALSE((cxx14::is_same<Rebound::allocator_type,
                               TrackerAlloc<char, DualTag> >::value));

  // 第二形参为非类型：Note A 无法处理，嵌套 rebind 必须可用。
  typedef cxx14::allocator_traits<NonTypeNestedAlloc<int, 3> > NonTypeTraits;
  EXPECT_TRUE((cxx14::is_same<
               NonTypeTraits::rebind_traits<long>::allocator_type,
               NonTypeNestedAlloc<long, 3> >::value));

  // __alloc_rebind 采用同一“嵌套优先”规则（契约 #24）。
  EXPECT_TRUE((cxx14::is_same<
               cxx14::__alloc_rebind<TrackerAlloc<int, DualTag>, char>::type,
               OtherAlloc<char> >::value));
  EXPECT_TRUE((cxx14::is_same<
               cxx14::__alloc_rebind<NonTypeNestedAlloc<int, 3>, long>::type,
               NonTypeNestedAlloc<long, 3> >::value));
}

// CONTRACT: memory:17
// CONTRACT: memory:24
TEST(MemoryAllocatorTraits, RebindNoteAFallback)
{
  // 单模板形参、无嵌套 rebind → Note A 兜底。
  typedef cxx14::allocator_traits<SingleAlloc<int> > SingleTraits;
  EXPECT_TRUE((cxx14::is_same<SingleTraits::rebind_traits<long>::value_type,
                              long>::value));
  EXPECT_TRUE((cxx14::is_same<
               SingleTraits::rebind_traits<long>::allocator_type,
               SingleAlloc<long> >::value));

  // 双类型形参、无嵌套 rebind → Note A 兜底并保留其余类型实参。
  typedef cxx14::allocator_traits<DualAlloc<int, DualTag> > DualTraits;
  EXPECT_TRUE((cxx14::is_same<
               DualTraits::rebind_traits<char>::allocator_type,
               DualAlloc<char, DualTag> >::value));

  // __alloc_rebind 同语义（契约 #24）。
  EXPECT_TRUE((cxx14::is_same<
               cxx14::__alloc_rebind<SingleAlloc<int>, char>::type,
               SingleAlloc<char> >::value));
  EXPECT_TRUE((cxx14::is_same<
               cxx14::__alloc_rebind<DualAlloc<int, DualTag>, char>::type,
               DualAlloc<char, DualTag> >::value));
}

// CONTRACT: memory:17
TEST(MemoryAllocatorTraits, ReboundAllocatorUsable)
{
  // 重绑后的 traits 是完整可用的分配器载体：能分配/构造/析构/释放。
  typedef cxx14::allocator_traits<SingleAlloc<int> > Traits;
  typedef Traits::rebind_traits<long> Rebound;
  typedef Rebound::allocator_type ReboundAlloc;

  ReboundAlloc alloc;
  Rebound::pointer p = Rebound::allocate(alloc, 1);
  ASSERT_TRUE(p != 0);
  Rebound::construct(alloc, p, 123L);
  EXPECT_EQ(123L, *p);
  Rebound::destroy(alloc, p);
  Rebound::deallocate(alloc, p, 1);
}

// CONTRACT: memory:24
// CONTRACT: memory:25
TEST(MemoryAllocatorTraits, PublicRebindAliases)
{
  // __alloc_rebind<A,U>::type 与 rebind_traits<U>::allocator_type 等价。
  EXPECT_TRUE((cxx14::is_same<
               cxx14::__alloc_rebind<cxx14::allocator<int>, char>::type,
               cxx14::allocator<char> >::value));

  // __alloc_traits<A>：容器子集 traits 载体（五件套 + max_size）。
  typedef cxx14::__alloc_traits<cxx14::allocator<int> > SubsetTraits;
  EXPECT_TRUE((cxx14::is_same<SubsetTraits::value_type, int>::value));
  EXPECT_TRUE((cxx14::is_same<SubsetTraits::pointer, int *>::value));
  EXPECT_TRUE((cxx14::is_same<SubsetTraits::const_pointer, const int *>::value));
  EXPECT_TRUE((cxx14::is_same<SubsetTraits::void_pointer, void *>::value));
  EXPECT_TRUE((cxx14::is_same<SubsetTraits::const_void_pointer,
                              const void *>::value));
  EXPECT_TRUE((cxx14::is_same<SubsetTraits::difference_type,
                              std::ptrdiff_t>::value));
  EXPECT_TRUE((cxx14::is_same<SubsetTraits::size_type, std::size_t>::value));
  cxx14::allocator<int> alloc;
  EXPECT_EQ(alloc.max_size(), SubsetTraits::max_size(alloc));

  // 与 allocator_traits 不是同一实体（P18 历史决策，契约 #25）。
  EXPECT_FALSE((cxx14::is_same<SubsetTraits,
                               cxx14::allocator_traits<cxx14::allocator<int> > >::value));

  // __alloc_rebind_traits<A,U>：重绑后的子集 traits 载体。
  typedef cxx14::__alloc_rebind_traits<cxx14::allocator<int>, char> ReboundTraits;
  EXPECT_TRUE((cxx14::is_same<ReboundTraits::value_type, char>::value));
  EXPECT_TRUE((cxx14::is_same<ReboundTraits::allocator_type,
                              cxx14::allocator<char> >::value));
}

// CONTRACT: memory:19
TEST(MemoryAllocatorTraits, AllocateDeallocateForwarding)
{
  Counters::allocates = 0;
  Counters::deallocates = 0;
  typedef cxx14::allocator_traits<HookingAlloc<int> > Traits;
  HookingAlloc<int> alloc;
  Traits::pointer p = Traits::allocate(alloc, 3);
  ASSERT_TRUE(p != 0);
  EXPECT_EQ(1, Counters::allocates);
  Traits::deallocate(alloc, p, 3);
  EXPECT_EQ(1, Counters::deallocates);

  // allocator<int> 的 traits 转发也正常（无计数，行为可观察）。
  typedef cxx14::allocator_traits<cxx14::allocator<int> > StdTraits;
  cxx14::allocator<int> std_alloc;
  StdTraits::pointer q = StdTraits::allocate(std_alloc, 2);
  ASSERT_TRUE(q != 0);
  q[0] = 4;
  EXPECT_EQ(4, q[0]);
  StdTraits::deallocate(std_alloc, q, 2);
}

// CONTRACT: memory:20
TEST(MemoryAllocatorTraits, AllocateForwardsHintWhenSupported)
{
  typedef cxx14::allocator_traits<HintAlloc<int> > Traits;
  HintAlloc<int> alloc;
  HintAlloc<int>::count().hint_calls = 0;
  HintAlloc<int>::count().last_hint = 0;

  const int marker = 0;
  const void *hint = &marker;
  Traits::pointer p = Traits::allocate(alloc, 2, hint);
  ASSERT_TRUE(p != 0);
  EXPECT_EQ(1, HintAlloc<int>::count().hint_calls);
  EXPECT_EQ(hint, HintAlloc<int>::count().last_hint);   // hint 原样转发
  Traits::deallocate(alloc, p, 2);

  // 无 hint 的两参调用仍走单参 allocate，不增加 hint 计数。
  Traits::pointer q = Traits::allocate(alloc, 1);
  ASSERT_TRUE(q != 0);
  EXPECT_EQ(1, HintAlloc<int>::count().hint_calls);
  Traits::deallocate(alloc, q, 1);
}

// CONTRACT: memory:20
TEST(MemoryAllocatorTraits, AllocateFallsBackWhenNoHintOverload)
{
  // MinimalAlloc 只有 allocate(n)：allocate(a,n,hint) 必须回退为 allocate(n)。
  typedef cxx14::allocator_traits<MinimalAlloc<int> > Traits;
  MinimalAlloc<int> alloc;
  const int marker = 0;
  Traits::pointer p = Traits::allocate(alloc, 3, &marker);
  ASSERT_TRUE(p != 0);
  p[0] = 1;
  p[1] = 2;
  p[2] = 3;
  EXPECT_EQ(6, p[0] + p[1] + p[2]);
  Traits::deallocate(alloc, p, 3);

  // 无两参重载的计数分配器：回退路径只调用一次 allocate(n)。
  Counters::allocates = 0;
  Counters::deallocates = 0;
  typedef cxx14::allocator_traits<HookingAlloc<int> > HookingTraits;
  HookingAlloc<int> hooking_alloc;
  HookingTraits::pointer q = HookingTraits::allocate(hooking_alloc, 1, &marker);
  ASSERT_TRUE(q != 0);
  EXPECT_EQ(1, Counters::allocates);
  HookingTraits::deallocate(hooking_alloc, q, 1);
  EXPECT_EQ(1, Counters::deallocates);
}

// CONTRACT: memory:21
TEST(MemoryAllocatorTraits, ConstructDestroyWithoutHooks)
{
  // 无 construct/destroy 钩子：回退 placement new / 显式析构，0~8 元都要支持。
  typedef cxx14::allocator_traits<MinimalAlloc<ArgPack> > Traits;
  MinimalAlloc<ArgPack> alloc;
  ArgPack *p = Traits::allocate(alloc, 1);
  ASSERT_TRUE(p != 0);

  Traits::construct(alloc, p);
  EXPECT_EQ(0, p->arity);
  EXPECT_EQ(0, p->sum);
  Traits::destroy(alloc, p);

  Traits::construct(alloc, p, 1);
  EXPECT_EQ(1, p->arity);
  EXPECT_EQ(1, p->sum);
  Traits::destroy(alloc, p);

  Traits::construct(alloc, p, 1, 2);
  EXPECT_EQ(2, p->arity);
  EXPECT_EQ(3, p->sum);
  Traits::destroy(alloc, p);

  Traits::construct(alloc, p, 1, 2, 3);
  EXPECT_EQ(3, p->arity);
  EXPECT_EQ(6, p->sum);
  Traits::destroy(alloc, p);

  Traits::construct(alloc, p, 1, 2, 3, 4);
  EXPECT_EQ(4, p->arity);
  EXPECT_EQ(10, p->sum);
  Traits::destroy(alloc, p);

  Traits::construct(alloc, p, 1, 2, 3, 4, 5);
  EXPECT_EQ(5, p->arity);
  EXPECT_EQ(15, p->sum);
  Traits::destroy(alloc, p);

  Traits::construct(alloc, p, 1, 2, 3, 4, 5, 6);
  EXPECT_EQ(6, p->arity);
  EXPECT_EQ(21, p->sum);
  Traits::destroy(alloc, p);

  Traits::construct(alloc, p, 1, 2, 3, 4, 5, 6, 7);
  EXPECT_EQ(7, p->arity);
  EXPECT_EQ(28, p->sum);
  Traits::destroy(alloc, p);

  Traits::construct(alloc, p, 1, 2, 3, 4, 5, 6, 7, 8);
  EXPECT_EQ(8, p->arity);
  EXPECT_EQ(36, p->sum);
  Traits::destroy(alloc, p);

  Traits::deallocate(alloc, p, 1);

  // 1 元参数保非 const 左值引用（T(int&) / T(volatile int&) 可构造）。
  typedef cxx14::allocator_traits<MinimalAlloc<RefOnly> > RefTraits;
  MinimalAlloc<RefOnly> ref_alloc;
  RefOnly *rp = RefTraits::allocate(ref_alloc, 1);
  int plain = 1;
  RefTraits::construct(ref_alloc, rp, plain);
  EXPECT_EQ(1, rp->kind);
  RefTraits::destroy(ref_alloc, rp);
  volatile int vol = 2;
  RefTraits::construct(ref_alloc, rp, vol);
  EXPECT_EQ(2, rp->kind);
  RefTraits::destroy(ref_alloc, rp);
  RefTraits::deallocate(ref_alloc, rp, 1);

  // 无钩子回退路径的析构计数与 construct 异常透传。
  Lifetime::constructed = 0;
  Lifetime::destroyed = 0;
  typedef cxx14::allocator_traits<MinimalAlloc<Lifetime> > LifeTraits;
  MinimalAlloc<Lifetime> life_alloc;
  Lifetime *lp = LifeTraits::allocate(life_alloc, 2);
  LifeTraits::construct(life_alloc, lp);
  LifeTraits::construct(life_alloc, lp + 1);
  EXPECT_EQ(2, Lifetime::constructed);
  LifeTraits::destroy(life_alloc, lp);
  LifeTraits::destroy(life_alloc, lp + 1);
  EXPECT_EQ(2, Lifetime::destroyed);
  LifeTraits::deallocate(life_alloc, lp, 2);

  typedef cxx14::allocator_traits<MinimalAlloc<ThrowingCtor> > ThrowTraits;
  MinimalAlloc<ThrowingCtor> throw_alloc;
  ThrowingCtor *tp = ThrowTraits::allocate(throw_alloc, 1);
  EXPECT_THROW(ThrowTraits::construct(throw_alloc, tp), int);
  ThrowTraits::deallocate(throw_alloc, tp, 1);
}

// CONTRACT: memory:21
TEST(MemoryAllocatorTraits, ConstructDestroyHooksPreferred)
{
  // 分配器提供钩子时优先调用钩子（0/1/2/3 元实测），而不是 placement new。
  typedef cxx14::allocator_traits<HookingAlloc<ArgPack> > Traits;
  HookingAlloc<ArgPack> alloc;
  ArgPack *p = Traits::allocate(alloc, 1);
  ASSERT_TRUE(p != 0);

  Counters::hook0 = 0;
  Counters::hook1 = 0;
  Counters::hook2 = 0;
  Counters::hook3 = 0;
  Counters::destroys = 0;

  Traits::construct(alloc, p);
  EXPECT_EQ(1, Counters::hook0);
  EXPECT_EQ(0, p->arity);

  Traits::construct(alloc, p, 7);
  EXPECT_EQ(1, Counters::hook1);
  EXPECT_EQ(1, p->arity);
  EXPECT_EQ(7, p->sum);

  Traits::construct(alloc, p, 7, 8);
  EXPECT_EQ(1, Counters::hook2);
  EXPECT_EQ(2, p->arity);
  EXPECT_EQ(15, p->sum);

  Traits::construct(alloc, p, 7, 8, 9);
  EXPECT_EQ(1, Counters::hook3);
  EXPECT_EQ(3, p->arity);
  EXPECT_EQ(24, p->sum);

  // 4 元没有对应钩子 → 回退 placement new（钩子计数不变）。
  Traits::construct(alloc, p, 1, 2, 3, 4);
  EXPECT_EQ(1, Counters::hook3);
  EXPECT_EQ(4, p->arity);
  EXPECT_EQ(10, p->sum);

  Traits::destroy(alloc, p);
  Traits::destroy(alloc, p);
  Traits::destroy(alloc, p);
  Traits::destroy(alloc, p);
  Traits::destroy(alloc, p);
  EXPECT_EQ(5, Counters::destroys);

  Traits::deallocate(alloc, p, 1);

  // 钩子抛出的构造/析构异常必须原样透传（不吞异常、不转换类型）。
  typedef cxx14::allocator_traits<ThrowingHookAlloc<int> > ThrowingTraits;
  ThrowingHookAlloc<int> throwing_alloc;
  int *throwing_p = ThrowingTraits::allocate(throwing_alloc, 1);
  EXPECT_THROW(ThrowingTraits::construct(throwing_alloc, throwing_p), int);
  EXPECT_THROW(ThrowingTraits::destroy(throwing_alloc, throwing_p), int);
  ThrowingTraits::deallocate(throwing_alloc, throwing_p, 1);
}

// CONTRACT: memory:21
TEST(MemoryAllocatorTraits, ConstructWithMoveTagCarrier)
{
  // cxx14::tag<T> 移动载体路径：traits::construct(a,p,tag) 必须把 tag 传给 T 的
  // tag 构造入口（C++98 的移动载体）。
  typedef cxx14::allocator_traits<MinimalAlloc<TagMovable> > Traits;
  MinimalAlloc<TagMovable> alloc;
  TagMovable *p = Traits::allocate(alloc, 1);
  ASSERT_TRUE(p != 0);

  TagMovable source;
  EXPECT_FALSE(source.moved);
  Traits::construct(alloc, p, cxx14::move(source));
  EXPECT_TRUE(p->moved);
  Traits::destroy(alloc, p);
  Traits::deallocate(alloc, p, 1);
}

// CONTRACT: memory:22
TEST(MemoryAllocatorTraits, MaxSizeMemberAndFallback)
{
  // 有成员用成员。
  cxx14::allocator_traits<MemberMaxSizeAlloc>::allocator_type member_alloc;
  EXPECT_EQ(static_cast<std::size_t>(7),
            cxx14::allocator_traits<MemberMaxSizeAlloc>::max_size(member_alloc));

  // allocator<T> 的 max_size 成员透传。
  cxx14::allocator<int> std_alloc;
  EXPECT_EQ(std_alloc.max_size(),
            cxx14::allocator_traits<cxx14::allocator<int> >::max_size(std_alloc));

  // 缺失 max_size：回退 numeric_limits<size_type>::max() / sizeof(value_type)。
  MinimalAlloc<int> minimal_alloc;
  EXPECT_EQ(static_cast<std::size_t>(-1) / sizeof(int),
            cxx14::allocator_traits<MinimalAlloc<int> >::max_size(minimal_alloc));
  MinimalAlloc<char> char_alloc;
  EXPECT_EQ(static_cast<std::size_t>(-1) / sizeof(char),
            cxx14::allocator_traits<MinimalAlloc<char> >::max_size(char_alloc));
}

// CONTRACT: memory:23
TEST(MemoryAllocatorTraits, SelectOnContainerCopyConstruction)
{
  // 无钩子：返回副本（有状态分配器的状态一致）。
  StatefulAlloc alloc(42);
  StatefulAlloc copy =
    cxx14::allocator_traits<StatefulAlloc>::select_on_container_copy_construction(
      alloc);
  EXPECT_EQ(42, copy.id);

  // 有钩子：调用钩子（计数）。
  typedef cxx14::allocator_traits<HookingAlloc<int> > HookTraits;
  HookingAlloc<int> hook_alloc;
  Counters::soccc = 0;
  HookTraits::allocator_type selected =
    HookTraits::select_on_container_copy_construction(hook_alloc);
  EXPECT_EQ(1, Counters::soccc);
  (void)selected;

  // 钩子异常必须透传。
  ThrowingSocccAlloc throwing_alloc;
  EXPECT_THROW(
    cxx14::allocator_traits<ThrowingSocccAlloc>::
      select_on_container_copy_construction(throwing_alloc),
    int);
}
