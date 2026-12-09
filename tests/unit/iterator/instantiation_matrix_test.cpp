/* ===========================================================================
 * iterator 实例化矩阵（v8.3.1）：类型类别 × 迭代器类别 × 代理引用（真实项目
 * 移植 findings.md B2/B3/B8 的最小复现面在测试侧的固化）。
 *
 * 矩阵维度：
 *   类型：整型 / 枚举 / 指针 / const / 用户类 / 函数指针
 *   迭代器类别：输入 / 前向 / 双向 / 随机访问（自研最小迭代器 + 裸指针 +
 *               宿主 std 容器迭代器 + 本库容器迭代器）
 *   代理：vector<bool> 代理引用、自研 ProxyIterator（返回非引用代理）
 *   适配器：reverse_iterator / move_iterator / 插入迭代器 / 流迭代器
 *
 * 编译期断言用「数组尺寸 typedef」（C++98 无 static_assert），运行期每个实例化
 * 至少真实调用一次（避免只声明不实例化的死代码）。成员-only range 是 C++98
 * 语言边界（begin/end 需嵌套 iterator typedef，A2 由 v8.3.1 在 C++11 消费
 * 方言修复中），本文件只锁 C++98 可用面并在依赖处注明。
 * =========================================================================== */

#include <cxx14/container/container.hpp>
#include <cxx14/iterator/iterator.hpp>

#include <gtest/gtest.h>

#include <cstddef>
#include <iterator>
#include <list>
#include <sstream>
#include <string>
#include <vector>

