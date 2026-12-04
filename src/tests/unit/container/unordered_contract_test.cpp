/* ===========================================================================
 * 无序关联容器契约测试（[unord] 23.5）：
 * unordered_map / unordered_multimap / unordered_set / unordered_multiset。
 *
 * 黑盒：只 include <cxx14/container/container.hpp>。覆盖契约：
 *   - 桶接口：bucket_count / max_bucket_count / bucket_size / bucket(key)
 *   - 局部迭代器：begin(n)/end(n)/cbegin(n)/cend(n)（const/非 const）
 *   - 哈希策略：load_factor / max_load_factor / rehash / reserve 不变式
 *   - 迭代器失效边界：rehash 后**引用/指针仍有效**，元素仍可查；reserve 后
 *     未触发 rehash 时既有迭代器保持有效
 *   - 观察器：hash_function / key_eq（含带状态哈希）
 *   - 六个比较运算符（无序容器只有 == / !=；同大小不同元素、不同大小）
 *   - 多值容器等键相邻（equal_range 连续段语义）
 *   - CONTAINER-002：分配器单参构造 + get_allocator
 *   - oracle 双标准差分（同一场景表）
 * =========================================================================== */
#include <gtest/gtest.h>
#include <cxx14/cxx14.hpp>

#include <cstddef>
#include <functional>
#include <typeinfo>

#include "unordered_contract_cases.hpp"

namespace
{

// 带状态哈希 / 相等谓词（验证 hash_function()/key_eq() 可观察语义）。
struct state_hash
{
  int seed;
  explicit state_hash(int s = 0) : seed(s) {}
  std::size_t operator()(int v) const
  {
    return (std::size_t)(v * 131 + seed);
  }
};

struct mod_eq
{
  int mod;
  explicit mod_eq(int m = 1000000) : mod(m) {}
  bool operator()(int a, int b) const
  {
    return a % mod == b % mod;
  }
};

} // namespace

// ---------------------------------------------------------------------------
// 桶接口：bucket_count/bucket_size/bucket(key)/max_bucket_count
// ---------------------------------------------------------------------------
TEST(UnorderedContract, BucketInterface)
{
  typedef cxx14::unordered_map<int, int> M;
  M m;
  EXPECT_TRUE(m.bucket_count() >= 1u);
  EXPECT_TRUE(m.max_bucket_count() >= m.bucket_count());

  for (int i = 0; i < 20; ++i)
    m.insert(M::value_type(i, i * 10));
  EXPECT_EQ(m.size(), 20u);
  EXPECT_TRUE(m.bucket_count() >= 20u / 2); // 不超过 max_load_factor 隐含下界

  std::size_t sum = 0;
  for (M::size_type b = 0; b < m.bucket_count(); ++b)
    sum += m.bucket_size(b);
  EXPECT_EQ(sum, m.size());

  for (M::const_iterator it = m.begin(); it != m.end(); ++it)
  {
    M::size_type b = m.bucket(it->first);
    EXPECT_TRUE(b < m.bucket_count());
    EXPECT_TRUE(m.bucket_size(b) >= 1u);
  }
}

// ---------------------------------------------------------------------------
// 局部迭代器：非 const/const 各三对；每个桶遍历元素数 == bucket_size
// ---------------------------------------------------------------------------
TEST(UnorderedContract, LocalIterators)
{
  typedef cxx14::unordered_map<int, int> M;
  M m;
  for (int i = 0; i < 40; ++i)
    m.insert(M::value_type(i, i));

  std::size_t via_local = 0;
  for (M::size_type b = 0; b < m.bucket_count(); ++b)
  {
    std::size_t n = 0;
    for (M::local_iterator it = m.begin(b); it != m.end(b); ++it)
      ++n;
    EXPECT_EQ(n, (std::size_t)m.bucket_size(b));
    via_local += n;

    const M &cm = m;
    std::size_t nc = 0;
    for (M::const_local_iterator it2 = cm.begin(b); it2 != cm.end(b); ++it2)
      ++nc;
    EXPECT_EQ(nc, n);
    std::size_t nc2 = 0;
    for (M::const_local_iterator it3 = cm.cbegin(b); it3 != cm.cend(b); ++it3)
      ++nc2;
    EXPECT_EQ(nc2, n);
  }
  EXPECT_EQ(via_local, m.size());

  // unordered_multimap 的局部迭代器（重复键同桶）
  typedef cxx14::unordered_multimap<int, int> MM;
  MM mm;
  mm.insert(MM::value_type(1, 1));
  mm.insert(MM::value_type(1, 2));
  mm.insert(MM::value_type(2, 3));
  std::size_t total = 0;
  for (MM::size_type b = 0; b < mm.bucket_count(); ++b)
  {
    std::size_t n = 0;
    for (MM::local_iterator it = mm.begin(b); it != mm.end(b); ++it)
      ++n;
    EXPECT_EQ(n, (std::size_t)mm.bucket_size(b));
    total += n;
    const MM &cmm = mm;
    std::size_t nc = 0;
    for (MM::const_local_iterator it = cmm.begin(b); it != cmm.end(b); ++it)
      ++nc;
    EXPECT_EQ(nc, n);
    std::size_t nc2 = 0;
    for (MM::const_local_iterator it = cmm.cbegin(b); it != cmm.cend(b); ++it)
      ++nc2;
    EXPECT_EQ(nc2, n);
  }
  EXPECT_EQ(total, mm.size());
}

