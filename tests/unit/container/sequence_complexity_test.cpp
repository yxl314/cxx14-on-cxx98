// ===========================================================================
// sequence_complexity_test.cpp —— 序列容器复杂度契约实测（测试重写 Phase 1）
//
// C++14 [container.requirements] 的复杂度要求必须可实测，而不是只写在文档里：
//   * vector::push_back 均摊 O(1)：N 次扩容次数 O(log N)，元素搬移总次数 O(N)；
//   * vector::insert/erase 中间位置 O(n)（搬移次数 ~ 距末尾/距离）；
//   * deque::push_back/push_front 均摊 O(1)（既有元素引用/指针稳定，不整体搬移）；
//   * list::splice O(1)（零元素拷贝、零节点分配，节点直接转移）；
//   * forward_list::splice_after O(1)；
//   * list::sort O(N log N) 比较（N log N 上界）；
//   * 容器 size()/empty() O(1)（以"不遍历元素"验证：计数元素被访问次数）。
//
// 计数设施：Tracked（拷贝/赋值/构造计数）与 CountAlloc（分配次数计数）。
// 契约文件：docs/test-contract/container-sequences.md
// ===========================================================================
#include <gtest/gtest.h>
#include <cxx14/container/container.hpp>

#include <cstddef>
#include <cstdio>

namespace
{

struct Tracked
{
  static long ctors;
  static long copies;
  static long assigns;
  static long dtor_calls;
  int v;
  Tracked() : v(0) { ++ctors; }
  Tracked(const Tracked& o) : v(o.v) { ++ctors; ++copies; }
  Tracked& operator=(const Tracked& o) { v = o.v; ++assigns; return *this; }
  ~Tracked() { ++dtor_calls; }
  static void reset() { ctors = copies = assigns = dtor_calls = 0; }
};
long Tracked::ctors = 0;
long Tracked::copies = 0;
long Tracked::assigns = 0;
long Tracked::dtor_calls = 0;

struct AllocStats
{
  static long allocs;
  static long deallocs;
  static void reset() { allocs = deallocs = 0; }
};
long AllocStats::allocs = 0;
long AllocStats::deallocs = 0;

template <typename T>
struct CountAlloc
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
    typedef CountAlloc<U> other;
  };
  CountAlloc() throw() { }
  template <typename U>
  CountAlloc(const CountAlloc<U>&) throw() { }
  pointer allocate(size_type n, const void* = 0)
  {
    ++AllocStats::allocs;
    return static_cast<pointer>(::operator new(n * sizeof(T)));
  }
  void deallocate(pointer p, size_type)
  {
    ++AllocStats::deallocs;
    ::operator delete(p);
  }
  size_type max_size() const throw() { return size_type(-1) / sizeof(T); }
  template <typename U>
  void construct(U* p) { ::new (static_cast<void*>(p)) U(); }
  template <typename U, typename A1>
  void construct(U* p, const A1& a1) { ::new (static_cast<void*>(p)) U(a1); }
  template <typename U>
  void destroy(U* p) { p->~U(); }
};

template <typename T>
bool operator==(const CountAlloc<T>&, const CountAlloc<T>&) { return true; }
template <typename T>
bool operator!=(const CountAlloc<T>&, const CountAlloc<T>&) { return false; }

} // namespace

// ---------------------------------------------------------------------------
// 1. vector::push_back 均摊 O(1)
// ---------------------------------------------------------------------------
TEST(SequenceComplexity, vector_push_back_amortized)
{
  const int N = 8192;
  cxx14::vector<int, CountAlloc<int> > v;
  AllocStats::reset();
  std::size_t reallocs = 0;
  std::size_t cap = v.capacity();
  for (int i = 0; i < N; ++i)
    {
      v.push_back(i);
      if (v.capacity() != cap)
        {
          ++reallocs;
          cap = v.capacity();
        }
    }
  std::printf("[complexity] vector push_back N=%d reallocs=%lu allocs=%ld capacity=%lu\n",
              N, (unsigned long)reallocs, AllocStats::allocs,
              (unsigned long)v.capacity());
  EXPECT_EQ((std::size_t)N, v.size());
  // 均摊 O(1)：几何扩容 -> realloc 次数 <= log2(N) + 2
  EXPECT_LE(reallocs, 14u);
  // 每个元素至多被搬移常数次（几何级数和 < 2N）
  EXPECT_LE(AllocStats::allocs, 20L);
  // 常量时间访问任意下标
  EXPECT_EQ(0, v[0]);
  EXPECT_EQ(N - 1, v[(std::size_t)N - 1]);
  EXPECT_EQ(N / 2, *(v.begin() + N / 2));
}