namespace
{

enum Color { cxx14_color_red = 1, cxx14_color_green = 2 };

struct Widget
{
  int v;
  Widget() : v(0) { }
  explicit Widget(int x) : v(x) { }
  bool operator<(const Widget& o) const { return v < o.v; }
};

// 重载了 operator& 的类型：addressof 矩阵用（不取地址运算符）。
struct OverloadedAddr
{
  int v;
  OverloadedAddr() : v(0) { }
  explicit OverloadedAddr(int x) : v(x) { }
  OverloadedAddr* operator&() { return 0; }
  const OverloadedAddr* operator&() const { return 0; }
};

/* ---- 四类最小自研迭代器（同一存储布局，仅类别/运算面不同） ---- */
template <typename T>
struct InputIt
{
  typedef cxx14::input_iterator_tag iterator_category;
  typedef T value_type;
  typedef std::ptrdiff_t difference_type;
  typedef const T* pointer;
  typedef const T& reference;
  const T* p;
  explicit InputIt(const T* x) : p(x) { }
  reference operator*() const { return *p; }
  InputIt& operator++() { ++p; return *this; }
  InputIt operator++(int) { InputIt t(*this); ++p; return t; }
  bool operator==(const InputIt& o) const { return p == o.p; }
  bool operator!=(const InputIt& o) const { return p != o.p; }
};

template <typename T>
struct ForwardIt
{
  typedef cxx14::forward_iterator_tag iterator_category;
  typedef T value_type;
  typedef std::ptrdiff_t difference_type;
  typedef const T* pointer;
  typedef const T& reference;
  const T* p;
  ForwardIt() : p(0) { }
  explicit ForwardIt(const T* x) : p(x) { }
  reference operator*() const { return *p; }
  ForwardIt& operator++() { ++p; return *this; }
  ForwardIt operator++(int) { ForwardIt t(*this); ++p; return t; }
  bool operator==(const ForwardIt& o) const { return p == o.p; }
  bool operator!=(const ForwardIt& o) const { return p != o.p; }
};

template <typename T>
struct BidiIt
{
  typedef cxx14::bidirectional_iterator_tag iterator_category;
  typedef T value_type;
  typedef std::ptrdiff_t difference_type;
  typedef const T* pointer;
  typedef const T& reference;
  const T* p;
  BidiIt() : p(0) { }
  explicit BidiIt(const T* x) : p(x) { }
  reference operator*() const { return *p; }
  BidiIt& operator++() { ++p; return *this; }
  BidiIt operator++(int) { BidiIt t(*this); ++p; return t; }
  BidiIt& operator--() { --p; return *this; }
  BidiIt operator--(int) { BidiIt t(*this); --p; return t; }
  bool operator==(const BidiIt& o) const { return p == o.p; }
  bool operator!=(const BidiIt& o) const { return p != o.p; }
};

template <typename T>
struct RandomIt
{
  typedef cxx14::random_access_iterator_tag iterator_category;
  typedef T value_type;
  typedef std::ptrdiff_t difference_type;
  typedef T* pointer;
  typedef T& reference;
  T* p;
  RandomIt() : p(0) { }
  explicit RandomIt(T* x) : p(x) { }
  reference operator*() const { return *p; }
  reference operator[](difference_type n) const { return p[n]; }
  RandomIt& operator++() { ++p; return *this; }
  RandomIt operator++(int) { RandomIt t(*this); ++p; return t; }
  RandomIt& operator--() { --p; return *this; }
  RandomIt operator--(int) { RandomIt t(*this); --p; return t; }
  RandomIt& operator+=(difference_type n) { p += n; return *this; }
  RandomIt& operator-=(difference_type n) { p -= n; return *this; }
  RandomIt operator+(difference_type n) const { RandomIt t(*this); t += n; return t; }
  RandomIt operator-(difference_type n) const { RandomIt t(*this); t -= n; return t; }
  difference_type operator-(const RandomIt& o) const { return p - o.p; }
  bool operator==(const RandomIt& o) const { return p == o.p; }
  bool operator!=(const RandomIt& o) const { return p != o.p; }
  bool operator<(const RandomIt& o) const { return p < o.p; }
};

/* ---- 代理引用迭代器（返回非引用代理；vector<bool> 同型的最小自研版） ---- */
struct ProxyValue
{
  int* p;
  explicit ProxyValue(int* x) : p(x) { }
  operator int() const { return *p; }
  ProxyValue& operator=(int v) { *p = v; return *this; }
};

struct ProxyIt
{
  typedef cxx14::random_access_iterator_tag iterator_category;
  typedef int value_type;
  typedef std::ptrdiff_t difference_type;
  typedef void pointer;
  typedef ProxyValue reference;
  int* p;
  explicit ProxyIt(int* x) : p(x) { }
  reference operator*() const { return ProxyValue(p); }
  ProxyIt& operator++() { ++p; return *this; }
  ProxyIt operator++(int) { ProxyIt t(*this); ++p; return t; }
  ProxyIt& operator--() { --p; return *this; }
  ProxyIt& operator+=(difference_type n) { p += n; return *this; }
  ProxyIt& operator-=(difference_type n) { p -= n; return *this; }
  ProxyIt operator+(difference_type n) const { ProxyIt t(*this); t += n; return t; }
  ProxyIt operator-(difference_type n) const { ProxyIt t(*this); t -= n; return t; }
  difference_type operator-(const ProxyIt& o) const { return p - o.p; }
  bool operator==(const ProxyIt& o) const { return p == o.p; }
  bool operator!=(const ProxyIt& o) const { return p != o.p; }
};

inline int cxx14_matrix_function(int x) { return x + 1; }

/* ---- 编译期断言（命名空间作用域 typedef，无 -Wunused-local-typedefs） ---- */
#define CXX14_MATRIX_CAT_(a, b) a##b
#define CXX14_MATRIX_CAT(a, b) CXX14_MATRIX_CAT_(a, b)
#define CXX14_MATRIX_SAME(A, B) \
  typedef char CXX14_MATRIX_CAT(cxx14_matrix_same_, __LINE__)[ \
      (cxx14::is_same<A, B>::value) ? 1 : -1]
#define CXX14_MATRIX_CHECK(Cond) \
  typedef char CXX14_MATRIX_CAT(cxx14_matrix_check_, __LINE__)[(Cond) ? 1 : -1]

typedef cxx14::iterator_traits<int*> TraitsIntPtr;
typedef cxx14::iterator_traits<const int*> TraitsConstIntPtr;
typedef cxx14::iterator_traits<InputIt<Color> > TraitsInput;
typedef cxx14::iterator_traits<ForwardIt<int> > TraitsForward;
typedef cxx14::iterator_traits<BidiIt<int> > TraitsBidi;
typedef cxx14::iterator_traits<RandomIt<int> > TraitsRandomInt;
typedef cxx14::iterator_traits<RandomIt<Widget> > TraitsRandomWidget;
typedef cxx14::iterator_traits<ProxyIt> TraitsProxy;
typedef cxx14::iterator_traits< ::std::vector<int>::iterator> TraitsStdVector;
typedef cxx14::iterator_traits<cxx14::vector<int>::iterator> TraitsCxxVector;
typedef cxx14::iterator_traits<cxx14::vector<bool>::iterator> TraitsBoolProxy;

CXX14_MATRIX_SAME(TraitsIntPtr::iterator_category, cxx14::random_access_iterator_tag);
CXX14_MATRIX_SAME(TraitsIntPtr::value_type, int);
CXX14_MATRIX_SAME(TraitsIntPtr::reference, int&);
CXX14_MATRIX_SAME(TraitsConstIntPtr::value_type, int);
CXX14_MATRIX_SAME(TraitsConstIntPtr::reference, const int&);
CXX14_MATRIX_SAME(TraitsInput::iterator_category, cxx14::input_iterator_tag);
CXX14_MATRIX_SAME(TraitsInput::value_type, Color);
CXX14_MATRIX_SAME(TraitsForward::iterator_category, cxx14::forward_iterator_tag);
CXX14_MATRIX_SAME(TraitsBidi::iterator_category, cxx14::bidirectional_iterator_tag);
CXX14_MATRIX_SAME(TraitsRandomInt::iterator_category, cxx14::random_access_iterator_tag);
CXX14_MATRIX_SAME(TraitsRandomWidget::pointer, Widget*);
CXX14_MATRIX_SAME(TraitsProxy::reference, ProxyValue); // 代理原样保留
CXX14_MATRIX_CHECK((!cxx14::is_same<TraitsProxy::reference, int&>::value));
CXX14_MATRIX_CHECK((!cxx14::is_same<TraitsProxy::reference, int>::value));
CXX14_MATRIX_SAME(TraitsStdVector::value_type, int); // 宿主 std 迭代器可被本库 traits 读取
CXX14_MATRIX_SAME(TraitsCxxVector::iterator_category, cxx14::random_access_iterator_tag);
CXX14_MATRIX_SAME(TraitsBoolProxy::value_type, bool);
CXX14_MATRIX_CHECK((!cxx14::is_same<TraitsBoolProxy::reference, bool&>::value));
CXX14_MATRIX_CHECK((!cxx14::is_same<TraitsBoolProxy::reference, bool>::value));

// 类别关系：派生 tag 的"是输入迭代器"语义（宿主 std 与本库两套 tag 的边界，
// B3：两套类型 is_same 全 false，只能经值语义互操作，不能按 std 类型分派）。
CXX14_MATRIX_CHECK((cxx14::is_convertible<cxx14::forward_iterator_tag*,
                                            cxx14::input_iterator_tag*>::value));
CXX14_MATRIX_CHECK((cxx14::is_convertible<cxx14::bidirectional_iterator_tag*,
                                            cxx14::forward_iterator_tag*>::value));
CXX14_MATRIX_CHECK((cxx14::is_convertible<cxx14::random_access_iterator_tag*,
                                            cxx14::bidirectional_iterator_tag*>::value));
CXX14_MATRIX_CHECK((!cxx14::is_same<cxx14::random_access_iterator_tag,
                                    ::std::random_access_iterator_tag>::value));

// 适配器/函数返回值签名矩阵。
typedef cxx14::reverse_iterator<RandomIt<Widget> > RevRandomWidget;
typedef cxx14::move_iterator<RandomIt<Widget> > MoveRandomWidget;
CXX14_MATRIX_SAME(RevRandomWidget::iterator_type, RandomIt<Widget>);
CXX14_MATRIX_SAME(RevRandomWidget::value_type, Widget);
CXX14_MATRIX_SAME(RevRandomWidget::iterator_category,
                  cxx14::random_access_iterator_tag);
CXX14_MATRIX_SAME(MoveRandomWidget::iterator_type, RandomIt<Widget>);
CXX14_MATRIX_SAME(MoveRandomWidget::reference, cxx14::tag<Widget>);
CXX14_MATRIX_SAME(cxx14::move_iterator<int*>::reference, int);

typedef std::ptrdiff_t (*DistanceFn)(RandomIt<int>, RandomIt<int>);
typedef std::ptrdiff_t (*DistancePtrFn)(const int*, const int*);
typedef void (*AdvanceRandomFn)(RandomIt<int>&, std::ptrdiff_t);
typedef void (*AdvanceInputFn)(InputIt<int>&, std::ptrdiff_t);
typedef RandomIt<int> (*NextRandomFn)(RandomIt<int>, std::ptrdiff_t);
typedef BidiIt<int> (*PrevBidiFn)(BidiIt<int>, std::ptrdiff_t);
typedef int* (*BeginArrayFn)(int (&)[3]);
typedef int* (*EndArrayFn)(int (&)[3]);
typedef cxx14::vector<int>::iterator (*BeginVectorFn)(cxx14::vector<int>&);
typedef cxx14::vector<int>::iterator (*EndVectorFn)(cxx14::vector<int>&);

CXX14_MATRIX_CHECK((cxx14::is_same<DistanceFn, std::ptrdiff_t (*)(RandomIt<int>,
                                                                 RandomIt<int>)>::value));
CXX14_MATRIX_CHECK((cxx14::is_same<NextRandomFn,
        RandomIt<int> (*)(RandomIt<int>, std::ptrdiff_t)>::value));

} // namespace