// ---------------------------------------------------------------------------
// 哈希策略：load_factor / max_load_factor / rehash / reserve 不变式
// ---------------------------------------------------------------------------
TEST(UnorderedContract, HashPolicy)
{
  typedef cxx14::unordered_map<int, int> M;
  M m;
  EXPECT_TRUE(m.load_factor() >= 0.0f);
  EXPECT_TRUE(m.max_load_factor() > 0.0f);
  EXPECT_TRUE(m.load_factor() <= m.max_load_factor());

  for (int i = 0; i < 100; ++i)
    m.insert(M::value_type(i, i));
  EXPECT_TRUE(m.load_factor() <= m.max_load_factor());
  EXPECT_TRUE(m.bucket_count() >=
              (std::size_t)(m.size() / m.max_load_factor()));

  // reserve：桶数至少满足 n / max_load_factor
  M r;
  r.reserve(500);
  EXPECT_TRUE(r.bucket_count() >=
              (std::size_t)(500 / r.max_load_factor()));
  EXPECT_TRUE(r.load_factor() <= r.max_load_factor());

  // rehash：桶数下界，元素仍可查
  M h;
  for (int i = 0; i < 50; ++i)
    h.insert(M::value_type(i, i));
  std::size_t bc = h.bucket_count();
  h.rehash(bc * 4);
  EXPECT_TRUE(h.bucket_count() >= bc * 4);
  EXPECT_TRUE(h.load_factor() <= h.max_load_factor());
  for (int i = 0; i < 50; ++i)
    EXPECT_EQ(h.count(i), 1u);

  // max_load_factor 上调后插入不超限
  M l;
  l.max_load_factor(4.0f);
  EXPECT_TRUE(l.max_load_factor() >= 4.0f);
  for (int i = 0; i < 100; ++i)
    l.insert(M::value_type(i, i));
  EXPECT_TRUE(l.load_factor() <= l.max_load_factor());

  // max_load_factor 下调后，桶数应随下一次插入增长到不超限
  l.max_load_factor(0.5f);
  for (int i = 100; i < 400; ++i)
    l.insert(M::value_type(i, i));
  EXPECT_TRUE(l.load_factor() <= l.max_load_factor());
}

// ---------------------------------------------------------------------------
// 迭代器失效边界：rehash 后引用/指针仍有效；reserve 后未 rehash 时迭代器有效
// ---------------------------------------------------------------------------
TEST(UnorderedContract, IteratorValidity)
{
  typedef cxx14::unordered_map<int, int> M;
  M m;
  for (int i = 0; i < 10; ++i)
    m.insert(M::value_type(i, i * 10));
  M::iterator it = m.find(3);
  ASSERT_TRUE(it != m.end());
  int *p = &it->second;
  M::size_type bc = m.bucket_count();

  // rehash：迭代器失效（标准），但引用/指针保持有效
  m.rehash(bc * 8);
  *p = 999;
  EXPECT_EQ(m.find(3)->second, 999);
  EXPECT_EQ(m.at(3), 999);
  EXPECT_EQ(m.size(), 10u);

  // reserve 后桶数足够，插入不触发 rehash：既有迭代器仍应有效
  M q;
  q.reserve(100);
  q.insert(M::value_type(1, 10));
  M::iterator qit = q.find(1);
  ASSERT_TRUE(qit != q.end());
  q.insert(M::value_type(2, 20)); // 远低于 load factor，不触发 rehash
  EXPECT_EQ(qit->first, 1);
  EXPECT_EQ(qit->second, 10);
  EXPECT_EQ(q.size(), 2u);
}

// ---------------------------------------------------------------------------
// 观察器：hash_function / key_eq（带状态）
// ---------------------------------------------------------------------------
TEST(UnorderedContract, Observers)
{
  typedef cxx14::unordered_map<int, int, state_hash, mod_eq> M;
  M m(100, state_hash(7), mod_eq(1000000));
  m.insert(M::value_type(1, 10));

  state_hash h = m.hash_function();
  EXPECT_EQ(h.seed, 7);
  EXPECT_EQ(h(5), (std::size_t)(5 * 131 + 7));
  EXPECT_EQ(m.hash_function()(9), h(9));

  mod_eq eq = m.key_eq();
  EXPECT_TRUE(eq(1, 1));
  EXPECT_TRUE(eq(3, 3));
  EXPECT_FALSE(eq(3, 4));
}

