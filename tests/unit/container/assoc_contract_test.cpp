/* ===========================================================================
 * 关联容器契约测试（[associative] 23.4）：map / multimap / set / multiset。
 *
 * 黑盒：只 include <cxx14/container/container.hpp>。覆盖契约：
 *   - at()（const/非 const，命中/越界抛出）
 *   - 六个非成员比较运算符（相等/不等/序关系；同大小不同值、不同大小）
 *   - CONTAINER-002：分配器单参构造 + get_allocator
 *   - CONTAINER-003：erase(cbegin()) / erase(const_iterator)
 *   - hint 插入（insert(pos, value)、emplace_hint）及重复键返回值
 *   - tag 载体移动构造（含分配器不传播的 O(n) 复制路径，set/multiset）
 *   - 分配器感知：分配/释放配平
 *   - 透明比较器查找（is_transparent，B 类边界）
 *   - 与 std 的双标准 oracle 差分（同一场景表）
 * =========================================================================== */
#include <gtest/gtest.h>
#include <cxx14/container/container.hpp>

#include <functional>
#include <stdexcept>
#include <string>

#include "assoc_contract_cases.hpp"

namespace
{

// ---------------------------------------------------------------------------
// 分配器：带状态（id 可比），用于验证“分配器不相等时 tag 移动构造走复制”。
// ---------------------------------------------------------------------------
struct stateful_alloc_state
{
  static long allocs;
  static long deallocs;
};

long stateful_alloc_state::allocs = 0;
long stateful_alloc_state::deallocs = 0;

template <typename T>
struct stateful_alloc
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
    typedef stateful_alloc<U> other;
  };

  stateful_alloc() throw() : id(0) {}
  explicit stateful_alloc(int i) throw() : id(i) {}
  template <typename U>
  stateful_alloc(const stateful_alloc<U> &o) throw() : id(o.id)
  {
  }

  pointer allocate(size_type n, const void * = 0)
  {
    ++stateful_alloc_state::allocs;
    return static_cast<pointer>(::operator new(n * sizeof(T)));
  }
  void deallocate(pointer p, size_type)
  {
    ++stateful_alloc_state::deallocs;
    ::operator delete(p);
  }
  size_type max_size() const throw() { return size_type(-1) / sizeof(T); }
};

template <typename T, typename U>
bool operator==(const stateful_alloc<T> &a, const stateful_alloc<U> &b)
{
  return a.id == b.id;
}

template <typename T, typename U>
bool operator!=(const stateful_alloc<T> &a, const stateful_alloc<U> &b)
{
  return a.id != b.id;
}

// at() 越界抛出的探测：命中返回 1，其它异常返回 -1。
template <typename M>
int at_throws(M &m, const typename M::key_type &k)
{
  try
  {
    (void)m.at(k);
  }
  catch (std::out_of_range &)
  {
    return 1;
  }
  catch (...)
  {
    return -1;
  }
  return 0;
}

} // namespace

// ---------------------------------------------------------------------------
// at()：命中与越界（const/非 const 两条路径）
// ---------------------------------------------------------------------------
TEST(AssocContract, MapAt)
{
  cxx14::map<int, int> m;
  m.insert(cxx14::map<int, int>::value_type(1, 10));
  m.insert(cxx14::map<int, int>::value_type(2, 20));

  EXPECT_EQ(m.at(1), 10);
  EXPECT_EQ(m.at(2), 20);
  EXPECT_EQ(at_throws(m, 3), 1);
  EXPECT_EQ(at_throws(m, 0), 1);

  const cxx14::map<int, int> &cm = m;
  EXPECT_EQ(cm.at(1), 10);
  EXPECT_EQ(at_throws(cm, 9), 1);
  // 非 end 且 key_comp(键, 首不小于键的键) 为真的越界路径
  cxx14::map<int, int> g;
  g.insert(cxx14::map<int, int>::value_type(1, 10));
  g.insert(cxx14::map<int, int>::value_type(3, 30));
  const cxx14::map<int, int> &cg = g;
  EXPECT_EQ(at_throws(cg, 2), 1);
  EXPECT_EQ(at_throws(g, 2), 1);
}

