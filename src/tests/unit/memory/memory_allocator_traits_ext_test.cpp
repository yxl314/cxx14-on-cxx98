// ===========================================================================
// memory_allocator_traits_ext_test.cpp —— memory 剩余缺陷回归用例
// （BUG-MEMORY-002/003/004/005/006，P0+007 回归见
//   memory_allocator_overaligned_test.cpp / memory_allocator_test.cpp）
//
// 逐条锁定（每例对应报告 reports/memory.md 的一条缺陷）：
//   * BUG-MEMORY-002：allocator_traits 回退类型必须按 GCC 6.4/C++14 推导链
//     派生 —— const/void 指针经 pointer_traits<pointer>::rebind<T>、
//     difference_type 经 pointer_traits<pointer>::difference_type、
//     size_type 经 make_unsigned<difference_type>（花式指针分配器为证）；
//   * BUG-MEMORY-003：allocate(a, n, hint) 在 a.allocate(n, hint) 良构时
//     必须把 hint 转发给两参重载；
//   * BUG-MEMORY-004：分配器无 max_size() 成员时，allocator_traits::max_size
//     回退 numeric_limits<size_type>::max() / sizeof(value_type)（LWG2466 /
//     GCC 6.4），不得硬编译错误；
//   * BUG-MEMORY-005：allocator<T>/allocator<void>/new_allocator 提供 LWG2103
//     propagate_on_container_move_assignment=true_type（allocator_traits 透传）；
//   * BUG-MEMORY-006：__alloc_rebind 对「无嵌套 rebind 的类模板分配器」按
//     [allocator.requirements] Note A 兜底为 Template<U, Args...>，
//     allocator_traits<A>::rebind_traits<U> 不得硬错误；有嵌套 rebind 时优先
//     用它（allocator<T> 的 rebind_traits 仍指向 allocator<U>）。
// 只包含 memory 模块聚合头，不引入 smart_ptr/容器内部头（测试 include 纪律）。
// ===========================================================================
#include <gtest/gtest.h>
#include <cxx14/memory/memory.hpp>

#include <cstddef>
#include <limits>
#include <new>
#include <stdexcept>

namespace
{

// ---------------------------------------------------------------------------
// BUG-MEMORY-002 用：花式指针（只提供 element_type/difference_type/rebind，
// 让 allocator_traits 的 const_pointer/void_pointer/difference_type/size_type
// 全部走回退分支）。
// 不提供 operator*/pointer_to：FancyPtr<void>/<const void> 是 traits 回退
// 目标类型，成员声明里不能出现 void&（标准库对花式指针也不要求这两个成员
// 被 allocator_traits 用到）。
// ---------------------------------------------------------------------------
template <typename T>
struct FancyPtr
{
  typedef T element_type;
  typedef short difference_type;   // 刻意与 ptrdiff_t/size_t 不同
  T* raw;

  FancyPtr() : raw(0) { }
  explicit FancyPtr(T* p) : raw(p) { }

  template <typename U>
  struct rebind
  { typedef FancyPtr<U> other; };
};

template <typename T>
struct FancyAlloc
{
  typedef T value_type;
  typedef FancyPtr<T> pointer;

  template <typename U>
  struct rebind
  { typedef FancyAlloc<U> other; };

  FancyAlloc() { }
  template <typename U> FancyAlloc(const FancyAlloc<U>&) { }

  pointer allocate(std::size_t n)
  { return pointer(static_cast<T*>(::operator new(n * sizeof(T)))); }
  void deallocate(pointer p, std::size_t)
  { ::operator delete(p.raw); }
};
template <typename T, typename U>
bool operator==(const FancyAlloc<T>&, const FancyAlloc<U>&) { return true; }
template <typename T, typename U>
bool operator!=(const FancyAlloc<T>&, const FancyAlloc<U>&) { return false; }

// 只给 difference_type、不给 size_type 的分配器（size_type 必须由
// make_unsigned<difference_type> 派生）。
template <typename T>
struct DiffOnlyAlloc
{
  typedef T value_type;
  typedef T* pointer;
  typedef short difference_type;

  template <typename U>
  struct rebind
  { typedef DiffOnlyAlloc<U> other; };

  DiffOnlyAlloc() { }
  template <typename U> DiffOnlyAlloc(const DiffOnlyAlloc<U>&) { }