// ---------------------------------------------------------------------------
// 比较运算符（unordered 只有 == / !=）
// ---------------------------------------------------------------------------
TEST(UnorderedContract, Comparisons)
{
  typedef cxx14::unordered_map<int, int> M;
  M a, b, c, d;
  a.insert(M::value_type(1, 10));
  a.insert(M::value_type(2, 20));
  b.insert(M::value_type(2, 20));
  b.insert(M::value_type(1, 10)); // 顺序不同仍相等
  EXPECT_TRUE(a == b);
  EXPECT_FALSE(a != b);

  c = a;
  c.erase(2);
  EXPECT_FALSE(a == c); // 不同大小
  EXPECT_TRUE(a != c);

  d = a; // 同大小不同映射值
  d.erase(2);
  d.insert(M::value_type(2, 21));
  EXPECT_FALSE(a == d);
  EXPECT_TRUE(a != d);
  // 同大小、键不同（find 落空）
  M e;
  e.insert(M::value_type(1, 10));
  e.insert(M::value_type(3, 20));
  EXPECT_FALSE(a == e);
  EXPECT_TRUE(a != e);

  // unordered_multimap：重复键的计数比较
  typedef cxx14::unordered_multimap<int, int> MM;
  MM ma, mb;
  ma.insert(MM::value_type(1, 10));
  ma.insert(MM::value_type(1, 11));
  mb = ma;
  EXPECT_TRUE(ma == mb);
  EXPECT_FALSE(ma != mb);
  mb.erase(mb.find(1));
  EXPECT_FALSE(ma == mb); // 重复数不同
  EXPECT_TRUE(ma != mb);

  // 同重复数、不同第二值分布
  MM x, y;
  x.insert(MM::value_type(1, 10));
  x.insert(MM::value_type(1, 10));
  y.insert(MM::value_type(1, 10));
  y.insert(MM::value_type(1, 11));
  EXPECT_FALSE(x == y);
  EXPECT_TRUE(x != y);
  // 多组重复键、第二值多重集相同但插入顺序不同 → 相等
  MM p, q;
  p.insert(MM::value_type(1, 10));
  p.insert(MM::value_type(1, 11));
  p.insert(MM::value_type(2, 20));
  q.insert(MM::value_type(2, 20));
  q.insert(MM::value_type(1, 11));
  q.insert(MM::value_type(1, 10));
  EXPECT_TRUE(p == q);
  // 一组第二值计数不同（__na != __nb 分支）
  MM r, s;
  r.insert(MM::value_type(3, 30));
  r.insert(MM::value_type(3, 30));
  r.insert(MM::value_type(3, 31));
  s.insert(MM::value_type(3, 30));
  s.insert(MM::value_type(3, 31));
  s.insert(MM::value_type(3, 31));
  EXPECT_FALSE(r == s);

  // 迭代中途发现缺失键 / 不同映射值（覆盖 operator== 循环内两条失败分支）
  {
    typedef cxx14::unordered_map<int, int> BIG;
    BIG big1, big2;
    for (int i = 0; i < 20; ++i)
      big1.insert(BIG::value_type(i, i));
    big2 = big1;
    big2.erase(7);
    big2.insert(BIG::value_type(99, 99));
    EXPECT_FALSE(big1 == big2); // 同大小、某键在另一侧缺失
    BIG big3 = big1;
    big3.erase(13);
    big3.insert(BIG::value_type(13, 1300));
    EXPECT_FALSE(big1 == big3); // 同大小、某键映射值不同
    BIG big4 = big1;
    big4.erase(19);
    big4.insert(BIG::value_type(19, 1900));
    EXPECT_FALSE(big1 == big4);
  }

  // unordered_multiset：重复数不同
  typedef cxx14::unordered_multiset<int> MS;
  MS sa, sb;
  sa.insert(1);
  sa.insert(1);
  sa.insert(2);
  sb.insert(1);
  sb.insert(2);
  sb.insert(2);
  EXPECT_FALSE(sa == sb);
  EXPECT_TRUE(sa != sb);
  MS sc;
  sc.insert(2);
  sc.insert(1);
  sc.insert(1);
  EXPECT_TRUE(sa == sc);

  // unordered_set：同大小不同元素
  typedef cxx14::unordered_set<int> S;
  S s1, s2;
  s1.insert(1);
  s1.insert(2);
  s2.insert(1);
  s2.insert(3);
  EXPECT_FALSE(s1 == s2);
  EXPECT_TRUE(s1 != s2);
  s2.erase(3);
  s2.insert(2);
  EXPECT_TRUE(s1 == s2);
}