// ---------------------------------------------------------------------------
// 比较运算符：map / multimap / set / multiset 六个（相等/不等/序）
// ---------------------------------------------------------------------------
TEST(AssocContract, MapComparisons)
{
  typedef cxx14::map<int, int> M;
  M a, b, c, d;
  a.insert(M::value_type(1, 10));
  a.insert(M::value_type(2, 20));
  b = a;
  EXPECT_TRUE(a == b);
  EXPECT_FALSE(a != b);
  EXPECT_FALSE(a < b);
  EXPECT_FALSE(a > b);
  EXPECT_TRUE(a <= b);
  EXPECT_TRUE(a >= b);

  c = a;
  c.erase(2);
  EXPECT_FALSE(a == c);
  EXPECT_TRUE(a != c);
  EXPECT_FALSE(a < c); // a 更大：前缀相同，a 有额外元素
  EXPECT_TRUE(c < a);
  EXPECT_TRUE(c <= a);
  EXPECT_TRUE(a > c);
  EXPECT_TRUE(a >= c);

  d = a; // 同大小、不同映射值
  d.erase(2);
  d.insert(M::value_type(2, 21));
  EXPECT_FALSE(a == d);
  EXPECT_TRUE(a != d);
  EXPECT_TRUE(a < d); // 分开点处 20 < 21

  M e; // 空
  EXPECT_FALSE(e == a);
  EXPECT_TRUE(e < a);
  EXPECT_TRUE(e <= a);
  EXPECT_TRUE(a > e);
}

TEST(AssocContract, MultimapComparisons)
{
  typedef cxx14::multimap<int, int> MM;
  MM a, b, c;
  a.insert(MM::value_type(1, 10));
  a.insert(MM::value_type(1, 11));
  a.insert(MM::value_type(2, 20));
  b = a;
  EXPECT_TRUE(a == b);
  EXPECT_FALSE(a != b);

  c = a;
  c.erase(c.find(1));
  EXPECT_FALSE(a == c);
  EXPECT_TRUE(a != c);
  // 字典序：a=[(1,10),(1,11),(2,20)]，c=[(1,11),(2,20)]，
  // 首个元素 10 < 11 → a < c（即使 a 更长）
  EXPECT_TRUE(a < c);
  EXPECT_FALSE(c < a);
  EXPECT_TRUE(c > a);
  EXPECT_TRUE(a <= c);
  EXPECT_TRUE(c >= a);
}

TEST(AssocContract, SetComparisons)
{
  typedef cxx14::set<int> S;
  S a, b, c;
  a.insert(1);
  a.insert(2);
  a.insert(3);
  b = a;
  EXPECT_TRUE(a == b);
  EXPECT_FALSE(a != b);
  EXPECT_FALSE(a < b);
  EXPECT_TRUE(a <= b);
  EXPECT_TRUE(a >= b);

  c = a;
  c.erase(3);
  EXPECT_FALSE(a == c);
  EXPECT_TRUE(a != c);
  EXPECT_TRUE(c < a);
  EXPECT_TRUE(c <= a);
  EXPECT_TRUE(a > c);
  EXPECT_TRUE(a >= c);

  S d; // 同大小不同元素
  d.insert(1);
  d.insert(2);
  d.insert(4);
  EXPECT_FALSE(a == d);
  EXPECT_TRUE(a < d);
  EXPECT_TRUE(d > a);
}

TEST(AssocContract, MultisetComparisons)
{
  typedef cxx14::multiset<int> MS;
  MS a, b, c;
  a.insert(1);
  a.insert(1);
  a.insert(2);
  b = a;
  EXPECT_TRUE(a == b);
  EXPECT_FALSE(a != b);

  c = a;
  c.erase(c.find(2));
  EXPECT_FALSE(a == c);
  EXPECT_TRUE(a != c);
  EXPECT_TRUE(c < a);
  EXPECT_TRUE(a > c);
  EXPECT_TRUE(a >= c);
  EXPECT_TRUE(c <= a);
}

// ---------------------------------------------------------------------------
// CONTAINER-002：分配器单参构造 + get_allocator（关联容器四类）
// ---------------------------------------------------------------------------
TEST(AssocContract, AllocatorOnlyConstructor)
{
  cxx14::map<int, int> m((cxx14::map<int, int>::allocator_type()));
  EXPECT_TRUE(m.empty());
  EXPECT_TRUE((m.get_allocator() == cxx14::map<int, int>::allocator_type()));

  cxx14::multimap<int, int> mm((cxx14::multimap<int, int>::allocator_type()));
  EXPECT_TRUE(mm.empty());
  EXPECT_TRUE((mm.get_allocator() ==
               cxx14::multimap<int, int>::allocator_type()));

  cxx14::set<int> s((cxx14::set<int>::allocator_type()));
  EXPECT_TRUE(s.empty());
  EXPECT_TRUE((s.get_allocator() == cxx14::set<int>::allocator_type()));

  cxx14::multiset<int> ms((cxx14::multiset<int>::allocator_type()));
  EXPECT_TRUE(ms.empty());
  EXPECT_TRUE((ms.get_allocator() == cxx14::multiset<int>::allocator_type()));

  // 分配器扩展拷贝构造
  cxx14::set<int> src;
  src.insert(7);
  cxx14::set<int> dst(src, cxx14::set<int>::allocator_type());
  EXPECT_EQ(dst.size(), 1u);
  EXPECT_EQ(*dst.begin(), 7);
}

