// ===========================================================================
// container_deque_test.cpp —— cxx14::deque（GCC 6.4 源码 C++98 改造版）自测
//
// 覆盖：
//   1. 构造族 / 赋值 / assign（含整型-迭代器分派）/ assign 自赋值
//   2. 元素访问（at 越界、operator[]、front/back、const 形态）
//   3. 迭代器：完整算术矩阵、跨 chunk、比较、operator->/operator[]、
//      iterator ↔ const_iterator 互操作、reverse_iterator 全部算术
//   4. push/pop/emplace 0~8 元（前后端与中间位置、节点边界）
//   5. insert（单元素/计数/迭代器区间/输入迭代器区间）/erase（单/区间/两端）
//   6. resize / shrink_to_fit / clear / swap / 六个比较运算
//   7. tag 移动构造/赋值（O(1) 接管）、tag 元素插入
//   8. 大对象（每节点 1 个）与超大 deque（map 增长/收缩）
//   9. 引用稳定性（两端插入不失效）
//  10. 异常安全：拷贝构造/insert/assign 抛出时容器与元素计数不泄漏
//  11. 分配计数（自定义 allocator：alloc == dealloc）
//  12. 随机操作序列与简单模型逐步对照
//  13. 类型别名/get_allocator/max_size
// ===========================================================================
#include <gtest/gtest.h>
#include <cxx14/container/container.hpp>

#include <cassert>
#include <sstream>
#include <iterator>
#include <string>
#include <cstdio>
#include <cstddef>



// ---------------------------------------------------------------------------
// 测试辅助类型
// ---------------------------------------------------------------------------

// 计数对象：live/构造/拷贝/赋值/析构全部计数，用于泄漏与异常安全验证。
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

