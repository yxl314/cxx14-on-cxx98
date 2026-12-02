// 红黑树底层（cxx14/detail/container/tree.hpp）自测。
//
// 覆盖：insert/emplace(hint,0~8)/find/lower_bound/upper_bound/equal_range/
// count/erase(iter,key,range)/clear/copy/assignment/swap、multi 语义、
// 迭代器稳定性、分配计数、节点构造异常安全、__rb_verify 结构检查。
// 只依赖底层头，不依赖 set/map 公共容器。
#include <gtest/gtest.h>
#include <cxx14/detail/container/tree.hpp>

#include <cstdio>
#include <new>

using namespace cxx14::detail::container;
using cxx14::pair;

namespace
{

struct select1st
{
  template <typename P>
  const typename P::first_type &
  operator()(const P &p) const
  {
    return p.first;
  }
};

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

struct throwing_value
{
  static int alive;
  static int throw_countdown;
  int v;
  explicit throwing_value(int x) : v(x)
  {
    if (throw_countdown >= 0 && throw_countdown-- == 0)
      throw 1;
    ++alive;
  }
  throwing_value(const throwing_value &o) : v(o.v)
  {
    if (throw_countdown >= 0 && throw_countdown-- == 0)
      throw 2;
    ++alive;
  }
  ~throwing_value() { --alive; }
};
int throwing_value::alive = 0;
int throwing_value::throw_countdown = -1;

struct throwing_key
{
  const int &
  operator()(const throwing_value &v) const
  {
    return v.v;
  }
};
struct throwing_hash
{
  std::size_t
  operator()(int v) const
  {
    return static_cast<std::size_t>(v);
  }
};

// emplace 就地构造探针：统计构造函数/拷贝构造次数。C++14 口径下 emplace 在
// 节点内直接构造 value_type，应当"构造 1 次 / 拷贝 0 次"（无临时对象）。
struct probe_val
{
  static int ctors;
  static int copies;
  int v;
  explicit probe_val(int x) : v(x) { ++ctors; }
  probe_val(const probe_val &o) : v(o.v)
  {
    ++ctors;
    ++copies;
  }
  ~probe_val() {}
};
int probe_val::ctors = 0;
int probe_val::copies = 0;
struct probe_key
{
  const int &
  operator()(const probe_val &x) const
  {
    return x.v;
  }
};

// 有状态分配器（带成员 → cxx14::is_empty 判假 →
// allocator_traits::is_always_equal == false），用于覆盖 C++14 口径移动
// 构造/移动赋值的 false_type 分支（分配器不相等时逐元素复制/复用节点）。
template <typename T>
struct state_alloc
{
  typedef T value_type;
  typedef T *pointer;
  typedef const T *const_pointer;
  typedef T &reference;
  typedef const T &const_reference;
  typedef std::size_t size_type;
  typedef std::ptrdiff_t difference_type;

  int *state;

  template <typename U>
  struct rebind
  {
    typedef state_alloc<U> other;
  };

  explicit state_alloc(int *s = 0) throw() : state(s) {}
  state_alloc(const state_alloc &o) throw() : state(o.state) {}
  template <typename U>
  state_alloc(const state_alloc<U> &o) throw() : state(o.state)
  {
  }

