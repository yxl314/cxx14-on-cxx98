/* ===========================================================================
 * iterator 行为级契约测试（v8.3.1；真实项目 findings.md A2/B2/B3/B8 的高风险面）。
 *
 * 断言重点（行为面）：
 *   - distance/advance 按迭代器类别的最优路径（random O(1) / input 线性；
 *     用计次迭代器观测 ++、-、+= 次数）；
 *   - 反向迭代器 base() 恒等式：rbegin().base()==end()、distance==size、
 *     *rbegin==back、随机访问反向迭代器的加减；
 *   - move_iterator 的 base()/解引用类别（类类型 → tag 载体，标量 → 值）；
 *   - 插入迭代器赋值语义：back/front/insert 的位置行为；
 *   - begin/end/cbegin/cend 范围访问（容器 + 数组）；
 *   - 两套 tag 的身份边界（cxx14 tag 与 std tag 不同型，B3）与宿主 std
 *     迭代器经本库 distance/advance 的互操作；
 *   - 成员-only range 的 B 类边界：泛型 begin/end 的返回类型是嵌套
 *     `iterator/const_iterator` typedef，仅提供成员函数的 range 不满足重载
 *     （负向用例 tests/negative/iterator/neg_range_access_member_only_range.cpp）。
 * =========================================================================== */

#include <cxx14/container/container.hpp>
#include <cxx14/iterator/iterator.hpp>

#include <gtest/gtest.h>

#include <cstddef>
#include <iterator>
#include <list>
#include <string>
#include <vector>

namespace
{

struct Counters
{
  int inc;
  int dec;
  int sub;
  int add_assign;
  Counters() : inc(0), dec(0), sub(0), add_assign(0) { }
};

template <typename T>
struct CountingInput
{
  typedef cxx14::input_iterator_tag iterator_category;
  typedef T value_type;
  typedef std::ptrdiff_t difference_type;
  typedef const T* pointer;
  typedef const T& reference;
  const T* p;
  Counters* c;
  CountingInput(const T* x, Counters* ctr) : p(x), c(ctr) { }
  reference operator*() const { return *p; }
  CountingInput& operator++() { ++p; ++c->inc; return *this; }
  CountingInput operator++(int)
  {
    CountingInput t(*this);
    ++p;
    ++c->inc;
    return t;
  }
  bool operator==(const CountingInput& o) const { return p == o.p; }
  bool operator!=(const CountingInput& o) const { return p != o.p; }
};

template <typename T>
struct CountingRandom
{
  typedef cxx14::random_access_iterator_tag iterator_category;
  typedef T value_type;
  typedef std::ptrdiff_t difference_type;
  typedef T* pointer;
  typedef T& reference;
  T* p;
  Counters* c;
  CountingRandom(T* x, Counters* ctr) : p(x), c(ctr) { }
  reference operator*() const { return *p; }
  CountingRandom& operator++() { ++p; ++c->inc; return *this; }
  CountingRandom& operator--() { --p; ++c->dec; return *this; }
  CountingRandom& operator+=(difference_type n) { p += n; ++c->add_assign; return *this; }
  CountingRandom operator+(difference_type n) const { CountingRandom t(*this); t += n; return t; }
  CountingRandom operator-(difference_type n) const { CountingRandom t(*this); t -= n; return t; }
  difference_type operator-(const CountingRandom& o) const
  {
    ++c->sub;
    return p - o.p;
  }
  bool operator==(const CountingRandom& o) const { return p == o.p; }
  bool operator!=(const CountingRandom& o) const { return p != o.p; }
  bool operator<(const CountingRandom& o) const { return p < o.p; }
};

struct Widget
{
  int v;
  Widget() : v(0) { }
  explicit Widget(int x) : v(x) { }
};

} // namespace

TEST(IteratorBehaviorContract, DistanceAdvanceOptimalPaths)
{
  int a[6] = {0, 1, 2, 3, 4, 5};

  Counters cin;
  CountingInput<int> ifirst(a, &cin);
  CountingInput<int> ilast(a + 4, &cin);
  EXPECT_EQ(4, (int)cxx14::distance(ifirst, ilast));
  EXPECT_EQ(4, cin.inc); // input：线性 ++
  EXPECT_EQ(0, cin.sub);

  Counters cr;
  CountingRandom<int> rfirst(a, &cr);
  CountingRandom<int> rlast(a + 4, &cr);
  EXPECT_EQ(4, (int)cxx14::distance(rfirst, rlast));
  EXPECT_EQ(1, cr.sub); // random：一次相减
  EXPECT_EQ(0, cr.inc);

  Counters ca;
  CountingRandom<int> it(a, &ca);
  cxx14::advance(it, 3);
  EXPECT_EQ(3, *it);
  EXPECT_EQ(1, ca.add_assign); // random：一次 +=
  cxx14::advance(it, -2);
  EXPECT_EQ(1, *it);
  EXPECT_EQ(2, ca.add_assign);

  int b[5] = {0, 1, 2, 3, 4};
  std::list<int> l(b, b + 5);
  std::list<int>::iterator li = l.begin();
  cxx14::advance(li, 3);
  EXPECT_EQ(3, *li);
  EXPECT_EQ(5, (int)cxx14::distance(l.begin(), l.end())); // 宿主 std 迭代器互操作
}