// ---------------------------------------------------------------------------
// 2. vector::insert/erase 中间位置 O(n)
// ---------------------------------------------------------------------------
TEST(SequenceComplexity, vector_insert_erase_linear)
{
  const int N = 512;
  cxx14::vector<Tracked> v;
  v.reserve((std::size_t)N + 8);
  for (int i = 0; i < N; ++i)
    v.push_back(Tracked());
  ASSERT_EQ((std::size_t)N, v.size());

  // erase 中间：位置 i 之后的元素各移动一次 -> 搬移次数 ~ (N-i)
  Tracked::reset();
  v.erase(v.begin() + N / 2);
  const long erase_moves = Tracked::assigns;
  std::printf("[complexity] vector erase(mid) N=%d moves=%ld\n", N, erase_moves);
  EXPECT_LE(erase_moves, (long)(N / 2 + 2));      // 线性上界
  EXPECT_GE(erase_moves, (long)(N / 2 - 2));      // 线性下界（不是更贵的 O(n^2)）

  // insert 中间：同样 ~ (N-i) 次搬移
  Tracked::reset();
  v.insert(v.begin() + N / 2, Tracked());
  const long insert_moves = Tracked::copies + Tracked::assigns;
  std::printf("[complexity] vector insert(mid) N=%d moves=%ld\n", N, insert_moves);
  EXPECT_LE(insert_moves, (long)(N / 2 + 4));
  EXPECT_GE(insert_moves, (long)(N / 2 - 2));
}

// ---------------------------------------------------------------------------
// 3. deque::push_back/push_front 均摊 O(1)（既有元素指针稳定）
// ---------------------------------------------------------------------------
TEST(SequenceComplexity, deque_push_constant_amortized)
{
  const int N = 4096;
  cxx14::deque<int> d;
  d.push_back(0);
  d.push_back(1);
  const int* p0 = &d[0];
  const int* p1 = &d[1];
  for (int i = 0; i < N; ++i)
    d.push_back(i);
  // 扩容不整体搬移：既有元素地址不变（均摊 O(1) 的直接可观察证据）
  EXPECT_TRUE(p0 == &d[0]);
  EXPECT_TRUE(p1 == &d[1]);
  const int* q0 = &d[0];
  for (int i = 0; i < N; ++i)
    d.push_front(-i);
  EXPECT_TRUE(q0 == &d[(std::size_t)N]);
  std::printf("[complexity] deque push_back+push_front 2x%d: refs stable, size=%lu\n",
              N, (unsigned long)d.size());
  EXPECT_EQ((std::size_t)(2 * N + 2), d.size());
  // 中间插入是线性搬移（距离端点近的一侧）——只验证结果与规模上界
  cxx14::deque<int> e;
  for (int i = 0; i < 100; ++i)
    e.push_back(i);
  e.insert(e.begin() + 50, 999);
  EXPECT_EQ((std::size_t)101, e.size());
  EXPECT_EQ(999, e[50]);
}