  T* allocate(std::size_t n)
  { return static_cast<T*>(::operator new(n * sizeof(T))); }
  void deallocate(T* p, std::size_t) { ::operator delete(p); }
  std::size_t max_size() const { return (std::size_t)(-1) / sizeof(T); }
};
template <typename T, typename U>
bool operator==(const DiffOnlyAlloc<T>&, const DiffOnlyAlloc<U>&) { return true; }
template <typename T, typename U>
bool operator!=(const DiffOnlyAlloc<T>&, const DiffOnlyAlloc<U>&) { return false; }

// ---------------------------------------------------------------------------
// BUG-MEMORY-003 用：同时提供 allocate(n) 与 allocate(n, hint) 的计数分配器
// ---------------------------------------------------------------------------
int g_one_arg_calls = 0;
int g_two_arg_calls = 0;
const void* g_hint_seen = 0;

template <typename T>
struct HintAlloc
{
  typedef T value_type;
  typedef T* pointer;

  template <typename U>
  struct rebind
  { typedef HintAlloc<U> other; };

  HintAlloc() { }
  template <typename U> HintAlloc(const HintAlloc<U>&) { }

  T* allocate(std::size_t n)
  {
    ++g_one_arg_calls;
    return static_cast<T*>(::operator new(n * sizeof(T)));
  }
  T* allocate(std::size_t n, const void* hint)
  {
    ++g_two_arg_calls;
    g_hint_seen = hint;
    return static_cast<T*>(::operator new(n * sizeof(T)));
  }
  void deallocate(T* p, std::size_t) { ::operator delete(p); }
  std::size_t max_size() const { return (std::size_t)(-1) / sizeof(T); }
};
template <typename T, typename U>
bool operator==(const HintAlloc<T>&, const HintAlloc<U>&) { return true; }
template <typename T, typename U>
bool operator!=(const HintAlloc<T>&, const HintAlloc<U>&) { return false; }

// ---------------------------------------------------------------------------
// BUG-MEMORY-004 用：无 max_size() 成员的合法 C++14 分配器
// ---------------------------------------------------------------------------
template <typename T>
struct NoMaxAlloc
{
  typedef T value_type;

  template <typename U>
  struct rebind
  { typedef NoMaxAlloc<U> other; };

  NoMaxAlloc() { }
  template <typename U> NoMaxAlloc(const NoMaxAlloc<U>&) { }

  T* allocate(std::size_t n)
  { return static_cast<T*>(::operator new(n * sizeof(T))); }
  void deallocate(T* p, std::size_t) { ::operator delete(p); }
  // 故意不提供 max_size()
};
template <typename T, typename U>
bool operator==(const NoMaxAlloc<T>&, const NoMaxAlloc<U>&) { return true; }
template <typename T, typename U>
bool operator!=(const NoMaxAlloc<T>&, const NoMaxAlloc<U>&) { return false; }

// ---------------------------------------------------------------------------
// BUG-MEMORY-006 用：无嵌套 rebind 的类模板分配器（N4140 最小分配器形态）
// ---------------------------------------------------------------------------
template <typename T>
struct NoteAAlloc
{
  typedef T value_type;

  NoteAAlloc() { }
  template <typename U> NoteAAlloc(const NoteAAlloc<U>&) { }

  T* allocate(std::size_t n)
  { return static_cast<T*>(::operator new(n * sizeof(T))); }
  void deallocate(T* p, std::size_t) { ::operator delete(p); }
  std::size_t max_size() const { return (std::size_t)(-1) / sizeof(T); }
};
template <typename T, typename U>
bool operator==(const NoteAAlloc<T>&, const NoteAAlloc<U>&) { return true; }
template <typename T, typename U>
bool operator!=(const NoteAAlloc<T>&, const NoteAAlloc<U>&) { return false; }

// 双类型形参（第二参数带默认值）的类模板分配器：Note A 兜底必须保留
// 首参替换后的其余模板实参。
template <typename T, typename Tag = int>
struct TaggedAlloc
{
  typedef T value_type;

  TaggedAlloc() { }
  template <typename U, typename UTag>
  TaggedAlloc(const TaggedAlloc<U, UTag>&) { }