// ---------------------------------------------------------------------------
// CONTAINER-003：erase(cbegin()) / erase(const_iterator) 存在且返回下一元素
// ---------------------------------------------------------------------------
TEST(AssocContract, EraseCbegin)
{
  {
    cxx14::map<int, int> m;
    m.insert(cxx14::map<int, int>::value_type(1, 1));
    m.insert(cxx14::map<int, int>::value_type(2, 2));
    m.insert(cxx14::map<int, int>::value_type(3, 3));
    cxx14::map<int, int>::const_iterator next = m.erase(m.cbegin());
    EXPECT_EQ(m.size(), 2u);
    ASSERT_TRUE(next != m.end());
    EXPECT_EQ(next->first, 2);
    EXPECT_EQ(m.count(1), 0u);
  }
  {
    cxx14::multimap<int, int> m;
    m.insert(cxx14::multimap<int, int>::value_type(1, 1));
    m.insert(cxx14::multimap<int, int>::value_type(1, 2));
    cxx14::multimap<int, int>::const_iterator next = m.erase(m.cbegin());
    EXPECT_EQ(m.size(), 1u);
    ASSERT_TRUE(next != m.end());
    EXPECT_EQ(m.count(1), 1u);
  }
  {
    cxx14::set<int> s;
    s.insert(1);
    s.insert(2);
    cxx14::set<int>::const_iterator next = s.erase(s.cbegin());
    EXPECT_EQ(s.size(), 1u);
    ASSERT_TRUE(next != s.end());
    EXPECT_EQ(*next, 2);
  }
  {
    cxx14::multiset<int> s;
    s.insert(1);
    s.insert(1);
    cxx14::multiset<int>::const_iterator next = s.erase(s.cbegin());
    EXPECT_EQ(s.size(), 1u);
    ASSERT_TRUE(next != s.end());
    EXPECT_EQ(*next, 1);
  }
}

// ---------------------------------------------------------------------------
// hint 插入：insert(pos, value) 与 emplace_hint；返回迭代器可用
// ---------------------------------------------------------------------------
TEST(AssocContract, HintInsert)
{
  typedef cxx14::map<int, int> M;
  M m;
  for (int i = 0; i < 10; ++i)
    m.insert(M::value_type(i * 2, i)); // 0,2,4,...
  // 正确提示：在 5 之后（即 6 的位置）插入 5
  M::iterator it = m.insert(m.find(6), M::value_type(5, 50));
  EXPECT_EQ(it->first, 5);
  EXPECT_EQ(m.size(), 11u);
  // end() 提示（追加最大键）
  M::iterator it2 = m.insert(m.end(), M::value_type(100, 1));
  EXPECT_EQ(it2->first, 100);
  EXPECT_EQ(m.size(), 12u);
  // 已存在键：hint 版本返回已有元素且不插入
  M::iterator it3 = m.insert(m.begin(), M::value_type(5, 999));
  EXPECT_EQ(it3->first, 5);
  EXPECT_EQ(it3->second, 50);
  EXPECT_EQ(m.size(), 12u);
  // emplace_hint 正确提示
  M::iterator it4 = m.emplace_hint(m.find(5), 7, 70);
  EXPECT_EQ(it4->first, 7);
  EXPECT_EQ(m.size(), 13u);

  // multimap：hint 插入重复键
  typedef cxx14::multimap<int, int> MM;
  MM mm;
  mm.insert(MM::value_type(1, 1));
  mm.insert(MM::value_type(1, 2));
  MM::iterator mit = mm.insert(mm.end(), MM::value_type(1, 3));
  EXPECT_EQ(mit->first, 1);
  EXPECT_EQ(mm.size(), 3u);
  EXPECT_EQ(mm.count(1), 3u);

  // multimap 同大小但元素不同：operator== 的 equal 返回 false 分支
  {
    cxx14::multimap<int, int> x, y;
    x.insert(cxx14::multimap<int, int>::value_type(1, 10));
    x.insert(cxx14::multimap<int, int>::value_type(2, 20));
    y.insert(cxx14::multimap<int, int>::value_type(1, 10));
    y.insert(cxx14::multimap<int, int>::value_type(2, 21));
    EXPECT_FALSE(x == y);
    EXPECT_TRUE(x != y);
    y.erase(2);
    y.insert(cxx14::multimap<int, int>::value_type(2, 20));
    EXPECT_TRUE(x == y);
  }

  // set/multiset hint
  typedef cxx14::set<int> S;
  S s;
  s.insert(1);
  s.insert(3);
  S::iterator sit = s.insert(s.find(3), 2);
  EXPECT_EQ(*sit, 2);
  EXPECT_EQ(s.size(), 3u);
  S::iterator sit2 = s.emplace_hint(s.end(), 4);
  EXPECT_EQ(*sit2, 4);
  typedef cxx14::multiset<int> MS;
  MS ms;
  ms.insert(1);
  MS::iterator msit = ms.insert(ms.end(), 1);
  EXPECT_EQ(*msit, 1);
  EXPECT_EQ(ms.count(1), 2u);
}