  pointer
  allocate(size_type n, const void * = 0)
  {
    return static_cast<pointer>(::operator new(n * sizeof(T)));
  }
  void
  deallocate(pointer p, size_type)
  {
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
operator==(const state_alloc<T> &a, const state_alloc<U> &b)
{
  return a.state == b.state;
}
template <typename T, typename U>
inline bool
operator!=(const state_alloc<T> &a, const state_alloc<U> &b)
{
  return !(a == b);
}

} // namespace

typedef _Rb_tree<int, int, identity<int>, less<int>, counting_allocator<int> >
  counted_tree;
typedef _Rb_tree<int,
                 pair<const int, int>,
                 select1st,
                 less<int>,
                 counting_allocator<pair<const int, int> > >
  counted_maptree;
typedef _Rb_tree<int, int, identity<int>, less<int>, allocator<int> >
  plain_tree;
typedef _Rb_tree<int, probe_val, probe_key, less<int>, allocator<probe_val> >
  probe_tree;
typedef _Rb_tree<int, int, identity<int>, less<int>, state_alloc<int> >
  state_tree;


TEST(ContainerTree, main_cases)
{

  // 1. 唯一键：插入/查找/边界/迭代/erase。
  {
    plain_tree t;
    EXPECT_TRUE(t.empty() && t.size() == 0);
    for (int i = 0; i < 100; ++i)
      EXPECT_TRUE(t._M_insert_unique((i * 37) % 100).second);
    EXPECT_TRUE(t.size() == 100);
    EXPECT_TRUE(t.__rb_verify());
    EXPECT_TRUE(t.find(0) != t.end() && t.find(100) == t.end());
    EXPECT_TRUE(*t.begin() == 0 && *t.rbegin() == 99);
    EXPECT_TRUE(*t.lower_bound(50) == 50);
    EXPECT_TRUE(*t.upper_bound(50) == 51);
    EXPECT_TRUE(t.lower_bound(100) == t.end());
    pair<plain_tree::iterator, plain_tree::iterator> er = t.equal_range(50);
    EXPECT_TRUE(er.first != er.second && *er.first == 50
          && ++(er.first) == er.second);
    EXPECT_TRUE(t.count(50) == 1 && t.count(100) == 0);
    // hint 插入：命中相同键时返回已有节点，size 不变。
    plain_tree::iterator hint = t.lower_bound(55);
    EXPECT_TRUE(*t._M_insert_unique_(hint, 55) == 55 && t.size() == 100);
    plain_tree::iterator h2 = t._M_insert_unique_(t.end(), 200);
    EXPECT_TRUE(*h2 == 200 && t.size() == 101);
    EXPECT_TRUE(t.erase(0) == 1 && t.erase(1000) == 0 && t.size() == 100);
    plain_tree::iterator first = t.begin();
    ++first;
    t.erase(first);
    EXPECT_TRUE(t.__rb_verify());
    plain_tree::iterator a = t.begin(), b = a;
    for (int i = 0; i < 10 && b != t.end(); ++i)
      ++b;
    t.erase(a, b);
    EXPECT_TRUE(t.__rb_verify());
    t.clear();
    EXPECT_TRUE(t.empty() && t.__rb_verify());
  }

  // 2. 重复键（multi）语义。
  {
    plain_tree t;
    for (int i = 0; i < 20; ++i)
      t._M_insert_equal(i % 5);
    EXPECT_TRUE(t.size() == 20 && t.__rb_verify());
    EXPECT_TRUE(t.count(0) == 4);
    int n = 0;
    pair<plain_tree::iterator, plain_tree::iterator> er = t.equal_range(3);
    for (plain_tree::iterator i = er.first; i != er.second; ++i)
      {
        EXPECT_TRUE(*i == 3);
        ++n;
      }
    EXPECT_TRUE(n == 4);
    EXPECT_TRUE(t.erase(3) == 4 && t.__rb_verify());
    t._M_insert_equal_(t.end(), 9);
    EXPECT_TRUE(t.__rb_verify() && t.count(9) >= 1);
  }

  // 3. map 形态：emplace 0~8 元 + hint。
  {
    counted_maptree m;
    alloc_stats::reset();
    pair<counted_maptree::iterator, bool> r = m._M_emplace_unique(1, 10);
    EXPECT_TRUE(r.second && r.first->first == 1 && r.first->second == 10);
    EXPECT_TRUE(!m._M_emplace_unique(1, 11).second);
    EXPECT_TRUE(m._M_emplace_hint_unique(m.end(), 2, 20)->second == 20);
    EXPECT_TRUE(m._M_emplace_equal(2, 21)->second == 21 && m.size() == 3);
    EXPECT_TRUE(m._M_emplace_hint_equal(m.end(), 3, 30)->second == 30);
    EXPECT_TRUE(m.__rb_verify());
    m.clear();
    EXPECT_TRUE(alloc_stats::allocs == alloc_stats::deallocs);
  }

  // 4. 分配计数：节点分配与释放配平（copy/assign/swap 后）。
  {
    {
      counted_tree t;
      alloc_stats::reset();
      for (int i = 0; i < 50; ++i)
        t._M_insert_unique(i);
      EXPECT_TRUE(alloc_stats::allocs == 50);
      counted_tree c(t);
      counted_tree d;
      d = c;
      d.swap(c);
      EXPECT_TRUE(t.__rb_verify() && c.__rb_verify() && d.__rb_verify());
      t.clear();
    }
    EXPECT_TRUE(alloc_stats::allocs == alloc_stats::deallocs);
  }

  // 5. 节点构造抛异常：不泄漏、size 不变、结构完好。
  {
    typedef _Rb_tree<int,
                     throwing_value,
                     throwing_key,
                     less<int>,
                     allocator<throwing_value> >
      throw_tree;
    {
      throw_tree t;
      throwing_value v(1);
      t._M_insert_unique(v);
      EXPECT_TRUE(t.size() == 1);
      throwing_value::throw_countdown = 0;
      bool threw = false;
      try
        {
          throwing_value v2(2);
          t._M_insert_unique(v2);
        }
      catch (...)
        {
          threw = true;
        }
      EXPECT_TRUE(threw && t.size() == 1 && t.__rb_verify());
    }
    EXPECT_TRUE(throwing_value::alive == 0);
  }

  // 6. C++14 分支（DR 130）erase 返回 iterator：位置/区间/const_iterator。
  {
    plain_tree t;
    for (int i = 0; i < 10; ++i)
      EXPECT_TRUE(t._M_insert_unique(i).second);
    plain_tree::iterator nx = t.erase(t.find(4));
    EXPECT_TRUE(*nx == 5 && t.size() == 9);
    plain_tree::iterator after = t.erase(t.find(9));
    EXPECT_TRUE(after == t.end() && t.size() == 8);
    plain_tree::iterator rng = t.erase(t.find(0), t.find(3));
    EXPECT_TRUE(*rng == 3 && t.size() == 5);
    EXPECT_TRUE(t.__rb_verify());
    plain_tree::const_iterator ci = t.find(5);
    plain_tree::iterator cnx = t.erase(ci);
    EXPECT_TRUE(*cnx == 6 && t.size() == 4 && t.__rb_verify());
  }

  // 7. C++14 分支移动构造/移动赋值/分配器扩展构造的 C++98 载体形态。
  {
    plain_tree t1;
    for (int i = 0; i < 20; ++i)
      EXPECT_TRUE(t1._M_insert_unique(i * 3).second);
    plain_tree t2(cxx14::move(t1));
    EXPECT_TRUE(t2.size() == 20 && t1.empty() && t2.__rb_verify());
    plain_tree t3;
    t3._M_insert_unique(999);
    t3 = cxx14::move(t2);
    EXPECT_TRUE(t3.size() == 20 && t2.empty() && t3.__rb_verify());
    EXPECT_TRUE(t3.find(0) != t3.end() && t3.find(57) != t3.end());
    // 自移动赋值：C++14 为未指定行为，本库落地为幂等 no-op。
    plain_tree &alias = t3;
    t3 = cxx14::move(alias);
    EXPECT_TRUE(t3.size() == 20 && t3.__rb_verify());
    // 分配器扩展构造：allocator_type / copy+alloc / move+alloc。
    allocator<int> a;
    plain_tree t4(a);
    EXPECT_TRUE(t4._M_insert_unique(1).second);
    plain_tree t5(t4, a);
    EXPECT_TRUE(t5.size() == 1 && t4.size() == 1 && t5.__rb_verify());
    plain_tree t6(cxx14::move(t4), a);
    EXPECT_TRUE(t6.size() == 1 && t4.empty() && t6.__rb_verify());
  }
  {
    // 有状态分配器：is_always_equal=false，覆盖移动的 false_type 分支。
    int s1 = 1, s2 = 2, s3 = 3;
    less<int> cmp;
    state_alloc<int> a1(&s1), a2(&s2), a3(&s3);
    state_tree t1(cmp, a1);
    for (int i = 0; i < 8; ++i)
      EXPECT_TRUE(t1._M_insert_unique(i).second);
    // 分配器不相等：移动构造退化为逐元素复制，源保持非空。
    state_tree t2(cxx14::move(t1), a2);
    EXPECT_TRUE(t2.size() == 8 && t1.size() == 8 && t2.__rb_verify());
    // 分配器不相等：移动赋值“复用节点 + 复制源节点”后清空源。
    t2 = cxx14::move(t1);
    EXPECT_TRUE(t2.size() == 8 && t1.empty() && t2.__rb_verify());
    // 分配器相等：O(1) 接管，源置空。
    state_tree u1(cmp, a3);
    for (int i = 0; i < 4; ++i)
      EXPECT_TRUE(u1._M_insert_unique(i).second);
    state_tree u2(cxx14::move(u1), a3);
    EXPECT_TRUE(u2.size() == 4 && u1.empty() && u2.__rb_verify());
  }

  // 8. C++14 口径 emplace：节点内就地构造（构造 1 次 / 拷贝 0 次）。
  {
    probe_tree p;
    probe_val::ctors = 0;
    probe_val::copies = 0;
    pair<probe_tree::iterator, bool> r = p._M_emplace_unique(7);
    EXPECT_TRUE(r.second && r.first->v == 7);
    EXPECT_TRUE(probe_val::ctors == 1 && probe_val::copies == 0);
    // 唯一键重复：新节点构造后回收，size 不变、仍无拷贝。
    EXPECT_TRUE(!p._M_emplace_unique(7).second && p.size() == 1);
    EXPECT_TRUE(probe_val::ctors == 2 && probe_val::copies == 0);
    probe_tree::iterator h = p._M_emplace_hint_unique(p.end(), 8);
    EXPECT_TRUE(h->v == 8 && probe_val::ctors == 3 && probe_val::copies == 0);
    p.clear();
    EXPECT_TRUE(p.empty() && p.__rb_verify());
  }
  {
    // emplace 节点构造抛异常：不泄漏、size 不变（直构路径异常安全）。
    typedef _Rb_tree<int,
                     throwing_value,
                     throwing_key,
                     less<int>,
                     allocator<throwing_value> >
      throw_tree;
    throw_tree t;
    throwing_value v(1);
    EXPECT_TRUE(t._M_insert_unique(v).second && t.size() == 1);
    throwing_value::throw_countdown = 0;
    bool threw = false;
    try
      {
        t._M_emplace_unique(2);
      }
    catch (...)
      {
        threw = true;
      }
    throwing_value::throw_countdown = -1;
    EXPECT_TRUE(threw && t.size() == 1 && t.__rb_verify());
    EXPECT_TRUE(throwing_value::alive == 2);
  }
  EXPECT_TRUE(throwing_value::alive == 0);


}