TEST(IteratorInstantiationMatrix, TraitsAcrossTypeAndCategory)
{
  int ia[6] = {0, 1, 2, 3, 4, 5};
  EXPECT_EQ(5, cxx14::distance(InputIt<int>(ia), InputIt<int>(ia + 5)));
  EXPECT_EQ(5, cxx14::distance(ForwardIt<int>(ia), ForwardIt<int>(ia + 5)));
  EXPECT_EQ(5, cxx14::distance(BidiIt<int>(ia), BidiIt<int>(ia + 5)));
  EXPECT_EQ(5, cxx14::distance(RandomIt<int>(ia), RandomIt<int>(ia + 5)));
  EXPECT_EQ(5, cxx14::distance(ia, ia + 5));
  EXPECT_EQ(5, cxx14::distance(static_cast<const int*>(ia),
                               static_cast<const int*>(ia + 5)));

  Color colors[2] = {cxx14_color_red, cxx14_color_green};
  EXPECT_EQ(1, cxx14::distance(InputIt<Color>(colors), InputIt<Color>(colors + 1)));

  Widget widgets[3];
  widgets[0] = Widget(1);
  widgets[1] = Widget(2);
  widgets[2] = Widget(3);
  EXPECT_EQ(2, cxx14::distance(RandomIt<Widget>(widgets),
                               RandomIt<Widget>(widgets + 2)));
  EXPECT_EQ(sizeof(std::ptrdiff_t),
            sizeof(TraitsRandomWidget::difference_type));
}