// ---------------------------------------------------------------------------
// tag 载体自赋值：`m = cxx14::tag<M>(m)` 不破坏容器
// ---------------------------------------------------------------------------
TEST(UnorderedContract, SelfTagAssignment)
{
  typedef cxx14::unordered_map<int, int> M;
  M m;
  m.insert(M::value_type(1, 10));
  m.insert(M::value_type(2, 20));
  m = cxx14::tag<M>(m);
  EXPECT_EQ(m.size(), 2u);
  EXPECT_EQ(m.find(1)->second, 10);

  typedef cxx14::unordered_multimap<int, int> MM;
  MM mm;
  mm.insert(MM::value_type(1, 10));
  mm.insert(MM::value_type(1, 11));
  mm = cxx14::tag<MM>(mm);
  EXPECT_EQ(mm.size(), 2u);
  EXPECT_EQ(mm.count(1), 2u);

  typedef cxx14::unordered_set<int> S;
  S s;
  s.insert(1);
  s.insert(2);
  s = cxx14::tag<S>(s);
  EXPECT_EQ(s.size(), 2u);

  typedef cxx14::unordered_multiset<int> MS;
  MS ms;
  ms.insert(1);
  ms.insert(1);
  ms = cxx14::tag<MS>(ms);
  EXPECT_EQ(ms.size(), 2u);
  EXPECT_EQ(ms.count(1), 2u);
}

// ---------------------------------------------------------------------------
// type_index 键 swap ADL（历史缺陷：unordered_* 的 type_index 键 swap 解析）
// ---------------------------------------------------------------------------
namespace
{
struct local_a_tag
{
};
struct local_b_tag
{
};
} // namespace

TEST(UnorderedContract, TypeIndexKeySwapAdl)
{
  // unordered_map<type_index, int>：键只在单 TU 内使用（不跨 TU 判等）
  typedef cxx14::unordered_map<cxx14::type_index, int> M;
  M a, b;
  cxx14::type_index ta(typeid(local_a_tag));
  cxx14::type_index tb(typeid(local_b_tag));
  a[ta] = 1;
  a[tb] = 2;
  b[ta] = 10;
  EXPECT_EQ(a.size(), 2u);
  EXPECT_EQ(b.size(), 1u);
  // 成员 swap：ADL 会经 cxx14::swap/hash 查找 type_index 相关重载
  a.swap(b);
  EXPECT_EQ(a.size(), 1u);
  EXPECT_EQ(b.size(), 2u);
  EXPECT_EQ(a.find(ta)->second, 10);
  EXPECT_EQ(b.find(tb)->second, 2);
  // 自由 swap
  cxx14::swap(a, b);
  EXPECT_EQ(a.size(), 2u);
  EXPECT_EQ(a.find(ta)->second, 1);
  // 无序 multiset<type_index> 容器自身 swap
  typedef cxx14::unordered_multiset<cxx14::type_index> MS;
  MS x, y;
  x.insert(ta);
  x.insert(tb);
  y.insert(ta);
  x.swap(y);
  EXPECT_EQ(x.size(), 1u);
  EXPECT_EQ(y.size(), 2u);
}

// ---------------------------------------------------------------------------
// 多值容器：等键元素在遍历中相邻（标准要求等价键相邻）
// ---------------------------------------------------------------------------
TEST(UnorderedContract, MultiEqualKeyAdjacent)
{
  typedef cxx14::unordered_multimap<int, int> MM;
  MM m;
  for (int i = 0; i < 30; ++i)
    m.insert(MM::value_type(i % 3, i));
  EXPECT_EQ(m.count(0), 10u);
  EXPECT_EQ(m.count(1), 10u);
  EXPECT_EQ(m.count(2), 10u);
  for (int k = 0; k < 3; ++k)
  {
    cxx14::pair<MM::iterator, MM::iterator> r = m.equal_range(k);
    std::size_t n = 0;
    for (MM::iterator it = r.first; it != r.second; ++it)
    {
      EXPECT_EQ(it->first, k);
      ++n;
    }
    EXPECT_EQ(n, 10u);
  }
}

// ---------------------------------------------------------------------------
// CONTAINER-002：分配器单参构造（unordered 四类）
// ---------------------------------------------------------------------------
TEST(UnorderedContract, AllocatorOnlyConstructor)
{
  typedef cxx14::unordered_map<int, int> UM;
  UM um((UM::allocator_type()));
  EXPECT_TRUE(um.empty());
  EXPECT_TRUE((um.get_allocator() == UM::allocator_type()));

  typedef cxx14::unordered_multimap<int, int> UMM;
  UMM umm((UMM::allocator_type()));
  EXPECT_TRUE(umm.empty());

  typedef cxx14::unordered_set<int> US;
  US us((US::allocator_type()));
  EXPECT_TRUE(us.empty());
  EXPECT_TRUE((us.get_allocator() == US::allocator_type()));

  typedef cxx14::unordered_multiset<int> UMS;
  UMS ums((UMS::allocator_type()));
  EXPECT_TRUE(ums.empty());
}

