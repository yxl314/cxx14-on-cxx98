/* ===========================================================================
 * 关联容器：分配器扩展 tag 移动构造的**缺陷锁定**测试（红色，待库修复）。
 *
 * 缺陷：BUG-TESTREWRITE-CONTAINER-001
 *   `set/multiset/unordered_set/unordered_multiset` 的
 *   `X(const tag<X>&, const allocator_type&)` 用
 *   `allocator_type(_M_t.get_allocator()) == __a` 判断分配器相等，但 `_M_t`
 *   刚用 `__a` 构造，比较恒为真 → 分配器**不相等**时也走 swap 路径，
 *   C++14 要求的逐元素 O(n) 移动路径是死代码（`_M_insert_*` + `clear`）。
 *
 * 期望（[container.adaptors] 无关；[associative] 23.4.4.2 / [unord] 23.5.4.2）：
 *   `X(X&&, const allocator_type&)`：分配器不相等时逐元素移动构造（分配新节点）。
 * 实际：不分配新节点、直接交换（源容器分配器被换成目标分配器）。
 *
 * 本用例在模块 ctest 中**保持红色**，直到库修复（按 reports/test-found-bugs.md
 * 的团队纪律）。黑盒：只 include <cxx14/container/container.hpp>。
 * =========================================================================== */
#include <gtest/gtest.h>
#include <cxx14/container/container.hpp>

#include <cstddef>

namespace
{

struct alloc_state
{
  static long allocs;
};
long alloc_state::allocs = 0;

template <typename T>
struct counted_alloc
{
  typedef T value_type;
  typedef T *pointer;
  typedef const T *const_pointer;
  typedef T &reference;
  typedef const T &const_reference;
  typedef std::size_t size_type;
  typedef std::ptrdiff_t difference_type;
  int id;
  template <typename U>
  struct rebind
  {
    typedef counted_alloc<U> other;
  };
  counted_alloc() throw() : id(0) {}
  explicit counted_alloc(int i) throw() : id(i) {}
  template <typename U>
  counted_alloc(const counted_alloc<U> &o) throw() : id(o.id)
  {
  }
  pointer allocate(size_type n, const void * = 0)
  {
    ++alloc_state::allocs;
    return static_cast<pointer>(::operator new(n * sizeof(T)));
  }
  void deallocate(pointer p, size_type) { ::operator delete(p); }
  size_type max_size() const throw() { return size_type(-1) / sizeof(T); }
};
template <typename T, typename U>
bool operator==(const counted_alloc<T> &a, const counted_alloc<U> &b)
{
  return a.id == b.id;
}
template <typename T, typename U>
bool operator!=(const counted_alloc<T> &a, const counted_alloc<U> &b)
{
  return a.id != b.id;
}

} // namespace

// C++14：分配器不相等 → 逐元素移动（O(n)，需分配新节点）。
TEST(AssocKnownBug, SetTagMoveUnequalAllocatorCopies)
{
  typedef cxx14::set<int, std::less<int>, counted_alloc<int> > S;
  S src((S::allocator_type(1)));
  for (int i = 0; i < 16; ++i)
    src.insert(i);
  long before = alloc_state::allocs;
  S dst(cxx14::tag<S>(src), S::allocator_type(2));
  long after = alloc_state::allocs;
  EXPECT_EQ(dst.size(), 16u);
  EXPECT_EQ(dst.get_allocator().id, 2);
  // 缺陷实际值：0（走了 swap 路径）；标准语义要求 ≥ 16（节点逐个移动）
  EXPECT_GT(after - before, 0);
}

TEST(AssocKnownBug, MultisetTagMoveUnequalAllocatorCopies)
{
  typedef cxx14::multiset<int, std::less<int>, counted_alloc<int> > MS;
  MS src((MS::allocator_type(1)));
  for (int i = 0; i < 8; ++i)
    src.insert(i % 4);
  long before = alloc_state::allocs;
  MS dst(cxx14::tag<MS>(src), MS::allocator_type(2));
  long after = alloc_state::allocs;
  EXPECT_EQ(dst.size(), 8u);
  EXPECT_GT(after - before, 0);
}

TEST(AssocKnownBug, UnorderedSetTagMoveUnequalAllocatorCopies)
{
  typedef cxx14::unordered_set<int, cxx14::hash<int>, cxx14::equal_to<int>,
                              counted_alloc<int> >
      US;
  US src((US::allocator_type(1)));
  for (int i = 0; i < 16; ++i)
    src.insert(i);
  long before = alloc_state::allocs;
  US dst(cxx14::tag<US>(src), US::allocator_type(2));
  long after = alloc_state::allocs;
  EXPECT_EQ(dst.size(), 16u);
  // 标准：不等分配器 → 逐元素移动，至少 size 次节点分配；swap 路径只分配
  // 目标容器的初始 bucket 数组（≤ a few），故以 size 为界可区分两者。
  EXPECT_GE(after - before, 16);
}

/* -O0 覆盖率重基线（task-139）：unordered_multiset 的分配器扩展 tag 移动构造
 * 在“分配器不相等”时的逐元素移动路径（insert_equal + 源容器 clear）从未被测
 * （其余 set/multiset/unordered_set 已在上方用例覆盖）。 */
TEST(AssocKnownBug, UnorderedMultisetTagMoveUnequalAllocatorCopies)
{
  typedef cxx14::unordered_multiset<int, cxx14::hash<int>, cxx14::equal_to<int>,
                                    counted_alloc<int> >
      UMS;
  UMS src((UMS::allocator_type(1)));
  for (int i = 0; i < 16; ++i)
    src.insert(i % 8); // 多重集合：每值 2 个
  long before = alloc_state::allocs;
  UMS dst(cxx14::tag<UMS>(src), UMS::allocator_type(2));
  long after = alloc_state::allocs;
  EXPECT_EQ(dst.size(), 16u);
  EXPECT_EQ(src.size(), 0u); // 不等分配器路径：源容器被清空
  EXPECT_EQ(dst.get_allocator().id, 2);
  EXPECT_EQ(dst.count(3), 2u);
  EXPECT_GE(after - before, 16); // 逐元素移动至少 size 次节点分配
}