// 8 元构造对象：验证 emplace 0~8 元重载确实按对应元数就地构造。
struct Eight
{
  int a[9];
  Eight()
  {
    a[0] = -1;
    for (int i = 1; i < 9; ++i)
      a[i] = 0;
  }
  Eight(int x)
  {
    a[0] = 0;
    a[1] = x;
  }
  Eight(int x1, int x2)
  {
    a[0] = 1;
    a[1] = x1;
    a[2] = x2;
  }
  Eight(int x1, int x2, int x3)
  {
    a[0] = 2;
    a[1] = x1;
    a[2] = x2;
    a[3] = x3;
  }
  Eight(int x1, int x2, int x3, int x4)
  {
    a[0] = 3;
    a[1] = x1;
    a[2] = x2;
    a[3] = x3;
    a[4] = x4;
  }
  Eight(int x1, int x2, int x3, int x4, int x5)
  {
    a[0] = 4;
    a[1] = x1;
    a[2] = x2;
    a[3] = x3;
    a[4] = x4;
    a[5] = x5;
  }
  Eight(int x1, int x2, int x3, int x4, int x5, int x6)
  {
    a[0] = 5;
    a[1] = x1;
    a[2] = x2;
    a[3] = x3;
    a[4] = x4;
    a[5] = x5;
    a[6] = x6;
  }
  Eight(int x1, int x2, int x3, int x4, int x5, int x6, int x7)
  {
    a[0] = 6;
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
    a[0] = 7;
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

// 抛异常对象：throw_after 递减到 0 时在下一次构造/拷贝中抛出。
struct Thrower
{
  static int live;
  static int throw_after;
  int v;
  explicit Thrower(int x) : v(x)
  {
    maybe_throw();
    ++live;
  }
  Thrower(const Thrower &o) : v(o.v)
  {
    maybe_throw();
    ++live;
  }
  Thrower &
  operator=(const Thrower &o)
  {
    v = o.v;
    return *this;
  }
  ~Thrower() { --live; }
  static void
  maybe_throw()
  {
    if (throw_after >= 0 && throw_after-- == 0)
      throw 42;
  }
};
int Thrower::live = 0;
int Thrower::throw_after = -1;

// 无默认构造的对象：push/insert 可以用，resize/默认构造不可用（本测试不触发）。
struct NoDefault
{
  int v;
  explicit NoDefault(int x) : v(x) {}
  bool
  operator==(const NoDefault &o) const
  {
    return v == o.v;
  }
};

// 计数分配器（标准形态：模板 + rebind；map 节点与元素节点都计数）。
struct CountState
{
  static int allocs;
  static int deallocs;
};
int CountState::allocs = 0;
int CountState::deallocs = 0;

template <typename T>
struct CountAlloc
{
  typedef std::size_t size_type;
  typedef std::ptrdiff_t difference_type;
  typedef T *pointer;
  typedef const T *const_pointer;
  typedef T &reference;
  typedef const T &const_reference;
  typedef T value_type;
  template <typename U>
  struct rebind
  {
    typedef CountAlloc<U> other;
  };
  CountAlloc() {}
  CountAlloc(const CountAlloc &) {}
  template <typename U>
  CountAlloc(const CountAlloc<U> &)
  {
  }
  T *
  allocate(size_type n, const void * = 0)
  {
    ++CountState::allocs;
    return static_cast<T *>(::operator new(n * sizeof(T)));
  }
  void
  deallocate(T *p, size_type)
  {
    ++CountState::deallocs;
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

// 大对象：sizeof > 512，_S_buffer_size() == 1（每个元素一个节点）。
struct BigType
{
  char buf[600];
  int v;
  BigType() : v(0) { buf[0] = 0; }
  explicit BigType(int x) : v(x) { buf[0] = 0; }
};

// 迭代器算术矩阵：同一组断言分别作用于 iterator / const_iterator /
// reverse_iterator（模板函数）。
template <typename _Iter>
static void
check_iterator_matrix(_Iter first, _Iter last, int n)
{
  EXPECT_TRUE(last - first == n);
  EXPECT_TRUE(first + n == last);
  EXPECT_TRUE(first + (n - 1) == last - 1);
  EXPECT_TRUE((n >= 2) ? (*(first + 1) == first[1]) : true);
  EXPECT_TRUE(first < last);
  EXPECT_TRUE(!(last < first));
  EXPECT_TRUE(first <= last);
  EXPECT_TRUE(last >= first);
  EXPECT_TRUE(first != last);
  _Iter it = first;
  it += n;
  EXPECT_TRUE(it == last);
  it -= n;
  EXPECT_TRUE(it == first);
  _Iter tmp = it++;
  EXPECT_TRUE(tmp == first);
  EXPECT_TRUE(it == first + 1);
  tmp = it--;
  EXPECT_TRUE(tmp == first + 1);
  EXPECT_TRUE(it == first);
  tmp = ++it;
  EXPECT_TRUE(tmp == it);
  EXPECT_TRUE(++it == first + 2);
  tmp = --it;
  EXPECT_TRUE(tmp == it);
  EXPECT_TRUE(--it == first);
  // 正反向全遍历
  int count = 0;
  for (_Iter p = first; p != last; ++p)
    ++count;
  EXPECT_TRUE(count == n);
}

TEST(ContainerDeque, construction_and_assign)
{
  cxx14::deque<int> a;
  EXPECT_TRUE(a.empty());
  EXPECT_TRUE(a.size() == 0);
  EXPECT_TRUE(a.begin() == a.end());
  EXPECT_TRUE(a.max_size() > 1000);

  cxx14::deque<int> b(3, 7);
  EXPECT_TRUE(b.size() == 3 && b[0] == 7 && b[2] == 7);

  cxx14::deque<int> c(4);
  EXPECT_TRUE(c.size() == 4 && c[0] == 0 && c[3] == 0);

  cxx14::deque<int> copy(c);
  EXPECT_TRUE(copy == c);

  const int raw[4] = { 1, 2, 3, 4 };
  cxx14::deque<int> range(raw, raw + 4);
  EXPECT_TRUE(range.size() == 4 && range[0] == 1 && range[3] == 4);

  cxx14::deque<int> assigned;
  assigned.assign(5, 9);
  EXPECT_TRUE(assigned.size() == 5 && assigned[0] == 9 && assigned[4] == 9);
  assigned.assign(raw, raw + 4);
  EXPECT_TRUE(assigned.size() == 4 && assigned[0] == 1 && assigned[3] == 4);
  assigned.assign(0, 3);
  EXPECT_TRUE(assigned.empty());

  // 整型-迭代器分派：deque<int>(n, v) 不能把两个 int 当迭代器区间。
  cxx14::deque<int> dispatch(2, 5);
  EXPECT_TRUE(dispatch.size() == 2 && dispatch[0] == 5 && dispatch[1] == 5);

  // 输入迭代器（istream_iterator）区间：走 input_iterator_tag 分支。
  std::istringstream in("11 22 33 44");
  std::istream_iterator<int> in_first(in), in_last;
  cxx14::deque<int> from_input(in_first, in_last);
  EXPECT_TRUE(from_input.size() == 4);
  EXPECT_TRUE(from_input[0] == 11 && from_input[3] == 44);

  // 空区间
  cxx14::deque<int> empty_range(raw, raw);
  EXPECT_TRUE(empty_range.empty());

  // 拷贝赋值：长→短、短→长、自赋值
  cxx14::deque<int> x(3, 1), y(20, 2);
  x = y;
  EXPECT_TRUE(x.size() == 20 && x[0] == 2);
  y = x;
  EXPECT_TRUE(y.size() == 20);
  cxx14::deque<int> z(2, 3);
  y = z;
  EXPECT_TRUE(y.size() == 2 && y[0] == 3);
  // 有意覆盖自赋值路径；clang 对它报 -Wself-assign-overloaded，局部抑制。
#if defined(__clang__)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wself-assign-overloaded"
#endif
  y = y;
#if defined(__clang__)
#pragma clang diagnostic pop
#endif
  EXPECT_TRUE(y.size() == 2 && y[0] == 3);

  // 自区间 assign（标准允许；不得因失效迭代器而错乱）
  cxx14::deque<int> selfassign(6, 4);
  selfassign.assign(selfassign.begin(), selfassign.end());
  EXPECT_TRUE(selfassign.size() == 6 && selfassign[0] == 4 && selfassign[5] == 4);

  // 分配器构造函数
  CountAlloc<int> alloc_obj;
  cxx14::deque<int, CountAlloc<int> > with_alloc(alloc_obj);
  EXPECT_TRUE(with_alloc.empty());
}

// C++14 口径落地回归（对应 docs/cxx14差分-02-STL.md 中本轮改写的
// 条目）：deque(n)/deque(n,alloc) 默认初始化、resize(n) 尾部就地默认构造、
// allocator 扩展拷贝构造、insert* 返回 iterator 且位置类型接受 const_iterator、
// shrink_to_fit 走新 _M_shrink_to_fit。
TEST(ContainerDeque, cxx14_alignment)
{
  // 1) deque(n)：C++14 下默认构造 n 个元素（而不是「1 个 value_type() + n
  // 次拷贝」）。
  {
    int c0 = Counted::ctors, cp0 = Counted::copies;
    cxx14::deque<Counted> dn(5);
    EXPECT_TRUE(dn.size() == 5);
    EXPECT_TRUE(dn[0].v == 0 && dn[4].v == 0);
    EXPECT_TRUE(Counted::ctors - c0 == 5);
    EXPECT_TRUE(Counted::copies - cp0 == 0);
  }

  // 2) deque(n, alloc)：C++14 的显式默认初始化构造（C++98 基线缺此重载）。
  {
    int a0 = CountState::allocs, d0 = CountState::deallocs;
    CountAlloc<int> a;
    {
      cxx14::deque<int, CountAlloc<int> > da(4, a);
      EXPECT_TRUE(da.size() == 4 && da[0] == 0 && da[3] == 0);
      EXPECT_TRUE(da.get_allocator() == a);
    }
    EXPECT_TRUE(CountState::allocs - a0 > 0);
    EXPECT_TRUE(CountState::allocs - a0 == CountState::deallocs - d0);
  }

  // 3) resize(n)：C++14 的 _M_default_append 就地默认构造（零拷贝）。
  {
    cxx14::deque<Counted> dr;
    int c1 = Counted::ctors, cp1 = Counted::copies;
    dr.resize(5);
    EXPECT_TRUE(dr.size() == 5 && dr[0].v == 0 && dr[4].v == 0);
    EXPECT_TRUE(Counted::ctors - c1 == 5);
    EXPECT_TRUE(Counted::copies - cp1 == 0);
    int c2 = Counted::ctors;
    dr.resize(8);
    EXPECT_TRUE(dr.size() == 8);
    EXPECT_TRUE(Counted::ctors - c2 == 3);
    dr.resize(2);
    EXPECT_TRUE(dr.size() == 2);
  }

  // 4) allocator 扩展拷贝构造（C++14 deque(const deque&, const
  // allocator_type&)）。
  {
    cxx14::deque<int, CountAlloc<int> > src(3, 7);
    CountAlloc<int> a;
    cxx14::deque<int, CountAlloc<int> > cp(src, a);
    EXPECT_TRUE(cp == src && cp.size() == 3 && cp[0] == 7);
    EXPECT_TRUE(cp.get_allocator() == a);
  }

  // 5) insert* 返回首个插入元素（C++14），位置类型接受 const_iterator。
  {
    const int raw[3] = { 1, 2, 3 };
    cxx14::deque<int> d(3, 0);
    cxx14::deque<int>::iterator it = d.insert(d.cbegin(), 2, 9);
    EXPECT_TRUE(*it == 9);
    EXPECT_TRUE(it == d.begin());
    EXPECT_TRUE(d.size() == 5 && d[0] == 9 && d[1] == 9 && d[2] == 0);

    it = d.insert(d.cbegin() + 2, raw, raw + 3);
    EXPECT_TRUE(*it == 1);
    EXPECT_TRUE(it == d.begin() + 2);
    EXPECT_TRUE(d.size() == 8 && d[2] == 1 && d[3] == 2 && d[4] == 3);

    // C++98 兼容的 iterator 位置重载同样返回插入位置。
    it = d.insert(d.begin() + 1, 1, 42);
    EXPECT_TRUE(*it == 42 && it == d.begin() + 1);

    int one = 77;
    it = d.insert(d.begin() + 4, &one, &one + 1);
    EXPECT_TRUE(*it == 77 && it == d.begin() + 4);

    // C++14 位置类型：erase 接受 const_iterator。
    cxx14::deque<int>::iterator eit = d.erase(d.cbegin());
    EXPECT_TRUE(eit == d.begin());
    eit = d.erase(d.cbegin(), d.cbegin() + 2);
    EXPECT_TRUE(eit == d.begin());
    EXPECT_TRUE(d.size() == 7 && d[0] == 1);
  }

  // 6) shrink_to_fit 走 _M_shrink_to_fit（非绑定请求：内容/尺寸不变）。
  {
    cxx14::deque<int> s(100, 3);
    s.resize(10);
    s.pop_front();
    s.shrink_to_fit();
    EXPECT_TRUE(s.size() == 9 && s[0] == 3 && s[8] == 3);
    s.shrink_to_fit();
    EXPECT_TRUE(s.size() == 9);
  }
}

TEST(ContainerDeque, element_access)
{
  cxx14::deque<int> d(5, 7);
  d[0] = 10;
  d[4] = 40;
  EXPECT_TRUE(d.front() == 10);
  EXPECT_TRUE(d.back() == 40);
  EXPECT_TRUE(d[2] == 7);

  const cxx14::deque<int> &cd = d;
  EXPECT_TRUE(cd.front() == 10);
  EXPECT_TRUE(cd.back() == 40);
  EXPECT_TRUE(cd[0] == 10 && cd[4] == 40);

  bool caught = false;
  try
    {
      (void)d.at(5);
    }
  catch (const std::out_of_range &)
    {
      caught = true;
    }
  EXPECT_TRUE(caught);
  caught = false;
  try
    {
      (void)cd.at(5);
    }
  catch (const std::out_of_range &)
    {
      caught = true;
    }
  EXPECT_TRUE(caught);
  caught = false;
  try
    {
      (void)d.at(static_cast<cxx14::deque<int>::size_type>(-1));
    }
  catch (const std::out_of_range &)
    {
      caught = true;
    }
  EXPECT_TRUE(caught);
  EXPECT_TRUE(d.at(2) == 7);
  d.at(2) = 8;
  EXPECT_TRUE(d[2] == 8);

  cxx14::deque<int> one(1, 42);
  EXPECT_TRUE(one.front() == 42 && one.back() == 42);
  EXPECT_TRUE(&one.front() == &one.back());
}

TEST(ContainerDeque, iterators)
{
  cxx14::deque<int> d;
  for (int i = 0; i < 300; ++i)
    d.push_back(i);

  EXPECT_TRUE(d.size() == 300);
  EXPECT_TRUE(d[0] == 0 && d[299] == 299);
  EXPECT_TRUE(d.end() - d.begin() == 300);

  // 写迭代器
  *d.begin() = 1000;
  *(d.end() - 1) = 2000;
  EXPECT_TRUE(d[0] == 1000 && d[299] == 2000);

  // 迭代器算术矩阵（单对象形态）
  check_iterator_matrix(d.begin(), d.end(), 300);
  check_iterator_matrix(d.cbegin(), d.cend(), 300);

  // 随机访问抽查（跨 chunk：int 的缓冲区 128 个元素）
  EXPECT_TRUE(*(d.begin() + 5) == 5);
  EXPECT_TRUE(*(5 + d.begin()) == 5);
  EXPECT_TRUE(d.begin()[129] == 129);
  EXPECT_TRUE(d.end()[-2] == 298);
  EXPECT_TRUE(d.begin() + 127 + 1 == d.begin() + 128);
  EXPECT_TRUE(d.begin() + 128 - 1 == d.begin() + 127);
  EXPECT_TRUE(d.end() - d.begin() == 300);
  EXPECT_TRUE(d.begin() - d.end() == -300);

  // iterator → const_iterator、跨类型比较
  cxx14::deque<int>::iterator it = d.begin();
  cxx14::deque<int>::const_iterator cit = it;
  EXPECT_TRUE(cit == it);
  EXPECT_TRUE(it == cit);
  EXPECT_TRUE(!(cit != it));
  EXPECT_TRUE(cit < d.end());
  EXPECT_TRUE(d.end() - cit == 300);
  EXPECT_TRUE(cit - d.begin() == 0);
  cit += 250;
  EXPECT_TRUE(*cit == 250);
  EXPECT_TRUE(cit - 250 == d.begin());

  // 正向全遍历
  long sum = 0;
  for (cxx14::deque<int>::iterator p = d.begin(); p != d.end(); ++p)
    sum += *p;
  EXPECT_TRUE(sum == 1000 + 2000 + (long)(299 * 300 / 2) - 0 - 299);

  // reverse_iterator 全套
  EXPECT_TRUE(*d.rbegin() == 2000);
  EXPECT_TRUE(*(d.rend() - 1) == 1000);
  EXPECT_TRUE(d.rend() - d.rbegin() == 300);
  EXPECT_TRUE(d.rbegin() - d.rend() == -300);
  check_iterator_matrix(d.rbegin(), d.rend() - 0, 300);
  cxx14::deque<int>::reverse_iterator rp = d.rbegin();
  EXPECT_TRUE(*rp == 2000);
  rp += 10;
  EXPECT_TRUE(*rp == d[289]);
  rp -= 5;
  EXPECT_TRUE(*rp == d[294]);
  EXPECT_TRUE(*(rp++) == d[294]);
  EXPECT_TRUE(*rp == d[293]);
  EXPECT_TRUE(*(++rp) == d[292]);
  EXPECT_TRUE(*(rp + 7) == d[285]);
  EXPECT_TRUE(rp[3] == d[289]);
  EXPECT_TRUE(cxx14::distance(d.rbegin(), d.rend()) == 300);
  EXPECT_TRUE(cxx14::distance(d.begin(), d.end()) == 300);

  // reverse_iterator ↔ const_reverse_iterator
  cxx14::deque<int>::const_reverse_iterator crp = d.rbegin();
  EXPECT_TRUE(crp == d.rbegin());
  EXPECT_TRUE(crp.base() - d.begin() == 300);
  crp = d.crend() - 1;
  EXPECT_TRUE(*crp == 1000);

  // cxx14::advance / next / prev
  cxx14::deque<int>::iterator a = d.begin();
  cxx14::advance(a, 150);
  EXPECT_TRUE(*a == d[150]);
  EXPECT_TRUE(*cxx14::next(d.begin(), 7) == d[7]);
  EXPECT_TRUE(*cxx14::prev(d.end(), 7) == d[293]);

  // operator->（类类型元素）
  cxx14::deque<Counted> cd;
  cd.push_back(Counted(5));
  EXPECT_TRUE(cd.begin()->v == 5);
  EXPECT_TRUE((*cd.begin()).v == 5);

  // 空 deque 迭代器
  cxx14::deque<int> empty;
  EXPECT_TRUE(empty.begin() == empty.end());
  EXPECT_TRUE(empty.end() - empty.begin() == 0);
  EXPECT_TRUE(empty.rbegin() == empty.rend());

  // 迭代器比较混合形态
  EXPECT_TRUE(d.begin() == d.begin());
  EXPECT_TRUE(d.begin() != d.end());
  EXPECT_TRUE(d.begin() < d.end());
  EXPECT_TRUE(d.end() > d.begin());
  EXPECT_TRUE(d.begin() <= d.begin());
  EXPECT_TRUE(d.begin() >= d.begin());
}

TEST(ContainerDeque, push_pop_emplace)
{
  cxx14::deque<int> d;
  for (int i = 0; i < 100; ++i)
    {
      d.push_back(i);
      d.push_front(-i);
    }
  EXPECT_TRUE(d.size() == 200);
  EXPECT_TRUE(d.front() == -99 && d.back() == 99);
  d.pop_front();
  d.pop_back();
  EXPECT_TRUE(d.front() == -98 && d.back() == 98);
  EXPECT_TRUE(d.size() == 198);

  // 节点边界处反复 push/pop
  cxx14::deque<int> b;
  for (int round = 0; round < 3; ++round)
    {
      for (int i = 0; i < 128; ++i)
        b.push_back(i);
      for (int i = 0; i < 128; ++i)
        {
          EXPECT_TRUE(b.back() == 127 - i);
          b.pop_back();
        }
      EXPECT_TRUE(b.empty());
      for (int i = 0; i < 128; ++i)
        b.push_front(i);
      for (int i = 0; i < 128; ++i)
        {
          EXPECT_TRUE(b.front() == 127 - i);
          b.pop_front();
        }
      EXPECT_TRUE(b.empty());
    }

  // emplace_back / emplace_front / emplace 0~8 元
  cxx14::deque<Eight> e8;
  e8.emplace_back();
  e8.emplace_back(1);
  e8.emplace_back(1, 2);
  e8.emplace_back(1, 2, 3);
  e8.emplace_back(1, 2, 3, 4);
  e8.emplace_back(1, 2, 3, 4, 5);
  e8.emplace_back(1, 2, 3, 4, 5, 6);
  e8.emplace_back(1, 2, 3, 4, 5, 6, 7);
  e8.emplace_back(1, 2, 3, 4, 5, 6, 7, 8);
  EXPECT_TRUE(e8.size() == 9);
  EXPECT_TRUE(e8[0].a[0] == -1);
  for (int n = 1; n <= 8; ++n)
    {
      EXPECT_TRUE(e8[n].a[0] == n - 1);
      for (int k = 1; k <= n; ++k)
        EXPECT_TRUE(e8[n].a[k] == k);
    }

  e8.emplace_front();
  e8.emplace_front(9);
  EXPECT_TRUE(e8.size() == 11 && e8[0].a[0] == 0 && e8[1].a[0] == -1);

  cxx14::deque<Eight>::iterator epos = e8.begin() + 3;
  e8.emplace(epos, 1, 2, 3);
  EXPECT_TRUE(e8.size() == 12 && e8[3].a[0] == 2 && e8[3].a[3] == 3);
  e8.emplace(e8.begin(), 5);
  EXPECT_TRUE(e8[0].a[0] == 0 && e8[0].a[1] == 5);
  e8.emplace(e8.end(), 6);
  EXPECT_TRUE(e8.back().a[0] == 0 && e8.back().a[1] == 6);

  // 含类类型元素（拷贝计数不泄漏）
  std::size_t before = (std::size_t)Counted::live;
  {
    cxx14::deque<Counted> cd;
    cd.emplace_back(1);
    cd.emplace_front(2);
    cd.emplace(cd.begin() + 1, 3);
    EXPECT_TRUE(cd.size() == 3);
    EXPECT_TRUE(cd[0].v == 2 && cd[1].v == 3 && cd[2].v == 1);
  }
  EXPECT_TRUE((std::size_t)Counted::live == before);
}

TEST(ContainerDeque, insert_erase)
{
  cxx14::deque<int> d(5, 1);
  d.insert(d.begin(), 0);
  EXPECT_TRUE(d.size() == 6 && d[0] == 0 && d[1] == 1);
  d.insert(d.end(), 2);
  EXPECT_TRUE(d.size() == 7 && d[6] == 2);
  d.insert(d.begin() + 3, 5, 9);
  EXPECT_TRUE(d.size() == 12);
  EXPECT_TRUE(d[2] == 1 && d[3] == 9 && d[7] == 9 && d[8] == 1);

  const int arr[3] = { 7, 8, 9 };
  d.insert(d.begin() + 2, arr, arr + 3);
  EXPECT_TRUE(d.size() == 15);
  EXPECT_TRUE(d[2] == 7 && d[3] == 8 && d[4] == 9);

  // 输入迭代器区间插入（input_iterator_tag 分支）
  std::istringstream in("101 102 103");
  std::istream_iterator<int> in_first(in), in_last;
  d.insert(d.begin() + 1, in_first, in_last);
  EXPECT_TRUE(d.size() == 18);
  EXPECT_TRUE(d[1] == 101 && d[2] == 102 && d[3] == 103);

  // 单元素 erase
  cxx14::deque<int>::iterator er = d.erase(d.begin());
  EXPECT_TRUE(er == d.begin());
  EXPECT_TRUE(d.size() == 17);

  // 区间 erase：两端/中间/全部
  std::size_t old_size = d.size();
  er = d.erase(d.begin() + 2, d.begin() + 5);
  EXPECT_TRUE(d.size() == old_size - 3);
  d.erase(d.begin(), d.begin() + 2);
  d.erase(d.end() - 2, d.end());
  EXPECT_TRUE(d.size() == old_size - 7);
  d.erase(d.begin(), d.end());
  EXPECT_TRUE(d.empty());

  // 100 个元素上各位置 erase 后内容正确
  cxx14::deque<int> st;
  for (int i = 0; i < 100; ++i)
    st.push_back(i);
  st.erase(st.begin() + 50);
  EXPECT_TRUE(st.size() == 99 && st[49] == 49 && st[50] == 51);
  st.erase(st.begin() + 10, st.begin() + 20);
  EXPECT_TRUE(st.size() == 89 && st[10] == 20);
  st.erase(st.begin(), st.begin() + 30);
  EXPECT_TRUE(st.size() == 59 && st[0] == 40);
  st.erase(st.end() - 10, st.end());
  EXPECT_TRUE(st.size() == 49 && st[48] == 89);

  // insert/erase 后引用/迭代器重算
  cxx14::deque<int> m;
  for (int i = 0; i < 200; ++i)
    m.push_back(i);
  m.insert(m.begin() + 100, 999);
  EXPECT_TRUE(m.size() == 201 && m[100] == 999 && m[101] == 100);
  EXPECT_TRUE(m.end() - m.begin() == 201);
}

TEST(ContainerDeque, resize_shrink_swap_compare)
{
  cxx14::deque<int> d(3, 1);
  d.resize(6, 2);
  EXPECT_TRUE(d.size() == 6 && d[5] == 2);
  d.resize(6, 3);
  EXPECT_TRUE(d.size() == 6 && d[5] == 2);
  d.resize(2);
  EXPECT_TRUE(d.size() == 2 && d[0] == 1 && d[1] == 1);
  d.resize(0);
  EXPECT_TRUE(d.empty());
  d.resize(3);
  EXPECT_TRUE(d.size() == 3 && d[0] == 0 && d[2] == 0);

  cxx14::deque<int> big(1000, 5);
  big.resize(2);
  big.shrink_to_fit();
  EXPECT_TRUE(big.size() == 2 && big[0] == 5 && big[1] == 5);
  big.shrink_to_fit();
  EXPECT_TRUE(big.size() == 2);

  cxx14::deque<int> sself(3, 1);
  sself.swap(sself);
  EXPECT_TRUE(sself.size() == 3 && sself[0] == 1);

  cxx14::deque<int> s1(3, 1), s2(3, 2);
  s1.swap(s2);
  EXPECT_TRUE(s1[0] == 2 && s2[0] == 1);
  s1.swap(s2);
  EXPECT_TRUE(s1[0] == 1 && s2[0] == 2);
  cxx14::swap(s1, s2);
  EXPECT_TRUE(s1[0] == 2 && s2[0] == 1);
  using std::swap;
  swap(s1, s2);
  EXPECT_TRUE(s1[0] == 1 && s2[0] == 2);

  EXPECT_TRUE(!(s1 == s2));
  EXPECT_TRUE(s1 != s2);
  EXPECT_TRUE(s1 < s2);
  EXPECT_TRUE(s2 > s1);
  EXPECT_TRUE(s1 <= s2);
  EXPECT_TRUE(s2 >= s1);
  cxx14::deque<int> s3(s1);
  EXPECT_TRUE(s1 == s3);
  EXPECT_TRUE(!(s1 < s3));
  EXPECT_TRUE(s1 <= s3);
  EXPECT_TRUE(!(s1 != s3));

  // 不同长度比较
  cxx14::deque<int> shortd, longd(4, 1);
  EXPECT_TRUE(shortd < longd);
  EXPECT_TRUE(longd > shortd);
  EXPECT_TRUE(shortd != longd);

  // 空 deque 比较
  EXPECT_TRUE(cxx14::deque<int>() == cxx14::deque<int>());
  EXPECT_TRUE(!(cxx14::deque<int>() < cxx14::deque<int>()));

  // clear 之后可复用
  cxx14::deque<int> cl(100, 7);
  cl.clear();
  EXPECT_TRUE(cl.empty() && cl.begin() == cl.end());
  cl.push_back(1);
  EXPECT_TRUE(cl.size() == 1 && cl[0] == 1);
}

TEST(ContainerDeque, move_tag)
{
  cxx14::deque<int> src(4, 8);
  cxx14::deque<int> dst(cxx14::move(src));
  EXPECT_TRUE(dst.size() == 4 && dst[0] == 8 && dst[3] == 8);
  EXPECT_TRUE(src.empty());
  EXPECT_TRUE(src.begin() == src.end());
  // 源容器仍可复用
  src.push_back(1);
  EXPECT_TRUE(src.size() == 1 && src[0] == 1);

  cxx14::deque<int> dst2(2, 3);
  dst2 = cxx14::move(dst);
  EXPECT_TRUE(dst2.size() == 4 && dst2[0] == 8);
  EXPECT_TRUE(dst.empty());
  dst2 = cxx14::move(dst2); // 自 tag 移动赋值：不改变
  EXPECT_TRUE(dst2.size() == 4 && dst2[0] == 8);

  // tag 元素插入（类类型：cxx14::move 返回 tag<T>）
  {
    std::size_t before = (std::size_t)Counted::live;
    cxx14::deque<Counted> mt;
    Counted co(11);
    mt.push_back(cxx14::move(co));
    mt.push_front(cxx14::move(co));
    mt.insert(mt.begin(), cxx14::move(co));
    EXPECT_TRUE(mt.size() == 3 && mt[0].v == 11 && mt[1].v == 11 && mt[2].v == 11);
    EXPECT_TRUE(co.v == 11);
    (void)before;
  }
  EXPECT_TRUE(Counted::live == 0);
}

TEST(ContainerDeque, large_and_map_growth)
{
  // 大对象：每节点 1 个元素，map 增长路径充分覆盖
  cxx14::deque<BigType> big;
  for (int i = 0; i < 300; ++i)
    big.push_back(BigType(i));
  EXPECT_TRUE(big.size() == 300 && big[0].v == 0 && big[299].v == 299);
  for (int i = 0; i < 300; ++i)
    EXPECT_TRUE(big[i].v == i);
  big.erase(big.begin() + 100, big.begin() + 200);
  EXPECT_TRUE(big.size() == 200 && big[100].v == 200);

  // 超大 deque：map 多次增长/收缩 + 逐元素校验
  cxx14::deque<long> gd;
  for (long i = 0; i < 20000; ++i)
    gd.push_back(i * 3);
  EXPECT_TRUE(gd.size() == 20000);
  for (long i = 0; i < 20000; ++i)
    EXPECT_TRUE(gd[i] == i * 3);
  for (long i = 0; i < 10000; ++i)
    gd.pop_front();
  EXPECT_TRUE(gd.size() == 10000 && gd[0] == 30000 && gd[9999] == 59997);
  for (long i = 0; i < 5000; ++i)
    gd.push_front(-i);
  EXPECT_TRUE(gd.size() == 15000 && gd[0] == -4999 && gd[5000] == 30000);
  gd.clear();
  EXPECT_TRUE(gd.empty());

  // 引用稳定性：两端插入/删除不使引用失效
  cxx14::deque<int> rd;
  for (int i = 0; i < 500; ++i)
    rd.push_back(i);
  int *ref200 = &rd[200];
  int *ref0 = &rd[0];
  int *ref499 = &rd[499];
  for (int i = 0; i < 500; ++i)
    {
      rd.push_back(1000 + i);
      rd.push_front(-1000 - i);
    }
  EXPECT_TRUE(*ref200 == 200);
  EXPECT_TRUE(*ref0 == 0);
  EXPECT_TRUE(*ref499 == 499);
  rd.pop_front();
  rd.pop_back();
  EXPECT_TRUE(*ref200 == 200);
  EXPECT_TRUE(*ref0 == 0);
}

TEST(ContainerDeque, exception_safety)
{
  // 拷贝构造抛出：源容器不变、元素不泄漏
  {
    cxx14::deque<Thrower> src;
    src.push_back(Thrower(1));
    src.push_back(Thrower(2));
    src.push_back(Thrower(3));
    int live_before = Thrower::live;
    std::size_t size_before = src.size();

    Thrower::throw_after = 2;
    bool thrown = false;
    try
      {
        cxx14::deque<Thrower> copy(src);
      }
    catch (int)
      {
        thrown = true;
      }
    Thrower::throw_after = -1;
    EXPECT_TRUE(thrown);
    EXPECT_TRUE(src.size() == size_before);
    EXPECT_TRUE(Thrower::live == live_before);
    EXPECT_TRUE(src[0].v == 1 && src[2].v == 3);
  }
  EXPECT_TRUE(Thrower::live == 0);

  // 区间构造抛出：部分构造的元素必须析构，不泄漏
  {
    int values[5] = { 1, 2, 3, 4, 5 };
    Thrower::throw_after = 2;
    bool thrown = false;
    try
      {
        cxx14::deque<Thrower> r(values, values + 5);
      }
    catch (int)
      {
        thrown = true;
      }
    Thrower::throw_after = -1;
    EXPECT_TRUE(thrown);
    EXPECT_TRUE(Thrower::live == 0);
  }

  // insert 抛出：容器尺寸不变、元素不泄漏
  {
    cxx14::deque<Thrower> d;
    for (int i = 0; i < 5; ++i)
      d.push_back(Thrower(i));
    int live_before = Thrower::live;
    Thrower::throw_after = 1;
    bool thrown = false;
    try
      {
        d.insert(d.begin() + 2, Thrower(9));
      }
    catch (int)
      {
        thrown = true;
      }
    Thrower::throw_after = -1;
    EXPECT_TRUE(thrown);
    EXPECT_TRUE(d.size() == 5);
    EXPECT_TRUE(Thrower::live == live_before);
    for (int i = 0; i < 5; ++i)
      EXPECT_TRUE(d[i].v == i);
  }
  EXPECT_TRUE(Thrower::live == 0);

  // 计数插入（n 个）在构造新元素时抛出
  {
    cxx14::deque<Thrower> d;
    d.push_back(Thrower(1));
    int live_before = Thrower::live;
    Thrower::throw_after = 2;
    bool thrown = false;
    try
      {
        d.insert(d.begin(), 4, Thrower(7));
      }
    catch (int)
      {
        thrown = true;
      }
    Thrower::throw_after = -1;
    EXPECT_TRUE(thrown);
    EXPECT_TRUE(d.size() == 1);
    EXPECT_TRUE(Thrower::live == live_before);
  }
  EXPECT_TRUE(Thrower::live == 0);

  // assign 抛出：容器仍有效（基本保证）
  {
    cxx14::deque<Thrower> d;
    d.push_back(Thrower(1));
    Thrower::throw_after = 0;
    bool thrown = false;
    try
      {
        d.assign(4, Thrower(5));
      }
    catch (int)
      {
        thrown = true;
      }
    Thrower::throw_after = -1;
    EXPECT_TRUE(thrown);
    // 不要求内容，但容器必须可析构、可继续使用
    d.push_back(Thrower(2));
    EXPECT_TRUE(d.size() >= 1);
  }
  EXPECT_TRUE(Thrower::live == 0);
}

// 可注入分配失败的分配器：第 fail_at 次 allocate 抛 bad_alloc。
struct FailState
{
  static int calls;
  static int fail_at;
};
int FailState::calls = 0;
int FailState::fail_at = -1;

template <typename T>
struct FailAlloc
{
  typedef std::size_t size_type;
  typedef std::ptrdiff_t difference_type;
  typedef T *pointer;
  typedef const T *const_pointer;
  typedef T &reference;
  typedef const T &const_reference;
  typedef T value_type;
  template <typename U>
  struct rebind
  {
    typedef FailAlloc<U> other;
  };
  FailAlloc() {}
  FailAlloc(const FailAlloc &) {}
  template <typename U>
  FailAlloc(const FailAlloc<U> &)
  {
  }
  T *
  allocate(size_type n, const void * = 0)
  {
    if (FailState::fail_at >= 0 && ++FailState::calls == FailState::fail_at)
      throw std::bad_alloc();
    return static_cast<T *>(::operator new(n * sizeof(T)));
  }
  void
  deallocate(T *p, size_type)
  {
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
operator==(const FailAlloc<T> &, const FailAlloc<U> &)
{
  return true;
}
template <typename T, typename U>
bool
operator!=(const FailAlloc<T> &, const FailAlloc<U> &)
{
  return false;
}

TEST(ContainerDeque, alloc_failure_rollback)
{
  // 对 push_back 的每一次后续分配注入失败：容器必须保持强保证（内容不变、
  // 不泄漏）。覆盖节点分配失败与 map 重分配失败两类路径。
  typedef cxx14::deque<int, FailAlloc<int> > FD;
  FailState::calls = 0;
  FailState::fail_at = -1;
  FD d;
  for (int i = 0; i < 300; ++i)
    d.push_back(i);
  EXPECT_TRUE(d.size() == 300);

  for (int k = 1; k <= 12; ++k)
    {
      int before_calls = FailState::calls;
      FailState::fail_at = before_calls + k;
      FailState::calls = 0;
      bool thrown = false;
      try
        {
          d.push_back(7777);
        }
      catch (const std::bad_alloc &)
        {
          thrown = true;
        }
      if (!thrown)
        {
          // 该注入点没有分配到内存就成功了：回滚并要求内容正确
          EXPECT_TRUE(d.back() == 7777);
          d.pop_back();
        }
      else
        {
          EXPECT_TRUE(d.size() == 300);
          for (int i = 0; i < 300; ++i)
            EXPECT_TRUE(d[i] == i);
        }
      FailState::fail_at = -1;
    }
  EXPECT_TRUE(d.size() == 300);

  // shrink_to_fit 的分配失败：原容器必须保持可用且内容不变。
  FailState::calls = 0;
  FailState::fail_at = 1;
  bool thrown = false;
  try
    {
      d.shrink_to_fit();
    }
  catch (const std::bad_alloc &)
    {
      thrown = true;
    }
  FailState::fail_at = -1;
  if (thrown)
    {
      EXPECT_TRUE(d.size() == 300);
      for (int i = 0; i < 300; ++i)
        EXPECT_TRUE(d[i] == i);
    }
}

TEST(ContainerDeque, allocator_counting)
{
  CountState::allocs = 0;
  CountState::deallocs = 0;
  {
    cxx14::deque<int, CountAlloc<int> > d;
    for (int i = 0; i < 500; ++i)
      d.push_back(i);
    EXPECT_TRUE(d.size() == 500);
    EXPECT_TRUE(d[499] == 499);
    for (int i = 0; i < 200; ++i)
      d.pop_front();
    EXPECT_TRUE(d.size() == 300);
    // get_allocator 返回同型分配器
    CountAlloc<int> a = d.get_allocator();
    (void)a;
  }
  EXPECT_TRUE(CountState::allocs > 0);
  EXPECT_TRUE(CountState::allocs == CountState::deallocs);
}

TEST(ContainerDeque, random_sequence)
{
  cxx14::deque<int> rq;
  static int model[4000];
  int msize = 0;
  unsigned seed = 12345u;
  for (int step = 0; step < 20000; ++step)
    {
      seed = seed * 1103515245u + 12345u;
      int op = (int)((seed >> 16) % 6);
      int val = (int)((seed >> 8) % 1000);
      if (op == 0 || msize == 0)
        {
          rq.push_back(val);
          model[msize++] = val;
        }
      else if (op == 1)
        {
          rq.push_front(val);
          for (int i = msize; i > 0; --i)
            model[i] = model[i - 1];
          model[0] = val;
          ++msize;
        }
      else if (op == 2)
        {
          rq.pop_back();
          --msize;
        }
      else if (op == 3)
        {
          rq.pop_front();
          for (int i = 0; i < msize - 1; ++i)
            model[i] = model[i + 1];
          --msize;
        }
      else if (op == 4)
        {
          int pos = val % (msize + 1);
          rq.insert(rq.begin() + pos, val);
          for (int i = msize; i > pos; --i)
            model[i] = model[i - 1];
          model[pos] = val;
          ++msize;
        }
      else
        {
          int pos = val % msize;
          rq.erase(rq.begin() + pos);
          for (int i = pos; i < msize - 1; ++i)
            model[i] = model[i + 1];
          --msize;
        }
      if (step % 97 == 0)
        {
          EXPECT_TRUE((int)rq.size() == msize);
          for (int i = 0; i < msize; ++i)
            EXPECT_TRUE(rq[i] == model[i]);
          EXPECT_TRUE(rq.end() - rq.begin() == msize);
        }
    }
  EXPECT_TRUE((int)rq.size() == msize);
  for (int i = 0; i < msize; ++i)
    EXPECT_TRUE(rq[i] == model[i]);
}

TEST(ContainerDeque, types_and_aliases)
{
  typedef cxx14::deque<int> DI;
  DI x;
  DI::value_type v = 1;
  DI::size_type s = 0;
  DI::difference_type df = 0;
  (void)v;
  (void)s;
  (void)df;
  x.emplace_back(3);
  DI::reference r = x.front();
  DI::const_reference cr = x[0];
  DI::pointer pt = &x[0];
  DI::const_pointer cpt = &x[0];
  DI::iterator ii = x.begin();
  DI::const_iterator ci = x.begin();
  DI::reverse_iterator ri = x.rbegin();
  DI::const_reverse_iterator cri = x.rbegin();
  DI::allocator_type at = x.get_allocator();
  (void)r;
  (void)cr;
  (void)pt;
  (void)cpt;
  (void)ii;
  (void)ci;
  (void)ri;
  (void)cri;
  (void)at;
  EXPECT_TRUE(x.max_size() > 1000);

  // 无默认构造元素类型：push/insert/erase 可用
  cxx14::deque<NoDefault> nd;
  nd.push_back(NoDefault(1));
  nd.push_front(NoDefault(2));
  nd.insert(nd.begin() + 1, NoDefault(3));
  EXPECT_TRUE(nd.size() == 3);
  EXPECT_TRUE(nd[0].v == 2 && nd[1].v == 3 && nd[2].v == 1);
  nd.erase(nd.begin() + 1);
  EXPECT_TRUE(nd.size() == 2 && nd[0].v == 2 && nd[1].v == 1);

  // bool 元素（小对象，buffer 512 个元素）
  cxx14::deque<bool> db;
  for (int i = 0; i < 100; ++i)
    db.push_back((i % 2) != 0);
  EXPECT_TRUE(db.size() == 100);
  EXPECT_TRUE(!db[0] && db[1] && db[99]);
}


TEST(ContainerDeque, main_cases)
{















  EXPECT_TRUE(Counted::live == 0);
  EXPECT_TRUE(Thrower::live == 0);


}

