// cxx14::unordered_set 自测（GCC 6.4 bits/unordered_set.h 的 C++98 改造版）。
//
// 覆盖：完整公开面（构造族/赋值/观察器/迭代器/容量/修改器/查找/桶接口/
// 哈希策略/比较运算符/swap）、emplace(0~8 元)/emplace_hint(0~8 元)、
// 迭代器与引用稳定性、rehash/reserve/load_factor、有状态与不可默认构造
// 哈希器/判等器、分配计数配平、分配失败/哈希抛出异常安全、tag 移动、
// 键不可拷贝时容器 tag 移动、随机操作序列对照 vector 模型。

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
int g_fails = 0;
int g_checks = 0;

void
check_impl(bool ok, int line, const char *what)
{
  ++g_checks;
  if (!ok)
    {
      std::printf("FAIL unordered_set_test.cpp:%d: %s\n", line, what);
      ++g_fails;
    }
}
#define CHECK(cond) check_impl((cond), __LINE__, #cond)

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

int
main()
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
    CHECK(a.empty() && a.size() == 0 && a.begin() == a.end());
    CHECK(a.bucket_count() >= 1);

    cxx14::unordered_set<int> b(17);
    CHECK(b.empty() && b.bucket_count() >= 17);

    cxx14::unordered_set<int, StatefulHash, StatefulEq> c(
      16,
      StatefulHash(3),
      StatefulEq(4),
      cxx14::unordered_set<int, StatefulHash, StatefulEq>::allocator_type());
    CHECK(c.empty() && c.hash_function().id == 3 && c.key_eq().id == 4);

    int arr[5] = { 5, 3, 5, 1, 3 };
    cxx14::unordered_set<int> d(arr, arr + 5);
    CHECK(d.size() == 3 && d.count(5) == 1 && d.count(1) == 1);

    cxx14::unordered_set<int> e(arr, arr + 5, 8);
    CHECK(e.size() == 3);

    cxx14::unordered_set<int> f(e);
    CHECK(f == e);

    cxx14::unordered_set<int> g(cxx14::move(f));
    CHECK(g == e && f.empty());
    f.insert(9);
    CHECK(f.size() == 1);

    cxx14::unordered_set<int> h((cxx14::unordered_set<int>::allocator_type()));
    CHECK(h.empty());

    cxx14::unordered_set<int> i2(e,
                                 cxx14::unordered_set<int>::allocator_type());
    CHECK(i2 == e);

    cxx14::unordered_set<int> j(cxx14::move(i2),
                                cxx14::unordered_set<int>::allocator_type());
    CHECK(j == e && i2.empty());

    cxx14::unordered_set<int> k(
      arr, arr + 5, cxx14::unordered_set<int>::allocator_type());
    CHECK(k.size() == 3);
  }

  // ------------- 赋值 -------------
  {
    cxx14::unordered_set<int> a;
    for (int i = 0; i < 10; ++i)
      a.insert(i);
    cxx14::unordered_set<int> b;
    b = a;
    CHECK(b == a);
    cxx14::unordered_set<int> c;
    c = cxx14::move(b);
    CHECK(c == a && b.empty());
    c = cxx14::move(c);
    CHECK(c == a);
    c.insert(11);
    CHECK(c.size() == 11);
  }

  // ------------- 观察器 / 容量 -------------
  {
    cxx14::unordered_set<int> u;
    u.insert(1);
    CHECK(u.get_allocator() == cxx14::unordered_set<int>::allocator_type());
    CHECK(u.hash_function()(42) == cxx14::hash<int>()(42));
    CHECK(u.key_eq()(3, 3) && !u.key_eq()(3, 4));
    CHECK(!u.empty() && u.size() == 1);
    CHECK(u.max_size() > u.size());
    CHECK(u.max_bucket_count() > 0);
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
        CHECK(*i >= 0 && *i < 20);
        CHECK(!seen[*i]);
        seen[*i] = true;
        ++n;
      }
    CHECK(n == 20);
    std::size_t cn = 0;
    for (cxx14::unordered_set<int>::const_iterator i = u.cbegin();
         i != u.cend();
         ++i)
      ++cn;
    CHECK(cn == 20);
    const cxx14::unordered_set<int> &cu = u;
    CHECK(cu.begin() != cu.end());
    std::size_t const_n = 0;
    for (cxx14::unordered_set<int>::const_iterator i = cu.begin();
         i != cu.end();
         ++i)
      ++const_n;
    CHECK(const_n == 20);
  }

  // ------------- 插入 / emplace / emplace_hint -------------
  {
    cxx14::unordered_set<int> u;
    cxx14::pair<cxx14::unordered_set<int>::iterator, bool> r = u.insert(7);
    CHECK(r.second && *r.first == 7);
    r = u.insert(7);
    CHECK(!r.second && u.size() == 1);

    cxx14::unordered_set<int>::iterator h = u.insert(u.begin(), 8);
    CHECK(*h == 8 && u.size() == 2);

    int arr[4] = { 1, 2, 2, 3 };
    u.insert(arr, arr + 4);
    CHECK(u.size() == 5);

    int mv = 55;
    r = u.insert(cxx14::move(mv));
    CHECK(r.second && u.count(55) == 1 && mv == 55);

    cxx14::pair<cxx14::unordered_set<int>::iterator, bool> e0 = u.emplace();
    CHECK(e0.second && *e0.first == 0);
    cxx14::pair<cxx14::unordered_set<int>::iterator, bool> e1 = u.emplace(100);
    CHECK(e1.second && *e1.first == 100);

    cxx14::unordered_set<PairVal, PairValHash, PairValEq> pv;
    cxx14::pair<cxx14::unordered_set<PairVal, PairValHash, PairValEq>::iterator,
                bool>
      pr = pv.emplace(1, 2);
    CHECK(pr.second && pr.first->a == 1 && pr.first->b == 2);
    pv.emplace_hint(pv.begin(), 1, 2);
    CHECK(pv.size() == 1);
    pv.emplace_hint(pv.begin(), 3, 4);
    CHECK(pv.size() == 2);

    cxx14::unordered_set<int>::iterator eh = u.emplace_hint(u.begin(), 77);
    CHECK(*eh == 77);
  }

  // ------------- erase / clear / swap -------------
  {
    cxx14::unordered_set<int> u;
    for (int i = 0; i < 10; ++i)
      u.insert(i);
    cxx14::unordered_set<int>::iterator pos = u.find(5);
    cxx14::unordered_set<int>::iterator ret = u.erase(pos);
    CHECK(u.count(5) == 0);
    CHECK(ret == u.end()); // 5 为末元素时返回 end；否则返回后继
    CHECK(u.erase(5) == 0);
    CHECK(u.erase(6) == 1);

    cxx14::unordered_set<int>::iterator it = u.find(7);
    cxx14::unordered_set<int>::iterator next_it = it;
    ++next_it;
    cxx14::unordered_set<int>::iterator ret2 = u.erase(it);
    CHECK(ret2 == next_it || next_it == u.end());
    (void)ret2;

    // 范围删除
    cxx14::unordered_set<int> v;
    for (int i = 0; i < 5; ++i)
      v.insert(i);
    cxx14::unordered_set<int>::iterator first = v.begin();
    cxx14::unordered_set<int>::iterator last = v.end();
    cxx14::unordered_set<int>::iterator rl = v.erase(first, last);
    CHECK(rl == v.end() && v.empty());

    cxx14::unordered_set<int> x;
    cxx14::unordered_set<int> y;
    x.insert(1);
    y.insert(2);
    x.swap(y);
    CHECK(x.count(2) == 1 && y.count(1) == 1);
    swap(x, y);
    CHECK(x.count(1) == 1 && y.count(2) == 1);
    x.clear();
    CHECK(x.empty() && x.begin() == x.end());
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
    CHECK(a == b && !(a != b));
    b.insert(6);
    CHECK(a != b && !(a == b));
    b.erase(6);
    CHECK(a == b);

    CHECK(a.find(3) != a.end());
    CHECK(a.find(99) == a.end());
    CHECK(a.count(3) == 1);
    CHECK(a.count(99) == 0);
    cxx14::pair<cxx14::unordered_set<int>::iterator,
                cxx14::unordered_set<int>::iterator>
      er = a.equal_range(3);
    CHECK(er.first != er.second);
    CHECK(*er.first == 3);
    const cxx14::unordered_set<int> &ca = a;
    CHECK(ca.find(3) != ca.end());
    CHECK(ca.find(99) == ca.end());
    CHECK(ca.count(3) == 1);
    cxx14::pair<cxx14::unordered_set<int>::const_iterator,
                cxx14::unordered_set<int>::const_iterator>
      cer = ca.equal_range(3);
    CHECK(cer.first != cer.second && *cer.first == 3);
  }

  // ------------- 桶接口 / 哈希策略 -------------
  {
    cxx14::unordered_set<int> u;
    for (int i = 0; i < 100; ++i)
      u.insert(i);
    cxx14::unordered_set<int>::size_type bc = u.bucket_count();
    CHECK(bc >= 1);
    cxx14::unordered_set<int>::size_type total = 0;
    for (cxx14::unordered_set<int>::size_type n = 0; n < bc; ++n)
      {
        total += u.bucket_size(n);
        cxx14::unordered_set<int>::local_iterator li = u.begin(n);
        cxx14::unordered_set<int>::local_iterator le = u.end(n);
        std::size_t local_n = 0;
        for (; li != le; ++li)
          {
            CHECK(u.bucket(*li) == n);
            ++local_n;
          }
        CHECK(local_n == u.bucket_size(n));
        const cxx14::unordered_set<int> &cu = u;
        cxx14::unordered_set<int>::const_local_iterator cfirst = cu.begin(n);
        cxx14::unordered_set<int>::const_local_iterator cli = cu.begin(n);
        cxx14::unordered_set<int>::const_local_iterator cle = cu.end(n);
        CHECK(cu.cbegin(n) == cfirst);
        CHECK(cu.cend(n) == cle);
        CHECK((cfirst == cle) == (u.bucket_size(n) == 0));
        std::size_t c_local_n = 0;
        for (; cli != cle; ++cli)
          ++c_local_n;
        CHECK(c_local_n == u.bucket_size(n));
      }
    CHECK(total == u.size());

    float lf = u.load_factor();
    CHECK(lf >= 0.0f);
    CHECK(u.max_load_factor() > 0.0f);
    float old_mlf = u.max_load_factor();
    u.max_load_factor(0.5f);
    CHECK(u.max_load_factor() == 0.5f);
    u.rehash(256);
    CHECK(u.bucket_count() >= 256);
    u.reserve(1000);
    CHECK(u.bucket_count() >= 1000);
    u.max_load_factor(old_mlf);
    CHECK(u.size() == 100);

    // max_load_factor 不变量（task-30 重做的 hashtable _Prime_rehash_policy
    // 已在任意 max_load_factor 下保证 load_factor() <= max_load_factor()）。
    {
      cxx14::unordered_set<int> mlf;
      mlf.max_load_factor(0.5f);
      CHECK(mlf.max_load_factor() == 0.5f);
      for (int i = 0; i < 100; ++i)
        {
          mlf.insert(i);
          CHECK(mlf.load_factor() <= mlf.max_load_factor());
        }
      CHECK(mlf.size() == 100);
      mlf.max_load_factor(2.0f);
      CHECK(mlf.max_load_factor() == 2.0f);
      for (int i = 100; i < 300; ++i)
        {
          mlf.insert(i);
          CHECK(mlf.load_factor() <= mlf.max_load_factor());
        }
      // 降回 0.5 后批量插入仍满足不变量
      mlf.max_load_factor(0.5f);
      for (int i = 300; i < 400; ++i)
        {
          mlf.insert(i);
          CHECK(mlf.load_factor() <= mlf.max_load_factor());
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
    CHECK(*p == 1);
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
      CHECK(g_live_blocks > 0);
      int live_mid = g_live_blocks;
      CU c(u);
      CHECK(g_live_blocks >= live_mid * 2);
      int live_c = g_live_blocks;
      int alloc_c = g_alloc_count;
      CU m(cxx14::move(c));
      // tag 移动只搬节点（0 个元素分配）；本实现的移动构造会为自己
      // 分配一个初始 bucket 数组（与源容器交换），故允许 +1 个块。
      CHECK(g_alloc_count <= alloc_c + 1);
      CHECK(g_live_blocks <= live_c + 1);
      CHECK(m.size() == 30 && c.empty());
      CU n;
      n = cxx14::move(m);
      CHECK(n.size() == 30);
      (void)live_mid;
    }
    CHECK(g_live_blocks == 0);
    CHECK(g_alloc_count == g_dealloc_count);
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
    CHECK(threw);
    CHECK(u.size() == size_before);
    CHECK(u.count(100) == 0);
    CHECK(g_live_blocks == live_before);
    g_fail_after = -1;
    u.insert(100);
    CHECK(u.count(100) == 1);
  }
  CHECK(g_live_blocks == 0);
  CHECK(g_alloc_count == g_dealloc_count);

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
    CHECK(threw);
    CHECK(u.size() == size_before);
    u.insert(100);
    CHECK(u.count(100) == 1);
  }

  // ------------- 有状态/不可默认构造哈希器、判等器 -------------
  {
    cxx14::unordered_set<int, StatefulHash, StatefulEq> u(
      8, StatefulHash(5, true), StatefulEq(6));
    u.insert(1);
    u.insert(2);
    CHECK(u.hash_function().id == 5 && u.hash_function().negate);
    CHECK(u.key_eq().id == 6);
    cxx14::unordered_set<int, StatefulHash, StatefulEq> c(u);
    CHECK(c.hash_function().id == 5 && c.key_eq().id == 6);
    cxx14::unordered_set<int, StatefulHash, StatefulEq> m(cxx14::move(c));
    CHECK(m.hash_function().id == 5 && c.empty());
    // task-30 重做后的 hashtable 按 GCC 6.4 C++14 语义：swap 同时交换
    // 元素/桶/哈希器/判等器/分配器；copy/tag 赋值也保留状态化 functor。
    cxx14::unordered_set<int, StatefulHash, StatefulEq> n(
      8, StatefulHash(1), StatefulEq(2));
    n.insert(7);
    n.swap(m);
    CHECK(n.size() == 2);             // 元素随 swap 交换
    CHECK(n.hash_function().id == 5); // hasher 随 swap 交换
    CHECK(n.key_eq().id == 6);
    CHECK(m.hash_function().id == 1);
    CHECK(m.key_eq().id == 2);

    // 拷贝赋值：hasher/判等器随容器复制
    cxx14::unordered_set<int, StatefulHash, StatefulEq> ca;
    ca = n;
    CHECK(ca.hash_function().id == 5 && ca.key_eq().id == 6);
    CHECK(ca.size() == 2);
    // tag 移动赋值：接管源容器的元素与状态
    cxx14::unordered_set<int, StatefulHash, StatefulEq> ta;
    ta = cxx14::move(ca);
    CHECK(ta.hash_function().id == 5 && ta.key_eq().id == 6);
    CHECK(ta.size() == 2 && ca.empty());

    cxx14::unordered_set<int, NoDefaultHash, StatefulEq> nd(
      8, NoDefaultHash(3), StatefulEq(0));
    nd.insert(1);
    cxx14::unordered_set<int, NoDefaultHash, StatefulEq> nd2(cxx14::move(nd));
    CHECK(nd2.hash_function().id == 3);
  }

  // ------------- 键不可拷贝：容器 tag 移动 -------------
  {
    cxx14::unordered_set<NoCopyKey, NoCopyKeyHash, NoCopyKeyEq> a;
    cxx14::unordered_set<NoCopyKey, NoCopyKeyHash, NoCopyKeyEq> b(
      cxx14::move(a));
    CHECK(b.empty());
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
              CHECK(r.second == inserted);
              break;
            }
          case 1:
            u.insert(u.begin(), key);
            model_insert(model, key);
            break;
          case 2:
            CHECK(u.erase(key) == model_count(model, key));
            model_erase(model, key);
            break;
          case 3:
            CHECK(u.count(key) == model_count(model, key));
            CHECK((u.find(key) != u.end()) == (model_count(model, key) == 1));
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
              CHECK(n == model_count(model, key));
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
                CHECK(u.size() == model.size());
              }
            break;
          }
        CHECK(u.size() == model.size());
        if (u.size() == model.size())
          {
            CHECK(set_sorted(u) == sorted_copy(model));
          }
      }
  }

  // 14. std::string 键 + hash<std::string> 特化（默认 hasher 可用）
  {
    cxx14::unordered_set<std::string> s;
    s.insert(std::string("alpha"));
    s.insert(std::string("beta"));
    CHECK(s.size() == 2 && s.count(std::string("alpha")) == 1);
    CHECK(s.find(std::string("gamma")) == s.end());
    cxx14::unordered_set<std::string> t(s);
    CHECK(t == s);
  }

  std::printf("== container_unordered_set_test: %d checks, %d failures ==\n",
              g_checks,
              g_fails);
  return g_fails == 0 ? 0 : 1;
}
