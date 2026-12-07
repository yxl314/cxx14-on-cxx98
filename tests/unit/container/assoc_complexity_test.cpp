/* ===========================================================================
 * 关联/无序容器：复杂度契约与异常保证（[associative]/[unord] 容器要求）。
 *
 * 复杂度用**计数器断言**（标准条款：[associative] 表 102、[unord] 表 103）：
 *   - 有序：find/count/erase/insert O(log n)，hint 插入正确提示下摊还 O(1)
 *   - 无序：find/insert 均摊 O(1)，rehash 摊还 O(n)，负载因子约束
 * 异常保证（[container.requirements]）：
 *   - 单元素 insert 失败（元素构造抛出/分配失败）时容器不变（强保证）
 *   - erase 不抛（元素析构不抛时）
 * 黑盒：只 include <cxx14/container/container.hpp>。
 * =========================================================================== */
#include <gtest/gtest.h>
#include <cxx14/container/container.hpp>

#include <cstddef>
#include <new>

namespace
{

// ---------------------------------------------------------------------------
// 计数比较器
// ---------------------------------------------------------------------------
struct cmp_count
{
  static long calls;
  bool operator()(int a, int b) const
  {
    ++calls;
    return a < b;
  }
};
long cmp_count::calls = 0;

// ---------------------------------------------------------------------------
// 计数哈希 / 相等
// ---------------------------------------------------------------------------
struct hash_count
{
  static long calls;
  std::size_t operator()(int v) const
  {
    ++calls;
    return (std::size_t)v;
  }
};
long hash_count::calls = 0;

struct eq_count
{
  static long calls;
  bool operator()(int a, int b) const
  {
    ++calls;
    return a == b;
  }
};
long eq_count::calls = 0;

// ---------------------------------------------------------------------------
// 抛异常的拷贝类型（用于 insert 强保证）
// ---------------------------------------------------------------------------
struct throw_copy
{
  static bool armed;
  int v;
  explicit throw_copy(int x = 0) : v(x) {}
  throw_copy(const throw_copy &o) : v(o.v)
  {
    if (armed)
      throw 42;
  }
  throw_copy &operator=(const throw_copy &o)
  {
    if (armed)
      throw 42;
    v = o.v;
    return *this;
  }
};
bool throw_copy::armed = false;

// ---------------------------------------------------------------------------
// 分配失败分配器（用于 insert 失败不改变容器 + 配平）
// ---------------------------------------------------------------------------
struct fail_alloc_state
{
  static bool armed;
  static long allocs;
  static long deallocs;
};
bool fail_alloc_state::armed = false;
long fail_alloc_state::allocs = 0;
long fail_alloc_state::deallocs = 0;

template <typename T>
struct fail_alloc
{
  typedef T value_type;
  typedef T *pointer;
  typedef const T *const_pointer;
  typedef T &reference;
  typedef const T &const_reference;
  typedef std::size_t size_type;
  typedef std::ptrdiff_t difference_type;
  template <typename U>
  struct rebind
  {
    typedef fail_alloc<U> other;
  };
  fail_alloc() throw() {}
  template <typename U>
  fail_alloc(const fail_alloc<U> &) throw()
  {
  }
  pointer allocate(size_type n, const void * = 0)
  {
    if (fail_alloc_state::armed)
      throw std::bad_alloc();
    ++fail_alloc_state::allocs;
    return static_cast<pointer>(::operator new(n * sizeof(T)));
  }
  void deallocate(pointer p, size_type)
  {
    ++fail_alloc_state::deallocs;
    ::operator delete(p);
  }
  size_type max_size() const throw() { return size_type(-1) / sizeof(T); }
};
template <typename T, typename U>
bool operator==(const fail_alloc<T> &, const fail_alloc<U> &)
{
  return true;
}
template <typename T, typename U>
bool operator!=(const fail_alloc<T> &, const fail_alloc<U> &)
{
  return false;
}

int ilog2_ceil(int n)
{
  int k = 0;
  while ((1 << k) < n)
    ++k;
  return k;
}

} // namespace

