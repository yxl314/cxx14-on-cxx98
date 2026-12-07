// memory 模块：allocator_traits 完整公开契约
// （[allocator.traits] 20.6.8 / N4140 20.6.8.1-2、[allocator.requirements]
//   Table 28 Note A；参考 GCC 6.4 bits/alloc_traits.h C++14 分支）。
//
// 覆盖的历史缺陷回归：
//   * BUG-MEMORY-002：pointer/const_pointer/void_pointer/const_void_pointer/
//     difference_type/size_type 的回退推导链（pointer_traits + make_unsigned）。
//   * BUG-MEMORY-003：allocate(a,n,hint) 必须优先转发良构的两参重载。
//   * BUG-MEMORY-004：无 max_size() 成员时的 numeric_limits 回退。
//   * BUG-MEMORY-005：allocator 的 pocma/is_always_equal（另见 allocator_test）。
//   * BUG-MEMORY-006 + 19cebd8 回归：__alloc_rebind 的 Note A 兜底与嵌套
//     rebind 探测（含“第二模板形参非类型”的 allocator；旧探测恒 false 时
//     会错误走 Note A 并硬错）。
//   * LWG2070：construct/destroy 优先调用分配器成员钩子，缺失才回退。
#include <cxx14/memory/memory.hpp>

#include <gtest/gtest.h>

#include <cstddef>
#include <limits>
#include <new>

#if defined(_MSC_VER)
# define MEM_TEST_ALIGNOF(t) __alignof(t)
#else
# define MEM_TEST_ALIGNOF(t) __alignof__(t)
#endif

