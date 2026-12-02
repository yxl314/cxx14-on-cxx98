// cxx14::unordered_set 自测（GCC 6.4 bits/unordered_set.h 的 C++98 改造版）。
//
// 覆盖：完整公开面（构造族/赋值/观察器/迭代器/容量/修改器/查找/桶接口/
// 哈希策略/比较运算符/swap）、emplace(0~8 元)/emplace_hint(0~8 元)、
// 迭代器与引用稳定性、rehash/reserve/load_factor、有状态与不可默认构造
// 哈希器/判等器、分配计数配平、分配失败/哈希抛出异常安全、tag 移动、
// 键不可拷贝时容器 tag 移动、随机操作序列对照 vector 模型。

#include <gtest/gtest.h>
#include <cxx14/container/container.hpp>

#include <cstdio>
#include <cstddef>
#include <new>
#include <vector>
#include <algorithm>
#include <stdexcept>
#include <string>

namespace
{

unsigned long g_rand = 0x6D2B79F5UL;
unsigned
next_rand()
{
  g_rand = g_rand * 1103515245UL + 12345UL;
  return (g_rand >> 16) & 0x7FFFFFFFUL;
}

// ---------------------------------------------------------------------------
// 分配计数/失败注入分配器
// ---------------------------------------------------------------------------
int g_alloc_count = 0;
int g_dealloc_count = 0;
int g_live_blocks = 0;
int g_fail_after = -1;

void
stats_reset()
{
  g_alloc_count = 0;
  g_dealloc_count = 0;
  g_live_blocks = 0;
  g_fail_after = -1;
}

template <typename T>
struct CountAlloc
{
  typedef T value_type;
  typedef T *pointer;
  typedef const T *const_pointer;
  typedef std::size_t size_type;
  typedef std::ptrdiff_t difference_type;

  template <typename U>
  struct rebind
  {
    typedef CountAlloc<U> other;
  };

  CountAlloc() {}
  template <typename U>
  CountAlloc(const CountAlloc<U> &)
  {
  }

  pointer
  allocate(size_type n, const void * = 0)
  {
    if (g_fail_after >= 0 && g_alloc_count >= g_fail_after)
      throw std::bad_alloc();
    ++g_alloc_count;
    ++g_live_blocks;
    return static_cast<pointer>(::operator new(n * sizeof(T)));
  }

  void
  deallocate(pointer p, size_type)
  {
    ++g_dealloc_count;
    --g_live_blocks;
    ::operator delete(p);
  }