// ---------------------------------------------------------------------------
// 有序容器：查找/插入/删除 O(log n)，hint 插入摊还 O(1)
// ---------------------------------------------------------------------------
TEST(AssocComplexity, OrderedLogarithmic)
{
  typedef cxx14::map<int, int, cmp_count> M;
  const int N = 1024;
  M m;
  for (int i = 0; i < N; ++i)
    m.insert(M::value_type(i, i));

  const int lg = ilog2_ceil(N); // 10

  // find 命中 / 未命中：比较次数 ≤ 2*log2(n)+2（GCC 6.4 红黑树实现口径）
  cmp_count::calls = 0;
  EXPECT_TRUE(m.find(512) != m.end());
  EXPECT_TRUE(cmp_count::calls <= 2 * lg + 2);
  cmp_count::calls = 0;
  EXPECT_TRUE(m.find(-1) == m.end());
  EXPECT_TRUE(cmp_count::calls <= 2 * lg + 2);

  // count / lower_bound / upper_bound / equal_range
  cmp_count::calls = 0;
  EXPECT_EQ(m.count(300), 1u);
  EXPECT_TRUE(cmp_count::calls <= 2 * lg + 2);
  cmp_count::calls = 0;
  EXPECT_EQ(m.lower_bound(300)->first, 300);
  EXPECT_TRUE(cmp_count::calls <= 2 * lg + 2);
  cmp_count::calls = 0;
  EXPECT_EQ(m.upper_bound(300)->first, 301);
  EXPECT_TRUE(cmp_count::calls <= 2 * lg + 2);
  cmp_count::calls = 0;
  cxx14::pair<M::iterator, M::iterator> r = m.equal_range(300);
  EXPECT_EQ(r.first->first, 300);
  EXPECT_TRUE(cmp_count::calls <= 4 * lg + 4);

  // 单次 insert O(log n)
  cmp_count::calls = 0;
  m.insert(M::value_type(N, N));
  EXPECT_TRUE(cmp_count::calls <= 2 * lg + 2);

  // erase(key) O(log n)
  cmp_count::calls = 0;
  EXPECT_EQ(m.erase(300), 1u);
  EXPECT_TRUE(cmp_count::calls <= 2 * lg + 2);

  // hint 插入（正确提示）：摊还 O(1)，仅验证 insert 自身的比较次数
  // （hint 的定位 lower_bound 是 O(log n)，不计入摊还常数）
  typedef cxx14::map<int, int, cmp_count> HM;
  HM h;
  int max_calls = 0;
  for (int i = 0; i < 512; ++i)
  {
    HM::iterator hint = h.lower_bound(i);
    cmp_count::calls = 0;
    h.insert(hint, HM::value_type(i, i));
    if (cmp_count::calls > max_calls)
      max_calls = (int)cmp_count::calls;
  }
  EXPECT_EQ(h.size(), 512u);
  EXPECT_TRUE(max_calls <= 6);

  // multimap：count/equal_range 对数
  typedef cxx14::multimap<int, int, cmp_count> MM;
  MM mm;
  for (int i = 0; i < 256; ++i)
    mm.insert(MM::value_type(i % 16, i));
  cmp_count::calls = 0;
  EXPECT_EQ(mm.count(7), 16u);
  EXPECT_TRUE(cmp_count::calls <= 4 * ilog2_ceil(256) + 4);
  cmp_count::calls = 0;
  cxx14::pair<MM::iterator, MM::iterator> mr = mm.equal_range(7);
  int n = 0;
  for (MM::iterator it = mr.first; it != mr.second; ++it)
    ++n;
  EXPECT_EQ(n, 16);
  EXPECT_TRUE(cmp_count::calls <= 4 * ilog2_ceil(256) + 8);
}

// ---------------------------------------------------------------------------
// 无序容器：插入/查找均摊 O(1)，rehash 摊还 O(n)
// ---------------------------------------------------------------------------
TEST(AssocComplexity, UnorderedAmortizedConstant)
{
  typedef cxx14::unordered_map<int, int, hash_count, eq_count> M;
  const int N = 4096;
  M m;
  hash_count::calls = 0;
  eq_count::calls = 0;
  for (int i = 0; i < N; ++i)
    m.insert(M::value_type(i, i));
  // 均摊：总哈希调用不超过 ~12n（含 rehash 重算的摊还代价）
  EXPECT_TRUE(hash_count::calls <= 12 * N);
  EXPECT_TRUE(eq_count::calls <= 12 * N);

  // 单次 find：哈希 ≤ 2 次（未命中允许一次额外桶判定）、比较 ≤ 2 次
  hash_count::calls = 0;
  eq_count::calls = 0;
  EXPECT_TRUE(m.find(2048) != m.end());
  EXPECT_TRUE(hash_count::calls <= 2);
  EXPECT_TRUE(eq_count::calls <= 2);
  hash_count::calls = 0;
  eq_count::calls = 0;
  EXPECT_TRUE(m.find(-5) == m.end());
  EXPECT_TRUE(hash_count::calls <= 3);
  EXPECT_TRUE(eq_count::calls <= 2);

  // 负载因子约束
  EXPECT_TRUE(m.load_factor() <= m.max_load_factor());

  // reserve 后插入不再触发 rehash：插入前后 bucket_count 不变
  M r;
  r.reserve(2048);
  std::size_t bc = r.bucket_count();
  int changes = 0;
  for (int i = 0; i < 1024; ++i)
  {
    r.insert(M::value_type(i, i));
    if (r.bucket_count() != bc)
    {
      ++changes;
      bc = r.bucket_count();
    }
  }
  EXPECT_EQ(changes, 0);
  EXPECT_TRUE(r.load_factor() <= r.max_load_factor());

  // unordered_multimap 等键查找均摊 O(1)（哈希命中后组内线性）
  typedef cxx14::unordered_multimap<int, int, hash_count, eq_count> MM;
  MM mm;
  for (int i = 0; i < 1024; ++i)
    mm.insert(MM::value_type(i % 64, i));
  hash_count::calls = 0;
  EXPECT_EQ(mm.count(5), 16u);
  EXPECT_TRUE(hash_count::calls <= 40); // 均摊 O(1) 桶定位 + 等键组扫描
}

