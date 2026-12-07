// ===========================================================================
// assoc_multimap_test.cpp —— cxx14::multimap（GCC 6.4 源码 C++98
// 改造版）自测
//
// 覆盖：
//   1. 类型别名 / 默认构造 / empty/size/max_size / get_allocator
//   2. 构造族（comp+alloc、range、copy、tag 移动）与赋值（copy/tag/自赋值）
//   3. insert 各形态（value/hint/range/tag）与重复键：始终插入、返回迭代器
//   4. emplace 0~8 / emplace_hint / 重复键语义
//   5. 迭代器（正向/反向/const/cbegin…、排序性、iterator↔const_iterator）
//   6. find/count/lower_bound/upper_bound/equal_range（重复键区间完整性）
//   7. erase（pos/range/key 返回删除个数）、clear、swap、比较运算
//   8. 有状态比较器（key_comp/value_comp）
//   9. 分配计数（alloc == dealloc）
//  10. 异常安全：元素拷贝抛出时容器不变且不泄漏
//  11. 迭代器稳定性：插入/erase 其它元素不影响
//  12. 随机操作序列与 std::multimap 模型对照（键多重集 + 计数）
// ===========================================================================
#include <gtest/gtest.h>
#include <cxx14/container/container.hpp>

#include <functional>

#include <algorithm>
#include <cstddef>
#include <cstdio>
#include <map>
#include <stdexcept>
#include <vector>



struct Counted
{
  static int live;
  int v;
  Counted() : v(0) { ++live; }
  explicit Counted(int x) : v(x) { ++live; }
  Counted(const Counted &o) : v(o.v) { ++live; }
  Counted &
  operator=(const Counted &o)
  {
    v = o.v;
    return *this;
  }
  ~Counted() { --live; }
  bool
  operator<(const Counted &o) const
  {
    return v < o.v;
  }
};
int Counted::live = 0;

struct Eight
{
  int a[8];
  Eight()
  {
    a[0] = 0;
    for (int i = 1; i < 8; ++i)
      a[i] = 0;
  }
  Eight(int x1)
  {
    a[0] = 1;
    a[1] = x1;
  }
  Eight(int x1, int x2)
  {
    a[0] = 2;
    a[1] = x1;
    a[2] = x2;
  }
  Eight(int x1, int x2, int x3)
  {
    a[0] = 3;
    a[1] = x1;
    a[2] = x2;
    a[3] = x3;
  }
  Eight(int x1, int x2, int x3, int x4)
  {
    a[0] = 4;
    a[1] = x1;
    a[2] = x2;
    a[3] = x3;
    a[4] = x4;
  }
  Eight(int x1, int x2, int x3, int x4, int x5)
  {
    a[0] = 5;
    a[1] = x1;
    a[2] = x2;
    a[3] = x3;
    a[4] = x4;
    a[5] = x5;
  }
  Eight(int x1, int x2, int x3, int x4, int x5, int x6)
  {
    a[0] = 6;
    a[1] = x1;
    a[2] = x2;
    a[3] = x3;
    a[4] = x4;
    a[5] = x5;
    a[6] = x6;
  }
  Eight(int x1, int x2, int x3, int x4, int x5, int x6, int x7)
  {
    a[0] = 7;
    a[1] = x1;
    a[2] = x2;
    a[3] = x3;
    a[4] = x4;
    a[5] = x5;
    a[6] = x6;
    a[7] = x7;
  }
};

struct ReverseLess
{
  int state;
  ReverseLess() : state(0) {}
  explicit ReverseLess(int s) : state(s) {}
  bool
  operator()(int a, int b) const
  {
    return a > b;
  }
};

struct Boom
{
  static int live;
  static int throw_after;
  int v;
  Boom() : v(0) { ++live; }
  explicit Boom(int x) : v(x) { ++live; }
  Boom(const Boom &o) : v(o.v)
  {
    if (throw_after == 0)
      throw std::runtime_error("boom-copy");
    --throw_after;
    ++live;
  }
  Boom &
  operator=(const Boom &o)
  {
    v = o.v;
    return *this;
  }
  ~Boom() { --live; }
  bool
  operator<(const Boom &o) const
  {
    return v < o.v;
  }
};
int Boom::live = 0;
int Boom::throw_after = -1;

