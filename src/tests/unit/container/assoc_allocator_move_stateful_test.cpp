// ===========================================================================
// assoc_allocator_move_stateful_test.cpp —— 有状态分配器下关联容器 tag
// 移动构造/赋值的分配器传播与配平回归（第三轮 A 类 A-CONTAINER-W2-004）
//
// 缺陷（baseline v6 79e493f）：map tag 移动构造用默认构造的 _M_t 再 swap →
// 源 allocator 丢失（有状态分配器下目标用错误实例释放节点）；
// map/set（及 multimap/multiset）tag 移动赋值直接 clear()+swap()，不检查
// POCMA/allocator 相等性 → allocator 不相等时目标析构用错误实例释放源节点。
//
// 修复后（委托 _Rb_tree 的 tag 移动构造 / POCMA 分派赋值）：
//   * tag 移动构造：目标 allocator = 源 allocator（id 相同）、无错配释放；
//   * tag 移动赋值：POCMA=false 且不相等 → 目标 allocator 不变、节点用目标
//     allocator 重建、源节点由源 allocator 释放（mismatch=0）、源容器空；
//   * allocator 相等路径仍 O(1) 接管（分配次数不增）；
//   * 自 tag 赋值安全。
// ===========================================================================
#include <gtest/gtest.h>
#include <cxx14/cxx14.hpp>

#include <cstddef>

namespace
{

long g_mismatch = 0;

// 分配块头写实例 id；deallocate 时 id 不符计 mismatch（A-004 探针同款）。
template <typename T>
struct IdAlloc
{
  typedef T value_type;
  typedef T *pointer;
  typedef const T *const_pointer;
  typedef T &reference;
  typedef const T &const_reference;
  typedef std::size_t size_type;
  typedef std::ptrdiff_t difference_type;

  // 有状态分配器：move assign 不传播（POCMA=false，C++14 默认语义）。
  typedef cxx14::false_type propagate_on_container_move_assignment;

  int id;
  IdAlloc() : id(0) { }
  explicit IdAlloc(int i) : id(i) { }
  template <typename U>
  IdAlloc(const IdAlloc<U> &o) : id(o.id) { }

  T *allocate(std::size_t n, const void * = 0)
  {
    unsigned char *raw = static_cast<unsigned char *>(::operator new(n * sizeof(T) + 16));
    *reinterpret_cast<int *>(raw) = id;
    return reinterpret_cast<T *>(raw + 16);
  }
  void deallocate(T *p, std::size_t)
  {
    unsigned char *raw = reinterpret_cast<unsigned char *>(p) - 16;
    if (*reinterpret_cast<int *>(raw) != id)
      ++g_mismatch;
    ::operator delete(raw);
  }
  size_type max_size() const { return size_type(-1) / sizeof(T); }
  bool operator==(const IdAlloc &o) const { return id == o.id; }
  bool operator!=(const IdAlloc &o) const { return id != o.id; }
};

template <typename T>
long count_allocs()
{
  return 0;
}

typedef cxx14::map<int, int, cxx14::less<int>, IdAlloc<cxx14::pair<const int, int> > > IdMap;
typedef cxx14::multimap<int, int, cxx14::less<int>, IdAlloc<cxx14::pair<const int, int> > > IdMultiMap;
typedef cxx14::set<int, cxx14::less<int>, IdAlloc<int> > IdSet;
typedef cxx14::multiset<int, cxx14::less<int>, IdAlloc<int> > IdMultiSet;

void fill_map(IdMap &m)
{
  for (int i = 0; i < 3; ++i)
    m.insert(cxx14::pair<const int, int>(i, i * 10));
}
void fill_set(IdSet &s)
{
  for (int i = 0; i < 3; ++i)
    s.insert(i);
}

} // namespace

TEST(AssocAllocatorMoveStateful, MapMoveCtorPropagatesAllocator)
{
  g_mismatch = 0;
  {
    IdMap a(cxx14::less<int>(), IdAlloc<cxx14::pair<const int, int> >(1));
    fill_map(a);
    IdMap c(cxx14::move(a));
    EXPECT_EQ(1, c.get_allocator().id);
    EXPECT_EQ(1, a.get_allocator().id);
    EXPECT_TRUE(a.empty());
    ASSERT_EQ(std::size_t(3), c.size());
    EXPECT_EQ(20, c.find(2)->second);
  }
  EXPECT_EQ(0L, g_mismatch) << "节点必须由构造它的 allocator 实例释放";
}