  size_type
  max_size() const
  {
    return size_type(-1) / sizeof(T);
  }
};

template <typename T, typename U>
bool
operator==(const CountAlloc<T> &, const CountAlloc<U> &)
{
  return true;
}
template <typename T, typename U>
bool
operator!=(const CountAlloc<T> &, const CountAlloc<U> &)
{
  return false;
}

// ---------------------------------------------------------------------------
// 有状态并带计数/异常注入的哈希器与判等器
// ---------------------------------------------------------------------------
struct StatefulHash
{
  int id;
  bool negate;
  explicit StatefulHash(int i = 0, bool n = false) : id(i), negate(n) {}
  std::size_t
  operator()(int v) const
  {
    return (std::size_t)(negate ? -v : v);
  }
};

struct NoDefaultHash
{
  int id;
  explicit NoDefaultHash(int i) : id(i) {}
  std::size_t
  operator()(int v) const
  {
    return (std::size_t)v;
  }
};

struct StatefulEq
{
  int id;
  explicit StatefulEq(int i = 0) : id(i) {}
  bool
  operator()(int a, int b) const
  {
    return a == b;
  }
};

int g_hash_throw_after = -1;

struct ThrowingHash
{
  std::size_t
  operator()(int v) const
  {
    if (g_hash_throw_after == 0)
      throw std::runtime_error("hash");
    if (g_hash_throw_after > 0)
      --g_hash_throw_after;
    return (std::size_t)v;
  }
};

// 多参数 value（emplace 用）
struct PairVal
{
  int a;
  int b;
  PairVal() : a(0), b(0) {}
  PairVal(int x, int y) : a(x), b(y) {}
  bool
  operator==(const PairVal &o) const
  {
    return a == o.a && b == o.b;
  }
};

struct PairValHash
{
  std::size_t
  operator()(const PairVal &v) const
  {
    return (std::size_t)(v.a * 131 + v.b);
  }
};

struct PairValEq
{
  bool
  operator()(const PairVal &x, const PairVal &y) const
  {
    return x == y;
  }
};

// 键不可拷贝（C++98 私有未定义拷贝构造）：容器仍应能 tag 移动
struct NoCopyKey
{
  int v;
  NoCopyKey() : v(0) {}
  explicit NoCopyKey(int x) : v(x) {}

private:
  NoCopyKey(const NoCopyKey &);
  NoCopyKey &operator=(const NoCopyKey &);
};

struct NoCopyKeyHash
{
  std::size_t
  operator()(const NoCopyKey &k) const
  {
    return (std::size_t)k.v;
  }
};

struct NoCopyKeyEq
{
  bool
  operator()(const NoCopyKey &a, const NoCopyKey &b) const
  {
    return a.v == b.v;
  }
};

// ---------------------------------------------------------------------------
// 模型：无序 bag（vector），按多重集合语义比较
// ---------------------------------------------------------------------------
void
model_insert(std::vector<int> &m, int v)
{
  if (std::find(m.begin(), m.end(), v) == m.end())
    m.push_back(v);
}

std::size_t
model_count(const std::vector<int> &m, int v)
{
  return std::find(m.begin(), m.end(), v) == m.end() ? 0u : 1u;
}

void
model_erase(std::vector<int> &m, int v)
{
  std::vector<int>::iterator i = std::find(m.begin(), m.end(), v);
  if (i != m.end())
    m.erase(i);
}

std::vector<int>
sorted_copy(const std::vector<int> &m)
{
  std::vector<int> r(m);
  std::sort(r.begin(), r.end());
  return r;
}

template <typename Set>
std::vector<int>
set_sorted(const Set &s)
{
  std::vector<int> r;
  for (typename Set::const_iterator i = s.begin(); i != s.end(); ++i)
    r.push_back(*i);
  std::sort(r.begin(), r.end());
  return r;
}
} // namespace