// ---------------------------------------------------------------------------
// tag 载体移动构造（分配器不传播：O(n) 复制路径）
// ---------------------------------------------------------------------------
TEST(AssocContract, AllocatorExtendedTagMove)
{
  typedef cxx14::set<int, std::less<int>, stateful_alloc<int> > S;
  {
    S src((S::allocator_type(1)));
    for (int i = 0; i < 5; ++i)
      src.insert(i);
    // 分配器不相等 → 复制元素并清空源（O(n) 路径）
    S dst(cxx14::tag<S>(src), S::allocator_type(2));
    EXPECT_EQ(dst.size(), 5u);
    EXPECT_TRUE(src.empty());
    EXPECT_EQ(dst.get_allocator().id, 2);
    // 分配器相等 → swap 路径
    S src2((S::allocator_type(3)));
    src2.insert(9);
    S dst2(cxx14::tag<S>(src2), S::allocator_type(3));
    EXPECT_EQ(dst2.size(), 1u);
    EXPECT_TRUE(src2.empty());
  }
  typedef cxx14::multiset<int, std::less<int>, stateful_alloc<int> > MS;
  {
    MS src((MS::allocator_type(1)));
    src.insert(1);
    src.insert(1);
    src.insert(2);
    MS dst(cxx14::tag<MS>(src), MS::allocator_type(2));
    EXPECT_EQ(dst.size(), 3u);
    EXPECT_EQ(dst.count(1), 2u);
    EXPECT_TRUE(src.empty());
    MS src2((MS::allocator_type(3)));
    src2.insert(5);
    MS dst2(cxx14::tag<MS>(src2), MS::allocator_type(3));
    EXPECT_EQ(dst2.size(), 1u);
    EXPECT_TRUE(src2.empty());
  }
  EXPECT_EQ(stateful_alloc_state::allocs, stateful_alloc_state::deallocs);
}

// ---------------------------------------------------------------------------
// tag 载体自赋值：`m = cxx14::tag<M>(m)` 不破坏容器（标准自移动赋值边界）
// ---------------------------------------------------------------------------
TEST(AssocContract, SelfTagAssignment)
{
  cxx14::map<int, int> m;
  m.insert(cxx14::map<int, int>::value_type(1, 10));
  m.insert(cxx14::map<int, int>::value_type(2, 20));
  m = cxx14::tag<cxx14::map<int, int> >(m);
  EXPECT_EQ(m.size(), 2u);
  EXPECT_EQ(m.find(1)->second, 10);

  cxx14::multimap<int, int> mm;
  mm.insert(cxx14::multimap<int, int>::value_type(1, 10));
  mm.insert(cxx14::multimap<int, int>::value_type(1, 11));
  mm = cxx14::tag<cxx14::multimap<int, int> >(mm);
  EXPECT_EQ(mm.size(), 2u);
  EXPECT_EQ(mm.count(1), 2u);

  cxx14::set<int> s;
  s.insert(1);
  s.insert(2);
  s = cxx14::tag<cxx14::set<int> >(s);
  EXPECT_EQ(s.size(), 2u);
  EXPECT_TRUE(s.count(1) == 1u);

  cxx14::multiset<int> ms;
  ms.insert(1);
  ms.insert(1);
  ms = cxx14::tag<cxx14::multiset<int> >(ms);
  EXPECT_EQ(ms.size(), 2u);
  EXPECT_EQ(ms.count(1), 2u);
}