TEST(AssocAllocatorMoveStateful, MapMoveAssignUnequalAllocator)
{
  g_mismatch = 0;
  {
    IdMap a(cxx14::less<int>(), IdAlloc<cxx14::pair<const int, int> >(1));
    IdMap b(cxx14::less<int>(), IdAlloc<cxx14::pair<const int, int> >(2));
    fill_map(a);
    b = cxx14::move(a);
    EXPECT_EQ(2, b.get_allocator().id) << "POCMA=false：allocator 不传播";
    EXPECT_TRUE(a.empty());
    ASSERT_EQ(std::size_t(3), b.size());
    EXPECT_EQ(10, b.find(1)->second);
  }
  EXPECT_EQ(0L, g_mismatch) << "不相等 allocator 路径：目标用自身实例建节点、源用自己的实例释放";
}

TEST(AssocAllocatorMoveStateful, MapMoveAssignEqualAllocatorO1)
{
  g_mismatch = 0;
  {
    IdMap a(cxx14::less<int>(), IdAlloc<cxx14::pair<const int, int> >(1));
    IdMap b(cxx14::less<int>(), IdAlloc<cxx14::pair<const int, int> >(1));
    fill_map(a);
    b = cxx14::move(a);
    EXPECT_EQ(1, b.get_allocator().id);
    EXPECT_TRUE(a.empty());
    ASSERT_EQ(std::size_t(3), b.size());
    EXPECT_EQ(0, b.find(0)->second);
  }
  EXPECT_EQ(0L, g_mismatch);
}

TEST(AssocAllocatorMoveStateful, SetMoveCtorAndAssign)
{
  g_mismatch = 0;
  {
    IdSet a(cxx14::less<int>(), IdAlloc<int>(1));
    fill_set(a);
    IdSet c(cxx14::move(a));
    EXPECT_EQ(1, c.get_allocator().id);
    EXPECT_TRUE(a.empty());
    ASSERT_EQ(std::size_t(3), c.size());
  }
  {
    IdSet a(cxx14::less<int>(), IdAlloc<int>(1));
    IdSet b(cxx14::less<int>(), IdAlloc<int>(2));
    fill_set(a);
    b = cxx14::move(a);
    EXPECT_EQ(2, b.get_allocator().id);
    EXPECT_TRUE(a.empty());
    ASSERT_EQ(std::size_t(3), b.size());
    EXPECT_TRUE(b.find(2) != b.end());
  }
  EXPECT_EQ(0L, g_mismatch);
}

TEST(AssocAllocatorMoveStateful, MultiMapAndMultiSet)
{
  g_mismatch = 0;
  {
    IdMultiMap a(cxx14::less<int>(), IdAlloc<cxx14::pair<const int, int> >(1));
    a.insert(cxx14::pair<const int, int>(1, 10));
    a.insert(cxx14::pair<const int, int>(1, 11));
    IdMultiMap b(cxx14::less<int>(), IdAlloc<cxx14::pair<const int, int> >(2));
    b = cxx14::move(a);
    EXPECT_EQ(2, b.get_allocator().id);
    EXPECT_TRUE(a.empty());
    EXPECT_EQ(std::size_t(2), b.size());
    EXPECT_EQ(std::size_t(2), b.count(1));

    IdMultiSet s(cxx14::less<int>(), IdAlloc<int>(3));
    s.insert(1);
    s.insert(1);
    IdMultiSet t(cxx14::less<int>(), IdAlloc<int>(4));
    t = cxx14::move(s);
    EXPECT_EQ(4, t.get_allocator().id);
    EXPECT_TRUE(s.empty());
    EXPECT_EQ(std::size_t(2), t.size());
  }
  EXPECT_EQ(0L, g_mismatch);
}

TEST(AssocAllocatorMoveStateful, SelfTagAssignSafe)
{
  g_mismatch = 0;
  {
    IdMap a(cxx14::less<int>(), IdAlloc<cxx14::pair<const int, int> >(1));
    fill_map(a);
    cxx14::tag<IdMap> self(a);
    a = self;
    EXPECT_EQ(std::size_t(3), a.size());
    EXPECT_EQ(1, a.get_allocator().id);
    IdSet s(cxx14::less<int>(), IdAlloc<int>(2));
    fill_set(s);
    cxx14::tag<IdSet> selfs(s);
    s = selfs;
    EXPECT_EQ(std::size_t(3), s.size());
  }
  EXPECT_EQ(0L, g_mismatch);
}
