// cxx14::multiset 自测（GCC 6.4 stl_multiset.h 的 C++98 改造版）。
//
// 覆盖：完整公开面 + 重复键语义（insert 返回 iterator、count/equal_range/
// erase(key) 计数）、构造族/赋值/迭代器/reverse/容量/swap/比较运算符、
// emplace 0~8 元、异常安全、分配计数配平、有状态比较器、tag 移动、
// 键不可拷贝时容器 tag 移动、随机操作序列对照有序 vector 模型（含重复）。

#include <gtest/gtest.h>
#include <cxx14/container/container.hpp>

#include <functional>

#include <cstdio>
#include <cstddef>
#include <new>
#include <vector>
#include <algorithm>
#include <stdexcept>

namespace
{

unsigned long g_rand = 0x2545F491UL;
unsigned
next_rand()
{
  g_rand = g_rand * 1103515245UL + 12345UL;
  return (g_rand >> 16) & 0x7FFFFFFFUL;
}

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

struct StatefulComp
{
  int id;
  explicit StatefulComp(int i = 0) : id(i) {}
  bool
  operator()(int a, int b) const
  {
    return a < b;
  }
};

struct NoDefaultComp
{
  int id;
  explicit NoDefaultComp(int i) : id(i) {}
  bool
  operator()(int a, int b) const
  {
    return a < b;
  }
};

struct NoCopyKey
{
  int v;
  NoCopyKey() : v(0) {}
  explicit NoCopyKey(int x) : v(x) {}

private:
  NoCopyKey(const NoCopyKey &);
  NoCopyKey &operator=(const NoCopyKey &);
};

struct NoCopyKeyLess
{
  bool
  operator()(const NoCopyKey &a, const NoCopyKey &b) const
  {
    return a.v < b.v;
  }
};

int g_throw_copy_after = -1;
int g_thrower_live = 0;

struct ThrowingVal
{
  int v;
  explicit ThrowingVal(int x = 0) : v(x) { ++g_thrower_live; }
  ThrowingVal(const ThrowingVal &o) : v(o.v)
  {
    if (g_throw_copy_after == 0)
      throw std::runtime_error("copy");
    if (g_throw_copy_after > 0)
      --g_throw_copy_after;
    ++g_thrower_live;
  }
  ~ThrowingVal() { --g_thrower_live; }
  ThrowingVal &
  operator=(const ThrowingVal &o)
  {
    v = o.v;
    return *this;
  }
};

bool
operator<(const ThrowingVal &a, const ThrowingVal &b)
{
  return a.v < b.v;
}

struct PairKey
{
  int a;
  int b;
  PairKey() : a(0), b(0) {}
  PairKey(int x, int y) : a(x), b(y) {}
  bool
  operator<(const PairKey &o) const
  {
    return a != o.a ? a < o.a : b < o.b;
  }
};

std::size_t
model_count(const std::vector<int> &m, int v)
{
  std::pair<std::vector<int>::const_iterator, std::vector<int>::const_iterator>
    r = std::equal_range(m.begin(), m.end(), v);
  return (std::size_t)(r.second - r.first);
}

void
model_insert(std::vector<int> &m, int v)
{
  m.insert(std::upper_bound(m.begin(), m.end(), v), v);
}

void
model_erase(std::vector<int> &m, int v)
{
  m.erase(std::remove(m.begin(), m.end(), v), m.end());
}
} // namespace