TEST(IteratorInstantiationMatrix, DistanceUsesCategoryDispatch)
{
  int ia[4] = {0, 1, 2, 3};
  DistanceFn rf = &cxx14::distance<RandomIt<int> >;
  DistancePtrFn pf = &cxx14::distance<const int*>;
  EXPECT_EQ(3, rf(RandomIt<int>(ia), RandomIt<int>(ia + 3)));
  EXPECT_EQ(3, pf(ia, ia + 3));

  InputIt<int> iin(ia);
  AdvanceInputFn inf = &cxx14::advance<InputIt<int>, std::ptrdiff_t>;
  inf(iin, 2);
  EXPECT_EQ(2, *iin);
  RandomIt<int> rin(ia);
  AdvanceRandomFn rnf = &cxx14::advance<RandomIt<int>, std::ptrdiff_t>;
  rnf(rin, 3);
  EXPECT_EQ(3, *rin);

  NextRandomFn nf = &cxx14::next<RandomIt<int> >;
  EXPECT_EQ(1, *nf(RandomIt<int>(ia), 1));
  PrevBidiFn pf2 = &cxx14::prev<BidiIt<int> >;
  EXPECT_EQ(2, *pf2(BidiIt<int>(ia + 3), 1));
}

TEST(IteratorInstantiationMatrix, ReverseAndMoveIteratorAdapters)
{
  Widget w[3];
  w[0] = Widget(1);
  w[1] = Widget(2);
  w[2] = Widget(3);
  RevRandomWidget rb(RandomIt<Widget>(w + 3));
  EXPECT_EQ(3, rb->v);
  EXPECT_EQ(2, (++rb)->v);
  EXPECT_EQ(2, (rb--)->v); // 后置递减返回当前元素（2）
  EXPECT_EQ(3, rb->v);     // 反向迭代器的 -- 走 ++current（指回原位置）

  int ia[2] = {7, 8};
  cxx14::move_iterator<int*> mi(ia);
  EXPECT_EQ(7, *mi);
  EXPECT_EQ(8, *(++mi));

  MoveRandomWidget mw((RandomIt<Widget>(w)));
  cxx14::tag<Widget> tw = *mw; // 类类型 reference 映射为 tag 载体
  EXPECT_EQ(1, tw.get().v);
}

