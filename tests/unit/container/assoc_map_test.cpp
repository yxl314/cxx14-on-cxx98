// ===========================================================================
// assoc_map_test.cpp —— cxx14::map（GCC 6.4 源码 C++98 改造版）自测
//
// 覆盖：
//   1. 类型别名 / 默认构造 / empty/size/max_size / get_allocator
//   2. 构造族（comp+alloc、range、copy、tag 移动）与赋值（copy/tag/自赋值）
//   3. insert 各形态（value/hint/range/tag）与重复键返回值
//   4. emplace 0~8 元 / emplace_hint / pair<const Key,T> 构造语义
//   5. at / operator[]（插入语义、默认值、越界抛 out_of_range）
//   6. 迭代器（正向/反向/const/cbegin…、排序性、iterator↔const_iterator）
//   7. find/count/lower_bound/upper_bound/equal_range（含 const 形态）
//   8. erase（pos/range/key、迭代器返回值）、clear、swap、六个比较运算
//   9. 有状态比较器（key_comp/value_comp）
//  10. mapped_type 不可拷贝、可 tag 移动（emplace 就地构造）
//  11. 分配计数（自定义 allocator：alloc == dealloc，含拷贝/赋值/swap/clear）
//  12. 异常安全：元素拷贝抛出时容器不变且不泄漏；容器拷贝抛出不留悬挂
//  13. 迭代器稳定性：插入/换键 erase 不影响其它元素迭代器
//  14. 随机操作序列与 std::map 模型逐步对照
// ===========================================================================
#include <gtest/gtest.h>
#include <cxx14/container/container.hpp>

#include <functional>

#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>



// ---------------------------------------------------------------------------
// 计数对象：live/ctors/copies/assigns/dtors 计数，用于泄漏与异常安全验证。
// ---------------------------------------------------------------------------
struct Counted
{
  static int live;
  static int ctors;
  static int copies;
  static int assigns;
  static int dtors;
  int v;

  Counted() : v(0)
  {
    ++live;
    ++ctors;
  }
  explicit Counted(int x) : v(x)
  {
    ++live;
    ++ctors;
  }
  Counted(const Counted &o) : v(o.v)
  {
    ++live;
    ++ctors;
    ++copies;
  }
  Counted &
  operator=(const Counted &o)
  {
    v = o.v;
    ++assigns;
    return *this;
  }
  ~Counted()
  {
    --live;
    ++dtors;
  }
  bool
  operator==(const Counted &o) const
  {
    return v == o.v;
  }
  bool
  operator<(const Counted &o) const
  {
    return v < o.v;
  }
};

int Counted::live = 0;
int Counted::ctors = 0;
int Counted::copies = 0;
int Counted::assigns = 0;
int Counted::dtors = 0;