// ---------------------------------------------------------------------------
// 分配器配平（构造/插入/拷贝/交换/清空后 allocs == deallocs）
// ---------------------------------------------------------------------------
TEST(AssocContract, AllocatorBalance)
{
  typedef cxx14::map<int, int, std::less<int>, stateful_alloc<int> > M;
  long a0 = stateful_alloc_state::allocs;
  long d0 = stateful_alloc_state::deallocs;
  {
    M m;
    for (int i = 0; i < 64; ++i)
      m.insert(M::value_type(i, i));
    M c(m);
    M t;
    t = c;
    c.swap(t);
    t.clear();
    EXPECT_EQ(m.size(), 64u);
  }
  EXPECT_EQ(stateful_alloc_state::allocs - a0,
            stateful_alloc_state::deallocs - d0);
}

// ---------------------------------------------------------------------------
// 透明比较器查找（B 类边界：仅有序容器，C++14 语义）
// ---------------------------------------------------------------------------
namespace
{
struct transparent_less
{
  typedef void is_transparent;
  bool operator()(int a, int b) const { return a < b; }
  bool operator()(int a, long b) const { return a < b; }
  bool operator()(long a, int b) const { return a < b; }
  bool operator()(long a, long b) const { return a < b; }
};
} // namespace

TEST(AssocContract, TransparentComparatorLookup)
{
  typedef cxx14::map<int, int, transparent_less> M;
  M m;
  m.insert(M::value_type(1, 10));
  m.insert(M::value_type(2, 20));
  m.insert(M::value_type(3, 30));
  long k = 2; // 异构键类型
  M::const_iterator it = m.find(k);
  ASSERT_TRUE(it != m.end());
  EXPECT_EQ(it->second, 20);
  EXPECT_EQ(m.count(k), 1u);
  EXPECT_EQ(m.lower_bound(k)->first, 2);
  EXPECT_EQ(m.upper_bound(k)->first, 3);
  cxx14::pair<M::const_iterator, M::const_iterator> r = m.equal_range(k);
  EXPECT_EQ(r.second->first, 3);

  typedef cxx14::set<int, transparent_less> S;
  S s;
  s.insert(1);
  s.insert(5);
  long k2 = 5;
  EXPECT_EQ(s.count(k2), 1u);
  EXPECT_TRUE(s.find(k2) != s.end());
}