namespace
{

typedef cxx14::true_type  ToTrue;
typedef cxx14::false_type ToFalse;

// ---------------------------------------------------------------------------
// 测试分配器族
// ---------------------------------------------------------------------------

// 最小 C++14 分配器：只有 value_type + allocate/deallocate（max_size、
// rebind、construct/destroy、传播 typedef 全缺 → 全部走 traits 默认/回退）。
template <typename T>
struct MinimalAlloc
{
  typedef T value_type;
  MinimalAlloc() {}
  T *allocate(std::size_t n)
  {
    return static_cast<T *>(::operator new(n * sizeof(T)));
  }
  void deallocate(T *p, std::size_t) { ::operator delete(p); }
};

// 无 rebind 的双类型形参类模板：Note A 兜底应得 TaggedAlloc<U, Tag>。
template <typename T, typename Tag>
struct TaggedAlloc
{
  typedef T value_type;
  TaggedAlloc() {}
  T *allocate(std::size_t n)
  {
    return static_cast<T *>(::operator new(n * sizeof(T)));
  }
  void deallocate(T *p, std::size_t) { ::operator delete(p); }
  std::size_t max_size() const { return 9; }
};

// GCC testsuite 风格 tracker：第二模板形参是类型（默认 MinimalAlloc<T>）；
// 嵌套 rebind 必须把 Under 一起 rebind（若探测恒 false 走 Note A，会得到
// TrackerAlloc<U, MinimalAlloc<T> > —— 类型错误，这是 P0 回归的观测点）。
template <typename T, typename Under = MinimalAlloc<T> >
struct TrackerAlloc
{
  typedef T value_type;
  typedef TrackerAlloc<T, Under> self_type;
  template <typename U>
  struct rebind
  {
    typedef TrackerAlloc<U, MinimalAlloc<U> > other;
  };
  TrackerAlloc() {}
  T *allocate(std::size_t n)
  {
    return static_cast<T *>(::operator new(n * sizeof(T)));
  }
  void deallocate(T *p, std::size_t) { ::operator delete(p); }
  std::size_t max_size() const { return 13; }
};

// 第二模板形参是非类型的 allocator：C++98/Note A 的模板模板偏特化无法匹配
// 非类型实参，因此**只能**依赖嵌套 rebind 探测（旧 __has_rebind 恒 false 时
// rebind_traits 直接硬错 —— 19cebd8 修复回归的直接复现面）。
template <typename T, int Bucket>
struct NonTypeRebindAlloc
{
  typedef T value_type;
  template <typename U>
  struct rebind
  {
    typedef NonTypeRebindAlloc<U, Bucket> other;
  };
  NonTypeRebindAlloc() {}
  T *allocate(std::size_t n)
  {
    return static_cast<T *>(::operator new(n * sizeof(T)));
  }
  void deallocate(T *p, std::size_t) { ::operator delete(p); }
  std::size_t max_size() const { return 15; }
};

// 花式指针：只给 pointer（allocator_traits 其余回退必须经 pointer_traits 派生）
struct FancyPtr2
{
  typedef int element_type;
  typedef short difference_type;
  int *raw;
  template <typename U>
  struct rebind
  {
    typedef FancyPtr2 other;
  };
  static FancyPtr2 pointer_to(element_type &r)
  {
    FancyPtr2 p;
    p.raw = &r;
    return p;
  }
};

template <typename T>
struct FancyAllocT
{
  typedef T value_type;
  typedef FancyPtr2 pointer;
  FancyAllocT() {}
  FancyPtr2 allocate(std::size_t n)
  {
    FancyPtr2 p;
    p.raw = static_cast<int *>(::operator new(n * sizeof(T)));
    return p;
  }
  void deallocate(FancyPtr2 p, std::size_t) { ::operator delete(p.raw); }
  std::size_t max_size() const { return 17; }
};

// 只给 difference_type（无 size_type/pointer）：size_type 必须 make_unsigned
template <typename T>
struct DiffOnlyAlloc
{
  typedef T value_type;
  typedef short difference_type;
  DiffOnlyAlloc() {}
  T *allocate(std::size_t n)
  {
    return static_cast<T *>(::operator new(n * sizeof(T)));
  }
  void deallocate(T *p, std::size_t) { ::operator delete(p); }
  std::size_t max_size() const { return 19; }
};

// 计数状态（跨用例 reset）
struct Counts
{
  static int allocate_plain;
  static int allocate_hint;
  static int hint_matches;
  static void reset()
  {
    allocate_plain = 0;
    allocate_hint = 0;
    hint_matches = 0;
  }
};
int Counts::allocate_plain = 0;
int Counts::allocate_hint = 0;
int Counts::hint_matches = 0;

// 同时提供 allocate(n) 与 allocate(n,hint) 的分配器（BUG-MEMORY-003 观测点）
struct HintAlloc
{
  typedef int value_type;
  int *allocate(std::size_t n)
  {
    ++Counts::allocate_plain;
    return static_cast<int *>(::operator new(n * sizeof(int)));
  }
  int *allocate(std::size_t n, const void *hint)
  {
    ++Counts::allocate_hint;
    if (hint != 0)
      ++Counts::hint_matches;
    return static_cast<int *>(::operator new(n * sizeof(int)));
  }
  void deallocate(int *p, std::size_t) { ::operator delete(p); }
  std::size_t max_size() const { return 23; }
};

// 只有单参 allocate 的分配器：hint 重载必须回退单参
struct NoHintAlloc
{
  typedef int value_type;
  int *allocate(std::size_t n)
  {
    ++Counts::allocate_plain;
    return static_cast<int *>(::operator new(n * sizeof(int)));
  }
  void deallocate(int *p, std::size_t) { ::operator delete(p); }
  std::size_t max_size() const { return 29; }
};

// 无 max_size() 成员（BUG-MEMORY-004 观测点）
struct NoMaxAlloc
{
  typedef int value_type;
  int *allocate(std::size_t n)
  {
    return static_cast<int *>(::operator new(n * sizeof(int)));
  }
  void deallocate(int *p, std::size_t) { ::operator delete(p); }
};

// LWG2070 钩子计数
struct HookCounts
{
  static int construct0;
  static int construct1;
  static int construct2;
  static int construct3;
  static int destroy;
  static void reset()
  {
    construct0 = construct1 = construct2 = construct3 = destroy = 0;
  }
};
int HookCounts::construct0 = 0;
int HookCounts::construct1 = 0;
int HookCounts::construct2 = 0;
int HookCounts::construct3 = 0;
int HookCounts::destroy = 0;

struct HookAlloc
{
  typedef int value_type;
  int *allocate(std::size_t n)
  {
    return static_cast<int *>(::operator new(n * sizeof(int)));
  }
  void deallocate(int *p, std::size_t) { ::operator delete(p); }
  std::size_t max_size() const { return 31; }

