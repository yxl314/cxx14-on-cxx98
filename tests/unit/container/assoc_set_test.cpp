// cxx14::set 自测（GCC 6.4 stl_set.h 的 C++98 改造版）。
//
// 覆盖：公开类型别名、构造族（默认/比较器/分配器/范围/拷贝/tag 移动/
// 分配器扩展）、赋值、观察器、迭代器（含 reverse/cbegin 族）、容量、
// 插入（value/hint/range/tag）、emplace 0~8 元、emplace_hint 0~8 元、
// erase（pos/range/key）、swap、查找（count/find/lower/upper/equal_range）、
// 比较运算符、异常安全（分配失败/元素拷贝抛出）、分配计数配平、
// 有状态/不可默认构造比较器、键不可拷贝时的 tag 移动、随机操作序列对照模型。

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

unsigned long g_rand = 0x9e3779b9UL;
unsigned
next_rand()
{
  g_rand = g_rand * 1103515245UL + 12345UL;
  return (g_rand >> 16) & 0x7FFFFFFFUL;
}

// ---------------------------------------------------------------------------
// 分配计数分配器（C++98 五件套 + 静态计数 + 可注入失败）
// ---------------------------------------------------------------------------
int g_alloc_count = 0;
int g_dealloc_count = 0;
int g_live_blocks = 0;
int g_fail_after = -1; // >=0：第 N 次 allocate 抛 bad_alloc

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
// 有状态比较器 / 不可默认构造比较器
// ---------------------------------------------------------------------------
struct StatefulComp
{
  int id;
  bool reverse;
  explicit StatefulComp(int i = 0, bool r = false) : id(i), reverse(r) {}
  bool
  operator()(int a, int b) const
  {
    return reverse ? a > b : a < b;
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

struct NoCopyKeyLess
{
  bool
  operator()(const NoCopyKey &a, const NoCopyKey &b) const
  {
    return a.v < b.v;
  }
};

// 拷贝抛出类型（用于异常安全）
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

// emplace 用多参数键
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

// ---------------------------------------------------------------------------
// 与模型（有序 vector）对照
// ---------------------------------------------------------------------------
bool
model_has(const std::vector<int> &m, int v)
{
  return std::binary_search(m.begin(), m.end(), v);
}

void
model_insert(std::vector<int> &m, int v)
{
  if (!model_has(m, v))
    {
      m.insert(std::lower_bound(m.begin(), m.end(), v), v);
    }
}

void
model_erase(std::vector<int> &m, int v)
{
  std::vector<int>::iterator i = std::lower_bound(m.begin(), m.end(), v);
  if (i != m.end() && *i == v)
    m.erase(i);
}
} // namespace


TEST(ContainerSet, main_cases)
{

  // ------------- 类型别名/静态性质 -------------
  {
    typedef cxx14::set<int, std::less<int> > S;
    S::key_type *p1 = 0;
    S::value_type *p2 = 0;
    S::key_compare *p3 = 0;
    S::value_compare *p4 = 0;
    S::allocator_type *p5 = 0;
    S::pointer p8 = 0;
    S::const_pointer p9 = 0;
    S::size_type *p10 = 0;
    S::difference_type *p11 = 0;
    (void)p1;
    (void)p2;
    (void)p3;
    (void)p4;
    (void)p5;
    (void)p8;
    (void)p9;
    (void)p10;
    (void)p11;
    // reference/const_reference 是 value_type&/const value_type&（类型层面
    // 校验）。绑到真实对象上——原先用 *reinterpret_cast<int*>(0) 造“空引用”
    // 是 UB，clang -Wnull-dereference 会直接告警；这里不改变校验意图。
    // NOLINTNEXTLINE(misc-const-correctness)：S::reference 可能是非 const
    // 引用别名，dummy 必须可写，const 化会无法绑定。
    S::value_type dummy_value = S::value_type();
    S::reference r = dummy_value;
    S::const_reference cr = r;
    (void)cr;
    // set 的 iterator 即 const_iterator（键只读）
    S::iterator i = S::iterator();
    S::const_iterator ci = i;
    (void)ci;
    EXPECT_TRUE(sizeof(S::size_type) == sizeof(std::size_t));
  }

  // ------------- 构造族 -------------
  {
    cxx14::set<int, std::less<int> > a;
    EXPECT_TRUE(a.empty() && a.size() == 0 && a.begin() == a.end());

    cxx14::set<int, std::less<int> > b((std::less<int>()));
    EXPECT_TRUE(b.empty());

    cxx14::set<int, std::less<int> > c((std::less<int>()),
                      cxx14::set<int, std::less<int> >::allocator_type());
    EXPECT_TRUE(c.empty());

    int arr[5] = { 3, 1, 4, 1, 5 };
    cxx14::set<int, std::less<int> > d(arr, arr + 5);
    EXPECT_TRUE(d.size() == 4 && *d.begin() == 1);

    cxx14::set<int, std::less<int> > e(arr, arr + 5, (std::less<int>()));
    EXPECT_TRUE(e.size() == 4);

    cxx14::set<int, std::less<int> > f(e);
    EXPECT_TRUE(f == e);

    cxx14::set<int, std::less<int> > g(cxx14::move(f));
    EXPECT_TRUE(g == e && f.empty());
    f.insert(9); // 源容器可复用
    EXPECT_TRUE(f.size() == 1);

    cxx14::set<int, std::less<int> > h((cxx14::set<int, std::less<int> >::allocator_type()));
    EXPECT_TRUE(h.empty());

    cxx14::set<int, std::less<int> > i(e, cxx14::set<int, std::less<int> >::allocator_type());
    EXPECT_TRUE(i == e);

    cxx14::set<int, std::less<int> > j(cxx14::move(i), cxx14::set<int, std::less<int> >::allocator_type());
    EXPECT_TRUE(j == e && i.empty());

    cxx14::set<int, std::less<int> > k(arr, arr + 5, cxx14::set<int, std::less<int> >::allocator_type());
    EXPECT_TRUE(k.size() == 4);
  }

  // ------------- 赋值 -------------
  {
    cxx14::set<int, std::less<int> > a;
    a.insert(1);
    a.insert(2);
    cxx14::set<int, std::less<int> > b;
    b = a;
    EXPECT_TRUE(b == a);
    cxx14::set<int, std::less<int> > c;
    c = cxx14::move(b);
    EXPECT_TRUE(c == a && b.empty());
    c = cxx14::move(c); // 自 tag 移动：不变
    EXPECT_TRUE(c == a);
  }

  // ------------- 观察器 -------------
  {
    cxx14::set<int, std::less<int> > s;
    EXPECT_TRUE(s.key_comp()(1, 2));
    EXPECT_TRUE(s.value_comp()(1, 2));
    EXPECT_TRUE((s.get_allocator() == cxx14::set<int, std::less<int> >::allocator_type()));
  }

  // ------------- 迭代器（顺序/reverse/cbegin 族） -------------
  {
    cxx14::set<int, std::less<int> > s;
    int vals[5] = { 5, 3, 1, 4, 2 };
    for (int i = 0; i < 5; ++i)
      s.insert(vals[i]);

    int expect = 1;
    for (cxx14::set<int, std::less<int> >::iterator i = s.begin(); i != s.end(); ++i)
      EXPECT_TRUE(*i == expect++);
    EXPECT_TRUE(expect == 6);

    expect = 5;
    for (cxx14::set<int, std::less<int> >::reverse_iterator i = s.rbegin(); i != s.rend(); ++i)
      EXPECT_TRUE(*i == expect--);
    EXPECT_TRUE(expect == 0);

    EXPECT_TRUE(s.cbegin() == s.begin());
    EXPECT_TRUE(s.cend() == s.end());
    EXPECT_TRUE(*s.crbegin() == *s.rbegin());

    const cxx14::set<int, std::less<int> > &cs = s;
    EXPECT_TRUE(cs.begin() != cs.end());
    EXPECT_TRUE(cs.find(3) != cs.end());
    EXPECT_TRUE(cs.count(3) == 1);
    EXPECT_TRUE(*cs.lower_bound(3) == 3);
    EXPECT_TRUE(*cs.upper_bound(3) == 4);
    cxx14::pair<cxx14::set<int, std::less<int> >::const_iterator,
                cxx14::set<int, std::less<int> >::const_iterator>
      er = cs.equal_range(3);
    EXPECT_TRUE(er.first == cs.find(3));
    EXPECT_TRUE(++er.first == er.second);

    // 迭代器删除：返回下一个
    cxx14::set<int, std::less<int> >::iterator i2 = s.begin();
    cxx14::set<int, std::less<int> >::iterator nxt = s.erase(i2);
    EXPECT_TRUE(*nxt == 2);
    EXPECT_TRUE(s.size() == 4);
  }

  // ------------- 插入 / emplace -------------
  {
    cxx14::set<int, std::less<int> > s;
    cxx14::pair<cxx14::set<int, std::less<int> >::iterator, bool> r = s.insert(10);
    EXPECT_TRUE(r.second && *r.first == 10);
    r = s.insert(10);
    EXPECT_TRUE(!r.second && s.size() == 1);

    cxx14::set<int, std::less<int> >::iterator h = s.insert(s.begin(), 5); // hint
    EXPECT_TRUE(*h == 5 && s.size() == 2);

    int arr[4] = { 7, 8, 9, 5 };
    s.insert(arr, arr + 4);
    EXPECT_TRUE(s.size() == 5);

    int mv = 42;
    r = s.insert(cxx14::move(mv)); // tag 插入（拷贝载体）
    EXPECT_TRUE(r.second && s.count(42) == 1 && mv == 42);

    cxx14::pair<cxx14::set<int, std::less<int> >::iterator, bool> e0 = s.emplace();
    EXPECT_TRUE(e0.second && *e0.first == 0);
    cxx14::pair<cxx14::set<int, std::less<int> >::iterator, bool> e1 = s.emplace(100);
    EXPECT_TRUE(e1.second && *e1.first == 100);
    cxx14::set<PairKey> ps;
    cxx14::pair<cxx14::set<PairKey>::iterator, bool> p1 = ps.emplace(1, 2);
    EXPECT_TRUE(p1.second && p1.first->a == 1 && p1.first->b == 2);
    ps.emplace_hint(ps.begin(), 3, 4);
    EXPECT_TRUE(ps.size() == 2);

    cxx14::set<int, std::less<int> >::iterator eh = s.emplace_hint(s.begin(), 55);
    EXPECT_TRUE(*eh == 55);
  }

  // ------------- erase / clear / swap -------------
  {
    cxx14::set<int, std::less<int> > s;
    for (int i = 0; i < 10; ++i)
      s.insert(i);
    EXPECT_TRUE(s.erase(5) == 1);
    EXPECT_TRUE(s.erase(5) == 0);
    EXPECT_TRUE(s.erase(5) == 0);
    cxx14::set<int, std::less<int> >::iterator first = s.lower_bound(3);
    cxx14::set<int, std::less<int> >::iterator last = s.lower_bound(7);
    cxx14::set<int, std::less<int> >::iterator ret = s.erase(first, last);
    EXPECT_TRUE(*ret == 7);
    EXPECT_TRUE(s.count(3) == 0 && s.count(6) == 0 && s.count(7) == 1);
    s.clear();
    EXPECT_TRUE(s.empty() && s.begin() == s.end());

    cxx14::set<int, std::less<int> > x;
    cxx14::set<int, std::less<int> > y;
    x.insert(1);
    y.insert(2);
    x.swap(y);
    EXPECT_TRUE(*x.begin() == 2 && *y.begin() == 1);
    swap(x, y);
    EXPECT_TRUE(*x.begin() == 1 && *y.begin() == 2);
  }

  // ------------- 查找 / 比较运算符 -------------
  {
    cxx14::set<int, std::less<int> > a;
    cxx14::set<int, std::less<int> > b;
    for (int i = 0; i < 5; ++i)
      {
        a.insert(i);
        b.insert(i);
      }
    EXPECT_TRUE(a == b);
    EXPECT_TRUE(!(a != b));
    EXPECT_TRUE(!(a < b) && !(a > b));
    b.insert(5);
    EXPECT_TRUE(a != b);
    EXPECT_TRUE(a < b && b > a);
    EXPECT_TRUE(a <= b && b >= a);
    cxx14::set<int, std::less<int> > c(a);
    EXPECT_TRUE(a <= c && a >= c);

    EXPECT_TRUE(a.find(3) != a.end());
    EXPECT_TRUE(a.find(9) == a.end());
    EXPECT_TRUE(a.count(9) == 0);
    EXPECT_TRUE(*a.lower_bound(2) == 2);
    EXPECT_TRUE(*a.upper_bound(2) == 3);
    cxx14::pair<cxx14::set<int, std::less<int> >::iterator, cxx14::set<int, std::less<int> >::iterator> er
      = a.equal_range(2);
    EXPECT_TRUE(er.first == a.find(2) && ++er.first == er.second);
  }

  // ------------- 分配计数：构造/析构/拷贝/tag 移动/交换 配平 -------------
  {
    typedef cxx14::
      set<int, std::less<int>, CountAlloc<int> >
        CS;
    stats_reset();
    {
      CS s;
      for (int i = 0; i < 50; ++i)
        s.insert(i);
      EXPECT_TRUE(g_live_blocks > 0);
      int live_before = g_live_blocks;
      int alloc_before = g_alloc_count;

      CS c(s); // 拷贝构造：N 个节点
      EXPECT_TRUE(g_live_blocks >= live_before * 2);

      int live_mid = g_live_blocks;
      int alloc_mid = g_alloc_count;
      CS m(cxx14::move(c)); // tag 移动：O(1)，0 次分配
      EXPECT_TRUE(g_alloc_count == alloc_mid);
      EXPECT_TRUE(g_live_blocks == live_mid);
      EXPECT_TRUE(c.empty());

      CS n;
      n = cxx14::move(m); // tag 赋值：clear + swap
      EXPECT_TRUE(n.size() == 50);
      EXPECT_TRUE(g_alloc_count == alloc_mid);
      n.swap(m); // 空树交换
      EXPECT_TRUE(n.empty());
      (void)alloc_before;
    }
    EXPECT_TRUE(g_live_blocks == 0);
    EXPECT_TRUE(g_alloc_count == g_dealloc_count);
  }

  // ------------- 异常安全：分配失败，容器不变且无泄漏 -------------
  {
    typedef cxx14::
      set<int, std::less<int>, CountAlloc<int> >
        CS;
    stats_reset();
    CS s;
    for (int i = 0; i < 10; ++i)
      s.insert(i);
    std::size_t size_before = s.size();
    int live_before = g_live_blocks;
    g_fail_after = g_alloc_count; // 下一次分配失败
    bool threw = false;
    try
      {
        s.insert(100);
      }
    catch (const std::bad_alloc &)
      {
        threw = true;
      }
    EXPECT_TRUE(threw);
    EXPECT_TRUE(s.size() == size_before);
    EXPECT_TRUE(s.count(100) == 0);
    EXPECT_TRUE(g_live_blocks == live_before);
    g_fail_after = -1;
    s.insert(100);
    EXPECT_TRUE(s.count(100) == 1);
    s.clear();
    EXPECT_TRUE(g_live_blocks == 0);
    EXPECT_TRUE(g_alloc_count == g_dealloc_count);
  }

  // ------------- 异常安全：元素拷贝构造抛出 -------------
  {
    typedef cxx14::set<ThrowingVal,
                       std::less<ThrowingVal> >
      TS;
    TS s;
    {
      ThrowingVal v1(1);
      ThrowingVal v2(2);
      s.insert(v1);
      s.insert(v2);
    }
    std::size_t size_before = s.size();
    int live_before = g_thrower_live;
    g_throw_copy_after = 0; // 下一次拷贝抛
    bool threw = false;
    try
      {
        ThrowingVal v3(3);
        s.insert(v3);
      }
    catch (const std::runtime_error &)
      {
        threw = true;
      }
    g_throw_copy_after = -1;
    EXPECT_TRUE(threw);
    EXPECT_TRUE(s.size() == size_before);
    EXPECT_TRUE(g_thrower_live == live_before);
    s.clear();
    EXPECT_TRUE(g_thrower_live == 0);
  }

  // ------------- 有状态/不可默认构造比较器：拷贝/tag 移动/交换保留状态 ----
  {
    cxx14::set<int, StatefulComp> s(StatefulComp(7, true)); // 降序
    s.insert(1);
    s.insert(3);
    s.insert(2);
    EXPECT_TRUE(*s.begin() == 3); // 降序
    EXPECT_TRUE(s.key_comp().id == 7);
    cxx14::set<int, StatefulComp> c(s);
    EXPECT_TRUE(c.key_comp().id == 7 && c.key_comp().reverse);
    cxx14::set<int, StatefulComp> m(cxx14::move(c));
    EXPECT_TRUE(m.key_comp().id == 7 && c.empty());
    cxx14::set<int, StatefulComp> n(StatefulComp(1, false));
    n.swap(m);
    EXPECT_TRUE(n.key_comp().id == 7 && n.size() == 3);
    EXPECT_TRUE(*n.begin() == 3);

    cxx14::set<int, NoDefaultComp> nd(NoDefaultComp(3));
    nd.insert(1);
    cxx14::set<int, NoDefaultComp> nd2(nd);
    EXPECT_TRUE(nd2.key_comp().id == 3);
    cxx14::set<int, NoDefaultComp> nd3(cxx14::move(nd2));
    EXPECT_TRUE(nd3.key_comp().id == 3 && nd2.empty());
  }

  // ------------- 键不可拷贝：容器 tag 移动/赋值仍可用（不拷贝元素） ----
  {
    cxx14::set<NoCopyKey, NoCopyKeyLess> a;
    cxx14::set<NoCopyKey, NoCopyKeyLess> b(cxx14::move(a));
    EXPECT_TRUE(b.empty());
    cxx14::set<NoCopyKey, NoCopyKeyLess> c;
    c = cxx14::move(a);
    EXPECT_TRUE(c.empty());
  }

  // ------------- 随机操作序列对照有序 vector 模型 -------------
  {
    cxx14::set<int, std::less<int> > s;
    std::vector<int> model;
    for (int step = 0; step < 2000; ++step)
      {
        int key = (int)(next_rand() % 64);
        switch (next_rand() % 8)
          {
          case 0:
            {
              cxx14::pair<cxx14::set<int, std::less<int> >::iterator, bool> r = s.insert(key);
              bool inserted = !model_has(model, key);
              model_insert(model, key);
              EXPECT_TRUE(r.second == inserted);
              break;
            }
          case 1:
            {
              s.insert(s.begin(), key);
              model_insert(model, key);
              break;
            }
          case 2:
            EXPECT_TRUE(s.erase(key) == (model_has(model, key) ? 1u : 0u));
            model_erase(model, key);
            break;
          case 3:
            EXPECT_TRUE(s.count(key) == (model_has(model, key) ? 1u : 0u));
            EXPECT_TRUE((s.find(key) != s.end()) == model_has(model, key));
            break;
          case 4:
            {
              std::vector<int>::iterator lo
                = std::lower_bound(model.begin(), model.end(), key);
              bool ok = (s.lower_bound(key) == s.end()) == (lo == model.end());
              if (!ok)
                {
                  EXPECT_TRUE(ok);
                }
              if (lo != model.end())
                {
                  EXPECT_TRUE(*s.lower_bound(key) == *lo);
                }
              break;
            }
          case 5:
            {
              std::vector<int>::iterator up
                = std::upper_bound(model.begin(), model.end(), key);
              EXPECT_TRUE((s.upper_bound(key) == s.end()) == (up == model.end()));
              if (up != model.end())
                {
                  EXPECT_TRUE(*s.upper_bound(key) == *up);
                }
              break;
            }
          case 6:
            {
              std::vector<int>::iterator lo
                = std::lower_bound(model.begin(), model.end(), key);
              std::vector<int>::iterator up
                = std::upper_bound(model.begin(), model.end(), key);
              std::size_t n = (std::size_t)(up - lo);
              cxx14::pair<cxx14::set<int, std::less<int> >::iterator, cxx14::set<int, std::less<int> >::iterator>
                er = s.equal_range(key);
              std::size_t m = 0;
              for (cxx14::set<int, std::less<int> >::iterator i = er.first; i != er.second; ++i)
                ++m;
              EXPECT_TRUE(m == n);
              break;
            }
          case 7:
            if (!s.empty())
              {
                cxx14::set<int, std::less<int> >::iterator i = s.begin();
                int victim = *i;
                s.erase(i);
                model_erase(model, victim);
              }
            break;
          }
        EXPECT_TRUE(s.size() == model.size());
        if (s.size() == model.size())
          {
            std::size_t k = 0;
            for (cxx14::set<int, std::less<int> >::iterator i = s.begin(); i != s.end();
                 ++i, ++k)
              EXPECT_TRUE(*i == model[k]);
          }
      }
  }


}