// ---------------------------------------------------------------------------
// 异常保证：元素拷贝抛出时单元素 insert 不改变容器（强保证）
// ---------------------------------------------------------------------------
TEST(AssocComplexity, InsertExceptionStrongGuarantee)
{
  typedef cxx14::map<int, throw_copy> M;
  M m;
  m.insert(M::value_type(1, throw_copy(10)));
  m.insert(M::value_type(2, throw_copy(20)));
  EXPECT_EQ(m.size(), 2u);

  // 新键插入：mapped 拷贝时抛出 → 容器不变
  throw_copy tmp(30);
  throw_copy::armed = true;
  bool threw = false;
  try
  {
    M::value_type v(3, tmp);
    m.insert(v);
  }
  catch (int)
  {
    threw = true;
  }
  throw_copy::armed = false;
  EXPECT_TRUE(threw);
  EXPECT_EQ(m.size(), 2u);
  EXPECT_EQ(m.count(3), 0u);
  EXPECT_EQ(m.find(1)->second.v, 10);
  EXPECT_EQ(m.find(2)->second.v, 20);

  // 解禁后同一插入成功
  m.insert(M::value_type(3, throw_copy(30)));
  EXPECT_EQ(m.size(), 3u);
  EXPECT_EQ(m.find(3)->second.v, 30);

  // unordered_map 同样强保证
  typedef cxx14::unordered_map<int, throw_copy> UM;
  UM um;
  um.insert(UM::value_type(1, throw_copy(1)));
  throw_copy::armed = true;
  threw = false;
  try
  {
    UM::value_type v(2, tmp);
    um.insert(v);
  }
  catch (int)
  {
    threw = true;
  }
  throw_copy::armed = false;
  EXPECT_TRUE(threw);
  EXPECT_EQ(um.size(), 1u);
}

// ---------------------------------------------------------------------------
// 异常保证：分配失败时 insert 不改变容器且无泄漏
// ---------------------------------------------------------------------------
TEST(AssocComplexity, InsertAllocFailureGuarantee)
{
  typedef cxx14::map<int, int, std::less<int>, fail_alloc<int> > M;
  fail_alloc_state::allocs = 0;
  fail_alloc_state::deallocs = 0;
  {
    M m;
    for (int i = 0; i < 16; ++i)
      m.insert(M::value_type(i, i));
    long alloc_before = fail_alloc_state::allocs;
    fail_alloc_state::armed = true;
    bool threw = false;
    try
    {
      m.insert(M::value_type(100, 100));
    }
    catch (std::bad_alloc &)
    {
      threw = true;
    }
    fail_alloc_state::armed = false;
    EXPECT_TRUE(threw);
    EXPECT_EQ(m.size(), 16u);
    EXPECT_EQ(m.count(100), 0u);
    for (int i = 0; i < 16; ++i)
      EXPECT_EQ(m.find(i)->second, i);
    (void)alloc_before;
  }
  EXPECT_EQ(fail_alloc_state::allocs, fail_alloc_state::deallocs);
}

// ---------------------------------------------------------------------------
// erase 不抛（元素析构不抛时）；空容器 erase 范围也不抛
// ---------------------------------------------------------------------------
TEST(AssocComplexity, EraseNoThrow)
{
  cxx14::map<int, int> m;
  for (int i = 0; i < 10; ++i)
    m.insert(cxx14::map<int, int>::value_type(i, i));
  bool threw = false;
  try
  {
    m.erase(m.begin());
    m.erase(5);
    m.erase(m.cbegin(), m.cend());
    cxx14::multimap<int, int> mm;
    mm.erase(mm.begin(), mm.end());
    cxx14::unordered_map<int, int> um;
    um.insert(cxx14::unordered_map<int, int>::value_type(1, 1));
    um.erase(um.cbegin());
    um.erase(um.cbegin(), um.cend());
  }
  catch (...)
  {
    threw = true;
  }
  EXPECT_FALSE(threw);
  EXPECT_TRUE(m.empty());
}