// ---------------------------------------------------------------------------
// oracle 双标准差分：无序容器语义（cxx14 C++98 侧）
// ---------------------------------------------------------------------------
namespace
{

typedef cxx14::unordered_map<int, int> UMapII;
typedef cxx14::unordered_multimap<int, int> UMultiMapII;
typedef cxx14::unordered_set<int> USetI;
typedef cxx14::unordered_multiset<int> UMultiSetI;

int c_u_size3()
{
  UMapII m;
  m.insert(UMapII::value_type(1, 10));
  m.insert(UMapII::value_type(2, 20));
  m.insert(UMapII::value_type(3, 30));
  return (int)m.size();
}
int c_u_find_hit_value()
{
  UMapII m;
  m.insert(UMapII::value_type(5, 50));
  return m.find(5)->second;
}
int c_u_count_miss()
{
  UMapII m;
  m.insert(UMapII::value_type(5, 50));
  return (int)m.count(6);
}
int c_u_erase_key()
{
  UMapII m;
  m.insert(UMapII::value_type(1, 10));
  m.insert(UMapII::value_type(2, 20));
  return (int)m.erase(1);
}
int c_u_equal_range_len()
{
  UMapII m;
  m.insert(UMapII::value_type(7, 70));
  cxx14::pair<UMapII::iterator, UMapII::iterator> r = m.equal_range(7);
  int n = 0;
  for (UMapII::iterator it = r.first; it != r.second; ++it)
    ++n;
  return n;
}
int c_u_cmp_eq()
{
  UMapII a, b;
  a.insert(UMapII::value_type(1, 10));
  b.insert(UMapII::value_type(1, 10));
  return (a == b) ? 1 : 0;
}
int c_u_cmp_ne()
{
  UMapII a, b;
  a.insert(UMapII::value_type(1, 10));
  a.insert(UMapII::value_type(2, 20));
  b.insert(UMapII::value_type(1, 10));
  return (a != b) ? 1 : 0;
}
int c_u_cmp_same_size_diff()
{
  UMapII a, b;
  a.insert(UMapII::value_type(1, 10));
  a.insert(UMapII::value_type(2, 20));
  b.insert(UMapII::value_type(1, 10));
  b.insert(UMapII::value_type(3, 20));
  return (a == b) ? 1 : 0;
}
int c_u_subscript_assign()
{
  UMapII m;
  m[9] = 90;
  return m[9];
}
int c_u_copy_eq()
{
  UMapII a;
  a.insert(UMapII::value_type(1, 10));
  UMapII b(a);
  return (a == b) ? 1 : 0;
}
int c_u_assign_eq()
{
  UMapII a;
  a.insert(UMapII::value_type(1, 10));
  UMapII b;
  b.insert(UMapII::value_type(9, 90));
  b = a;
  return (b == a) ? 1 : 0;
}
int c_u_swap_sizes()
{
  UMapII a, b;
  a.insert(UMapII::value_type(1, 10));
  b.insert(UMapII::value_type(2, 20));
  b.insert(UMapII::value_type(3, 30));
  a.swap(b);
  return (int)(a.size() * 10 + b.size());
}
int c_u_range_insert_size()
{
  UMapII::value_type arr[3] = { UMapII::value_type(1, 1),
                                UMapII::value_type(2, 2),
                                UMapII::value_type(3, 3) };
  UMapII m;
  m.insert(arr, arr + 3);
  return (int)m.size();
}
int c_u_multi_count()
{
  UMultiMapII m;
  m.insert(UMultiMapII::value_type(1, 10));
  m.insert(UMultiMapII::value_type(1, 11));
  m.insert(UMultiMapII::value_type(1, 12));
  return (int)m.count(1);
}
int c_u_multi_equal_range_len()
{
  UMultiMapII m;
  m.insert(UMultiMapII::value_type(1, 10));
  m.insert(UMultiMapII::value_type(1, 11));
  cxx14::pair<UMultiMapII::iterator, UMultiMapII::iterator> r =
      m.equal_range(1);
  int n = 0;
  for (UMultiMapII::iterator it = r.first; it != r.second; ++it)
    ++n;
  return n;
}
int c_u_multi_cmp_ne()
{
  UMultiMapII a, b;
  a.insert(UMultiMapII::value_type(1, 10));
  a.insert(UMultiMapII::value_type(1, 11));
  b.insert(UMultiMapII::value_type(1, 10));
  return (a != b) ? 1 : 0;
}
int c_u_multi_erase_key()
{
  UMultiMapII m;
  m.insert(UMultiMapII::value_type(1, 10));
  m.insert(UMultiMapII::value_type(1, 11));
  m.insert(UMultiMapII::value_type(2, 20));
  return (int)m.erase(1);
}
int c_u_set_size_unique()
{
  USetI s;
  s.insert(1);
  s.insert(1);
  s.insert(2);
  return (int)s.size();
}
int c_u_set_count()
{
  USetI s;
  s.insert(3);
  return (int)s.count(3);
}
int c_u_set_dup_insert()
{
  USetI s;
  s.insert(1);
  return s.insert(1).second ? 1 : 0;
}
int c_u_set_cmp_eq()
{
  USetI a, b;
  a.insert(1);
  a.insert(2);
  b.insert(2);
  b.insert(1);
  return (a == b) ? 1 : 0;
}
int c_u_set_cmp_ne()
{
  USetI a, b;
  a.insert(1);
  a.insert(2);
  b.insert(1);
  b.insert(3);
  return (a != b) ? 1 : 0;
}
int c_u_mset_count()
{
  UMultiSetI s;
  s.insert(1);
  s.insert(1);
  s.insert(1);
  s.insert(2);
  return (int)s.count(1);
}
int c_u_mset_cmp_ne()
{
  UMultiSetI a, b;
  a.insert(1);
  a.insert(1);
  b.insert(1);
  return (a != b) ? 1 : 0;
}
int c_u_bucket_sizes_sum()
{
  UMapII m;
  for (int i = 0; i < 25; ++i)
    m.insert(UMapII::value_type(i, i));
  std::size_t sum = 0;
  for (UMapII::size_type b = 0; b < m.bucket_count(); ++b)
    sum += m.bucket_size(b);
  return sum == m.size() ? 1 : 0;
}
int c_u_local_iter_sum()
{
  UMapII m;
  for (int i = 0; i < 25; ++i)
    m.insert(UMapII::value_type(i, i));
  std::size_t n = 0;
  for (UMapII::size_type b = 0; b < m.bucket_count(); ++b)
    for (UMapII::local_iterator it = m.begin(b); it != m.end(b); ++it)
      ++n;
  return n == m.size() ? 1 : 0;
}
int c_u_load_factor_ok()
{
  UMapII m;
  for (int i = 0; i < 60; ++i)
    m.insert(UMapII::value_type(i, i));
  return m.load_factor() <= m.max_load_factor() ? 1 : 0;
}
int c_u_reserve_invariant()
{
  UMapII m;
  m.reserve(300);
  return m.bucket_count() >=
                 (std::size_t)(300 / m.max_load_factor())
             ? 1
             : 0;
}
int c_u_clear_size()
{
  UMapII m;
  m.insert(UMapII::value_type(1, 10));
  m.clear();
  return (int)m.size();
}
int c_u_empty()
{
  UMapII m;
  return m.empty() ? 1 : 0;
}
int c_u_key_eq_true()
{
  UMapII m;
  return m.key_eq()(5, 5) ? 1 : 0;
}
int c_u_hash_consistent()
{
  UMapII m;
  return m.hash_function()(7) == m.hash_function()(7) ? 1 : 0;
}
int c_u_const_find()
{
  UMapII m;
  m.insert(UMapII::value_type(4, 40));
  const UMapII &cm = m;
  UMapII::const_iterator it = cm.find(4);
  return it != cm.end() ? it->second : -1;
}
int c_u_multi_total()
{
  UMultiSetI s;
  s.insert(1);
  s.insert(1);
  s.insert(2);
  s.insert(3);
  s.insert(3);
  s.insert(3);
  int n = 0;
  for (UMultiSetI::iterator it = s.begin(); it != s.end(); ++it)
    ++n;
  return n;
}
int c_u_tag_move_size()
{
  UMapII src;
  src.insert(UMapII::value_type(1, 10));
  src.insert(UMapII::value_type(2, 20));
  UMapII dst((cxx14::tag<UMapII>(src)));
  return (int)dst.size();
}

#define TT_UNORDERED_LOCAL_CASE(name) { #name, c_##name() },
static const TT_UNORDERED_CASE tt_local_cases[] = {
    TT_UNORDERED_LOCAL_CASE(u_size3)
    TT_UNORDERED_LOCAL_CASE(u_find_hit_value)
    TT_UNORDERED_LOCAL_CASE(u_count_miss)
    TT_UNORDERED_LOCAL_CASE(u_erase_key)
    TT_UNORDERED_LOCAL_CASE(u_equal_range_len)
    TT_UNORDERED_LOCAL_CASE(u_cmp_eq)
    TT_UNORDERED_LOCAL_CASE(u_cmp_ne)
    TT_UNORDERED_LOCAL_CASE(u_cmp_same_size_diff)
    TT_UNORDERED_LOCAL_CASE(u_subscript_assign)
    TT_UNORDERED_LOCAL_CASE(u_copy_eq)
    TT_UNORDERED_LOCAL_CASE(u_assign_eq)
    TT_UNORDERED_LOCAL_CASE(u_swap_sizes)
    TT_UNORDERED_LOCAL_CASE(u_range_insert_size)
    TT_UNORDERED_LOCAL_CASE(u_multi_count)
    TT_UNORDERED_LOCAL_CASE(u_multi_equal_range_len)
    TT_UNORDERED_LOCAL_CASE(u_multi_cmp_ne)
    TT_UNORDERED_LOCAL_CASE(u_multi_erase_key)
    TT_UNORDERED_LOCAL_CASE(u_set_size_unique)
    TT_UNORDERED_LOCAL_CASE(u_set_count)
    TT_UNORDERED_LOCAL_CASE(u_set_dup_insert)
    TT_UNORDERED_LOCAL_CASE(u_set_cmp_eq)
    TT_UNORDERED_LOCAL_CASE(u_set_cmp_ne)
    TT_UNORDERED_LOCAL_CASE(u_mset_count)
    TT_UNORDERED_LOCAL_CASE(u_mset_cmp_ne)
    TT_UNORDERED_LOCAL_CASE(u_bucket_sizes_sum)
    TT_UNORDERED_LOCAL_CASE(u_local_iter_sum)
    TT_UNORDERED_LOCAL_CASE(u_load_factor_ok)
    TT_UNORDERED_LOCAL_CASE(u_reserve_invariant)
    TT_UNORDERED_LOCAL_CASE(u_clear_size)
    TT_UNORDERED_LOCAL_CASE(u_empty)
    TT_UNORDERED_LOCAL_CASE(u_key_eq_true)
    TT_UNORDERED_LOCAL_CASE(u_hash_consistent)
    TT_UNORDERED_LOCAL_CASE(u_const_find)
    TT_UNORDERED_LOCAL_CASE(u_multi_total)
    TT_UNORDERED_LOCAL_CASE(u_tag_move_size)
};
#undef TT_UNORDERED_LOCAL_CASE

const int tt_local_count =
    (int)(sizeof(tt_local_cases) / sizeof(tt_local_cases[0]));

} // namespace