// ---------------------------------------------------------------------------
// oracle 双标准差分：关联容器关键语义（cxx14 C++98 侧）
// ---------------------------------------------------------------------------
namespace
{

typedef cxx14::map<int, int> MapII;
typedef cxx14::multimap<int, int> MultiMapII;
typedef cxx14::set<int> SetI;
typedef cxx14::multiset<int> MultiSetI;

int c_map_size3()
{
  MapII m;
  m.insert(MapII::value_type(1, 10));
  m.insert(MapII::value_type(2, 20));
  m.insert(MapII::value_type(3, 30));
  return (int)m.size();
}
int c_map_dup_insert_bool()
{
  MapII m;
  m.insert(MapII::value_type(1, 10));
  return m.insert(MapII::value_type(1, 99)).second ? 1 : 0;
}
int c_map_count_hit()
{
  MapII m;
  m.insert(MapII::value_type(1, 10));
  m.insert(MapII::value_type(2, 20));
  return (int)m.count(2);
}
int c_map_count_miss()
{
  MapII m;
  m.insert(MapII::value_type(1, 10));
  return (int)m.count(9);
}
int c_map_subscript_default()
{
  MapII m;
  return m[7];
}
int c_map_subscript_assign()
{
  MapII m;
  m[7] = 42;
  return m[7];
}
int c_map_at_valid()
{
  MapII m;
  m.insert(MapII::value_type(4, 40));
  return m.at(4);
}
int c_map_at_throw()
{
  MapII m;
  try
  {
    (void)m.at(8);
  }
  catch (std::out_of_range &)
  {
    return 1;
  }
  catch (...)
  {
    return -1;
  }
  return 0;
}
int c_map_erase_key_ret()
{
  MapII m;
  m.insert(MapII::value_type(1, 10));
  m.insert(MapII::value_type(2, 20));
  return (int)m.erase(1);
}
int c_map_erase_iter_next_key()
{
  MapII m;
  m.insert(MapII::value_type(1, 10));
  m.insert(MapII::value_type(2, 20));
  MapII::iterator it = m.erase(m.begin());
  return it == m.end() ? -1 : it->first;
}
int c_map_lower_bound_key()
{
  MapII m;
  for (int i = 0; i < 10; i += 2)
    m.insert(MapII::value_type(i, i));
  MapII::iterator it = m.lower_bound(5);
  return it == m.end() ? -1 : it->first;
}
int c_map_upper_bound_key()
{
  MapII m;
  for (int i = 0; i < 10; i += 2)
    m.insert(MapII::value_type(i, i));
  MapII::iterator it = m.upper_bound(4);
  return it == m.end() ? -1 : it->first;
}
int c_map_equal_range_len()
{
  MapII m;
  for (int i = 0; i < 10; i += 2)
    m.insert(MapII::value_type(i, i));
  cxx14::pair<MapII::iterator, MapII::iterator> r = m.equal_range(4);
  int n = 0;
  for (MapII::iterator it = r.first; it != r.second; ++it)
    ++n;
  return n;
}
int c_map_cmp_eq()
{
  MapII a, b;
  a.insert(MapII::value_type(1, 10));
  b.insert(MapII::value_type(1, 10));
  return (a == b) ? 1 : 0;
}
int c_map_cmp_ne()
{
  MapII a, b;
  a.insert(MapII::value_type(1, 10));
  a.insert(MapII::value_type(2, 20));
  b.insert(MapII::value_type(1, 10));
  return (a != b) ? 1 : 0;
}
int c_map_cmp_lt()
{
  MapII a, b;
  a.insert(MapII::value_type(1, 10));
  b.insert(MapII::value_type(1, 11));
  return (a < b) ? 1 : 0;
}
int c_map_copy_eq()
{
  MapII a;
  a.insert(MapII::value_type(1, 10));
  MapII b(a);
  return (a == b) ? 1 : 0;
}
int c_map_assign_eq()
{
  MapII a;
  a.insert(MapII::value_type(1, 10));
  MapII b;
  b.insert(MapII::value_type(9, 90));
  b = a;
  return (b == a && b.size() == 1) ? 1 : 0;
}
int c_map_swap_sizes()
{
  MapII a;
  a.insert(MapII::value_type(1, 10));
  MapII b;
  b.insert(MapII::value_type(2, 20));
  b.insert(MapII::value_type(3, 30));
  a.swap(b);
  return (int)(a.size() * 10 + b.size());
}
int c_map_range_insert_size()
{
  MapII::value_type arr[3] = { MapII::value_type(1, 1),
                               MapII::value_type(2, 2),
                               MapII::value_type(3, 3) };
  MapII m;
  m.insert(arr, arr + 3);
  return (int)m.size();
}
int c_map_tag_move_size()
{
  MapII src;
  src.insert(MapII::value_type(1, 10));
  src.insert(MapII::value_type(2, 20));
  MapII dst((cxx14::tag<MapII>(src)));
  return (int)dst.size();
}
int c_map_first_key()
{
  MapII m;
  m.insert(MapII::value_type(5, 50));
  m.insert(MapII::value_type(1, 10));
  return m.begin()->first;
}
int c_map_last_key()
{
  MapII m;
  m.insert(MapII::value_type(5, 50));
  m.insert(MapII::value_type(1, 10));
  return m.rbegin()->first;
}
int c_map_reverse_sum()
{
  MapII m;
  for (int i = 1; i <= 4; ++i)
    m.insert(MapII::value_type(i, i));
  int s = 0;
  for (MapII::reverse_iterator it = m.rbegin(); it != m.rend(); ++it)
    s += it->first;
  return s;
}
int c_map_hint_insert_size()
{
  MapII m;
  for (int i = 0; i < 10; ++i)
    m.insert(MapII::value_type(i * 2, i));
  m.insert(m.find(6), MapII::value_type(5, 5));
  return (int)m.size();
}
int c_map_emplace_hint_size()
{
  MapII m;
  m.insert(MapII::value_type(1, 10));
  m.insert(MapII::value_type(3, 30));
  m.emplace_hint(m.find(3), 2, 20);
  return (int)m.size();
}
int c_map_value_type_second()
{
  MapII m;
  m.insert(MapII::value_type(1, 10));
  return m.begin()->second;
}
int c_map_clear_size()
{
  MapII m;
  m.insert(MapII::value_type(1, 10));
  m.clear();
  return (int)m.size();
}
int c_map_empty_size()
{
  MapII m;
  return m.empty() ? 1 : 0;
}
int c_mmap_count_dup()
{
  MultiMapII m;
  m.insert(MultiMapII::value_type(1, 10));
  m.insert(MultiMapII::value_type(1, 11));
  m.insert(MultiMapII::value_type(1, 12));
  return (int)m.count(1);
}
int c_mmap_equal_range_len()
{
  MultiMapII m;
  m.insert(MultiMapII::value_type(1, 10));
  m.insert(MultiMapII::value_type(1, 11));
  cxx14::pair<MultiMapII::iterator, MultiMapII::iterator> r =
      m.equal_range(1);
  int n = 0;
  for (MultiMapII::iterator it = r.first; it != r.second; ++it)
    ++n;
  return n;
}
int c_mmap_erase_key_ret()
{
  MultiMapII m;
  m.insert(MultiMapII::value_type(1, 10));
  m.insert(MultiMapII::value_type(2, 20));
  m.insert(MultiMapII::value_type(2, 21));
  return (int)m.erase(2);
}
int c_mmap_cmp_eq()
{
  MultiMapII a, b;
  a.insert(MultiMapII::value_type(1, 10));
  a.insert(MultiMapII::value_type(1, 11));
  b = a;
  return (a == b) ? 1 : 0;
}
int c_mmap_cmp_ne()
{
  MultiMapII a, b;
  a.insert(MultiMapII::value_type(1, 10));
  a.insert(MultiMapII::value_type(1, 11));
  b.insert(MultiMapII::value_type(1, 10));
  return (a != b) ? 1 : 0;
}
int c_set_size_unique()
{
  SetI s;
  s.insert(1);
  s.insert(1);
  s.insert(2);
  return (int)s.size();
}
int c_set_dup_insert()
{
  SetI s;
  s.insert(1);
  return s.insert(1).second ? 1 : 0;
}
int c_set_count()
{
  SetI s;
  s.insert(3);
  return (int)s.count(3);
}
int c_set_erase_cbegin_next()
{
  SetI s;
  s.insert(1);
  s.insert(2);
  SetI::iterator it = s.erase(s.begin());
  return it == s.end() ? -1 : *it;
}
int c_set_cmp_lt()
{
  SetI a, b;
  a.insert(1);
  b.insert(2);
  return (a < b) ? 1 : 0;
}
int c_set_swap()
{
  SetI a, b;
  a.insert(1);
  b.insert(2);
  b.insert(3);
  a.swap(b);
  return (int)(a.size() * 10 + b.size());
}
int c_mset_count_dup()
{
  MultiSetI s;
  s.insert(1);
  s.insert(1);
  s.insert(1);
  s.insert(2);
  return (int)s.count(1);
}
int c_mset_cmp_ne()
{
  MultiSetI a, b;
  a.insert(1);
  a.insert(1);
  b.insert(1);
  return (a != b) ? 1 : 0;
}
int c_mset_erase_key_ret()
{
  MultiSetI s;
  s.insert(1);
  s.insert(1);
  s.insert(2);
  return (int)s.erase(1);
}
int c_map_key_comp_lt()
{
  MapII m;
  return m.key_comp()(1, 2) ? 1 : 0;
}
int c_map_value_comp_lt()
{
  MapII m;
  return m.value_comp()(MapII::value_type(1, 2),
                        MapII::value_type(1, 3))
             ? 1
             : 0;
}
int c_map_wrong_value_eq()
{
  MapII a, b;
  a.insert(MapII::value_type(1, 10));
  b.insert(MapII::value_type(1, 11));
  return (a == b) ? 1 : 0;
}
int c_map_insert_dup_size()
{
  MapII m;
  m.insert(MapII::value_type(1, 10));
  m.insert(MapII::value_type(1, 99));
  return (int)m.size();
}

#define TT_ASSOC_LOCAL_CASE(name) { #name, c_##name() },
static const TT_ASSOC_CASE tt_local_cases[] = {
    TT_ASSOC_LOCAL_CASE(map_size3)
    TT_ASSOC_LOCAL_CASE(map_dup_insert_bool)
    TT_ASSOC_LOCAL_CASE(map_count_hit)
    TT_ASSOC_LOCAL_CASE(map_count_miss)
    TT_ASSOC_LOCAL_CASE(map_subscript_default)
    TT_ASSOC_LOCAL_CASE(map_subscript_assign)
    TT_ASSOC_LOCAL_CASE(map_at_valid)
    TT_ASSOC_LOCAL_CASE(map_at_throw)
    TT_ASSOC_LOCAL_CASE(map_erase_key_ret)
    TT_ASSOC_LOCAL_CASE(map_erase_iter_next_key)
    TT_ASSOC_LOCAL_CASE(map_lower_bound_key)
    TT_ASSOC_LOCAL_CASE(map_upper_bound_key)
    TT_ASSOC_LOCAL_CASE(map_equal_range_len)
    TT_ASSOC_LOCAL_CASE(map_cmp_eq)
    TT_ASSOC_LOCAL_CASE(map_cmp_ne)
    TT_ASSOC_LOCAL_CASE(map_cmp_lt)
    TT_ASSOC_LOCAL_CASE(map_copy_eq)
    TT_ASSOC_LOCAL_CASE(map_assign_eq)
    TT_ASSOC_LOCAL_CASE(map_swap_sizes)
    TT_ASSOC_LOCAL_CASE(map_range_insert_size)
    TT_ASSOC_LOCAL_CASE(map_tag_move_size)
    TT_ASSOC_LOCAL_CASE(map_first_key)
    TT_ASSOC_LOCAL_CASE(map_last_key)
    TT_ASSOC_LOCAL_CASE(map_reverse_sum)
    TT_ASSOC_LOCAL_CASE(map_hint_insert_size)
    TT_ASSOC_LOCAL_CASE(map_emplace_hint_size)
    TT_ASSOC_LOCAL_CASE(map_value_type_second)
    TT_ASSOC_LOCAL_CASE(map_clear_size)
    TT_ASSOC_LOCAL_CASE(map_empty_size)
    TT_ASSOC_LOCAL_CASE(mmap_count_dup)
    TT_ASSOC_LOCAL_CASE(mmap_equal_range_len)
    TT_ASSOC_LOCAL_CASE(mmap_erase_key_ret)
    TT_ASSOC_LOCAL_CASE(mmap_cmp_eq)
    TT_ASSOC_LOCAL_CASE(mmap_cmp_ne)
    TT_ASSOC_LOCAL_CASE(set_size_unique)
    TT_ASSOC_LOCAL_CASE(set_dup_insert)
    TT_ASSOC_LOCAL_CASE(set_count)
    TT_ASSOC_LOCAL_CASE(set_erase_cbegin_next)
    TT_ASSOC_LOCAL_CASE(set_cmp_lt)
    TT_ASSOC_LOCAL_CASE(set_swap)
    TT_ASSOC_LOCAL_CASE(mset_count_dup)
    TT_ASSOC_LOCAL_CASE(mset_cmp_ne)
    TT_ASSOC_LOCAL_CASE(mset_erase_key_ret)
    TT_ASSOC_LOCAL_CASE(map_key_comp_lt)
    TT_ASSOC_LOCAL_CASE(map_value_comp_lt)
    TT_ASSOC_LOCAL_CASE(map_wrong_value_eq)
    TT_ASSOC_LOCAL_CASE(map_insert_dup_size)
};
#undef TT_ASSOC_LOCAL_CASE

const int tt_local_count =
    (int)(sizeof(tt_local_cases) / sizeof(tt_local_cases[0]));

} // namespace