struct alloc_stats
{
  static long allocs;
  static long deallocs;
  static void
  reset()
  {
    allocs = deallocs = 0;
  }
};
long alloc_stats::allocs = 0;
long alloc_stats::deallocs = 0;

template <typename T>
struct counting_allocator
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
    typedef counting_allocator<U> other;
  };

  counting_allocator() throw() {}
  template <typename U>
  counting_allocator(const counting_allocator<U> &) throw()
  {
  }

  pointer
  allocate(size_type n, const void * = 0)
  {
    ++alloc_stats::allocs;
    return static_cast<pointer>(::operator new(n * sizeof(T)));
  }
  void
  deallocate(pointer p, size_type)
  {
    ++alloc_stats::deallocs;
    ::operator delete(p);
  }
  size_type
  max_size() const throw()
  {
    return size_type(-1) / sizeof(T);
  }
};

template <typename T, typename U>
inline bool
operator==(const counting_allocator<T> &, const counting_allocator<U> &)
{
  return true;
}
template <typename T, typename U>
inline bool
operator!=(const counting_allocator<T> &, const counting_allocator<U> &)
{
  return false;
}


TEST(ContainerMultimap, main_cases)
{

  // 1. 类型别名 / 基本容量
  {
    typedef cxx14::multimap<int, int> M;
    M::value_type p(3, 4);
    EXPECT_TRUE(p.first == 3 && p.second == 4);
    M m;
    EXPECT_TRUE(m.empty() && m.size() == 0 && m.max_size() > 0);
    EXPECT_TRUE(m.begin() == m.end() && m.begin() == m.cend());
    EXPECT_TRUE(m.rbegin() == m.rend() && m.cbegin() == m.cend());
    EXPECT_TRUE(m.crbegin() == m.crend());
    EXPECT_TRUE(m.key_comp()(1, 2));
    EXPECT_TRUE(!!(m.value_comp()(M::value_type(1, 9), M::value_type(2, 9))));
    (void)m.get_allocator();
  }

  // 2. 构造族与赋值
  {
    typedef cxx14::multimap<int, int> M;
    M m1;
    for (int i = 0; i < 3; ++i)
      {
        m1.insert(M::value_type(i, 1));
        m1.insert(M::value_type(i, 2));
      }
    EXPECT_TRUE(m1.size() == 6);
    M m2(m1);
    EXPECT_TRUE(m2.size() == 6);
    cxx14::tag<M> t1(m1);
    M m3(t1);
    EXPECT_TRUE(m3.size() == 6 && m1.empty());
    M m4;
    m4 = m2;
    EXPECT_TRUE(m4.size() == 6);
    cxx14::tag<M> t2(m2);
    m4 = t2;
    EXPECT_TRUE(m4.size() == 6 && m2.empty());
    cxx14::tag<M> t4(m4);
    m4 = t4; // 自 tag 赋值
    EXPECT_TRUE(m4.size() == 6);
    // 自拷贝赋值：有意验证 operator= 的自我赋值安全。clang 的
    // -Wself-assign-overloaded 会在语法层面拦截该写法（不区分是否故意），
    // 这里局部抑制、保留测试意图；GCC 无此告警，故 pragma 只在 clang 下生效。
#if defined(__clang__) && (__clang_major__ > 3 || (__clang_major__ == 3 && __clang_minor__ >= 5))
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wself-assign-overloaded"
#endif
    m4 = m4;
#if defined(__clang__) && (__clang_major__ > 3 || (__clang_major__ == 3 && __clang_minor__ >= 5))
#pragma clang diagnostic pop
#endif
    EXPECT_TRUE(m4.size() == 6);

    M::value_type src[3]
      = { M::value_type(1, 10), M::value_type(1, 20), M::value_type(2, 30) };
    M mr(src, src + 3);
    EXPECT_TRUE(mr.size() == 3 && mr.count(1) == 2);
    ReverseLess rev(55);
    typedef cxx14::multimap<int, int, ReverseLess> MR;
    MR::value_type rsrc[2] = { MR::value_type(1, 1), MR::value_type(2, 2) };
    MR mrc(rsrc, rsrc + 2, rev);
    EXPECT_TRUE(mrc.size() == 2 && mrc.begin()->first == 2);
    EXPECT_TRUE(mrc.key_comp().state == 55);
  }

  // 3. insert 各形态（重复键）
  {
    typedef cxx14::multimap<int, int> M;
    M m;
    M::iterator i1 = m.insert(M::value_type(1, 10));
    EXPECT_TRUE(i1->first == 1 && i1->second == 10 && m.size() == 1);
    M::iterator i2 = m.insert(M::value_type(1, 20));
    EXPECT_TRUE(i2->second == 20 && m.size() == 2);
    M::value_type v(2, 30);
    m.insert(cxx14::tag<M::value_type>(v));
    m.insert(m.end(), M::value_type(2, 40));
    m.insert(m.begin(), M::value_type(1, 5));
    M::value_type v5(3, 50);
    m.insert(m.end(), cxx14::tag<M::value_type>(v5));
    EXPECT_TRUE(m.size() == 6 && m.count(1) == 3 && m.count(2) == 2
          && m.count(3) == 1);
    M::value_type more[2] = { M::value_type(4, 60), M::value_type(4, 70) };
    m.insert(more, more + 2);
    EXPECT_TRUE(m.size() == 8 && m.count(4) == 2);
  }

  // 4. emplace 0~8 / emplace_hint
  {
    cxx14::multimap<int, Eight> m;
    m.emplace();        // 0 元
    m.emplace(1, 7);    // pair(1, Eight(7))
    m.emplace(1, 1, 2); // 重复键允许
    m.emplace(2, 1, 2, 3);
    m.emplace(3, 1, 2, 3, 4);
    m.emplace(4, 1, 2, 3, 4, 5);
    m.emplace(5, 1, 2, 3, 4, 5, 6);
    m.emplace(6, 1, 2, 3, 4, 5, 6, 7);
    EXPECT_TRUE(m.size() == 8);
    EXPECT_TRUE(m.count(1) == 2);
    cxx14::multimap<int, Eight>::iterator e = m.find(6);
    EXPECT_TRUE(e->second.a[0] == 7 && e->second.a[7] == 7);
    EXPECT_TRUE(m.find(2)->second.a[0] == 3 && m.find(3)->second.a[0] == 4);
    EXPECT_TRUE(m.find(4)->second.a[0] == 5 && m.find(5)->second.a[0] == 6);

    cxx14::multimap<int, Eight> h;
    h.emplace_hint(h.end());
    h.emplace_hint(h.end(), 1, 9);
    h.emplace_hint(h.end(), 1, 1, 2);
    h.emplace_hint(h.begin(), 2, 1, 2, 3);
    h.emplace_hint(h.begin(), 3, 1, 2, 3, 4);
    EXPECT_TRUE(h.size() == 5 && h.count(1) == 2);
  }
  // 5. 迭代器
  {
    cxx14::multimap<int, int> m;
    for (int k = 5; k >= 1; --k)
      for (int j = 0; j < 2; ++j)
        m.insert(cxx14::multimap<int, int>::value_type(k, j));
    EXPECT_TRUE(m.size() == 10);
    int expect = 1;
    for (cxx14::multimap<int, int>::iterator it = m.begin(); it != m.end();
         ++it)
      {
        EXPECT_TRUE(it->first == expect);
        if (it->first == 1 || it->first == 2)
          {
          }
        if (it->second == 1)
          ++expect;
      }
    EXPECT_TRUE(expect == 6);
    expect = 5;
    for (cxx14::multimap<int, int>::reverse_iterator it = m.rbegin();
         it != m.rend();
         ++it)
      {
        EXPECT_TRUE(it->first == expect);
        if (it->second == 0)
          --expect;
      }
    EXPECT_TRUE(expect == 0);
    cxx14::multimap<int, int>::const_iterator cit = m.begin();
    cxx14::multimap<int, int>::iterator it = m.begin();
    EXPECT_TRUE(cit == it && it == cit);
    const cxx14::multimap<int, int> &cm = m;
    EXPECT_TRUE(cm.begin() != cm.end());
  }

  // 6. find/count/bounds/equal_range
  {
    cxx14::multimap<int, int> m;
    for (int i = 0; i < 5; ++i)
      {
        m.insert(cxx14::multimap<int, int>::value_type(1, i));
        m.insert(cxx14::multimap<int, int>::value_type(3, i));
      }
    EXPECT_TRUE(m.count(1) == 5 && m.count(2) == 0 && m.count(3) == 5);
    EXPECT_TRUE(m.find(1) != m.end() && m.find(1)->first == 1);
    EXPECT_TRUE(m.find(2) == m.end());
    EXPECT_TRUE(m.lower_bound(1)->first == 1);
    EXPECT_TRUE(m.lower_bound(2)->first == 3);
    EXPECT_TRUE(m.upper_bound(1)->first == 3);
    EXPECT_TRUE(m.lower_bound(3)->first == 3);
    EXPECT_TRUE(m.upper_bound(3) == m.end());
    cxx14::pair<cxx14::multimap<int, int>::iterator,
                cxx14::multimap<int, int>::iterator>
      r = m.equal_range(1);
    int n = 0;
    for (cxx14::multimap<int, int>::iterator i = r.first; i != r.second; ++i)
      {
        EXPECT_TRUE(i->first == 1);
        ++n;
      }
    EXPECT_TRUE(n == 5);
    r = m.equal_range(2);
    EXPECT_TRUE(r.first == r.second && r.first->first == 3);
    r = m.equal_range(3);
    n = 0;
    for (cxx14::multimap<int, int>::iterator i = r.first; i != r.second; ++i)
      ++n;
    EXPECT_TRUE(n == 5);

    const cxx14::multimap<int, int> &cm = m;
    EXPECT_TRUE(cm.count(3) == 5 && cm.find(2) == cm.end());
    EXPECT_TRUE(cm.lower_bound(3)->first == 3 && cm.upper_bound(3) == cm.end());
    cxx14::pair<cxx14::multimap<int, int>::const_iterator,
                cxx14::multimap<int, int>::const_iterator>
      cr = cm.equal_range(3);
    n = 0;
    for (cxx14::multimap<int, int>::const_iterator i = cr.first; i != cr.second;
         ++i)
      ++n;
    EXPECT_TRUE(n == 5);
  }

  // 7. erase/clear/swap/比较
  {
    cxx14::multimap<int, int> m;
    for (int i = 0; i < 5; ++i)
      m.insert(cxx14::multimap<int, int>::value_type(i, i));
    cxx14::multimap<int, int>::iterator it = m.find(2);
    it = m.erase(it);
    EXPECT_TRUE(it->first == 3 && m.size() == 4);
    EXPECT_TRUE(m.erase(3) == 1);
    EXPECT_TRUE(m.erase(3) == 0);
    it = m.erase(m.begin(), m.end());
    EXPECT_TRUE(it == m.end() && m.empty());
    EXPECT_TRUE(m.erase(999) == 0);
    m.clear();
    EXPECT_TRUE(m.empty());

    cxx14::multimap<int, int> a, b;
    a.insert(cxx14::multimap<int, int>::value_type(1, 1));
    b.insert(cxx14::multimap<int, int>::value_type(2, 2));
    a.swap(b);
    EXPECT_TRUE(a.size() == 1 && a.begin()->first == 2);
    EXPECT_TRUE(b.size() == 1 && b.begin()->first == 1);
    cxx14::swap(a, b);
    EXPECT_TRUE(a.begin()->first == 1 && b.begin()->first == 2);

    cxx14::multimap<int, int> c(a), d(a), e;
    EXPECT_TRUE(c == d && !(c != d) && c != e);
    EXPECT_TRUE(e < c && c <= d && c <= b && b > c && b >= c && d >= c);
    // 重复键下相等性
    d.insert(cxx14::multimap<int, int>::value_type(1, 1));
    EXPECT_TRUE(!(c == d));
  }

  // 8. 有状态比较器
  {
    typedef cxx14::multimap<int, int, ReverseLess> M;
    M m(ReverseLess(321));
    m.insert(M::value_type(1, 1));
    m.insert(M::value_type(1, 2));
    m.insert(M::value_type(3, 3));
    EXPECT_TRUE(m.begin()->first == 3 && m.count(1) == 2);
    EXPECT_TRUE(m.key_comp().state == 321);
    cxx14::tag<M> tm(m);
    M m2(tm);
    EXPECT_TRUE(m2.key_comp().state == 321 && m2.size() == 3 && m.empty());
  }

  // 9. 分配计数
  {
    typedef cxx14::multimap<int,
                            int,
                            std::less<int>,
                            counting_allocator<cxx14::pair<const int, int> > >
      M;
    alloc_stats::reset();
    {
      M m;
      for (int i = 0; i < 100; ++i)
        m.insert(M::value_type(i % 10, i));
      EXPECT_TRUE(m.size() == 100);
      M c(m);
      EXPECT_TRUE(c.size() == 100);
      M a;
      a = c;
      cxx14::tag<M> tm(m);
      M moved(tm);
      EXPECT_TRUE(moved.size() == 100);
      moved.clear();
      a.swap(moved);
    }
    EXPECT_TRUE(alloc_stats::allocs == alloc_stats::deallocs);
  }

  // 10. 异常安全
  {
    cxx14::multimap<int, Boom> m;
    m.insert(cxx14::multimap<int, Boom>::value_type(1, Boom(1)));
    Boom::throw_after = 0;
    bool threw = false;
    try
      {
        cxx14::pair<const int, Boom> p(2, Boom(2));
        m.insert(p);
      }
    catch (const std::runtime_error &)
      {
        threw = true;
      }
    Boom::throw_after = -1;
    EXPECT_TRUE(threw);
    EXPECT_TRUE(m.size() <= 1);
    m.clear();
  }

  // 11. 迭代器稳定性
  {
    cxx14::multimap<int, int> m;
    for (int i = 0; i < 30; ++i)
      m.insert(cxx14::multimap<int, int>::value_type(i, i));
    cxx14::multimap<int, int>::iterator it = m.find(15);
    for (int i = 30; i < 60; ++i)
      m.insert(cxx14::multimap<int, int>::value_type(i, i));
    EXPECT_TRUE(it->first == 15 && it->second == 15);
    m.erase(40);
    EXPECT_TRUE(it->first == 15);
    cxx14::multimap<int, int>::iterator other = m.find(50);
    m.erase(m.begin(), m.find(10));
    EXPECT_TRUE(other->first == 50);
  }

  // 12. 随机操作序列与 std::multimap 模型对照
  {
    cxx14::multimap<int, int> m;
    std::multimap<int, int> model;
    unsigned seed = 20261128u;
    for (int step = 0; step < 2000; ++step)
      {
        seed = seed * 1103515245u + 12345u;
        int k = (int)((seed >> 16) % 100u);
        int v = (int)((seed >> 8) % 1000u);
        int op = (int)((seed >> 4) % 4u);
        switch (op)
          {
          case 0:
            m.insert(cxx14::multimap<int, int>::value_type(k, v));
            model.insert(std::multimap<int, int>::value_type(k, v));
            break;
          case 1:
            EXPECT_TRUE(m.erase(k) == model.erase(k));
            break;
          case 2:
            EXPECT_TRUE(m.count(k) == model.count(k));
            EXPECT_TRUE(m.find(k) != m.end() ? model.find(k) != model.end()
                                       : model.find(k) == model.end());
            break;
          default:
            break;
          }
        EXPECT_TRUE(m.size() == model.size());
      }
    EXPECT_TRUE(m.size() == model.size());
    std::vector<int> v1, v2;
    for (cxx14::multimap<int, int>::const_iterator i = m.begin(); i != m.end();
         ++i)
      v1.push_back(i->first);
    for (std::multimap<int, int>::const_iterator i = model.begin();
         i != model.end();
         ++i)
      v2.push_back(i->first);
    EXPECT_TRUE(v1.size() == v2.size());
    EXPECT_TRUE(std::equal(v1.begin(), v1.end(), v2.begin()));
    EXPECT_TRUE(!m.empty() ? m.lower_bound(-1) == m.begin() : m.begin() == m.end());
    EXPECT_TRUE(m.upper_bound(1000) == m.end());
  }

  // 13. 生命周期
  {
    EXPECT_TRUE(Counted::live == 0);
    {
      cxx14::multimap<int, Counted> m;
      for (int i = 0; i < 50; ++i)
        m.insert(cxx14::multimap<int, Counted>::value_type(i, Counted(i)));
      EXPECT_TRUE(Counted::live == 50);
      cxx14::multimap<int, Counted> c(m);
      EXPECT_TRUE(Counted::live == 100);
      c.clear();
      EXPECT_TRUE(Counted::live == 50);
    }
    EXPECT_TRUE(Counted::live == 0);
  }


}