  T* allocate(std::size_t n)
  { return static_cast<T*>(::operator new(n * sizeof(T))); }
  void deallocate(T* p, std::size_t) { ::operator delete(p); }
  std::size_t max_size() const { return (std::size_t)(-1) / sizeof(T); }
};
template <typename T, typename Tag, typename U, typename UTag>
bool operator==(const TaggedAlloc<T, Tag>&, const TaggedAlloc<U, UTag>&)
{ return true; }
template <typename T, typename Tag, typename U, typename UTag>
bool operator!=(const TaggedAlloc<T, Tag>&, const TaggedAlloc<U, UTag>&)
{ return false; }

// 有嵌套 rebind 的分配器：Note A 兜底不得劫持「优先用 rebind」的分支。
template <typename T>
struct RebindingAlloc
{
  typedef T value_type;

  template <typename U>
  struct rebind
  { typedef RebindingAlloc<U> other; };

  RebindingAlloc() { }
  template <typename U> RebindingAlloc(const RebindingAlloc<U>&) { }

  T* allocate(std::size_t n)
  { return static_cast<T*>(::operator new(n * sizeof(T))); }
  void deallocate(T* p, std::size_t) { ::operator delete(p); }
  std::size_t max_size() const { return (std::size_t)(-1) / sizeof(T); }
};
template <typename T, typename U>
bool operator==(const RebindingAlloc<T>&, const RebindingAlloc<U>&) { return true; }
template <typename T, typename U>
bool operator!=(const RebindingAlloc<T>&, const RebindingAlloc<U>&) { return false; }

// ---------------------------------------------------------------------------
// BUG-MEMORY-002：回退类型按 pointer_traits / make_unsigned 派生
// ---------------------------------------------------------------------------
TEST(MemoryAllocatorTraitsExt, fancy_pointer_fallbacks)
{
  typedef cxx14::allocator_traits<FancyAlloc<int> > T;

  EXPECT_TRUE(static_cast<bool>(cxx14::is_same<T::pointer, FancyPtr<int> >::value));
  EXPECT_TRUE(static_cast<bool>(cxx14::is_same<T::const_pointer, FancyPtr<const int> >::value));
  EXPECT_TRUE(static_cast<bool>(cxx14::is_same<T::void_pointer, FancyPtr<void> >::value));
  EXPECT_TRUE(static_cast<bool>(
      cxx14::is_same<T::const_void_pointer, FancyPtr<const void> >::value));
  // FancyPtr 的 difference_type = short → size_type = make_unsigned<short>
  EXPECT_TRUE(static_cast<bool>(cxx14::is_same<T::difference_type, short>::value));
  EXPECT_TRUE(static_cast<bool>(cxx14::is_same<T::size_type, unsigned short>::value));

  // 经 traits 分配/释放仍配平
  FancyAlloc<int> a;
  T::pointer p = T::allocate(a, 2);
  EXPECT_TRUE(p.raw != 0);
  T::deallocate(a, p, 2);

  // 只给 difference_type 的分配器：size_type 由 make_unsigned 派生
  typedef cxx14::allocator_traits<DiffOnlyAlloc<int> > TD;
  EXPECT_TRUE(static_cast<bool>(cxx14::is_same<TD::difference_type, short>::value));
  EXPECT_TRUE(static_cast<bool>(cxx14::is_same<TD::size_type, unsigned short>::value));
}

// ---------------------------------------------------------------------------
// BUG-MEMORY-003：allocate(a, n, hint) 必须转发 hint
// ---------------------------------------------------------------------------
TEST(MemoryAllocatorTraitsExt, allocate_forwards_hint)
{
  typedef cxx14::allocator_traits<HintAlloc<int> > T;
  HintAlloc<int> a;
  int local = 0;

  g_one_arg_calls = 0;
  g_two_arg_calls = 0;
  g_hint_seen = 0;
  T::pointer p = T::allocate(a, 3, static_cast<T::const_void_pointer>(&local));
  T::deallocate(a, p, 3);

  EXPECT_TRUE(g_two_arg_calls == 1);
  EXPECT_TRUE(g_one_arg_calls == 0);
  EXPECT_TRUE(g_hint_seen == &local);

  // 无两参 allocate 的普通分配器仍走单参重载（回退分支可用）
  typedef cxx14::allocator_traits<cxx14::allocator<int> > TA;
  cxx14::allocator<int> ai;
  int* pi = TA::allocate(ai, 1, static_cast<TA::const_void_pointer>(&local));
  EXPECT_TRUE(pi != 0);
  TA::deallocate(ai, pi, 1);
}

// ---------------------------------------------------------------------------
// BUG-MEMORY-004：无 max_size() 成员时回退默认值，而不是硬编译错误
// ---------------------------------------------------------------------------
TEST(MemoryAllocatorTraitsExt, max_size_fallback)
{
  typedef cxx14::allocator_traits<NoMaxAlloc<int> > T;
  NoMaxAlloc<int> a;

  const std::size_t expected =
      (std::numeric_limits<std::size_t>::max)() / sizeof(int);
  EXPECT_TRUE(T::max_size(a) == expected);
  // 回退值非零且 = 默认值（LWG2466 / GCC 6.4 口径）
  EXPECT_TRUE(T::max_size(a) > 0);

  // 该分配器其余 traits 操作可用
  T::pointer p = T::allocate(a, 1);
  T::construct(a, p, 7);
  EXPECT_TRUE(*p == 7);
  T::destroy(a, p);
  T::deallocate(a, p, 1);
}

// ---------------------------------------------------------------------------
// BUG-MEMORY-005：LWG2103 pocma
// ---------------------------------------------------------------------------
TEST(MemoryAllocatorTraitsExt, propagate_on_container_move_assignment)
{
  typedef cxx14::allocator_traits<cxx14::allocator<int> > TA;
  EXPECT_TRUE(TA::propagate_on_container_move_assignment::value == true);
  EXPECT_TRUE(TA::propagate_on_container_copy_assignment::value == false);
  EXPECT_TRUE(TA::propagate_on_container_swap::value == false);
  EXPECT_TRUE(TA::is_always_equal::value == true);

  // 成员 typedef 本身必须存在（LWG2103），值为 true_type
  EXPECT_TRUE(static_cast<bool>(cxx14::is_same<
      cxx14::allocator<int>::propagate_on_container_move_assignment,
      cxx14::true_type>::value));
  EXPECT_TRUE(static_cast<bool>(cxx14::is_same<
      cxx14::new_allocator<int>::propagate_on_container_move_assignment,
      cxx14::true_type>::value));

  // allocator<void> 走通用 traits 主模板，同样必须透传 true
  typedef cxx14::allocator_traits<cxx14::allocator<void> > TV;
  EXPECT_TRUE(TV::propagate_on_container_move_assignment::value == true);
  EXPECT_TRUE(static_cast<bool>(cxx14::is_same<
      cxx14::allocator<void>::propagate_on_container_move_assignment,
      cxx14::true_type>::value));
}

// ---------------------------------------------------------------------------
// BUG-MEMORY-006：[allocator.requirements] Note A 模板实例化兜底
// ---------------------------------------------------------------------------
TEST(MemoryAllocatorTraitsExt, rebind_note_a_fallback)
{
  // 1) 无嵌套 rebind 的单参类模板分配器 → NoteAAlloc<U>
  typedef cxx14::allocator_traits<NoteAAlloc<int> > T;
  typedef T::rebind_traits<char> TC;
  EXPECT_TRUE(static_cast<bool>(cxx14::is_same<TC::value_type, char>::value));
  EXPECT_TRUE(static_cast<bool>(cxx14::is_same<TC::allocator_type, NoteAAlloc<char> >::value));

  // 2) 双类型形参模板（第二参数默认）→ TaggedAlloc<U, Tag>
  typedef cxx14::allocator_traits<TaggedAlloc<int> > TT;
  typedef TT::rebind_traits<char>::allocator_type TTA;
  EXPECT_TRUE(static_cast<bool>(cxx14::is_same<TTA, TaggedAlloc<char> >::value));

  // 3) 有嵌套 rebind 时优先用它（不得被 Note A 兜底劫持）
  typedef cxx14::allocator_traits<RebindingAlloc<int> > TR;
  typedef TR::rebind_traits<char>::allocator_type TRA;
  EXPECT_TRUE(static_cast<bool>(cxx14::is_same<TRA, RebindingAlloc<char> >::value));

  // 4) 标准分配器的 rebind_traits 仍指向标准分配器（GCC 6.4 特化语义）
  typedef cxx14::allocator_traits<cxx14::allocator<int> > TA;
  typedef TA::rebind_traits<char>::allocator_type TAA;
  EXPECT_TRUE(static_cast<bool>(cxx14::is_same<TAA, cxx14::allocator<char> >::value));

  // 5) rebind 结果可实例化并使用
  NoteAAlloc<char> ca;
  TC::pointer p = TC::allocate(ca, 1);
  TC::construct(ca, p, (char)9);
  EXPECT_TRUE(*p == 9);
  TC::destroy(ca, p);
  TC::deallocate(ca, p, 1);
}

} // namespace