/* 双标准差分：cxx14（C++98 编译）与 std（C++14 编译参考库）逐项一致。 */
TEST(AssocContract, OracleCasesMatchStd)
{
  const TT_ASSOC_CASE *std_cases = tt_assoc_std_cases();
  const int std_count = tt_assoc_std_count();
  ASSERT_EQ(tt_local_count, std_count);
  for (int i = 0; i < std_count; ++i)
  {
    EXPECT_STREQ(tt_local_cases[i].name, std_cases[i].name) << "case #" << i;
    EXPECT_EQ(tt_local_cases[i].value, std_cases[i].value)
        << tt_local_cases[i].name;
  }
}

// ---------------------------------------------------------------------------
// B-CONTAINER-R3-004（Wave-3）：观察器契约具体化用例（原证据列通配符）。
// ---------------------------------------------------------------------------
namespace
{
// 有状态比较器：key_comp() 返回构造时副本，value_comp() 按 key 比较。
struct reverse_less
{
  bool operator()(int a, int b) const { return a > b; }
};
} // namespace

TEST(AssocContract, Observers)
{
  typedef cxx14::map<int, int, reverse_less> M;
  M m;
  m.insert(M::value_type(1, 10));
  m.insert(M::value_type(3, 30));
  m.insert(M::value_type(2, 20));

  M::key_compare kc = m.key_comp();
  EXPECT_TRUE(kc(3, 1));          // reverse_less：3 排在 1 前
  EXPECT_FALSE(kc(1, 3));

  M::value_compare vc = m.value_comp();
  EXPECT_TRUE(vc(M::value_type(3, 0), M::value_type(1, 0)));
  EXPECT_FALSE(vc(M::value_type(1, 99), M::value_type(3, 0)));

  // 迭代序与比较器一致（降序）
  EXPECT_EQ(3, m.begin()->first);
  EXPECT_EQ(1, m.rbegin()->first);

  // set 的 key_comp/value_comp 同源
  typedef cxx14::set<int, reverse_less> S;
  S s;
  s.insert(2);
  s.insert(5);
  S::key_compare skc = s.key_comp();
  S::value_compare svc = s.value_comp();
  EXPECT_TRUE(skc(5, 2));
  EXPECT_TRUE(svc(5, 2));
  EXPECT_EQ(5, *s.begin());
}