/* 双标准差分：cxx14（C++98 编译）与 std（C++14 编译参考库）逐项一致。 */
TEST(UnorderedContract, OracleCasesMatchStd)
{
  const TT_UNORDERED_CASE *std_cases = tt_unordered_std_cases();
  const int std_count = tt_unordered_std_count();
  ASSERT_EQ(tt_local_count, std_count);
  for (int i = 0; i < std_count; ++i)
  {
    EXPECT_STREQ(tt_local_cases[i].name, std_cases[i].name) << "case #" << i;
    EXPECT_EQ(tt_local_cases[i].value, std_cases[i].value)
        << tt_local_cases[i].name;
  }
}

// ---------------------------------------------------------------------------
// B-CONTAINER-R3-004（Wave-3）：契约证据具体化的命名单用例。
// 原证据列多为 `unordered_*_test` 通配符，这里补类型别名/构造族/修改器/
// 查找/分配器配平五个可机器解析的命名单用例。
// ---------------------------------------------------------------------------
namespace
{

struct ua_state
{
  static long allocs;
  static long frees;
};
long ua_state::allocs = 0;
long ua_state::frees = 0;

// 计数分配器：验证 unordered 容器构造/拷贝/插入/clear/析构的分配配平。
template <typename T>
struct ua_alloc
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
    typedef ua_alloc<U> other;
  };
  ua_alloc() { }
  template <typename U>
  ua_alloc(const ua_alloc<U> &) { }
  pointer allocate(size_type n, const void * = 0)
  {
    ++ua_state::allocs;
    return static_cast<pointer>(::operator new(n * sizeof(T)));
  }
  void deallocate(pointer p, size_type)
  {
    ++ua_state::frees;
    ::operator delete(p);
  }
  size_type max_size() const { return size_type(-1) / sizeof(T); }
  template <typename U>
  void construct(U *p) { ::new (static_cast<void *>(p)) U(); }
  template <typename U, typename A1>
  void construct(U *p, const A1 &a1) { ::new (static_cast<void *>(p)) U(a1); }
  template <typename U>
  void destroy(U *p) { p->~U(); }
};