  template <typename U>
  void construct(U *p)
  {
    ++HookCounts::construct0;
    ::new (static_cast<void *>(p)) U();
  }
  template <typename U, typename A1>
  void construct(U *p, const A1 &a1)
  {
    ++HookCounts::construct1;
    ::new (static_cast<void *>(p)) U(a1);
  }
  template <typename U, typename A1, typename A2>
  void construct(U *p, const A1 &a1, const A2 &a2)
  {
    ++HookCounts::construct2;
    ::new (static_cast<void *>(p)) U(a1, a2);
  }
  template <typename U, typename A1, typename A2, typename A3>
  void construct(U *p, const A1 &a1, const A2 &a2, const A3 &a3)
  {
    ++HookCounts::construct3;
    ::new (static_cast<void *>(p)) U(a1, a2, a3);
  }
  template <typename U>
  void destroy(U *p)
  {
    ++HookCounts::destroy;
    p->~U();
  }
};

struct SocccAlloc
{
  typedef int value_type;
  int id;
  SocccAlloc() : id(0) {}
  explicit SocccAlloc(int i) : id(i) {}
  int *allocate(std::size_t n)
  {
    return static_cast<int *>(::operator new(n * sizeof(int)));
  }
  void deallocate(int *p, std::size_t) { ::operator delete(p); }
  std::size_t max_size() const { return 37; }
  SocccAlloc select_on_container_copy_construction() const
  {
    return SocccAlloc(id + 1);
  }
};

struct PlainSocccAlloc
{
  typedef int value_type;
  int id;
  PlainSocccAlloc() : id(5) {}
  int *allocate(std::size_t n)
  {
    return static_cast<int *>(::operator new(n * sizeof(int)));
  }
  void deallocate(int *p, std::size_t) { ::operator delete(p); }
  std::size_t max_size() const { return 41; }
};

// 传播 typedef 全真 + is_always_equal 显式 false
struct PropAlloc
{
  typedef int value_type;
  typedef ToTrue propagate_on_container_copy_assignment;
  typedef ToTrue propagate_on_container_move_assignment;
  typedef ToTrue propagate_on_container_swap;
  typedef ToFalse is_always_equal;
  int *allocate(std::size_t n)
  {
    return static_cast<int *>(::operator new(n * sizeof(int)));
  }
  void deallocate(int *p, std::size_t) { ::operator delete(p); }
  std::size_t max_size() const { return 43; }
};

// 非空且无 is_always_equal 成员：回退 is_empty<Alloc> = false
struct NonEmptyAlloc
{
  typedef int value_type;
  int state;
  NonEmptyAlloc() : state(0) {}
  int *allocate(std::size_t n)
  {
    return static_cast<int *>(::operator new(n * sizeof(int)));
  }
  void deallocate(int *p, std::size_t) { ::operator delete(p); }
  std::size_t max_size() const { return 47; }
};

// 0~3 参构造 + tag 移动构造
struct TwoArg
{
  int a;
  int b;
  TwoArg(const int &x, const int &y) : a(x), b(y) {}
};

struct ThreeArg
{
  int sum;
  ThreeArg(const int &a, const int &b, const int &c) : sum(a + b + c) {}
};

struct MoveOnly
{
  int value;
  MoveOnly() : value(0) {}
  explicit MoveOnly(int v) : value(v) {}
  MoveOnly(const cxx14::tag<MoveOnly> &from) : value(from.get().value) {}
  MoveOnly &operator=(const cxx14::tag<MoveOnly> &from)
  {
    value = from.get().value;
    return *this;
  }

private:
  MoveOnly(const MoveOnly &);
  MoveOnly &operator=(const MoveOnly &);
};

// ---------------------------------------------------------------------------
// 1. 标准 allocator 的 traits 全表
// ---------------------------------------------------------------------------
TEST(MemoryAllocatorTraits, StdAllocatorFullTable)
{
  typedef cxx14::allocator_traits<cxx14::allocator<int> > T;
  EXPECT_TRUE((cxx14::is_same<T::allocator_type, cxx14::allocator<int> >::value));
  EXPECT_TRUE((cxx14::is_same<T::value_type, int>::value));
  EXPECT_TRUE((cxx14::is_same<T::pointer, int *>::value));
  EXPECT_TRUE((cxx14::is_same<T::const_pointer, const int *>::value));
  EXPECT_TRUE((cxx14::is_same<T::void_pointer, void *>::value));
  EXPECT_TRUE((cxx14::is_same<T::const_void_pointer, const void *>::value));
  EXPECT_TRUE((cxx14::is_same<T::difference_type, std::ptrdiff_t>::value));
  EXPECT_TRUE((cxx14::is_same<T::size_type, std::size_t>::value));
  EXPECT_FALSE(T::propagate_on_container_copy_assignment::value);
  EXPECT_TRUE(T::propagate_on_container_move_assignment::value);
  EXPECT_FALSE(T::propagate_on_container_swap::value);
  EXPECT_TRUE(T::is_always_equal::value);

  // rebind_traits（C++98 载体：嵌套类继承，成员等价可用）
  typedef T::rebind_traits<char> TR;
  EXPECT_TRUE((cxx14::is_same<TR::value_type, char>::value));
  EXPECT_TRUE((cxx14::is_same<TR::pointer, char *>::value));
  EXPECT_TRUE((cxx14::is_same<TR::allocator_type,
                              cxx14::allocator<char> >::value));

  // rebind 链（逐级别名，避免 C++98 解析歧义）
  typedef cxx14::allocator_traits<cxx14::allocator<int> >::rebind_traits<char>
      TR1;
  /* TR1 是 rebind 链的中间产物（下一条注释说明注入类名限制），显式使用防
     -Wunused-local-typedefs。 */
  EXPECT_TRUE(sizeof(TR1) > 0);
  // rebind_traits 是嵌套类模板：经由其基类 allocator_traits<allocator<char>>
  // 再取一次 rebind_traits（TR1 自身名是注入类名，不能直接当模板名）。
  typedef cxx14::allocator_traits<cxx14::allocator<char> >::rebind_traits<long>
      TR2;
  EXPECT_TRUE((cxx14::is_same<TR2::value_type, long>::value));
}

TEST(MemoryAllocatorTraits, AllocatorVoidTraits)
{
  typedef cxx14::allocator_traits<cxx14::allocator<void> > T;
  EXPECT_TRUE((cxx14::is_same<T::value_type, void>::value));
  EXPECT_TRUE((cxx14::is_same<T::pointer, void *>::value));
  EXPECT_TRUE((cxx14::is_same<T::const_pointer, const void *>::value));
  EXPECT_TRUE(T::propagate_on_container_move_assignment::value);
  EXPECT_TRUE(T::is_always_equal::value);
  EXPECT_TRUE((cxx14::is_same<T::rebind_traits<int>::allocator_type,
                              cxx14::allocator<int> >::value));
}

// ---------------------------------------------------------------------------
// 2. 最小分配器的回退（BUG-MEMORY-002 的核心）
// ---------------------------------------------------------------------------
TEST(MemoryAllocatorTraits, MinimalAllocatorFallbacks)
{
  typedef cxx14::allocator_traits<MinimalAlloc<int> > T;
  EXPECT_TRUE((cxx14::is_same<T::pointer, int *>::value));
  EXPECT_TRUE((cxx14::is_same<T::const_pointer, const int *>::value));
  EXPECT_TRUE((cxx14::is_same<T::void_pointer, void *>::value));
  EXPECT_TRUE((cxx14::is_same<T::const_void_pointer, const void *>::value));
  EXPECT_TRUE((cxx14::is_same<T::difference_type, std::ptrdiff_t>::value));
  EXPECT_TRUE((cxx14::is_same<T::size_type, std::size_t>::value));
  EXPECT_FALSE(T::propagate_on_container_copy_assignment::value);
  EXPECT_FALSE(T::propagate_on_container_move_assignment::value);
  EXPECT_FALSE(T::propagate_on_container_swap::value);
  EXPECT_TRUE(T::is_always_equal::value); // 空分配器回退 is_empty=true

  // BUG-MEMORY-004：无 max_size() 成员 → numeric_limits<size_type>::max()/sizeof(T)
  EXPECT_TRUE(T::max_size(MinimalAlloc<int>())
              == (std::numeric_limits<std::size_t>::max)() / sizeof(int));
}

TEST(MemoryAllocatorTraits, FancyPointerFallbackDerivation)
{
  // BUG-MEMORY-002 回归：只给 pointer 的分配器，其余必须经 pointer_traits 派生。
  typedef cxx14::allocator_traits<FancyAllocT<int> > T;
  EXPECT_TRUE((cxx14::is_same<T::pointer, FancyPtr2>::value));
  EXPECT_TRUE((cxx14::is_same<T::const_pointer, FancyPtr2>::value));
  EXPECT_TRUE((cxx14::is_same<T::void_pointer, FancyPtr2>::value));
  EXPECT_TRUE((cxx14::is_same<T::const_void_pointer, FancyPtr2>::value));
  EXPECT_TRUE((cxx14::is_same<T::difference_type, short>::value));
  EXPECT_TRUE((cxx14::is_same<T::size_type, unsigned short>::value));

  // 只给 difference_type：size_type = make_unsigned<difference_type>
  typedef cxx14::allocator_traits<DiffOnlyAlloc<int> > D;
  EXPECT_TRUE((cxx14::is_same<D::difference_type, short>::value));
  EXPECT_TRUE((cxx14::is_same<D::size_type, unsigned short>::value));
  EXPECT_TRUE((cxx14::is_same<D::const_pointer, const int *>::value));
}

// ---------------------------------------------------------------------------
// 3. allocate/deallocate/hint 转发（BUG-MEMORY-003）
// ---------------------------------------------------------------------------
TEST(MemoryAllocatorTraits, AllocateDeallocateForwarding)
{
  typedef cxx14::allocator_traits<MinimalAlloc<int> > T;
  MinimalAlloc<int> a;
  int *p = T::allocate(a, 2);
  ASSERT_TRUE(p != 0);
  p[0] = 1;
  p[1] = 2;
  EXPECT_TRUE(p[0] + p[1] == 3);
  T::deallocate(a, p, 2);
}

TEST(MemoryAllocatorTraits, AllocateForwardsHintWhenSupported)
{
  Counts::reset();
  typedef cxx14::allocator_traits<HintAlloc> T;
  HintAlloc a;
  int local_hint = 0;
  int *p = T::allocate(a, 3, static_cast<const void *>(&local_hint));
  ASSERT_TRUE(p != 0);
  EXPECT_TRUE(Counts::allocate_hint == 1);   // 必须走两参重载
  EXPECT_TRUE(Counts::allocate_plain == 0);
  EXPECT_TRUE(Counts::hint_matches == 1);    // hint 值原样转发
  T::deallocate(a, p, 3);
}

TEST(MemoryAllocatorTraits, AllocateFallsBackWhenNoHintOverload)
{
  Counts::reset();
  typedef cxx14::allocator_traits<NoHintAlloc> T;
  NoHintAlloc a;
  int local_hint = 0;
  int *p = T::allocate(a, 1, static_cast<const void *>(&local_hint));
  ASSERT_TRUE(p != 0);
  EXPECT_TRUE(Counts::allocate_plain == 1);  // 回退单参重载
  T::deallocate(a, p, 1);
}

TEST(MemoryAllocatorTraits, MaxSizeMemberAndFallback)
{
  EXPECT_TRUE((cxx14::allocator_traits<TaggedAlloc<int, long> >::max_size(
                   TaggedAlloc<int, long>())
               == 9));
  EXPECT_TRUE((cxx14::allocator_traits<NoMaxAlloc>::max_size(NoMaxAlloc())
               == (std::numeric_limits<std::size_t>::max)() / sizeof(int)));
}

// ---------------------------------------------------------------------------
// 4. Note A rebind 兜底与嵌套 rebind 优先（BUG-MEMORY-006 + 19cebd8 回归）
// ---------------------------------------------------------------------------
TEST(MemoryAllocatorTraits, RebindNoteAFallback)
{
  // 单类型形参、无 rebind 成员 → Note A: MinimalAlloc<U>
  typedef cxx14::allocator_traits<MinimalAlloc<int> >::rebind_traits<char> A1;
  EXPECT_TRUE((cxx14::is_same<A1::allocator_type, MinimalAlloc<char> >::value));

  // 双类型形参、无 rebind 成员 → Note A: TaggedAlloc<U, Tag>
  typedef cxx14::allocator_traits<TaggedAlloc<int, long> >::rebind_traits<char>
      A2;
  EXPECT_TRUE((cxx14::is_same<A2::allocator_type,
                              TaggedAlloc<char, long> >::value));
}

TEST(MemoryAllocatorTraits, RebindPrefersNestedMemberTemplate)
{
  // tracker 风格：嵌套 rebind 必须把 Under 一并 rebind。
  // 若 __has_rebind 探测恒 false，会错误走 Note A →
  // TrackerAlloc<char, MinimalAlloc<int> >（Under 未 rebind）。
  typedef cxx14::allocator_traits<TrackerAlloc<int> >::rebind_traits<char>
      A1;
  EXPECT_TRUE((cxx14::is_same<A1::allocator_type,
                              TrackerAlloc<char, MinimalAlloc<char> > >::value));

  // 第二模板形参是非类型：Note A 无法匹配，只能靠嵌套 rebind。
  // 旧探测恒 false 时这里直接编译失败（19cebd8 修复的直接回归面）。
  typedef cxx14::allocator_traits<
      NonTypeRebindAlloc<int, 3> >::rebind_traits<char>
      A2;
  EXPECT_TRUE((cxx14::is_same<A2::allocator_type,
                              NonTypeRebindAlloc<char, 3> >::value));

  // allocator<T> → allocator<U>
  typedef cxx14::allocator_traits<cxx14::allocator<int> >::rebind_traits<long>
      A3;
  EXPECT_TRUE((cxx14::is_same<A3::allocator_type,
                              cxx14::allocator<long> >::value));
}

TEST(MemoryAllocatorTraits, PublicRebindAliases)
{
  // 公开便利别名（memory/allocator.hpp 顶层 using 出来的同一实体）
  EXPECT_TRUE((cxx14::is_same<
               cxx14::__alloc_rebind<cxx14::allocator<int>, char>::type,
               cxx14::allocator<char> >::value));
  EXPECT_TRUE((cxx14::is_same<
               cxx14::__alloc_rebind<MinimalAlloc<int>, char>::type,
               MinimalAlloc<char> >::value));
  EXPECT_TRUE((cxx14::is_same<
               cxx14::__alloc_rebind<TrackerAlloc<int>, char>::type,
               TrackerAlloc<char, MinimalAlloc<char> > >::value));

  // GCC 兼容名：__alloc_traits / __alloc_rebind_traits（容器支撑层导出）
  EXPECT_TRUE((cxx14::is_same<cxx14::__alloc_traits<
                              cxx14::allocator<int> >::value_type,
                              int>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::__alloc_rebind_traits<
                              cxx14::allocator<int>, char>::value_type,
                              char>::value));
}

// ---------------------------------------------------------------------------
// 5. 传播 traits / is_always_equal
// ---------------------------------------------------------------------------
TEST(MemoryAllocatorTraits, PropagateOverrides)
{
  typedef cxx14::allocator_traits<PropAlloc> T;
  EXPECT_TRUE(T::propagate_on_container_copy_assignment::value);
  EXPECT_TRUE(T::propagate_on_container_move_assignment::value);
  EXPECT_TRUE(T::propagate_on_container_swap::value);
  EXPECT_FALSE(T::is_always_equal::value);
}

TEST(MemoryAllocatorTraits, IsAlwaysEqualFallback)
{
  // 空分配器且无成员 → true；非空且无成员 → false。
  EXPECT_TRUE((cxx14::allocator_traits<MinimalAlloc<int> >::is_always_equal::value));
  EXPECT_FALSE(cxx14::allocator_traits<NonEmptyAlloc>::is_always_equal::value);
}

// ---------------------------------------------------------------------------
// 6. select_on_container_copy_construction
// ---------------------------------------------------------------------------
TEST(MemoryAllocatorTraits, SelectOnContainerCopyConstruction)
{
  SocccAlloc a(7);
  SocccAlloc copy =
      cxx14::allocator_traits<SocccAlloc>::select_on_container_copy_construction(a);
  EXPECT_TRUE(copy.id == 8);   // 钩子被调用

  PlainSocccAlloc b;
  PlainSocccAlloc bcopy =
      cxx14::allocator_traits<PlainSocccAlloc>::
          select_on_container_copy_construction(b);
  EXPECT_TRUE(bcopy.id == 5);  // 无钩子 → 返回副本（原样）
}

// ---------------------------------------------------------------------------
// 7. construct/destroy 分派（LWG2070）
// ---------------------------------------------------------------------------
TEST(MemoryAllocatorTraits, ConstructDestroyWithoutHooks)
{
  typedef cxx14::allocator_traits<MinimalAlloc<int> > T;
  MinimalAlloc<int> a;
  int *p = T::allocate(a, 3);
  ASSERT_TRUE(p != 0);

  T::construct(a, p + 0);
  EXPECT_TRUE(p[0] == 0);                 // 值初始化
  T::construct(a, p + 1, 7);              // 1 元
  EXPECT_TRUE(p[1] == 7);
  unsigned char raw[sizeof(TwoArg)];
  TwoArg *two = reinterpret_cast<TwoArg *>(raw);
  T::construct(a, two, 3, 4);             // 2 元
  EXPECT_TRUE(two->a == 3 && two->b == 4);
  T::destroy(a, two);

  unsigned char raw3[sizeof(ThreeArg)];
  ThreeArg *three = reinterpret_cast<ThreeArg *>(raw3);
  T::construct(a, three, 1, 2, 3);        // 3 元
  EXPECT_TRUE(three->sum == 6);
  T::destroy(a, three);

  T::destroy(a, p + 0);
  T::destroy(a, p + 1);
  T::deallocate(a, p, 3);
}

TEST(MemoryAllocatorTraits, ConstructDestroyHooksPreferred)
{
  HookCounts::reset();
  typedef cxx14::allocator_traits<HookAlloc> T;
  HookAlloc a;
  int *p = T::allocate(a, 4);
  ASSERT_TRUE(p != 0);

  T::construct(a, p + 0);                 // 0 元钩子
  T::construct(a, p + 1, 11);             // 1 元钩子
  EXPECT_TRUE(p[0] == 0 && p[1] == 11);
  EXPECT_TRUE(HookCounts::construct0 == 1);
  EXPECT_TRUE(HookCounts::construct1 == 1);

  unsigned char raw[sizeof(TwoArg) + sizeof(ThreeArg)];
  TwoArg *two = reinterpret_cast<TwoArg *>(raw);
  T::construct(a, two, 5, 6);
  EXPECT_TRUE(two->a == 5 && two->b == 6);
  EXPECT_TRUE(HookCounts::construct2 == 1);
  T::destroy(a, two);

  ThreeArg *three = reinterpret_cast<ThreeArg *>(raw);
  T::construct(a, three, 1, 2, 4);
  EXPECT_TRUE(three->sum == 7);
  EXPECT_TRUE(HookCounts::construct3 == 1);
  T::destroy(a, three);

  EXPECT_TRUE(HookCounts::destroy == 2);
  T::destroy(a, p + 0);
  T::destroy(a, p + 1);
  T::deallocate(a, p, 4);
}

TEST(MemoryAllocatorTraits, ConstructWithMoveTagCarrier)
{
  // C++98 载体：move-only 元素经 cxx14::move 的 tag<T> 构造（B 类语义，
  // 见 docs/cxx14兼容说明.md 的移动载体口径）。
  typedef cxx14::allocator_traits<MinimalAlloc<MoveOnly> > T;
  MinimalAlloc<MoveOnly> a;
  MoveOnly *p = T::allocate(a, 1);
  ASSERT_TRUE(p != 0);
  MoveOnly src(42);
  T::construct(a, p, cxx14::move(src));
  EXPECT_TRUE(p->value == 42);
  T::destroy(a, p);
  T::deallocate(a, p, 1);
}

// ---------------------------------------------------------------------------
// 8. 重新绑定后的分配器可实际使用
// ---------------------------------------------------------------------------
TEST(MemoryAllocatorTraits, ReboundAllocatorUsable)
{
  typedef cxx14::allocator_traits<MinimalAlloc<int> >::rebind_traits<char> TC;
  MinimalAlloc<char> a;
  char *p = TC::allocate(a, 2);
  ASSERT_TRUE(p != 0);
  TC::construct(a, p, 'x');
  EXPECT_TRUE(*p == 'x');
  TC::destroy(a, p);
  TC::deallocate(a, p, 2);
  EXPECT_TRUE((TC::max_size(a)
               == (std::numeric_limits<std::size_t>::max)() / sizeof(char)));
}

} // namespace