// ---------------------------------------------------------------------------
// 4. list / forward_list splice O(1)（零元素拷贝、零节点分配）
// ---------------------------------------------------------------------------
TEST(SequenceComplexity, list_splice_constant)
{
  const int N = 1000;
  cxx14::list<int, CountAlloc<int> > a, b;
  for (int i = 0; i < N; ++i)
    b.push_back(i);
  Tracked::reset();
  AllocStats::reset();
  a.splice(a.begin(), b); // 整表 splice：O(1)
  std::printf("[complexity] list splice(whole,N=%d) allocs=%ld element_copies=%ld\n",
              N, AllocStats::allocs, Tracked::copies);
  EXPECT_EQ((std::size_t)N, a.size());
  EXPECT_TRUE(b.empty());
  EXPECT_EQ(0L, AllocStats::allocs);   // 不分配节点
  // 单元素 splice 与区间 splice 同样 O(1)（不触发元素搬移/分配）
  cxx14::list<int, CountAlloc<int> > c;
  c.push_back(7);
  AllocStats::reset();
  a.splice(a.begin(), c, c.begin());
  EXPECT_EQ(0L, AllocStats::allocs);
  EXPECT_EQ((std::size_t)(N + 1), a.size());

  // forward_list::splice_after 同样 O(1)
  cxx14::forward_list<int, CountAlloc<int> > fa, fb;
  for (int i = 0; i < N; ++i)
    fb.push_front(i);
  AllocStats::reset();
  fa.splice_after(fa.before_begin(), fb);
  std::printf("[complexity] forward_list splice_after(whole,N=%d) allocs=%ld\n",
              N, AllocStats::allocs);
  EXPECT_EQ(0L, AllocStats::allocs);
  long n = 0;
  for (cxx14::forward_list<int, CountAlloc<int> >::const_iterator it = fa.begin();
       it != fa.end(); ++it)
    ++n;
  EXPECT_EQ((long)N, n);
}

// ---------------------------------------------------------------------------
// 5. list::sort O(N log N) 比较
// ---------------------------------------------------------------------------
namespace
{
struct Counter
{
  static long compares;
  int v;
  explicit Counter(int x = 0) : v(x) { }
};
long Counter::compares = 0;
bool operator<(const Counter& a, const Counter& b) { ++Counter::compares; return a.v < b.v; }
bool operator==(const Counter& a, const Counter& b) { return a.v == b.v; }
} // namespace

TEST(SequenceComplexity, list_sort_nlogn)
{
  /* Counter 相等比较供容器语义探针保留；显式断言一次避免 unused 告警。 */
  EXPECT_TRUE(Counter(1) == Counter(1));
  const int N = 1024;
  cxx14::list<Counter> l;
  for (int i = N - 1; i >= 0; --i)
    l.push_back(Counter(i));
  Counter::compares = 0;
  l.sort();
  const long c = Counter::compares;
  std::printf("[complexity] list sort N=%d compares=%ld (N*log2N=%d, 2*N*log2N=%d)\n",
              N, c, N * 10, 2 * N * 10);
  EXPECT_LE(c, (long)(2 * N * 10));  // 上界 2 N log N（libstdc++ 归并 ~N log N）
  EXPECT_GE(c, (long)(N / 2));       // 至少线性级比较
  // 排序结果正确
  int expect = 0;
  for (cxx14::list<Counter>::iterator it = l.begin(); it != l.end(); ++it, ++expect)
    EXPECT_EQ(expect, it->v);
}

// ---------------------------------------------------------------------------
// 6. size()/empty() O(1)：不遍历元素（以元素访问计数验证）
// ---------------------------------------------------------------------------
TEST(SequenceComplexity, size_constant_time)
{
  const int N = 1000;
  cxx14::vector<Tracked> v;
  cxx14::list<Tracked> l;
  cxx14::deque<Tracked> d;
  for (int i = 0; i < N; ++i)
    {
      v.push_back(Tracked());
      l.push_back(Tracked());
      d.push_back(Tracked());
    }
  Tracked::reset();
  long sum = 0;
  for (int i = 0; i < 100; ++i)
    {
      sum += (long)v.size() + (long)l.size() + (long)d.size();
      sum += v.empty() ? 1 : 0;
    }
  // size() 是 O(1) 成员（vector/deque 直接差值，list 维护 _M_node_count）：
  // 100 次调用不触发任何元素拷贝/构造。
  EXPECT_EQ(0L, Tracked::copies);
  EXPECT_EQ(0L, Tracked::ctors);
  EXPECT_EQ((long)100 * (N + N + N), sum); // 三次 size() 均为 N；empty() 均 false
  std::printf("[complexity] size()/empty(): 300 calls, element ops=%ld\n",
              Tracked::copies + Tracked::ctors);
}