template <typename T>
bool operator==(const ua_alloc<T> &, const ua_alloc<T> &) { return true; }
template <typename T>
bool operator!=(const ua_alloc<T> &, const ua_alloc<T> &) { return false; }

} // namespace

TEST(UnorderedContract, TypeAliases)
{
  typedef cxx14::unordered_map<int, int> UM;
  EXPECT_TRUE((UM::key_type(1) == 1));
  UM::mapped_type mv = 2;
  EXPECT_TRUE(mv == 2);
  UM::value_type p(3, 4);
  EXPECT_TRUE(p.first == 3 && p.second == 4);
  EXPECT_EQ(std::size_t(0), UM::size_type(0));
  EXPECT_TRUE(sizeof(UM::difference_type) > 0);
  EXPECT_TRUE(sizeof(UM::hasher) > 0);
  EXPECT_TRUE(sizeof(UM::key_equal) > 0);
  EXPECT_TRUE(sizeof(UM::iterator) > 0);
  EXPECT_TRUE(sizeof(UM::const_iterator) > 0);
  EXPECT_TRUE(sizeof(UM::local_iterator) > 0);
  EXPECT_TRUE(sizeof(UM::const_local_iterator) > 0);

  typedef cxx14::unordered_set<int> US;
  EXPECT_TRUE(sizeof(US::key_type) > 0);
  EXPECT_TRUE(sizeof(US::value_type) > 0);
}