TEST(IteratorBehaviorContract, ReverseIteratorBaseIdentity)
{
  int a[5] = {0, 1, 2, 3, 4};
  cxx14::reverse_iterator<int*> rb(a + 5);
  EXPECT_EQ(a + 5, rb.base());     // rbegin().base() == end()
  EXPECT_EQ(4, *rb);               // 指向最后一个元素
  EXPECT_EQ(5, (int)cxx14::distance(rb, cxx14::reverse_iterator<int*>(a)));
  ++rb;
  EXPECT_EQ(3, *rb);
  rb += 2;
  EXPECT_EQ(1, *rb);
  EXPECT_EQ(1, *rb--); // 后置递减返回当前元素（1）
  EXPECT_EQ(2, *rb);
  EXPECT_TRUE(rb.base() == a + 3); // 反向迭代器 base 恒等式

  cxx14::vector<int> v;
  v.push_back(10);
  v.push_back(20);
  v.push_back(30);
  EXPECT_EQ(30, *v.rbegin());
  EXPECT_EQ(v.end(), v.rbegin().base());
  EXPECT_EQ(3, (int)cxx14::distance(v.rbegin(), v.rend()));
  cxx14::vector<int>::reverse_iterator rv = v.rbegin();
  ++rv;
  EXPECT_EQ(20, *rv);
}

TEST(IteratorBehaviorContract, MoveIteratorCategories)
{
  int a[3] = {1, 2, 3};
  cxx14::move_iterator<int*> mi(a);
  EXPECT_EQ(a, mi.base());
  EXPECT_EQ(1, *mi); // 标量：值形态
  ++mi;
  EXPECT_EQ(2, *mi);

  Widget w[2];
  w[0] = Widget(7);
  w[1] = Widget(8);
  cxx14::move_iterator<Widget*> mw(w);
  EXPECT_EQ(w, mw.base());
  cxx14::tag<Widget> tw = *mw; // 类类型：tag 载体（B1/C 边界语义）
  EXPECT_EQ(7, tw.get().v);

  cxx14::vector<Widget> vw;
  vw.push_back(Widget(9));
  cxx14::move_iterator<cxx14::vector<Widget>::iterator> mv(vw.begin());
  cxx14::tag<Widget> tv = *mv;
  EXPECT_EQ(9, tv.get().v);
}

TEST(IteratorBehaviorContract, InsertIteratorPositions)
{
  cxx14::vector<int> v;
  *cxx14::back_inserter(v) = 1;
  *cxx14::back_inserter(v) = 2;
  EXPECT_EQ(2, (int)v.size());
  EXPECT_EQ(2, v[1]);

  int a[2] = {1, 2};
  cxx14::list<int> l;
  cxx14::copy(a, a + 2, cxx14::back_inserter(l));
  EXPECT_EQ(2, (int)l.size());
  EXPECT_EQ(2, l.back());

  cxx14::list<int>::iterator pos = l.begin();
  cxx14::insert_iterator<cxx14::list<int> > ins(l, pos);
  *ins = 0;
  EXPECT_EQ(0, l.front());
  EXPECT_EQ(3, (int)l.size());
}

TEST(IteratorBehaviorContract, RangeAccessAndTagBoundary)
{
  int a[3] = {1, 2, 3};
  EXPECT_EQ(a, cxx14::begin(a));
  EXPECT_EQ(a + 3, cxx14::end(a));

  cxx14::vector<int> v;
  v.push_back(4);
  v.push_back(5);
  EXPECT_EQ(4, *cxx14::begin(v));
  EXPECT_EQ(5, *(cxx14::end(v) - 1));
  const cxx14::vector<int>& cv = v;
  EXPECT_EQ(4, *cxx14::cbegin(cv));
  EXPECT_TRUE(cxx14::cend(cv) == cv.end());

  std::vector<int> hv;
  hv.push_back(6);
  hv.push_back(7);
  EXPECT_EQ(2, (int)cxx14::distance(hv.begin(), hv.end())); // 宿主 std 迭代器互操作

  // B3 边界：两套 tag 是不同类型（不能按 std 类型分派，只能值语义互操作）
  EXPECT_TRUE((cxx14::is_same<cxx14::iterator_traits<int*>::iterator_category,
                              cxx14::random_access_iterator_tag>::value));
  EXPECT_FALSE((cxx14::is_same<cxx14::random_access_iterator_tag,
                               std::random_access_iterator_tag>::value));

  // 成员-only range 边界：cxx14::begin 的返回类型是嵌套 iterator typedef；
  // 仅成员 begin()/end() 的 range 不满足重载（B 类边界），由负向用例
  // tests/negative/iterator/neg_range_access_member_only_range.cpp 锁定。
}
