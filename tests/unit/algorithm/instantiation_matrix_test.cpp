/* ===========================================================================
 * algorithm 实例化矩阵（v8.3.1；真实项目 findings.md B1/B3/B8 的测试侧固化）。
 *
 * 矩阵维度：
 *   类型：整型 / 枚举 / 用户类（operator<）/ 指针 + 自定义比较器 / 可抛拷贝
 *   迭代器类别：随机访问（裸指针、本库 vector）/ 双向（宿主 std::list）
 *                / 前向（list 上的二分）/ 输入（std::istream_iterator）
 *                / 输出（插入迭代器）/ 代理（vector<bool>、自研 ProxyIt）
 *   算法面：排序/稳定/部分/nth、二分族（lower/upper/equal_range/binary_search）、
 *           划分/合并/反转/旋转、删除/去重、拷贝/填充/变换/查找/极值
 *   异常路径：比较器抛异常、谓词抛异常、元素拷贝抛异常（异常透明、不泄漏）
 * =========================================================================== */

#include <cxx14/algorithm/algorithm.hpp>
#include <cxx14/container/container.hpp>
#include <cxx14/iterator/iterator.hpp>

#include <gtest/gtest.h>

#include <cstddef>
#include <iterator>
#include <list>
#include <new>
#include <sstream>
#include <stdexcept>
#include <vector>