TEST(UnorderedContract, Constructors)
{
  typedef cxx14::unordered_map<int, int> UM;
  UM m1;
  EXPECT_TRUE(m1.empty());
  EXPECT_TRUE(m1.bucket_count() > 0);

  UM m2(16);                                  // 桶数构造
  EXPECT_TRUE(m2.empty());

  UM::value_type src[3]
    = { UM::value_type(1, 11), UM::value_type(2, 22), UM::value_type(1, 111) };
  UM m3(src, src + 3);                        // range 构造（重复键取首个）
  EXPECT_EQ(std::size_t(2), m3.size());
  EXPECT_EQ(11, m3.find(1)->second);

  UM m4(m3);                                  // 拷贝构造
  EXPECT_EQ(std::size_t(2), m4.size());
  cxx14::tag<UM> t(m4);
  UM m5(t);                                   // tag 移动构造
  EXPECT_EQ(std::size_t(2), m5.size());
  EXPECT_TRUE(m4.empty());

  UM m6((UM::allocator_type()));              // CONTAINER-002 单参分配器构造
  EXPECT_TRUE(m6.empty());
  EXPECT_TRUE((m6.get_allocator() == UM::allocator_type()));
}

TEST(UnorderedContract, Modifiers)
{
  typedef cxx14::unordered_map<int, int> UM;
  UM m;
  for (int i = 0; i < 6; ++i)
    EXPECT_TRUE(m.insert(UM::value_type(i, i * 10)).second);
  EXPECT_FALSE(m.insert(UM::value_type(0, 999)).second); // 重复键
  EXPECT_EQ(std::size_t(6), m.size());

  // hint 插入 / emplace / emplace_hint
  m.insert(m.begin(), UM::value_type(6, 60));
  m.emplace(7, 70);
  m.emplace_hint(m.begin(), 8, 80);
  EXPECT_EQ(std::size_t(9), m.size());

  // range 插入
  UM::value_type extra[2] = { UM::value_type(9, 90), UM::value_type(10, 100) };
  m.insert(extra, extra + 2);
  EXPECT_EQ(std::size_t(11), m.size());

  // erase(pos) / erase(range) / erase(key)
  UM::iterator pos = m.find(0);
  EXPECT_TRUE(pos != m.end());
  m.erase(pos);
  EXPECT_TRUE(m.find(0) == m.end());
  UM::iterator first = m.find(1);
  UM::iterator last = m.find(3);
  m.erase(first, last);
  EXPECT_EQ(std::size_t(8), m.size());
  EXPECT_EQ(std::size_t(1), m.erase(10));
  EXPECT_EQ(std::size_t(0), m.erase(12345));

  UM other;
  other.insert(UM::value_type(100, 1000));
  m.swap(other);
  EXPECT_TRUE(m.find(100) != m.end());
  EXPECT_TRUE(other.find(1) == other.end());
  m.clear();
  EXPECT_TRUE(m.empty());
}

TEST(UnorderedContract, Lookup)
{
  typedef cxx14::unordered_map<int, int> UM;
  UM m;
  for (int i = 0; i < 5; ++i)
    m.insert(UM::value_type(i * 2, i));        // keys 0,2,4,6,8

  EXPECT_EQ(std::size_t(1), m.count(4));
  EXPECT_EQ(std::size_t(0), m.count(5));
  EXPECT_TRUE(m.find(6) != m.end());
  EXPECT_EQ(3, m.find(6)->second);
  EXPECT_TRUE(m.find(7) == m.end());

  // equal_range：命中组相邻（标准 [unord] 要求等价键元素相邻）
  cxx14::pair<UM::iterator, UM::iterator> er = m.equal_range(4);
  std::size_t eq_count = 0;
  for (UM::iterator it = er.first; it != er.second; ++it)
    ++eq_count;
  EXPECT_EQ(std::size_t(1), eq_count);
  EXPECT_EQ(4, er.first->first);

  const UM &cm = m;
  EXPECT_EQ(std::size_t(1), cm.count(8));
  EXPECT_TRUE(cm.find(0) != cm.end());
  cxx14::pair<UM::const_iterator, UM::const_iterator> cer = cm.equal_range(2);
  EXPECT_EQ(2, cer.first->first);
}

TEST(UnorderedContract, AllocatorBalance)
{
  typedef cxx14::pair<const int, int> value_pair;
  typedef cxx14::unordered_map<int, int, cxx14::hash<int>, cxx14::equal_to<int>,
                               ua_alloc<value_pair> > UM;
  ua_state::allocs = 0;
  ua_state::frees = 0;
  {
    UM m;
    for (int i = 0; i < 20; ++i)
      m.insert(UM::value_type(i, i));
    EXPECT_EQ(std::size_t(20), m.size());
    UM m2(m);
    EXPECT_EQ(std::size_t(20), m2.size());
    UM m3;
    cxx14::tag<UM> t(m2);
    m3 = t;
    EXPECT_EQ(std::size_t(20), m3.size());
    m.clear();
    EXPECT_TRUE(m.empty());
  }
  EXPECT_TRUE(ua_state::allocs > 0);
  EXPECT_EQ(ua_state::allocs, ua_state::frees);
}