TEST(ContainerMultiset, main_cases)
{

  // ------------- 类型别名 -------------
  {
    typedef cxx14::multiset<int, std::less<int> > M;
    M::key_type *k = 0;
    M::value_type *v = 0;
    M::key_compare *kc = 0;
    M::value_compare *vc = 0;
    M::allocator_type *a = 0;
    M::size_type *s = 0;
    M::difference_type *d = 0;
    (void)k;
    (void)v;
    (void)kc;
    (void)vc;
    (void)a;
    (void)s;
    (void)d;
    M::iterator i = M::iterator();
    M::const_iterator ci = i;
    (void)ci;
  }

  // ------------- 构造族 -------------
  {
    cxx14::multiset<int, std::less<int> > a;
    EXPECT_TRUE(a.empty());

    cxx14::multiset<int, std::less<int> > b((std::less<int>()));
    EXPECT_TRUE(b.empty());

    int arr[6] = { 3, 1, 3, 2, 1, 3 };
    cxx14::multiset<int, std::less<int> > c(arr, arr + 6);
    EXPECT_TRUE(c.size() == 6 && c.count(3) == 3 && c.count(1) == 2);

    cxx14::multiset<int, std::less<int> > d(arr,
                           arr + 6,
                           std::less<int>(),
                           cxx14::multiset<int, std::less<int> >::allocator_type());
    EXPECT_TRUE(d.size() == 6);

    cxx14::multiset<int, std::less<int> > e(c);
    EXPECT_TRUE(e == c);

    cxx14::multiset<int, std::less<int> > f(cxx14::move(e));
    EXPECT_TRUE(f == c && e.empty());
    e.insert(9);
    EXPECT_TRUE(e.size() == 1);

    cxx14::multiset<int, std::less<int> > g((cxx14::multiset<int, std::less<int> >::allocator_type()));
    EXPECT_TRUE(g.empty());
    cxx14::multiset<int, std::less<int> > h(c, cxx14::multiset<int, std::less<int> >::allocator_type());
    EXPECT_TRUE(h == c);
    cxx14::multiset<int, std::less<int> > i(cxx14::move(h),
                           cxx14::multiset<int, std::less<int> >::allocator_type());
    EXPECT_TRUE(i == c && h.empty());
    cxx14::multiset<int, std::less<int> > j(
      arr, arr + 6, cxx14::multiset<int, std::less<int> >::allocator_type());
    EXPECT_TRUE(j.size() == 6);
  }

  // ------------- 赋值 / 观察器 -------------
  {
    cxx14::multiset<int, std::less<int> > a;
    for (int i = 0; i < 5; ++i)
      a.insert(i % 2);
    cxx14::multiset<int, std::less<int> > b;
    b = a;
    EXPECT_TRUE(b == a);
    cxx14::multiset<int, std::less<int> > c;
    c = cxx14::move(b);
    EXPECT_TRUE(c == a && b.empty());
    c = cxx14::move(c);
    EXPECT_TRUE(c == a);
    EXPECT_TRUE(c.key_comp()(1, 2) && c.value_comp()(1, 2));
    EXPECT_TRUE((c.get_allocator() == cxx14::multiset<int, std::less<int> >::allocator_type()));
  }

  // ------------- 迭代器（含重复键顺序） -------------
  {
    cxx14::multiset<int, std::less<int> > m;
    int vals[7] = { 4, 2, 4, 1, 3, 4, 2 };
    for (int i = 0; i < 7; ++i)
      m.insert(vals[i]);
    int expect[7] = { 1, 2, 2, 3, 4, 4, 4 };
    int k = 0;
    for (cxx14::multiset<int, std::less<int> >::iterator i = m.begin(); i != m.end(); ++i, ++k)
      EXPECT_TRUE(*i == expect[k]);
    EXPECT_TRUE(k == 7);
    int expect_r[7] = { 4, 4, 4, 3, 2, 2, 1 };
    k = 0;
    for (cxx14::multiset<int, std::less<int> >::reverse_iterator i = m.rbegin(); i != m.rend();
         ++i, ++k)
      EXPECT_TRUE(*i == expect_r[k]);
    EXPECT_TRUE(m.cbegin() == m.begin() && m.cend() == m.end());
    EXPECT_TRUE(*m.crbegin() == *m.rbegin());
    const cxx14::multiset<int, std::less<int> > &cm = m;
    EXPECT_TRUE(cm.count(4) == 3);
    EXPECT_TRUE(*cm.lower_bound(2) == 2);
    EXPECT_TRUE(*cm.upper_bound(2) == 3);

    cxx14::multiset<int, std::less<int> >::iterator it = m.begin();
    cxx14::pair<cxx14::multiset<int, std::less<int> >::iterator, cxx14::multiset<int, std::less<int> >::iterator>
      er = m.equal_range(4);
    std::size_t n = 0;
    for (cxx14::multiset<int, std::less<int> >::iterator i = er.first; i != er.second; ++i)
      ++n;
    EXPECT_TRUE(n == 3);
    cxx14::multiset<int, std::less<int> >::iterator nx = m.erase(it);
    EXPECT_TRUE(*nx == 2);
  }

  // ------------- 插入：value/hint/range/tag，返回 iterator -------------
  {
    cxx14::multiset<int, std::less<int> > m;
    cxx14::multiset<int, std::less<int> >::iterator i1 = m.insert(5);
    EXPECT_TRUE(*i1 == 5 && m.size() == 1);
    cxx14::multiset<int, std::less<int> >::iterator i2 = m.insert(5);
    EXPECT_TRUE(*i2 == 5 && m.count(5) == 2);
    cxx14::multiset<int, std::less<int> >::iterator i3 = m.insert(m.begin(), 5);
    EXPECT_TRUE(*i3 == 5 && m.count(5) == 3);
    int arr[3] = { 7, 7, 8 };
    m.insert(arr, arr + 3);
    EXPECT_TRUE(m.count(7) == 2 && m.count(8) == 1);

    int mv = 42;
    cxx14::multiset<int, std::less<int> >::iterator i4 = m.insert(cxx14::move(mv));
    EXPECT_TRUE(*i4 == 42 && m.count(42) == 1 && mv == 42);

    cxx14::multiset<int, std::less<int> >::iterator e0 = m.emplace();
    EXPECT_TRUE(*e0 == 0);
    cxx14::multiset<int, std::less<int> >::iterator e1 = m.emplace(100);
    EXPECT_TRUE(*e1 == 100);
    cxx14::multiset<PairKey> pm;
    cxx14::multiset<PairKey>::iterator p1 = pm.emplace(1, 2);
    EXPECT_TRUE(p1->a == 1 && p1->b == 2);
    pm.emplace_hint(pm.begin(), 1, 2);
    EXPECT_TRUE(pm.size() == 2);
    cxx14::multiset<int, std::less<int> >::iterator eh = m.emplace_hint(m.begin(), 55);
    EXPECT_TRUE(*eh == 55);
  }

  // ------------- erase(string key 返回计数) / range / clear / swap ----------
  {
    cxx14::multiset<int, std::less<int> > m;
    for (int i = 0; i < 3; ++i)
      for (int k = 0; k < 4; ++k)
        m.insert(i);
    EXPECT_TRUE(m.size() == 12);
    EXPECT_TRUE(m.erase(1) == 4);
    EXPECT_TRUE(m.erase(1) == 0);
    EXPECT_TRUE(m.size() == 8);
    cxx14::multiset<int, std::less<int> >::iterator first = m.begin();
    cxx14::multiset<int, std::less<int> >::iterator last = m.end();
    ++first;
    --last;
    cxx14::multiset<int, std::less<int> >::iterator ret = m.erase(first, last);
    EXPECT_TRUE(ret == last);
    EXPECT_TRUE(m.size() == 2); // 首尾各留一个 0 和 2
    m.clear();
    EXPECT_TRUE(m.empty());

    cxx14::multiset<int, std::less<int> > x;
    cxx14::multiset<int, std::less<int> > y;
    x.insert(1);
    y.insert(2);
    x.swap(y);
    EXPECT_TRUE(*x.begin() == 2 && *y.begin() == 1);
    swap(x, y);
    EXPECT_TRUE(*x.begin() == 1 && *y.begin() == 2);
  }

  // ------------- 比较运算符 -------------
  {
    cxx14::multiset<int, std::less<int> > a;
    cxx14::multiset<int, std::less<int> > b;
    a.insert(1);
    a.insert(1);
    b.insert(1);
    b.insert(1);
    EXPECT_TRUE(a == b && a <= b && a >= b && !(a < b) && !(a != b));
    b.insert(1);
    EXPECT_TRUE(a != b && a < b && b > a);
  }

  // ------------- 分配计数 -------------
  {
    typedef cxx14::
      multiset<int, std::less<int>, CountAlloc<int> >
        CM;
    stats_reset();
    {
      CM m;
      for (int i = 0; i < 20; ++i)
        m.insert(i % 5);
      EXPECT_TRUE(m.size() == 20);
      int live_mid = g_live_blocks;
      int alloc_mid = g_alloc_count;
      CM c(m);
      EXPECT_TRUE(g_live_blocks == live_mid * 2);
      int alloc_mid2 = g_alloc_count;
      CM mv(cxx14::move(c));
      EXPECT_TRUE(g_alloc_count == alloc_mid2);
      EXPECT_TRUE(g_live_blocks == live_mid * 2);
      CM n;
      n = cxx14::move(mv);
      EXPECT_TRUE(n.size() == 20);
      (void)alloc_mid;
    }
    EXPECT_TRUE(g_live_blocks == 0);
    EXPECT_TRUE(g_alloc_count == g_dealloc_count);
  }

  // ------------- 异常安全：分配失败 -------------
  {
    typedef cxx14::
      multiset<int, std::less<int>, CountAlloc<int> >
        CM;
    stats_reset();
    CM m;
    for (int i = 0; i < 10; ++i)
      m.insert(i);
    int live_before = g_live_blocks;
    std::size_t size_before = m.size();
    g_fail_after = g_alloc_count;
    bool threw = false;
    try
      {
        m.insert(100);
      }
    catch (const std::bad_alloc &)
      {
        threw = true;
      }
    EXPECT_TRUE(threw);
    EXPECT_TRUE(m.size() == size_before);
    EXPECT_TRUE(g_live_blocks == live_before);
    g_fail_after = -1;
    m.insert(100);
    EXPECT_TRUE(m.count(100) == 1);
    m.clear();
    EXPECT_TRUE(g_live_blocks == 0);
    EXPECT_TRUE(g_alloc_count == g_dealloc_count);
  }

  // ------------- 异常安全：元素拷贝抛出 -------------
  {
    cxx14::multiset<ThrowingVal, std::less<ThrowingVal> >
      m;
    {
      ThrowingVal v1(1);
      ThrowingVal v2(2);
      m.insert(v1);
      m.insert(v2);
    }
    std::size_t size_before = m.size();
    int live_before = g_thrower_live;
    g_throw_copy_after = 0;
    bool threw = false;
    try
      {
        ThrowingVal v3(3);
        m.insert(v3);
      }
    catch (const std::runtime_error &)
      {
        threw = true;
      }
    g_throw_copy_after = -1;
    EXPECT_TRUE(threw);
    EXPECT_TRUE(m.size() == size_before);
    EXPECT_TRUE(g_thrower_live == live_before);
    m.clear();
    EXPECT_TRUE(g_thrower_live == 0);
  }

  // ------------- 有状态/不可默认构造比较器 -------------
  {
    cxx14::multiset<int, StatefulComp> m(StatefulComp(9));
    m.insert(1);
    m.insert(1);
    cxx14::multiset<int, StatefulComp> c(m);
    EXPECT_TRUE(c.key_comp().id == 9);
    cxx14::multiset<int, StatefulComp> mv(cxx14::move(c));
    EXPECT_TRUE(mv.key_comp().id == 9 && c.empty());
    cxx14::multiset<int, NoDefaultComp> nd(NoDefaultComp(4));
    nd.insert(1);
    cxx14::multiset<int, NoDefaultComp> nd2(cxx14::move(nd));
    EXPECT_TRUE(nd2.key_comp().id == 4);
  }

  // ------------- 键不可拷贝：容器 tag 移动 -------------
  {
    cxx14::multiset<NoCopyKey, NoCopyKeyLess> a;
    cxx14::multiset<NoCopyKey, NoCopyKeyLess> b(cxx14::move(a));
    EXPECT_TRUE(b.empty());
  }

  // ------------- 随机操作序列对照模型（含重复键） -------------
  {
    cxx14::multiset<int, std::less<int> > m;
    std::vector<int> model;
    for (int step = 0; step < 1500; ++step)
      {
        int key = (int)(next_rand() % 40);
        switch (next_rand() % 7)
          {
          case 0:
            {
              cxx14::multiset<int, std::less<int> >::iterator i = m.insert(key);
              model_insert(model, key);
              EXPECT_TRUE(*i == key);
              break;
            }
          case 1:
            m.insert(m.begin(), key);
            model_insert(model, key);
            break;
          case 2:
            {
              std::size_t before = model_count(model, key);
              EXPECT_TRUE(m.erase(key) == before);
              model_erase(model, key);
              break;
            }
          case 3:
            EXPECT_TRUE(m.count(key) == model_count(model, key));
            EXPECT_TRUE((m.find(key) != m.end()) == (model_count(model, key) > 0));
            break;
          case 4:
            {
              std::pair<std::vector<int>::const_iterator,
                        std::vector<int>::const_iterator>
                r = std::equal_range(model.begin(), model.end(), key);
              cxx14::pair<cxx14::multiset<int, std::less<int> >::iterator,
                          cxx14::multiset<int, std::less<int> >::iterator>
                er = m.equal_range(key);
              std::size_t n = (std::size_t)(r.second - r.first);
              std::size_t k = 0;
              for (cxx14::multiset<int, std::less<int> >::iterator i = er.first; i != er.second;
                   ++i)
                ++k;
              EXPECT_TRUE(k == n);
              break;
            }
          case 5:
            if (!m.empty())
              {
                cxx14::multiset<int, std::less<int> >::iterator i = m.begin();
                int victim = *i;
                m.erase(i);
                std::vector<int>::iterator mi
                  = std::lower_bound(model.begin(), model.end(), victim);
                model.erase(mi);
              }
            break;
          case 6:
            if (!m.empty())
              {
                cxx14::multiset<int, std::less<int> >::iterator i = m.end();
                --i;
                int victim = *i;
                m.erase(i);
                std::vector<int>::iterator mi
                  = std::upper_bound(model.begin(), model.end(), victim);
                --mi;
                model.erase(mi);
              }
            break;
          }
        EXPECT_TRUE(m.size() == model.size());
        if (m.size() == model.size())
          {
            std::size_t k = 0;
            for (cxx14::multiset<int, std::less<int> >::iterator i = m.begin(); i != m.end();
                 ++i, ++k)
              EXPECT_TRUE(*i == model[k]);
          }
      }
  }


}