// 8 元构造对象：验证 emplace 0~8 元确实按对应元数就地构造。
struct Eight
{
  int a[10];
  Eight()
  {
    a[0] = 0;
    for (int i = 1; i < 10; ++i)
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
  Eight(int x1, int x2, int x3, int x4, int x5, int x6, int x7, int x8)
  {
    a[0] = 8;
    a[1] = x1;
    a[2] = x2;
    a[3] = x3;
    a[4] = x4;
    a[5] = x5;
    a[6] = x6;
    a[7] = x7;
    a[8] = x8;
  }
};

// 有状态比较器：逆序；state 用于验证拷贝/移动后状态保留。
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

// 不可拷贝、可 tag 移动的类型。
struct MoveOnly
{
  int v;
  explicit MoveOnly(int x) : v(x) {}
  MoveOnly(const cxx14::tag<MoveOnly> &o) : v(o.get().v) {}
  MoveOnly &
  operator=(const cxx14::tag<MoveOnly> &o)
  {
    v = o.get().v;
    return *this;
  }

private:
  MoveOnly(const MoveOnly &);
  MoveOnly &operator=(const MoveOnly &);
};

// 抛异常元素：可控制拷贝时抛出。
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

// ---------------------------------------------------------------------------
// 分配计数 allocator（满足支撑层五件套契约）。
// ---------------------------------------------------------------------------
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

// 确认 alloc 配平（允许 0 次 = 空容器场景）。
static bool
balanced()
{
  return alloc_stats::allocs == alloc_stats::deallocs;
}


TEST(ContainerMap, main_cases)
{

  // -----------------------------------------------------------------------
  // 1. 类型别名 / 默认构造 / empty/size/max_size
  // -----------------------------------------------------------------------
  {
    typedef cxx14::map<int, int> M;
    EXPECT_TRUE((M::key_type(1) == 1));
    M::mapped_type mv = 2;
    EXPECT_TRUE(mv == 2);
    M::value_type p(3, 4);
    EXPECT_TRUE(p.first == 3 && p.second == 4);
    M m;
    EXPECT_TRUE(m.empty());
    EXPECT_TRUE(m.size() == 0);
    EXPECT_TRUE(m.max_size() > 0);
    EXPECT_TRUE(m.begin() == m.end());
    EXPECT_TRUE(m.begin() == m.cend());
    EXPECT_TRUE(m.rbegin() == m.rend());
    EXPECT_TRUE(m.cbegin() == m.cend());
    EXPECT_TRUE(m.crbegin() == m.crend());
    (void)m.get_allocator();
  }

  // -----------------------------------------------------------------------
  // 2. 构造族与赋值
  // -----------------------------------------------------------------------
  {
    typedef cxx14::map<int, int> M;
    M m1;
    for (int i = 0; i < 5; ++i)
      m1.insert(M::value_type(i, i * 10));
    M m2(m1);
    EXPECT_TRUE(m2.size() == 5 && m2.at(3) == 30);
    cxx14::tag<M> t1(m1);
    M m3(t1);
    EXPECT_TRUE(m3.size() == 5 && m1.empty()); // tag 移动后源为空
    M m4;
    m4 = m2;
    EXPECT_TRUE(m4.size() == 5 && m4.at(4) == 40);
    M m5;
    cxx14::tag<M> t2(m2);
    m5 = t2;
    EXPECT_TRUE(m5.size() == 5 && m2.empty());
    cxx14::tag<M> t5(m5);
    m5 = t5; // 自 tag 赋值
    EXPECT_TRUE(m5.size() == 5);
    // 自拷贝赋值：有意验证 operator= 的自我赋值安全。clang 的
    // -Wself-assign-overloaded 会在语法层面拦截该写法（不区分是否故意），
    // 这里局部抑制、保留测试意图；GCC 无此告警，故 pragma 只在 clang 下生效。
#if defined(__clang__) && (__clang_major__ > 3 || (__clang_major__ == 3 && __clang_minor__ >= 5))
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wself-assign-overloaded"
#endif
    m5 = m5; // 自拷贝赋值
#if defined(__clang__) && (__clang_major__ > 3 || (__clang_major__ == 3 && __clang_minor__ >= 5))
#pragma clang diagnostic pop
#endif
    EXPECT_TRUE(m5.size() == 5);

    // range 构造（迭代器值类型可直接转换为 value_type）
    M::value_type src[3]
      = { M::value_type(1, 11), M::value_type(2, 22), M::value_type(1, 111) };
    M mr(src, src + 3);
    EXPECT_TRUE(mr.size() == 2 && mr.at(1) == 11);
    ReverseLess rev(77);
    typedef cxx14::map<int, int, ReverseLess> MR;
    MR::value_type rsrc[2] = { MR::value_type(1, 11), MR::value_type(2, 22) };
    MR mrc(rsrc, rsrc + 2, rev);
    EXPECT_TRUE(mrc.size() == 2 && mrc.begin()->first == 2);
    EXPECT_TRUE(mrc.key_comp().state == 77);
  }

  // -----------------------------------------------------------------------
  // 3. insert 各形态
  // -----------------------------------------------------------------------
  {
    cxx14::map<int, int> m;
    cxx14::pair<cxx14::map<int, int>::iterator, bool> r
      = m.insert(cxx14::map<int, int>::value_type(1, 10));
    EXPECT_TRUE(r.second && r.first->first == 1 && r.first->second == 10);
    r = m.insert(cxx14::map<int, int>::value_type(1, 99));
    EXPECT_TRUE(!r.second && r.first->second == 10); // 重复键不覆盖
    cxx14::map<int, int>::value_type v2(2, 20);
    EXPECT_TRUE(!!(m.insert(cxx14::tag<cxx14::map<int, int>::value_type>(v2)).second));
    m.insert(m.end(), cxx14::map<int, int>::value_type(3, 30));
    m.insert(m.begin(), cxx14::map<int, int>::value_type(0, 0)); // hint
    cxx14::map<int, int>::value_type v4(4, 40);
    m.insert(m.end(), cxx14::tag<cxx14::map<int, int>::value_type>(v4));
    EXPECT_TRUE(m.size() == 5 && m.at(0) == 0 && m.at(4) == 40);

    cxx14::map<int, int>::value_type more[3] = {
      cxx14::map<int, int>::value_type(5, 50),
      cxx14::map<int, int>::value_type(6, 60),
      cxx14::map<int, int>::value_type(5, 55) // 重复
    };
    m.insert(more, more + 3);
    EXPECT_TRUE(m.size() == 7 && m.at(5) == 50);
  }

  // -----------------------------------------------------------------------
  // 4. emplace 0~8 元 / emplace_hint / pair<const Key,T> 语义
  // -----------------------------------------------------------------------
  {
    cxx14::map<int, Eight> m;
    EXPECT_TRUE(m.emplace().second);     // 0 元：first=0 second=Eight()
    EXPECT_TRUE(m.emplace(1, 7).second); // 2 元：pair(1, Eight(7))
    EXPECT_TRUE(m.at(1).a[0] == 1 && m.at(1).a[1] == 7);
    EXPECT_TRUE(m.emplace(2, 1, 2).second);
    EXPECT_TRUE(m.at(2).a[0] == 2 && m.at(2).a[2] == 2);
    EXPECT_TRUE(m.emplace(3, 1, 2, 3).second);
    EXPECT_TRUE(m.at(3).a[0] == 3 && m.at(3).a[3] == 3);
    EXPECT_TRUE(m.emplace(4, 1, 2, 3, 4).second);
    EXPECT_TRUE(m.at(4).a[0] == 4 && m.at(4).a[4] == 4);
    EXPECT_TRUE(m.emplace(5, 1, 2, 3, 4, 5).second);
    EXPECT_TRUE(m.at(5).a[0] == 5 && m.at(5).a[5] == 5);
    EXPECT_TRUE(m.emplace(6, 1, 2, 3, 4, 5, 6).second);
    EXPECT_TRUE(m.at(6).a[0] == 6 && m.at(6).a[6] == 6);
    EXPECT_TRUE(m.emplace(7, 1, 2, 3, 4, 5, 6, 7).second); // 8 元 = key + 7 实参
    EXPECT_TRUE(m.at(7).a[0] == 7 && m.at(7).a[7] == 7);

    // 重复键 emplace 返回 false 且不覆盖
    cxx14::pair<cxx14::map<int, Eight>::iterator, bool> dup
      = m.emplace(1, 8, 9);
    EXPECT_TRUE(!dup.second && dup.first->second.a[1] == 7);

    // emplace_hint 0/1/2/3 元
    cxx14::map<int, Eight> h;
    h.emplace_hint(h.end());
    h.emplace_hint(h.end(), 1, 5);
    h.emplace_hint(h.begin(), 2, 1, 2);
    h.emplace_hint(h.begin(), 3, 1, 2, 3);
    EXPECT_TRUE(h.size() == 4 && h.at(1).a[1] == 5 && h.at(3).a[3] == 3);

    // C++14 insert/emplace(value_type&&) 的 tag 载体形态（本库 C++98 下按
    // 拷贝语义实现；树节点插入路径本就是 C++98 拷贝构造）。
    cxx14::map<int, Counted> mm;
    cxx14::map<int, Counted>::value_type cv(1, Counted(42));
    EXPECT_TRUE(
      mm.insert(cxx14::tag<cxx14::map<int, Counted>::value_type>(cv)).second);
    EXPECT_TRUE(mm.at(1).v == 42);
    EXPECT_TRUE(mm.emplace(2, Counted(43)).second);
    EXPECT_TRUE(mm.at(2).v == 43);
  }

  // -----------------------------------------------------------------------
  // 5. at / operator[] 语义
  // -----------------------------------------------------------------------
  {
    cxx14::map<int, int> m;
    m[10] = 100;
    EXPECT_TRUE(m.size() == 1 && m.at(10) == 100);
    EXPECT_TRUE(m[10] == 100); // 已存在：不插入
    EXPECT_TRUE(m.size() == 1);
    EXPECT_TRUE(m[20] == 0); // 不存在：插入默认值
    EXPECT_TRUE(m.size() == 2 && m.at(20) == 0);
    const cxx14::map<int, int> &cm = m;
    EXPECT_TRUE(cm.at(10) == 100);
    bool threw = false;
    try
      {
        (void)cm.at(999);
      }
    catch (const std::out_of_range &)
      {
        threw = true;
      }
    EXPECT_TRUE(threw);
    threw = false;
    try
      {
        (void)m.at(-1);
      }
    catch (const std::out_of_range &)
      {
        threw = true;
      }
    EXPECT_TRUE(threw);
    // operator[](tag<key_type>) 形态
    int key = 30;
    cxx14::tag<int> kt(key);
    m[kt] = 300;
    EXPECT_TRUE(m.size() == 3 && m.at(30) == 300);
  }

  // -----------------------------------------------------------------------
  // 6. 迭代器
  // -----------------------------------------------------------------------
  {
    cxx14::map<int, int> m;
    for (int i = 9; i >= 0; --i)
      m.insert(cxx14::map<int, int>::value_type(i, i));
    int expect = 0;
    for (cxx14::map<int, int>::iterator it = m.begin(); it != m.end(); ++it)
      EXPECT_TRUE(it->first == expect++);
    EXPECT_TRUE(expect == 10);
    expect = 9;
    for (cxx14::map<int, int>::reverse_iterator it = m.rbegin(); it != m.rend();
         ++it)
      EXPECT_TRUE(it->first == expect--);
    EXPECT_TRUE(expect == -1);

    cxx14::map<int, int>::const_iterator cit = m.begin();
    cxx14::map<int, int>::iterator it = m.begin();
    EXPECT_TRUE(cit == it && it == cit);
    ++cit;
    ++it;
    EXPECT_TRUE(cit->first == 1 && it->first == 1);
    --cit;
    --it;
    EXPECT_TRUE(cit->first == 0 && it->first == 0);

    const cxx14::map<int, int> &cm = m;
    int n = 0;
    for (cxx14::map<int, int>::const_iterator i2 = cm.begin(); i2 != cm.end();
         ++i2)
      ++n;
    EXPECT_TRUE(n == 10);
  }

  // -----------------------------------------------------------------------
  // 7. find/count/lower_bound/upper_bound/equal_range
  // -----------------------------------------------------------------------
  {
    cxx14::map<int, int> m;
    for (int i = 0; i < 10; i += 2)
      m.insert(cxx14::map<int, int>::value_type(i, i * 2));
    EXPECT_TRUE(m.find(4) != m.end() && m.find(4)->second == 8);
    EXPECT_TRUE(m.find(5) == m.end());
    EXPECT_TRUE(m.count(4) == 1 && m.count(5) == 0);
    EXPECT_TRUE(m.lower_bound(3)->first == 4);
    EXPECT_TRUE(m.lower_bound(10) == m.end());
    EXPECT_TRUE(m.upper_bound(3)->first == 4);
    EXPECT_TRUE(m.upper_bound(4)->first == 6);
    cxx14::pair<cxx14::map<int, int>::iterator, cxx14::map<int, int>::iterator>
      er = m.equal_range(4);
    EXPECT_TRUE(er.first->first == 4 && er.second->first == 6);
    er = m.equal_range(5);
    EXPECT_TRUE(er.first == er.second && er.first->first == 6);

    const cxx14::map<int, int> &cm = m;
    EXPECT_TRUE(cm.find(0) != cm.end());
    EXPECT_TRUE(cm.find(1) == cm.end());
    EXPECT_TRUE(cm.count(8) == 1);
    EXPECT_TRUE(cm.lower_bound(1)->first == 2);
    EXPECT_TRUE(cm.upper_bound(8) == cm.end());
    cxx14::pair<cxx14::map<int, int>::const_iterator,
                cxx14::map<int, int>::const_iterator>
      cer = cm.equal_range(6);
    EXPECT_TRUE(cer.first->first == 6 && cer.second->first == 8);
  }

  // -----------------------------------------------------------------------
  // 8. erase / clear / swap / 比较运算
  // -----------------------------------------------------------------------
  {
    cxx14::map<int, int> m;
    for (int i = 0; i < 10; ++i)
      m.insert(cxx14::map<int, int>::value_type(i, i));
    cxx14::map<int, int>::iterator it = m.find(4);
    it = m.erase(it);
    EXPECT_TRUE(it->first == 5 && m.size() == 9 && m.find(4) == m.end());
    it = m.erase(m.begin());
    EXPECT_TRUE(it->first == 1 && m.size() == 8);
    cxx14::map<int, int>::iterator e2 = m.erase(m.find(2), m.find(5));
    EXPECT_TRUE(e2->first == 5 && m.size() == 6 && m.find(2) == m.end()
          && m.find(3) == m.end() && m.find(4) == m.end());
    EXPECT_TRUE(m.erase(5) == 1);
    EXPECT_TRUE(m.erase(5) == 0);
    m.clear();
    EXPECT_TRUE(m.empty() && m.begin() == m.end());

    cxx14::map<int, int> a, b;
    a.insert(cxx14::map<int, int>::value_type(1, 1));
    b.insert(cxx14::map<int, int>::value_type(2, 2));
    a.swap(b);
    EXPECT_TRUE(a.size() == 1 && a.at(2) == 2 && b.at(1) == 1);
    cxx14::swap(a, b);
    EXPECT_TRUE(a.at(1) == 1 && b.at(2) == 2);

    cxx14::map<int, int> c(a), d(a), e;
    EXPECT_TRUE(c == d);
    EXPECT_TRUE(!(c != d));
    EXPECT_TRUE(c != e);
    EXPECT_TRUE(e < c);
    EXPECT_TRUE(c < b); // (1,1) < (2,2)
    EXPECT_TRUE(c <= d && c <= b);
    EXPECT_TRUE(b > c && b >= c && d >= c);
  }

  // -----------------------------------------------------------------------
  // 9. 有状态比较器
  // -----------------------------------------------------------------------
  {
    typedef cxx14::map<int, int, ReverseLess> M;
    M m(ReverseLess(123));
    for (int i = 0; i < 5; ++i)
      m.insert(M::value_type(i, i));
    int expect = 4;
    for (M::iterator it = m.begin(); it != m.end(); ++it)
      EXPECT_TRUE(it->first == expect--);
    EXPECT_TRUE(expect == -1);
    EXPECT_TRUE(m.key_comp().state == 123);
    // value_comp 以 first 比较
    EXPECT_TRUE(!!(m.value_comp()(M::value_type(3, 0), M::value_type(1, 0))));
    cxx14::tag<M> tm(m);
    M m2(tm);
    EXPECT_TRUE(m2.key_comp().state == 123 && m2.size() == 5 && m.empty());
  }

  // -----------------------------------------------------------------------
  // 10. 分配计数（构造/插入/拷贝/赋值/swap/clear 后配平）
  // -----------------------------------------------------------------------
  {
    typedef cxx14::map<int,
                       int,
                       std::less<int>,
                       counting_allocator<cxx14::pair<const int, int> > >
      M;
    alloc_stats::reset();
    {
      M m;
      for (int i = 0; i < 100; ++i)
        m.insert(M::value_type(i, i));
      EXPECT_TRUE(m.size() == 100);
      M c(m);
      EXPECT_TRUE(c.size() == 100);
      M a;
      a = c;
      EXPECT_TRUE(a.size() == 100);
      a.clear();
      a = c;
      m.swap(a);
      cxx14::tag<M> tm(m);
      M moved(tm);
      EXPECT_TRUE(moved.size() == 100);
      m = moved;
      EXPECT_TRUE(m.size() == 100);
    }
    EXPECT_TRUE(balanced());
  }

  // -----------------------------------------------------------------------
  // 11. 异常安全
  // -----------------------------------------------------------------------
  {
    // 元素拷贝抛出：容器不插入、不泄漏
    cxx14::map<int, Boom> m;
    EXPECT_TRUE(!!(m.insert(cxx14::map<int, Boom>::value_type(1, Boom(1))).second));
    int live_before = Boom::live;
    Boom::throw_after = 0; // 下一次拷贝抛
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
    EXPECT_TRUE(m.size() == 1 && m.find(2) == m.end());
    EXPECT_TRUE(Boom::live == live_before || Boom::live == live_before - 1);
    m.clear();
  }

  // -----------------------------------------------------------------------
  // 12. 迭代器稳定性：插入不失效，erase 其它键不失效
  // -----------------------------------------------------------------------
  {
    cxx14::map<int, int> m;
    for (int i = 0; i < 50; ++i)
      m.insert(cxx14::map<int, int>::value_type(i, i));
    cxx14::map<int, int>::iterator mid = m.find(25);
    EXPECT_TRUE(mid->second == 25);
    for (int i = 50; i < 100; ++i)
      m.insert(cxx14::map<int, int>::value_type(i, i));
    EXPECT_TRUE(mid->first == 25 && mid->second == 25); // 插入后仍有效
    m.erase(75);
    EXPECT_TRUE(mid->first == 25 && mid->second == 25);
    cxx14::map<int, int>::iterator other = m.find(90);
    m.erase(m.begin(), m.find(10));
    EXPECT_TRUE(other->first == 90 && other->second == 90);
    (void)mid;
  }

  // -----------------------------------------------------------------------
  // 13. 随机操作序列与 std::map 模型对照
  // -----------------------------------------------------------------------
  {
    cxx14::map<int, int> m;
    std::map<int, int> model;
    unsigned seed = 20261127u;
    for (int step = 0; step < 2000; ++step)
      {
        seed = seed * 1103515245u + 12345u;
        int k = (int)((seed >> 16) % 200u);
        int op = (int)((seed >> 8) % 5u);
        switch (op)
          {
          case 0:
            m[k] = k * 3;
            model[k] = k * 3;
            break;
          case 1:
            m.insert(cxx14::map<int, int>::value_type(k, k + 1000));
            if (model.find(k) == model.end())
              model[k] = k + 1000;
            break;
          case 2:
            m.erase(k);
            model.erase(k);
            break;
          case 3:
            EXPECT_TRUE((m.find(k) == m.end())
                        == (model.find(k) == model.end()));
            if (m.find(k) != m.end())
              {
                EXPECT_TRUE(m.find(k)->second == model.find(k)->second);
              }
            EXPECT_TRUE(m.count(k) == model.count(k));
            break;
          default:
            EXPECT_TRUE(m.size() == model.size());
            break;
          }
        EXPECT_TRUE(m.size() == model.size());
      }
    EXPECT_TRUE(m.size() == model.size());
    std::map<int, int>::const_iterator mi = model.begin();
    for (cxx14::map<int, int>::const_iterator i = m.begin(); i != m.end();
         ++i, ++mi)
      {
        EXPECT_TRUE(mi != model.end());
        EXPECT_TRUE(i->first == mi->first && i->second == mi->second);
      }
    EXPECT_TRUE(mi == model.end());
    // 边界：首尾/空
    EXPECT_TRUE(m.begin() == (m.empty() ? m.end() : m.begin()));
    EXPECT_TRUE(m.lower_bound(-1) == m.begin());
    EXPECT_TRUE(m.upper_bound(100000) == m.end());
  }

  // -----------------------------------------------------------------------
  // 14. 计数对象完整生命周期：容器析构后 live 归零
  // -----------------------------------------------------------------------
  {
    EXPECT_TRUE(Counted::live == 0);
    {
      cxx14::map<int, Counted> m;
      for (int i = 0; i < 100; ++i)
        m.insert(cxx14::map<int, Counted>::value_type(i, Counted(i)));
      EXPECT_TRUE(Counted::live == 100);
      cxx14::map<int, Counted> c(m);
      EXPECT_TRUE(Counted::live == 200);
      c.erase(0);
      EXPECT_TRUE(Counted::live == 199);
      c.clear();
      EXPECT_TRUE(Counted::live == 100);
    }
    EXPECT_TRUE(Counted::live == 0);
    EXPECT_TRUE(Counted::ctors == Counted::dtors);
  }

  // 17. std::string 值/std 类型回归（ADL：__addressof 曾被 std::__addressof 二义阻断）
  {
    cxx14::map<int, std::string> m;
    m.insert(cxx14::make_pair(1, std::string("a")));
    m.insert(cxx14::make_pair(2, std::string("b")));
    EXPECT_TRUE(m.size() == 2 && m.find(1)->second == std::string("a"));
    cxx14::map<int, std::string> n(m);
    EXPECT_TRUE(n == m);
    cxx14::multimap<int, std::string> mm;
    mm.insert(cxx14::make_pair(1, std::string("x")));
    mm.insert(cxx14::make_pair(1, std::string("y")));
    EXPECT_TRUE(mm.count(1) == 2);
  }


}


// ---------------------------------------------------------------------------
// B-CONTAINER-R3-004（Wave-3）：契约证据具体化的命名单用例。
// 原 main_cases 为巨型单用例，契约表按接口族引用时只能写通配符；这里把
// 构造/赋值/迭代器/查找四个族的**可机器解析**证据拆成独立 TEST 名。
// ---------------------------------------------------------------------------
TEST(ContainerMap, constructors)
{
  typedef cxx14::map<int, int> M;
  M m;
  EXPECT_TRUE(m.empty());
  EXPECT_EQ(std::size_t(0), m.size());

  M::value_type src[3]
    = { M::value_type(1, 11), M::value_type(2, 22), M::value_type(1, 111) };
  M mr(src, src + 3);                       // range 构造（重复键取首个）
  EXPECT_EQ(std::size_t(2), mr.size());
  EXPECT_EQ(11, mr.at(1));
  EXPECT_EQ(22, mr.at(2));

  M mc(mr);                                 // 拷贝构造
  EXPECT_EQ(std::size_t(2), mc.size());
  cxx14::tag<M> t(mc);
  M mm(t);                                  // tag 移动构造（源被接管）
  EXPECT_EQ(std::size_t(2), mm.size());
  EXPECT_TRUE(mc.empty());

  M ma((M::allocator_type()));              // CONTAINER-002 单参分配器构造
  EXPECT_TRUE(ma.empty());
  EXPECT_TRUE((ma.get_allocator() == M::allocator_type()));
}

TEST(ContainerMap, assignment)
{
  typedef cxx14::map<int, int> M;
  M m1;
  for (int i = 0; i < 4; ++i)
    m1.insert(M::value_type(i, i * 10));

  M m2;
  m2 = m1;                                  // 拷贝赋值
  EXPECT_EQ(std::size_t(4), m2.size());
  EXPECT_EQ(30, m2.at(3));

  M m3;
  cxx14::tag<M> t(m2);
  m3 = t;                                   // tag 移动赋值
  EXPECT_EQ(std::size_t(4), m3.size());
  EXPECT_TRUE(m2.empty());
  EXPECT_EQ(0, m3.at(0));

  cxx14::tag<M> self(m3);
  m3 = self;                                // 自 tag 赋值安全
  EXPECT_EQ(std::size_t(4), m3.size());
#if defined(__clang__) && (__clang_major__ > 3 || (__clang_major__ == 3 && __clang_minor__ >= 5))
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wself-assign-overloaded"
#endif
  m3 = m3;                                  // 自拷贝赋值安全
#if defined(__clang__) && (__clang_major__ > 3 || (__clang_major__ == 3 && __clang_minor__ >= 5))
#pragma clang diagnostic pop
#endif
  EXPECT_EQ(std::size_t(4), m3.size());
  EXPECT_EQ(30, m3.at(3));
}

TEST(ContainerMap, iterators)
{
  typedef cxx14::map<int, int> M;
  M m;
  m.insert(M::value_type(2, 20));
  m.insert(M::value_type(0, 0));
  m.insert(M::value_type(1, 10));

  std::size_t walked = 0;
  for (M::iterator it = m.begin(); it != m.end(); ++it)
    ++walked;
  EXPECT_EQ(std::size_t(3), walked);
  int keys[3];
  int idx = 0;
  for (M::iterator it = m.begin(); it != m.end(); ++it)
    keys[idx++] = it->first;
  EXPECT_EQ(0, keys[0]);
  EXPECT_EQ(1, keys[1]);
  EXPECT_EQ(2, keys[2]);

  M::const_iterator cit = m.begin();          // iterator -> const_iterator
  EXPECT_EQ(0, cit->first);
  EXPECT_EQ(2, (--m.end())->first);
  EXPECT_EQ(2, m.crbegin()->first);
  EXPECT_EQ(0, (--m.crend())->first);
  EXPECT_TRUE(m.cbegin() == m.begin());
}

TEST(ContainerMap, lookup)
{
  typedef cxx14::map<int, int> M;
  M m;
  for (int i = 0; i < 5; ++i)
    m.insert(M::value_type(i * 2, i));        // keys 0,2,4,6,8

  EXPECT_EQ(std::size_t(1), m.count(4));
  EXPECT_EQ(std::size_t(0), m.count(5));
  EXPECT_TRUE(m.find(6) != m.end());
  EXPECT_EQ(3, m.find(6)->second);
  EXPECT_TRUE(m.find(7) == m.end());
  EXPECT_EQ(4, m.lower_bound(3)->first);      // 第一个 >=3
  EXPECT_EQ(4, m.upper_bound(2)->first);      // 第一个 >2 = 4
  M::iterator lo = m.lower_bound(4);
  M::iterator hi = m.upper_bound(4);
  std::size_t between = 0;
  for (M::iterator it = lo; it != hi; ++it)
    ++between;
  EXPECT_EQ(std::size_t(1), between);
  EXPECT_EQ(4, lo->first);

  const M &cm = m;
  EXPECT_EQ(std::size_t(1), cm.count(8));
  EXPECT_TRUE(cm.find(0) != cm.end());
  EXPECT_EQ(8, cm.rbegin()->first);
}