TEST(IteratorInstantiationMatrix, ProxyIteratorsAndVectorBool)
{
  int raw[3] = {1, 2, 3};
  ProxyIt pb(raw);
  EXPECT_EQ(3, cxx14::distance(pb, ProxyIt(raw + 3)));
  ProxyIt p2 = cxx14::next(pb, 2);
  EXPECT_EQ(3, (int)*p2);
  *pb = 9; // 经代理写穿
  EXPECT_EQ(9, raw[0]);

  cxx14::vector<bool> vb;
  vb.push_back(true);
  vb.push_back(false);
  vb.push_back(true);
  EXPECT_EQ(3, (int)cxx14::distance(vb.begin(), vb.end()));
  cxx14::vector<bool>::reference r = vb[1];
  r = true;
  EXPECT_TRUE((bool)vb[1]);
  EXPECT_EQ(3, std::size_t(vb.size()));
  cxx14::vector<bool>::iterator bit = vb.begin();
  EXPECT_TRUE((bool)*bit);
  ++bit;
  EXPECT_TRUE((bool)*bit);
}

TEST(IteratorInstantiationMatrix, InsertAndStreamIterators)
{
  cxx14::vector<int> v;
  cxx14::back_insert_iterator<cxx14::vector<int> > bi(v);
  *bi = 1; ++bi; *bi = 2;
  EXPECT_EQ(2, (int)v.size());
  EXPECT_EQ(2, v[1]);

  cxx14::vector<int> target;
  target.push_back(10);
  target.push_back(20);
  cxx14::insert_iterator<cxx14::vector<int> > ins(target, target.begin() + 1);
  *ins = 15;
  EXPECT_EQ(3, (int)target.size());
  EXPECT_EQ(15, target[1]);

  std::ostringstream os;
  cxx14::ostream_iterator<int> out(os, ",");
  *out = 3;
  EXPECT_EQ(std::string("3,"), os.str());

  std::istringstream is("4 5");
  cxx14::istream_iterator<int> in(is);
  cxx14::istream_iterator<int> end;
  EXPECT_EQ(4, *in);
  EXPECT_EQ(5, *(++in));
  EXPECT_TRUE(in != end);
}

TEST(IteratorInstantiationMatrix, RangeAccessAndFunctionPointerValueType)
{
  int arr[3] = {1, 2, 3};
  BeginArrayFn bf = &cxx14::begin<int, 3>;
  EndArrayFn ef = &cxx14::end<int, 3>;
  EXPECT_EQ(3, (int)(ef(arr) - bf(arr)));

  cxx14::vector<int> v;
  v.push_back(5);
  BeginVectorFn vb = &cxx14::begin<cxx14::vector<int> >;
  EndVectorFn ve = &cxx14::end<cxx14::vector<int> >;
  EXPECT_EQ(5, *vb(v));
  EXPECT_EQ(1, (int)(ve(v) - vb(v)));

  // 函数指针作 value_type（函数不可取址为值，但 traits 需可实例化该类型）
  EXPECT_EQ(2, cxx14_matrix_function(1));
  typedef cxx14::iterator_traits<int (*)(int)>::value_type FuncValueType;
  FuncValueType* fp = &cxx14_matrix_function;
  EXPECT_EQ(2, fp(1));
  EXPECT_EQ(sizeof(int (*)(int)), sizeof(FuncValueType*));
}