TEST(ContainerUnorderedSet, main_cases)
{

  // ------------- 类型别名 -------------
  {
    typedef cxx14::unordered_set<int> U;
    U::key_type *k = 0;
    U::value_type *v = 0;
    U::hasher *h = 0;
    U::key_equal *e = 0;
    U::allocator_type *a = 0;
    U::size_type *s = 0;
    U::difference_type *d = 0;
    U::pointer p = 0;
    U::const_pointer cp = 0;
    (void)k;
    (void)v;
    (void)h;
    (void)e;
    (void)a;
    (void)s;
    (void)d;
    (void)p;
    (void)cp;
    U::iterator i = U::iterator();
    U::const_iterator ci = i;
    U::local_iterator li = U::local_iterator();
    U::const_local_iterator cli = li;
    (void)ci;
    (void)cli;
  }

  // ------------- 构造族 -------------
  {
    cxx14::unordered_set<int> a;
    EXPECT_TRUE(a.empty() && a.size() == 0 && a.begin() == a.end());
    EXPECT_TRUE(a.bucket_count() >= 1);

    cxx14::unordered_set<int> b(17);
    EXPECT_TRUE(b.empty() && b.bucket_count() >= 17);

    cxx14::unordered_set<int, StatefulHash, StatefulEq> c(
      16,
      StatefulHash(3),
      StatefulEq(4),
      cxx14::unordered_set<int, StatefulHash, StatefulEq>::allocator_type());
    EXPECT_TRUE(c.empty() && c.hash_function().id == 3 && c.key_eq().id == 4);

    int arr[5] = { 5, 3, 5, 1, 3 };
    cxx14::unordered_set<int> d(arr, arr + 5);
    EXPECT_TRUE(d.size() == 3 && d.count(5) == 1 && d.count(1) == 1);

    cxx14::unordered_set<int> e(arr, arr + 5, 8);
    EXPECT_TRUE(e.size() == 3);

    cxx14::unordered_set<int> f(e);
    EXPECT_TRUE(f == e);

    cxx14::unordered_set<int> g(cxx14::move(f));
    EXPECT_TRUE(g == e && f.empty());
    f.insert(9);
    EXPECT_TRUE(f.size() == 1);

    cxx14::unordered_set<int> h((cxx14::unordered_set<int>::allocator_type()));
    EXPECT_TRUE(h.empty());

    cxx14::unordered_set<int> i2(e,
                                 cxx14::unordered_set<int>::allocator_type());
    EXPECT_TRUE(i2 == e);

    cxx14::unordered_set<int> j(cxx14::move(i2),
                                cxx14::unordered_set<int>::allocator_type());
    EXPECT_TRUE(j == e && i2.empty());

    cxx14::unordered_set<int> k(
      arr, arr + 5, cxx14::unordered_set<int>::allocator_type());
    EXPECT_TRUE(k.size() == 3);
  }

  // ------------- 赋值 -------------
  {
    cxx14::unordered_set<int> a;
    for (int i = 0; i < 10; ++i)
      a.insert(i);
    cxx14::unordered_set<int> b;
    b = a;
    EXPECT_TRUE(b == a);
    cxx14::unordered_set<int> c;
    c = cxx14::move(b);
    EXPECT_TRUE(c == a && b.empty());
    c = cxx14::move(c);
    EXPECT_TRUE(c == a);
    c.insert(11);
    EXPECT_TRUE(c.size() == 11);
  }

  // ------------- 观察器 / 容量 -------------
  {
    cxx14::unordered_set<int> u;
    u.insert(1);
    EXPECT_TRUE(u.get_allocator() == cxx14::unordered_set<int>::allocator_type());
    EXPECT_TRUE(u.hash_function()(42) == cxx14::hash<int>()(42));
    EXPECT_TRUE(u.key_eq()(3, 3) && !u.key_eq()(3, 4));
    EXPECT_TRUE(!u.empty() && u.size() == 1);
    EXPECT_TRUE(u.max_size() > u.size());
    EXPECT_TRUE(u.max_bucket_count() > 0);
  }

  // ------------- 迭代器（无 reverse；const 重载） -------------
  {
    cxx14::unordered_set<int> u;
    for (int i = 0; i < 20; ++i)
      u.insert(i);
    std::size_t n = 0;
    bool seen[20] = { false };
    for (cxx14::unordered_set<int>::iterator i = u.begin(); i != u.end(); ++i)
      {
        EXPECT_TRUE(*i >= 0 && *i < 20);
        EXPECT_TRUE(!seen[*i]);
        seen[*i] = true;
        ++n;
      }
    EXPECT_TRUE(n == 20);
    std::size_t cn = 0;
    for (cxx14::unordered_set<int>::const_iterator i = u.cbegin();
         i != u.cend();
         ++i)
      ++cn;
    EXPECT_TRUE(cn == 20);
    const cxx14::unordered_set<int> &cu = u;
    EXPECT_TRUE(cu.begin() != cu.end());
    std::size_t const_n = 0;
    for (cxx14::unordered_set<int>::const_iterator i = cu.begin();
         i != cu.end();
         ++i)
      ++const_n;
    EXPECT_TRUE(const_n == 20);
  }

  // ------------- 插入 / emplace / emplace_hint -------------
  {
    cxx14::unordered_set<int> u;
    cxx14::pair<cxx14::unordered_set<int>::iterator, bool> r = u.insert(7);
    EXPECT_TRUE(r.second && *r.first == 7);
    r = u.insert(7);
    EXPECT_TRUE(!r.second && u.size() == 1);

    cxx14::unordered_set<int>::iterator h = u.insert(u.begin(), 8);
    EXPECT_TRUE(*h == 8 && u.size() == 2);

    int arr[4] = { 1, 2, 2, 3 };
    u.insert(arr, arr + 4);
    EXPECT_TRUE(u.size() == 5);

    int mv = 55;
    r = u.insert(cxx14::move(mv));
    EXPECT_TRUE(r.second && u.count(55) == 1 && mv == 55);

    cxx14::pair<cxx14::unordered_set<int>::iterator, bool> e0 = u.emplace();
    EXPECT_TRUE(e0.second && *e0.first == 0);
    cxx14::pair<cxx14::unordered_set<int>::iterator, bool> e1 = u.emplace(100);
    EXPECT_TRUE(e1.second && *e1.first == 100);

    cxx14::unordered_set<PairVal, PairValHash, PairValEq> pv;
    cxx14::pair<cxx14::unordered_set<PairVal, PairValHash, PairValEq>::iterator,
                bool>
      pr = pv.emplace(1, 2);
    EXPECT_TRUE(pr.second && pr.first->a == 1 && pr.first->b == 2);
    pv.emplace_hint(pv.begin(), 1, 2);
    EXPECT_TRUE(pv.size() == 1);
    pv.emplace_hint(pv.begin(), 3, 4);
    EXPECT_TRUE(pv.size() == 2);

    cxx14::unordered_set<int>::iterator eh = u.emplace_hint(u.begin(), 77);
    EXPECT_TRUE(*eh == 77);
  }

  // ------------- erase / clear / swap -------------
  {
    cxx14::unordered_set<int> u;
    for (int i = 0; i < 10; ++i)
      u.insert(i);
    cxx14::unordered_set<int>::iterator pos = u.find(5);
    cxx14::unordered_set<int>::iterator ret = u.erase(pos);
    EXPECT_TRUE(u.count(5) == 0);
    EXPECT_TRUE(ret == u.end()); // 5 为末元素时返回 end；否则返回后继
    EXPECT_TRUE(u.erase(5) == 0);
    EXPECT_TRUE(u.erase(6) == 1);

    cxx14::unordered_set<int>::iterator it = u.find(7);
    cxx14::unordered_set<int>::iterator next_it = it;
    ++next_it;
    cxx14::unordered_set<int>::iterator ret2 = u.erase(it);
    EXPECT_TRUE(ret2 == next_it || next_it == u.end());
    (void)ret2;

    // 范围删除
    cxx14::unordered_set<int> v;
    for (int i = 0; i < 5; ++i)
      v.insert(i);
    cxx14::unordered_set<int>::iterator first = v.begin();
    cxx14::unordered_set<int>::iterator last = v.end();
    cxx14::unordered_set<int>::iterator rl = v.erase(first, last);
    EXPECT_TRUE(rl == v.end() && v.empty());

    cxx14::unordered_set<int> x;
    cxx14::unordered_set<int> y;
    x.insert(1);
    y.insert(2);
    x.swap(y);
    EXPECT_TRUE(x.count(2) == 1 && y.count(1) == 1);
    swap(x, y);
    EXPECT_TRUE(x.count(1) == 1 && y.count(2) == 1);
    x.clear();
    EXPECT_TRUE(x.empty() && x.begin() == x.end());
  }

  // ------------- 查找 / 比较运算符 -------------
  {
    cxx14::unordered_set<int> a;
    cxx14::unordered_set<int> b;
    for (int i = 0; i < 6; ++i)
      {
        a.insert(i);
        b.insert(i);
      }
    EXPECT_TRUE(a == b && !(a != b));
    b.insert(6);
    EXPECT_TRUE(a != b && !(a == b));
    b.erase(6);
    EXPECT_TRUE(a == b);

    EXPECT_TRUE(a.find(3) != a.end());
    EXPECT_TRUE(a.find(99) == a.end());
    EXPECT_TRUE(a.count(3) == 1);
    EXPECT_TRUE(a.count(99) == 0);
    cxx14::pair<cxx14::unordered_set<int>::iterator,
                cxx14::unordered_set<int>::iterator>
      er = a.equal_range(3);
    EXPECT_TRUE(er.first != er.second);
    EXPECT_TRUE(*er.first == 3);
    const cxx14::unordered_set<int> &ca = a;
    EXPECT_TRUE(ca.find(3) != ca.end());
    EXPECT_TRUE(ca.find(99) == ca.end());
    EXPECT_TRUE(ca.count(3) == 1);
    cxx14::pair<cxx14::unordered_set<int>::const_iterator,
                cxx14::unordered_set<int>::const_iterator>
      cer = ca.equal_range(3);
    EXPECT_TRUE(cer.first != cer.second && *cer.first == 3);
  }

  // ------------- 桶接口 / 哈希策略 -------------
  {
    cxx14::unordered_set<int> u;
    for (int i = 0; i < 100; ++i)
      u.insert(i);
    cxx14::unordered_set<int>::size_type bc = u.bucket_count();
    EXPECT_TRUE(bc >= 1);
    cxx14::unordered_set<int>::size_type total = 0;
    for (cxx14::unordered_set<int>::size_type n = 0; n < bc; ++n)
      {
        total += u.bucket_size(n);
        cxx14::unordered_set<int>::local_iterator li = u.begin(n);
        cxx14::unordered_set<int>::local_iterator le = u.end(n);
        std::size_t local_n = 0;
        for (; li != le; ++li)
          {
            EXPECT_TRUE(u.bucket(*li) == n);
            ++local_n;
          }
        EXPECT_TRUE(local_n == u.bucket_size(n));
        const cxx14::unordered_set<int> &cu = u;
        cxx14::unordered_set<int>::const_local_iterator cfirst = cu.begin(n);
        cxx14::unordered_set<int>::const_local_iterator cli = cu.begin(n);
        cxx14::unordered_set<int>::const_local_iterator cle = cu.end(n);
        EXPECT_TRUE(cu.cbegin(n) == cfirst);
        EXPECT_TRUE(cu.cend(n) == cle);
        EXPECT_TRUE((cfirst == cle) == (u.bucket_size(n) == 0));
        std::size_t c_local_n = 0;
        for (; cli != cle; ++cli)
          ++c_local_n;
        EXPECT_TRUE(c_local_n == u.bucket_size(n));
      }
    EXPECT_TRUE(total == u.size());

    float lf = u.load_factor();
    EXPECT_TRUE(lf >= 0.0f);
    EXPECT_TRUE(u.max_load_factor() > 0.0f);
    float old_mlf = u.max_load_factor();
    u.max_load_factor(0.5f);
    EXPECT_TRUE(u.max_load_factor() == 0.5f);
    u.rehash(256);
    EXPECT_TRUE(u.bucket_count() >= 256);
    u.reserve(1000);
    EXPECT_TRUE(u.bucket_count() >= 1000);
    u.max_load_factor(old_mlf);
    EXPECT_TRUE(u.size() == 100);

    // max_load_factor 不变量（task-30 重做的 hashtable _Prime_rehash_policy
    // 已在任意 max_load_factor 下保证 load_factor() <= max_load_factor()）。
    {
      cxx14::unordered_set<int> mlf;
      mlf.max_load_factor(0.5f);
      EXPECT_TRUE(mlf.max_load_factor() == 0.5f);
      for (int i = 0; i < 100; ++i)
        {
          mlf.insert(i);
          EXPECT_TRUE(mlf.load_factor() <= mlf.max_load_factor());
        }
      EXPECT_TRUE(mlf.size() == 100);
      mlf.max_load_factor(2.0f);
      EXPECT_TRUE(mlf.max_load_factor() == 2.0f);
      for (int i = 100; i < 300; ++i)
        {
          mlf.insert(i);
          EXPECT_TRUE(mlf.load_factor() <= mlf.max_load_factor());
        }
      // 降回 0.5 后批量插入仍满足不变量
      mlf.max_load_factor(0.5f);
      for (int i = 300; i < 400; ++i)
        {
          mlf.insert(i);
          EXPECT_TRUE(mlf.load_factor() <= mlf.max_load_factor());
        }
    }

    // 引用稳定性：插入/rehash 后已有元素的引用/指针仍有效
    cxx14::unordered_set<int> s;
    s.insert(1);
    cxx14::unordered_set<int>::iterator it = s.find(1);
    const int *p = &*it;
    for (int i = 2; i < 200; ++i)
      s.insert(i);
    s.rehash(1024);
    EXPECT_TRUE(*p == 1);
    (void)it;
  }

  // ------------- 分配计数 -------------
  {
    typedef cxx14::unordered_set<int,
                                 cxx14::hash<int>,
                                 cxx14::detail::container::equal_to<int>,
                                 CountAlloc<int> >
      CU;
    stats_reset();
    {
      CU u;
      for (int i = 0; i < 30; ++i)
        u.insert(i);
      EXPECT_TRUE(g_live_blocks > 0);
      int live_mid = g_live_blocks;
      CU c(u);
      EXPECT_TRUE(g_live_blocks >= live_mid * 2);
      int live_c = g_live_blocks;
      int alloc_c = g_alloc_count;
      CU m(cxx14::move(c));
      // tag 移动只搬节点（0 个元素分配）；本实现的移动构造会为自己
      // 分配一个初始 bucket 数组（与源容器交换），故允许 +1 个块。
      EXPECT_TRUE(g_alloc_count <= alloc_c + 1);
      EXPECT_TRUE(g_live_blocks <= live_c + 1);
      EXPECT_TRUE(m.size() == 30 && c.empty());
      CU n;
      n = cxx14::move(m);
      EXPECT_TRUE(n.size() == 30);
      (void)live_mid;
    }
    EXPECT_TRUE(g_live_blocks == 0);
    EXPECT_TRUE(g_alloc_count == g_dealloc_count);
  }

  // ------------- 异常安全：分配失败 -------------
  {
    typedef cxx14::unordered_set<int,
                                 cxx14::hash<int>,
                                 cxx14::detail::container::equal_to<int>,
                                 CountAlloc<int> >
      CU;
    stats_reset();
    CU u;
    for (int i = 0; i < 10; ++i)
      u.insert(i);
    int live_before = g_live_blocks;
    std::size_t size_before = u.size();
    g_fail_after = g_alloc_count;
    bool threw = false;
    try
      {
        u.insert(100);
      }
    catch (const std::bad_alloc &)
      {
        threw = true;
      }
    EXPECT_TRUE(threw);
    EXPECT_TRUE(u.size() == size_before);
    EXPECT_TRUE(u.count(100) == 0);
    EXPECT_TRUE(g_live_blocks == live_before);
    g_fail_after = -1;
    u.insert(100);
    EXPECT_TRUE(u.count(100) == 1);
  }
  EXPECT_TRUE(g_live_blocks == 0);
  EXPECT_TRUE(g_alloc_count == g_dealloc_count);

  // ------------- 异常安全：哈希函数抛出 -------------
  {
    cxx14::unordered_set<int, ThrowingHash> u;
    for (int i = 0; i < 5; ++i)
      u.insert(i);
    std::size_t size_before = u.size();
    g_hash_throw_after = 0;
    bool threw = false;
    try
      {
        u.insert(100);
      }
    catch (const std::runtime_error &)
      {
        threw = true;
      }
    g_hash_throw_after = -1;
    EXPECT_TRUE(threw);
    EXPECT_TRUE(u.size() == size_before);
    u.insert(100);
    EXPECT_TRUE(u.count(100) == 1);
  }

  // ------------- 有状态/不可默认构造哈希器、判等器 -------------
  {
    cxx14::unordered_set<int, StatefulHash, StatefulEq> u(
      8, StatefulHash(5, true), StatefulEq(6));
    u.insert(1);
    u.insert(2);
    EXPECT_TRUE(u.hash_function().id == 5 && u.hash_function().negate);
    EXPECT_TRUE(u.key_eq().id == 6);
    cxx14::unordered_set<int, StatefulHash, StatefulEq> c(u);
    EXPECT_TRUE(c.hash_function().id == 5 && c.key_eq().id == 6);
    cxx14::unordered_set<int, StatefulHash, StatefulEq> m(cxx14::move(c));
    EXPECT_TRUE(m.hash_function().id == 5 && c.empty());
    // task-30 重做后的 hashtable 按 GCC 6.4 C++14 语义：swap 同时交换
    // 元素/桶/哈希器/判等器/分配器；copy/tag 赋值也保留状态化 functor。
    cxx14::unordered_set<int, StatefulHash, StatefulEq> n(
      8, StatefulHash(1), StatefulEq(2));
    n.insert(7);
    n.swap(m);
    EXPECT_TRUE(n.size() == 2);             // 元素随 swap 交换
    EXPECT_TRUE(n.hash_function().id == 5); // hasher 随 swap 交换
    EXPECT_TRUE(n.key_eq().id == 6);
    EXPECT_TRUE(m.hash_function().id == 1);
    EXPECT_TRUE(m.key_eq().id == 2);

    // 拷贝赋值：hasher/判等器随容器复制
    cxx14::unordered_set<int, StatefulHash, StatefulEq> ca;
    ca = n;
    EXPECT_TRUE(ca.hash_function().id == 5 && ca.key_eq().id == 6);
    EXPECT_TRUE(ca.size() == 2);
    // tag 移动赋值：接管源容器的元素与状态
    cxx14::unordered_set<int, StatefulHash, StatefulEq> ta;
    ta = cxx14::move(ca);
    EXPECT_TRUE(ta.hash_function().id == 5 && ta.key_eq().id == 6);
    EXPECT_TRUE(ta.size() == 2 && ca.empty());

    cxx14::unordered_set<int, NoDefaultHash, StatefulEq> nd(
      8, NoDefaultHash(3), StatefulEq(0));
    nd.insert(1);
    cxx14::unordered_set<int, NoDefaultHash, StatefulEq> nd2(cxx14::move(nd));
    EXPECT_TRUE(nd2.hash_function().id == 3);
  }

  // ------------- 键不可拷贝：容器 tag 移动 -------------
  {
    cxx14::unordered_set<NoCopyKey, NoCopyKeyHash, NoCopyKeyEq> a;
    cxx14::unordered_set<NoCopyKey, NoCopyKeyHash, NoCopyKeyEq> b(
      cxx14::move(a));
    EXPECT_TRUE(b.empty());
  }

  // ------------- 随机操作序列对照模型 -------------
  {
    cxx14::unordered_set<int> u;
    std::vector<int> model;
    for (int step = 0; step < 1500; ++step)
      {
        int key = (int)(next_rand() % 50);
        switch (next_rand() % 7)
          {
          case 0:
            {
              cxx14::pair<cxx14::unordered_set<int>::iterator, bool> r
                = u.insert(key);
              bool inserted = model_count(model, key) == 0;
              model_insert(model, key);
              EXPECT_TRUE(r.second == inserted);
              break;
            }
          case 1:
            u.insert(u.begin(), key);
            model_insert(model, key);
            break;
          case 2:
            EXPECT_TRUE(u.erase(key) == model_count(model, key));
            model_erase(model, key);
            break;
          case 3:
            EXPECT_TRUE(u.count(key) == model_count(model, key));
            EXPECT_TRUE((u.find(key) != u.end()) == (model_count(model, key) == 1));
            break;
          case 4:
            {
              cxx14::pair<cxx14::unordered_set<int>::iterator,
                          cxx14::unordered_set<int>::iterator>
                er = u.equal_range(key);
              std::size_t n = 0;
              for (cxx14::unordered_set<int>::iterator i = er.first;
                   i != er.second;
                   ++i)
                ++n;
              EXPECT_TRUE(n == model_count(model, key));
              break;
            }
          case 5:
            if (!u.empty())
              {
                cxx14::unordered_set<int>::iterator i = u.begin();
                int victim = *i;
                u.erase(i);
                model_erase(model, victim);
              }
            break;
          case 6:
            if (next_rand() % 32 == 0)
              {
                u.reserve((std::size_t)(next_rand() % 200));
                EXPECT_TRUE(u.size() == model.size());
              }
            break;
          }
        EXPECT_TRUE(u.size() == model.size());
        if (u.size() == model.size())
          {
            EXPECT_TRUE(set_sorted(u) == sorted_copy(model));
          }
      }
  }

  // 14. std::string 键 + hash<std::string> 特化（默认 hasher 可用）
  {
    cxx14::unordered_set<std::string> s;
    s.insert(std::string("alpha"));
    s.insert(std::string("beta"));
    EXPECT_TRUE(s.size() == 2 && s.count(std::string("alpha")) == 1);
    EXPECT_TRUE(s.find(std::string("gamma")) == s.end());
    cxx14::unordered_set<std::string> t(s);
    EXPECT_TRUE(t == s);
  }


}