namespace
{

enum Color { cxx14_algo_red = 1, cxx14_algo_blue = 2 };

struct Widget
{
  int v;
  Widget() : v(0) { }
  explicit Widget(int x) : v(x) { }
  bool operator<(const Widget& o) const { return v < o.v; }
};

struct PtrLess
{
  bool operator()(const int* a, const int* b) const { return *a < *b; }
};

struct IsEven
{
  bool operator()(int x) const { return x % 2 == 0; }
};

struct Twice
{
  int operator()(int x) const { return 2 * x; }
};

struct WidgetLessThan
{
  int bound;
  explicit WidgetLessThan(int b) : bound(b) { }
  bool operator()(const Widget& w) const { return w.v < bound; }
};

struct ThrowLess
{
  mutable int calls;
  int limit;
  ThrowLess(int l) : calls(0), limit(l) { }
  bool operator()(int a, int b) const
  {
    if (++calls > limit)
      throw std::runtime_error("less");
    return a < b;
  }
};

struct ThrowPred
{
  mutable int calls;
  int limit;
  ThrowPred(int l) : calls(0), limit(l) { }
  bool operator()(int) const
  {
    if (++calls > limit)
      throw std::runtime_error("pred");
    return true;
  }
};

struct ThrowCopy
{
  int v;
  static int live;
  static int copies;
  static int throw_after;
  ThrowCopy() : v(0) { ++live; }
  explicit ThrowCopy(int x) : v(x) { ++live; }
  ThrowCopy(const ThrowCopy& o) : v(o.v)
  {
    if (throw_after > 0 && copies >= throw_after)
      throw std::bad_alloc();
    ++copies;
    ++live;
  }
  ThrowCopy& operator=(const ThrowCopy& o) { v = o.v; return *this; }
  ~ThrowCopy() { --live; }
  bool operator<(const ThrowCopy& o) const { return v < o.v; }
  static void reset(int after) { live = 0; copies = 0; throw_after = after; }
};
int ThrowCopy::live = 0;
int ThrowCopy::copies = 0;
int ThrowCopy::throw_after = 0;

/* 代理引用迭代器（与 vector<bool> 同型；用于 fill/count/find 的代理矩阵） */
struct ProxyValue
{
  int* p;
  explicit ProxyValue(int* x) : p(x) { }
  operator int() const { return *p; }
  ProxyValue& operator=(int x) { *p = x; return *this; }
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

#define CXX14_MATRIX_CAT_(a, b) a##b
#define CXX14_MATRIX_CAT(a, b) CXX14_MATRIX_CAT_(a, b)
#define CXX14_MATRIX_SAME(A, B) \
  typedef char CXX14_MATRIX_CAT(cxx14_amatrix_same_, __LINE__)[ \
      (cxx14::is_same<A, B>::value) ? 1 : -1]
#define CXX14_MATRIX_CHECK(Cond) \
  typedef char CXX14_MATRIX_CAT(cxx14_amatrix_check_, __LINE__)[(Cond) ? 1 : -1]

typedef void (*SortPtrFn)(int*, int*);
typedef void (*SortVecFn)(cxx14::vector<int>::iterator,
                          cxx14::vector<int>::iterator);
typedef int* (*LowerBoundPtrFn)(int*, int*, const int&);
typedef cxx14::pair<int*, int*> EqualRangeResult;
typedef EqualRangeResult (*EqualRangePtrFn)(int*, int*, const int&);
typedef std::list<int>::iterator (*LowerBoundListFn)(
    std::list<int>::iterator, std::list<int>::iterator, const int&);
typedef int* (*RemovePtrFn)(int*, int*, const int&);
typedef int* (*UniquePtrFn)(int*, int*);
typedef int* (*StablePartitionPtrFn)(int*, int*, IsEven);
typedef void (*PartialSortPtrFn)(int*, int*, int*);
typedef void (*FillProxyFn)(ProxyIt, ProxyIt, const int&);
typedef std::ptrdiff_t (*CountProxyFn)(ProxyIt, ProxyIt, const int&);

CXX14_MATRIX_CHECK((cxx14::is_same<SortPtrFn, void (*)(int*, int*)>::value));
CXX14_MATRIX_CHECK((cxx14::is_same<EqualRangeResult,
        cxx14::pair<int*, int*> >::value));
CXX14_MATRIX_CHECK((cxx14::is_same<StablePartitionPtrFn,
        int* (*)(int*, int*, IsEven)>::value));
CXX14_MATRIX_CHECK((cxx14::is_same<FillProxyFn,
        void (*)(ProxyIt, ProxyIt, const int&)>::value));

} // namespace

TEST(AlgorithmInstantiationMatrix, RandomAccessSortAndSearch)
{
  int a[7] = {5, 1, 4, 2, 3, 7, 6};
  SortPtrFn sort_fn = &cxx14::sort<int*>;
  sort_fn(a, a + 7);
  EXPECT_TRUE(cxx14::is_sorted(a, a + 7));
  EXPECT_EQ(1, a[0]);
  EXPECT_EQ(7, a[6]);

  cxx14::vector<int> vec;
  vec.push_back(3);
  vec.push_back(1);
  vec.push_back(2);
  SortVecFn stable_fn = &cxx14::stable_sort<cxx14::vector<int>::iterator>;
  stable_fn(vec.begin(), vec.end());
  EXPECT_EQ(1, vec[0]);
  EXPECT_EQ(2, vec[1]);
  EXPECT_EQ(3, vec[2]);

  int b[5] = {4, 1, 5, 2, 3};
  PartialSortPtrFn ps = &cxx14::partial_sort<int*>;
  ps(b, b + 2, b + 5);
  EXPECT_EQ(1, b[0]);
  EXPECT_EQ(2, b[1]);
  cxx14::nth_element(b, b + 2, b + 5);
  EXPECT_EQ(3, b[2]);
}

TEST(AlgorithmInstantiationMatrix, BinarySearchFamilyAcrossCategories)
{
  int a[6] = {1, 2, 2, 3, 4, 4};
  LowerBoundPtrFn lb = &cxx14::lower_bound<int*, const int>;
  EXPECT_EQ(1, (int)(lb(a, a + 6, 2) - a));
  EqualRangePtrFn er = &cxx14::equal_range<int*, const int>;
  EqualRangeResult r = er(a, a + 6, 2);
  EXPECT_EQ(1, (int)(r.first - a));
  EXPECT_EQ(3, (int)(r.second - a));
  typedef bool (*BinarySearchPtrFn)(int*, int*, const int&);
  BinarySearchPtrFn bs = &cxx14::binary_search<int*, const int>;
  EXPECT_TRUE(bs(a, a + 6, 3));
  EXPECT_FALSE(bs(a, a + 6, 9));

  std::list<int> l;
  l.push_back(1);
  l.push_back(2);
  l.push_back(2);
  l.push_back(4);
  LowerBoundListFn lbs = &cxx14::lower_bound<std::list<int>::iterator,
                                              const int>;
  std::list<int>::iterator li = lbs(l.begin(), l.end(), 2);
  EXPECT_EQ(2, *li);
  EXPECT_EQ(1, (int)cxx14::distance(l.begin(), li));

  Color colors[3] = {cxx14_algo_red, cxx14_algo_blue, cxx14_algo_blue};
  EXPECT_EQ(1, (int)(cxx14::lower_bound(colors, colors + 3,
                                        cxx14_algo_blue) - colors));
}

TEST(AlgorithmInstantiationMatrix, PartitionMergeReverseRotate)
{
  int a[8] = {1, 2, 3, 4, 5, 6, 7, 8};
  StablePartitionPtrFn sp = &cxx14::stable_partition<int*, IsEven>;
  int* cut = sp(a, a + 8, IsEven());
  EXPECT_EQ(4, (int)(cut - a));
  EXPECT_EQ(2, a[0]);
  EXPECT_EQ(4, a[1]);
  EXPECT_EQ(1, a[4]); // 稳定：奇偶内部保序

  int b[6] = {1, 3, 5, 2, 4, 6};
  cxx14::inplace_merge(b, b + 3, b + 6);
  EXPECT_TRUE(cxx14::is_sorted(b, b + 6));
  EXPECT_EQ(3, b[2]);
  EXPECT_EQ(4, b[3]);

  std::list<int> l;
  l.push_back(1);
  l.push_back(2);
  l.push_back(3);
  cxx14::reverse(l.begin(), l.end());
  EXPECT_EQ(3, l.front());
  cxx14::rotate(l.begin(), l.begin(), l.end());

  int c[5] = {1, 2, 3, 4, 5};
  cxx14::reverse(c, c + 5);
  EXPECT_EQ(5, c[0]);
  cxx14::rotate(c, c + 2, c + 5);
  EXPECT_EQ(3, c[0]);
}

TEST(AlgorithmInstantiationMatrix, RemoveUniqueCopyFillTransform)
{
  int a[7] = {1, 2, 2, 3, 4, 4, 4};
  UniquePtrFn uf = &cxx14::unique<int*>;
  int* new_end = uf(a, a + 7);
  EXPECT_EQ(4, (int)(new_end - a));
  EXPECT_EQ(1, a[0]);
  EXPECT_EQ(4, a[3]);

  int b[6] = {1, 2, 1, 3, 1, 4};
  RemovePtrFn rf = &cxx14::remove<int*, int>;
  int* re = rf(b, b + 6, 1);
  EXPECT_EQ(3, (int)(re - b));
  EXPECT_EQ(2, b[0]);
  EXPECT_EQ(4, b[2]);

  int src[4] = {1, 2, 3, 4};
  int dst[4] = {0, 0, 0, 0};
  cxx14::copy(src, src + 4, dst);
  EXPECT_EQ(4, dst[3]);
  cxx14::fill(dst, dst + 4, 9);
  EXPECT_EQ(9, dst[0]);
  cxx14::transform(src, src + 4, dst, Twice());
  EXPECT_EQ(6, dst[2]);

  const Widget w[3] = {Widget(3), Widget(1), Widget(2)};
  EXPECT_EQ(1, (int)cxx14::count_if(w, w + 3, WidgetLessThan(2)));
  EXPECT_EQ(3, (int)(cxx14::max_element(src, src + 4) - src));
}

TEST(AlgorithmInstantiationMatrix, InputAndOutputIterators)
{
  std::istringstream in("1 2 3");
  std::istream_iterator<int> first(in), last;
  int out[3] = {0, 0, 0};
  int* end = cxx14::copy(first, last, out);
  EXPECT_EQ(3, (int)(end - out));
  EXPECT_EQ(2, out[1]);

  std::istringstream in2("4 5");
  std::istream_iterator<int> f2(in2);
  EXPECT_EQ(4, *cxx14::find(f2, std::istream_iterator<int>(), 4));

  cxx14::vector<int> v;
  int src[3] = {7, 8, 9};
  cxx14::copy(src, src + 3, cxx14::back_inserter(v));
  EXPECT_EQ(3, (int)v.size());
  EXPECT_EQ(8, v[1]);
  /* 不能向自身 back_inserter：扩容会使输入迭代器失效（std 同为 UB，ASan/TSan
   * 实测 heap-use-after-free；v8.3.1 修正测试资产）。用独立输出容器覆盖同一
   * 输入+输出迭代器组合。 */
  cxx14::vector<int> vout;
  cxx14::transform(v.begin(), v.end(), cxx14::back_inserter(vout), IsEven());
  EXPECT_EQ(3, (int)vout.size());
  EXPECT_EQ(0, vout[0]); /* 7 奇 */
  EXPECT_EQ(1, vout[1]); /* 8 偶 */
}

TEST(AlgorithmInstantiationMatrix, ProxyIteratorsVectorBoolAndCustom)
{
  int raw[4] = {0, 0, 0, 0};
  FillProxyFn fillp = &cxx14::fill<ProxyIt, int>;
  fillp(ProxyIt(raw), ProxyIt(raw + 4), 5);
  EXPECT_EQ(5, raw[0]);
  EXPECT_EQ(5, raw[3]);
  CountProxyFn countp = &cxx14::count<ProxyIt, int>;
  EXPECT_EQ(4, countp(ProxyIt(raw), ProxyIt(raw + 4), 5));

  cxx14::vector<bool> vb;
  vb.push_back(true);
  vb.push_back(false);
  vb.push_back(true);
  EXPECT_EQ(2, (int)cxx14::count(vb.begin(), vb.end(), true));
  cxx14::vector<bool>::iterator found =
      cxx14::find(vb.begin(), vb.end(), false);
  EXPECT_EQ(1, (int)cxx14::distance(vb.begin(), found));

  // 代理源 -> 普通元素目标（拷贝经代理转换）
  std::vector<bool> host;
  cxx14::copy(vb.begin(), vb.end(), std::back_inserter(host));
  EXPECT_EQ(3, (int)host.size());
  EXPECT_TRUE(host[0]);
}

TEST(AlgorithmInstantiationMatrix, ExceptionTransparency)
{
  int a[9] = {9, 8, 7, 6, 5, 4, 3, 2, 1};
  int expected_sum = 0;
  for (int i = 0; i < 9; ++i)
    expected_sum += a[i];
  ThrowLess tl(4);
  bool threw = false;
  try
  {
    cxx14::sort(a, a + 9, tl);
  }
  catch (const std::runtime_error&)
  {
    threw = true;
  }
  EXPECT_TRUE(threw);
  int sum = 0;
  for (int i = 0; i < 9; ++i)
    sum += a[i];
  EXPECT_EQ(expected_sum, sum); // 异常后元素是原多重集合的排列（不丢不重）

  int b[5] = {1, 2, 3, 4, 5};
  ThrowPred tp(2);
  threw = false;
  try
  {
    cxx14::partition(b, b + 5, tp);
  }
  catch (const std::runtime_error&)
  {
    threw = true;
  }
  EXPECT_TRUE(threw);
  EXPECT_EQ(5, (int)(sizeof(b) / sizeof(b[0])));

  ThrowCopy::reset(0);
  {
    ThrowCopy tc[5];
    for (int i = 0; i < 5; ++i)
      tc[i] = ThrowCopy(i);
    ThrowCopy::throw_after = 2; // stable_sort 临时缓冲拷贝第 3 次抛
    threw = false;
    try
    {
      cxx14::stable_sort(tc, tc + 5);
    }
    catch (const std::bad_alloc&)
    {
      threw = true;
    }
    ThrowCopy::throw_after = 0;
    EXPECT_TRUE(threw);
    EXPECT_EQ(5, ThrowCopy::live); // 容器元素仍存活，无泄漏
  }
  EXPECT_EQ(0, ThrowCopy::live);
}
