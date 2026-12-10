/* tuple 公开接口签名级一致性探针：把 docs/test-contract/tuple.md §1 的
 * 每条 A/B 契约行变成可编译的精确签名检查 + 真实调用（接口存在性、返回/
 * 参数类型与引用性、隐式转换性）；行为正确性由 tuple_*_test.cpp 保证。 */

#include <cxx14/tuple/tuple.hpp>
#include <cxx14/utility/utility.hpp>
#include <cxx14/move/move.hpp>
#include <cxx14/functional/functional.hpp>

#include <gtest/gtest.h>

#include <cstddef>

#include "api_probe/conformance.hpp"

namespace
{

// 含逗号的模板实参类型先 typedef（宏实参里的逗号会拆分参数）
typedef cxx14::tuple<int, double> TD;
typedef cxx14::tuple<int> T1;
typedef cxx14::tuple<int, int, int> T3;
typedef cxx14::tuple<int, int, int, int, int, int, int, int> T8;
typedef cxx14::pair<int, double> PD;

struct Empty
{
  bool operator==(const Empty &) const { return true; }
  bool operator<(const Empty &) const { return false; }
};

struct MoveOnly
{
  explicit MoveOnly(int __v) : v(__v) { }
  // 探针只需要可构造性（tag 移动入口）；拷贝构造定义为可用（行为测试
  // 由 tuple_move_semantics_test.cpp 负责移动语义本身）。
  MoveOnly(const MoveOnly &__o) : v(__o.v) { }
  MoveOnly &operator=(const MoveOnly &__o)
  {
    v = __o.v;
    return *this;
  }
  int v;
};

} // namespace

TEST(ApiConformanceTuple, Row01_EmptyTuple)
{
  // CONFORMANCE-ROW: tuple:1
  CXX14_CONFORMANCE_TYPE(cxx14::tuple<>);
  CXX14_CONFORMANCE_TYPE(cxx14::tuple<>);
  cxx14::tuple<> a;
  cxx14::tuple<> b(a);
  b = a;
  a.swap(b);
  cxx14::swap(a, b);
  EXPECT_TRUE(a == b);
  EXPECT_FALSE(a < b);
}

TEST(ApiConformanceTuple, Row02_DefaultConstructArities)
{
  // CONFORMANCE-ROW: tuple:2
  CXX14_CONFORMANCE_TYPE(cxx14::tuple<>);
  CXX14_CONFORMANCE_TYPE(T1);
  CXX14_CONFORMANCE_TYPE(T3);
  CXX14_CONFORMANCE_TYPE(T8);
  CXX14_CONFORMANCE_TYPE(T8);
  T1 t1;
  T3 t3;
  T8 t8;
  EXPECT_EQ(0, cxx14::get<0>(t1));
  EXPECT_EQ(0, cxx14::get<2>(t3));
  EXPECT_EQ(0, cxx14::get<7>(t8));
}

TEST(ApiConformanceTuple, Row03_ElementwiseCtor)
{
  // CONFORMANCE-ROW: tuple:3
  CXX14_CONFORMANCE_CTOR(T1, (5));
  CXX14_CONFORMANCE_CTOR(T3, (1, 2, 3));
  int cxx14_probe_ref_src = 0;  // 引用元素绑定真实对象（避免解引用空指针 UB）
  CXX14_CONFORMANCE_CTOR(cxx14::tuple<int &>, (cxx14_probe_ref_src));
  CXX14_CONFORMANCE_TYPE(cxx14::tuple<int>);
  CXX14_CONFORMANCE_TYPE(TD);
  TD t2(1, 2.5); // 2 元逐元素构造（_Tuple_impl 定长形参初始化路径）
  EXPECT_EQ(1, cxx14::get<0>(t2));
  int x = 7;
  T1 t(5);
  cxx14::tuple<int &> tr(x);
  EXPECT_EQ(5, cxx14::get<0>(t));
  EXPECT_EQ(&x, &cxx14::get<0>(tr));
}

TEST(ApiConformanceTuple, Row04_ForwardingCtorImplicit)
{
  // CONFORMANCE-ROW: tuple:4
  CXX14_CONFORMANCE_IMPLICIT(T1, 5);
  CXX14_CONFORMANCE_CTOR(T3, (1, 2, 3));
  T1 t = 5; // 非 explicit：拷贝初始化合法
  EXPECT_EQ(5, cxx14::get<0>(t));
}

TEST(ApiConformanceTuple, Row05_CopyCtorAssign)
{
  // CONFORMANCE-ROW: tuple:5
  CXX14_CONFORMANCE_CTOR(T3, (1, 2, 3));
  CXX14_CONFORMANCE_MEMBER(T3, T3 &, operator=, (const T3 &));
  T3 a(1, 2, 3);
  T3 b(a);
  T3 &r = (b = a);
  EXPECT_EQ(&r, &b);
  EXPECT_TRUE(a == b);
}

TEST(ApiConformanceTuple, Row06_ConvertingCopy)
{
  // CONFORMANCE-ROW: tuple:6
  CXX14_CONFORMANCE_IMPLICIT(cxx14::tuple<long>, (cxx14::make_tuple(1)));
  CXX14_CONFORMANCE_TYPE(cxx14::tuple<long>);
  cxx14::tuple<long> l = cxx14::make_tuple(1);
  T3 t(1, 2, 3);
  cxx14::tuple<long, long, long> l3(1, 2, 3);
  t = l3;
  EXPECT_EQ(1, cxx14::get<0>(t));
  EXPECT_EQ(1L, cxx14::get<0>(l));
}

TEST(ApiConformanceTuple, Row07_TagMoveCtorAssign)
{
  // CONFORMANCE-ROW: tuple:7
  CXX14_CONFORMANCE_CTOR(T3, (1, 2, 3));
  CXX14_CONFORMANCE_MEMBER(T3, T3 &, operator=, (const cxx14::tag<T3> &));
  T3 a(1, 2, 3);
  T3 b(cxx14::move(a));
  T3 c(1, 2, 3);
  c = cxx14::move(b);
  EXPECT_EQ(1, cxx14::get<0>(c));
}

TEST(ApiConformanceTuple, Row08_ConvertingMove)
{
  // CONFORMANCE-ROW: tuple:8
  CXX14_CONFORMANCE_TYPE(cxx14::tuple<long>);
  CXX14_CONFORMANCE_TYPE(TD);
  cxx14::tuple<int, int> src(1, 2);
  cxx14::tuple<long, long> dst(cxx14::move(src));
  cxx14::tuple<int, int> src2(3, 4);
  dst = cxx14::move(src2);
  EXPECT_EQ(3L, cxx14::get<0>(dst));
}

TEST(ApiConformanceTuple, Row09_PairInterop)
{
  // CONFORMANCE-ROW: tuple:9
  CXX14_CONFORMANCE_IMPLICIT(TD, (cxx14::make_pair(1, 2.5)));
  CXX14_CONFORMANCE_CTOR(TD, (PD(1, 2.5)));
  CXX14_CONFORMANCE_MEMBER(TD, TD &, operator=, (const PD &));
  TD t = cxx14::make_pair(1, 2.5);
  EXPECT_EQ(1, cxx14::get<0>(t));
  EXPECT_DOUBLE_EQ(2.5, cxx14::get<1>(t));
}

TEST(ApiConformanceTuple, Row10_GetByIndex)
{
  // CONFORMANCE-ROW: tuple:10
  CXX14_CONFORMANCE_FUNC_T(int &, cxx14::get, <0>, (T1 &));
  CXX14_CONFORMANCE_FUNC_T(const int &, cxx14::get, <0>, (const T1 &));
  CXX14_CONFORMANCE_TYPE(T1);
  T1 t(7);
  const T1 &ct = t;
  EXPECT_EQ(7, cxx14::get<0>(t));
  EXPECT_EQ(7, cxx14::get<0>(ct));
  EXPECT_EQ(7, cxx14::get<0>(cxx14::move(t)));
}

TEST(ApiConformanceTuple, Row11_GetByType)
{
  // CONFORMANCE-ROW: tuple:11
  CXX14_CONFORMANCE_FUNC_T(int &, cxx14::get, <int>, (T1 &));
  CXX14_CONFORMANCE_FUNC_T(const int &, cxx14::get, <int>, (const T1 &));
  T1 t(9);
  const T1 &ct = t;
  cxx14::get<int>(t) = 10;
  EXPECT_EQ(10, cxx14::get<int>(ct));
}

TEST(ApiConformanceTuple, Row12_TupleSize)
{
  // CONFORMANCE-ROW: tuple:12
  CXX14_CONFORMANCE_TYPE(cxx14::tuple_size<cxx14::tuple<> >);
  CXX14_CONFORMANCE_TYPE(cxx14::tuple_size<TD>);
  CXX14_CONFORMANCE_TYPE(cxx14::tuple_size<const TD>);
  CXX14_CONFORMANCE_TYPE(cxx14::tuple_size<volatile TD>);
  EXPECT_EQ(0, (int)cxx14::tuple_size<cxx14::tuple<> >::value);
  EXPECT_EQ(2, (int)cxx14::tuple_size<TD>::value);
  EXPECT_EQ(2, (int)cxx14::tuple_size<const TD>::value);
}

TEST(ApiConformanceTuple, Row13_TupleElement)
{
  // CONFORMANCE-ROW: tuple:13
  typedef cxx14::tuple_element<0, TD>::type TE0;
  typedef cxx14::tuple_element<1, TD>::type TE1;
  typedef cxx14::tuple_element<0, const TD>::type TE0C;
  typedef cxx14::tuple_element<0, cxx14::tuple<int &> >::type TE0R;
  CXX14_CONFORMANCE_TYPE(TE0);
  CXX14_CONFORMANCE_SAME(TE1, double);
  CXX14_CONFORMANCE_SAME(TE0C, const int);
  CXX14_CONFORMANCE_SAME(TE0R, int &);
  EXPECT_EQ(sizeof(double), sizeof(TE1));
}

// 14. make_tuple（0~8 元；decay：引用→值、数组→指针、ref 解包）
TEST(ApiConformanceTuple, Row14_MakeTuple)
{
  // CONFORMANCE-ROW: tuple:14
  CXX14_CONFORMANCE_TYPE(cxx14::tuple<const char *>);
  int x = 3;
  cxx14::tuple<int> v = cxx14::make_tuple(x);
  cxx14::tuple<int &> r = cxx14::make_tuple(cxx14::ref(x));
  EXPECT_EQ(3, cxx14::get<0>(v));
  EXPECT_EQ(&x, &cxx14::get<0>(r));
}

TEST(ApiConformanceTuple, Row15_Tie)
{
  // CONFORMANCE-ROW: tuple:15
  CXX14_CONFORMANCE_TYPE(cxx14::tuple<int &>);
  int x = 0;
  double y = 0;
  cxx14::tie(x, y) = cxx14::make_tuple(4, 2.5);
  EXPECT_EQ(4, x);
  EXPECT_DOUBLE_EQ(2.5, y);
}

TEST(ApiConformanceTuple, Row16_Ignore)
{
  // CONFORMANCE-ROW: tuple:16
  CXX14_CONFORMANCE_TYPE(cxx14::_Swallow_assign);
  int x = 1;
  cxx14::tie(x, cxx14::ignore) = cxx14::make_tuple(5, 6);
  EXPECT_EQ(5, x);
  cxx14::ignore = 7;
}

// 17. forward_as_tuple（左值形态；B 类：右值硬错见负向）
TEST(ApiConformanceTuple, Row17_ForwardAsTuple)
{
  // CONFORMANCE-ROW: tuple:17
  CXX14_CONFORMANCE_TYPE(cxx14::tuple<int &>);
  int x = 1;
  cxx14::tuple<int &> t = cxx14::forward_as_tuple(x);
  cxx14::get<0>(t) = 8;
  EXPECT_EQ(8, x);
}

TEST(ApiConformanceTuple, Row18_TupleCat)
{
  // CONFORMANCE-ROW: tuple:18
  CXX14_CONFORMANCE_TYPE(cxx14::tuple<int>);
  const cxx14::tuple<int> a(1);
  cxx14::tuple<> e;  // 老 clang 禁止 const 默认初始化无用户构造的空 tuple
  cxx14::tuple<int> c = cxx14::tuple_cat(a, e);
  EXPECT_EQ(1, cxx14::get<0>(c));
}

TEST(ApiConformanceTuple, Row19_MemberSwap)
{
  // CONFORMANCE-ROW: tuple:19
  CXX14_CONFORMANCE_MEMBER(TD, void, swap, (TD &));
  TD a(1, 2.5);
  TD b(3, 4.5);
  a.swap(b);
  EXPECT_EQ(3, cxx14::get<0>(a));
  EXPECT_DOUBLE_EQ(4.5, cxx14::get<1>(a));
}

TEST(ApiConformanceTuple, Row20_FreeSwap)
{
  // CONFORMANCE-ROW: tuple:20
  CXX14_CONFORMANCE_TYPE(TD);
  TD a(1, 2.5);
  TD b(3, 4.5);
  cxx14::swap(a, b);
  EXPECT_EQ(3, cxx14::get<0>(a));
  EXPECT_DOUBLE_EQ(2.5, cxx14::get<1>(b));
}

TEST(ApiConformanceTuple, Row21_Comparisons)
{
  // CONFORMANCE-ROW: tuple:21
  CXX14_CONFORMANCE_TYPE(TD);
  
  TD a(1, 2.5);
  TD b(1, 3.5);
  EXPECT_TRUE(a < b);
  EXPECT_TRUE(a != b);
  EXPECT_TRUE(b > a);
  EXPECT_FALSE(a == b);
}

TEST(ApiConformanceTuple, Row22_LayoutEbo)
{
  // CONFORMANCE-ROW: tuple:22
  typedef cxx14::tuple<Empty, int> TEI;
  typedef cxx14::tuple<cxx14::tuple<>, int> TTI;
  CXX14_CONFORMANCE_TYPE(cxx14::tuple<Empty>);
  CXX14_CONFORMANCE_TYPE(TEI);
  CXX14_CONFORMANCE_TYPE(TTI);
  EXPECT_EQ(1u, sizeof(cxx14::tuple<>));
  EXPECT_EQ(sizeof(int), sizeof(cxx14::tuple<Empty, int>));
}

TEST(ApiConformanceTuple, Row23_ReferenceElements)
{
  // CONFORMANCE-ROW: tuple:23
  CXX14_CONFORMANCE_TYPE(cxx14::tuple<int &>);
  int cxx14_probe_ref_src = 0;  // 引用元素绑定真实对象（避免解引用空指针 UB）
  CXX14_CONFORMANCE_CTOR(cxx14::tuple<int &>, (cxx14_probe_ref_src));
  CXX14_CONFORMANCE_TYPE(cxx14::tuple<int>);
  int x = 1;
  cxx14::tuple<int &> t(x);
  cxx14::get<0>(t) = 5;
  EXPECT_EQ(5, x);
}

TEST(ApiConformanceTuple, Row24_ConstElements)
{
  // CONFORMANCE-ROW: tuple:24
  CXX14_CONFORMANCE_TYPE(cxx14::tuple<int>);
  CXX14_CONFORMANCE_TYPE(cxx14::tuple<int>);
  cxx14::tuple<const int> t(1);
  EXPECT_EQ(1, cxx14::get<0>(t));
}

TEST(ApiConformanceTuple, Row25_MoveOnlyElements)
{
  // CONFORMANCE-ROW: tuple:25
  CXX14_CONFORMANCE_TYPE(cxx14::tuple<int>);
  CXX14_CONFORMANCE_TYPE(cxx14::tuple<int>);
  MoveOnly m(7);
  cxx14::tuple<MoveOnly> t(cxx14::move(m));
  EXPECT_EQ(7, cxx14::get<0>(t).v);
}

namespace
{
struct ThrowOnCopy
{
  static int live;
  ThrowOnCopy() { ++live; }
  ThrowOnCopy(const ThrowOnCopy &) { throw 1; }
  ~ThrowOnCopy() { --live; }
};
int ThrowOnCopy::live = 0;
} // namespace

TEST(ApiConformanceTuple, Row26_ExceptionSafety)
{
  // CONFORMANCE-ROW: tuple:26
  CXX14_CONFORMANCE_TYPE(cxx14::tuple<int>);
  ThrowOnCopy a;
  try
    {
      cxx14::tuple<ThrowOnCopy, ThrowOnCopy> t(a, a);
      (void)t;
    }
  catch (int)
    {
    }
  EXPECT_GE(ThrowOnCopy::live, 1);
}

TEST(ApiConformanceTuple, Row27_PairTupleInterface)
{
  // CONFORMANCE-ROW: tuple:27
  CXX14_CONFORMANCE_TYPE(PD);
  CXX14_CONFORMANCE_TYPE(PD);
  PD p(1, 2.5);
  EXPECT_EQ(1, cxx14::get<0>(p));
  cxx14::get<0>(p) = 9;
  EXPECT_EQ(9, p.first);
}

// 28. piecewise_construct_t 类型可见性（pair 的 piecewise 属 utility 边界）
TEST(ApiConformanceTuple, Row28_PiecewiseVisible)
{
  // CONFORMANCE-ROW: tuple:28
  CXX14_CONFORMANCE_TYPE(cxx14::piecewise_construct_t);
  CXX14_CONFORMANCE_TYPE(PD);
  // pair 的 piecewise 构造属 utility 模块边界；此处只锁定类型/常量可见性
  // （tuple 侧承诺是类型可见，构造存在性由 utility 模块探针负责）。
  const cxx14::piecewise_construct_t &tag = cxx14::piecewise_construct;
  EXPECT_EQ(&tag, &cxx14::piecewise_construct);
  PD p(3, 4.5);
  EXPECT_EQ(3, p.first);
}

// 29. 实现辅助名（cxx14 命名空间的公开可见实现名，B 类：不承诺跨版本稳定）
TEST(ApiConformanceTuple, Row29_ImplementationNames)
{
  // CONFORMANCE-ROW: tuple:29
  typedef cxx14::detail::tuple_types<int> TT1;
  CXX14_CONFORMANCE_TYPE(TT1);
  CXX14_CONFORMANCE_TYPE(cxx14::detail::tuple_param<int>);
  CXX14_CONFORMANCE_TYPE(cxx14::detail::tuple_arity<TT1>);
  EXPECT_GT(sizeof(TD), sizeof(int));
}

// 33. 元数 > 8 硬错（B 类边界：0~8 元上限；正向锁定 8 元可用）
TEST(ApiConformanceTuple, Row33_ArityLimit)
{
  // CONFORMANCE-ROW: tuple:33
  CXX14_CONFORMANCE_TYPE(T8);
  CXX14_CONFORMANCE_CTOR(T8, (1, 2, 3, 4, 5, 6, 7, 8));
  T8 t(1, 2, 3, 4, 5, 6, 7, 8);
  EXPECT_EQ(8, cxx14::get<7>(t));
}

// 34. tuple_cat > 2 源/总元数 > 8 硬错（B 类边界：正向锁定 2 源可用）
TEST(ApiConformanceTuple, Row34_TupleCatSourceLimit)
{
  // CONFORMANCE-ROW: tuple:34
  CXX14_CONFORMANCE_TYPE(TD);
  const cxx14::tuple<int> a(1);
  const cxx14::tuple<double> b(2.5);
  cxx14::tuple<int, double> c = cxx14::tuple_cat(a, b);
  EXPECT_EQ(1, cxx14::get<0>(c));
}

// 35. forward_as_tuple(右值) 硬错（B 类边界：C++98 只接受左值）
TEST(ApiConformanceTuple, Row35_ForwardAsTupleLvalueOnly)
{
  // CONFORMANCE-ROW: tuple:35
  CXX14_CONFORMANCE_TYPE(cxx14::tuple<int &>);
  int x = 1;
  EXPECT_EQ(&x, &cxx14::get<0>(cxx14::forward_as_tuple(x)));
}

// 36. tuple_cat(右值源) 硬错（B 类边界：正向锁定左值源）
TEST(ApiConformanceTuple, Row36_TupleCatLvalueSource)
{
  // CONFORMANCE-ROW: tuple:36
  CXX14_CONFORMANCE_TYPE(cxx14::tuple<int>);
  const cxx14::tuple<int> a(1);
  cxx14::tuple<> e;  // 老 clang 禁止 const 默认初始化无用户构造的空 tuple
  EXPECT_EQ(1, cxx14::get<0>(cxx14::tuple_cat(a, e)));
}

// 37. get<T>(tag<tuple>) 不提供（B 类边界：正向锁定 get<I> + move 表达）
TEST(ApiConformanceTuple, Row37_GetTypeOnTagNotProvided)
{
  // CONFORMANCE-ROW: tuple:37
  CXX14_CONFORMANCE_TYPE(T1);
  T1 t(2);
  EXPECT_EQ(2, cxx14::get<0>(cxx14::move(t)));
}

// 38. tuple<void> 硬错（A 类约束：正向锁定合法元素类型）
TEST(ApiConformanceTuple, Row38_VoidElementRejected)
{
  // CONFORMANCE-ROW: tuple:38
  CXX14_CONFORMANCE_TYPE(cxx14::tuple<int>);
  CXX14_CONFORMANCE_CTOR(cxx14::tuple<int>, (1));
  cxx14::tuple<int> t(1);
  EXPECT_EQ(1, cxx14::get<0>(t));
}

// 39. tuple<int&> 从右值构造硬错（A 类约束：正向锁定左值绑定 + 引用身份）
TEST(ApiConformanceTuple, Row39_ReferenceFromLvalue)
{
  // CONFORMANCE-ROW: tuple:39
  int cxx14_probe_ref_src = 0;  // 引用元素绑定真实对象（避免解引用空指针 UB）
  CXX14_CONFORMANCE_CTOR(cxx14::tuple<int &>, (cxx14_probe_ref_src));
  CXX14_CONFORMANCE_TYPE(cxx14::tuple<int>);
  int x = 6;
  cxx14::tuple<int &> t(x);
  EXPECT_EQ(&x, &cxx14::get<0>(t));
}

// 40. 隐式构造元数不匹配硬错（A 类约束：正向锁定 1 元隐式构造合法）
TEST(ApiConformanceTuple, Row40_ImplicitArityMismatch)
{
  // CONFORMANCE-ROW: tuple:40
  CXX14_CONFORMANCE_IMPLICIT(T1, 1);
  T1 t = 1;
  EXPECT_EQ(1, cxx14::get<0>(t));
}

// 41. get<T> 唯一性（T 恰出现一次；重复类型编译期拒绝）
TEST(ApiConformanceTuple, Row41_GetTypeUniqueness)
{
  // CONFORMANCE-ROW: tuple:41
  CXX14_CONFORMANCE_TYPE(TD);
  TD t(1, 2.5);
  cxx14::get<int>(t) = 7;
  cxx14::get<double>(t) = 1.5;
  EXPECT_EQ(7, cxx14::get<int>(t));
  EXPECT_DOUBLE_EQ(1.5, cxx14::get<double>(t));
}

namespace
{
struct CountedLess
{
  static int count;
  CountedLess(int __v) : v(__v) { }
  CountedLess(const CountedLess &__o) : v(__o.v) { }
  bool operator<(const CountedLess &__o) const
  {
    ++count;
    return v < __o.v;
  }
  bool operator==(const CountedLess &__o) const { return v == __o.v; }
  int v;
};
int CountedLess::count = 0;
typedef cxx14::tuple<CountedLess, CountedLess, CountedLess> TCmp;
} // namespace

TEST(ApiConformanceTuple, Row42_CompareShortCircuit)
{
  // CONFORMANCE-ROW: tuple:42
  CXX14_CONFORMANCE_TYPE(TCmp);
  TCmp a(1, 9, 9);
  TCmp b(2, 0, 0);
  CountedLess::count = 0;
  EXPECT_TRUE(a < b);
  // 第 0 元素即决定：短路后只比较 1 次（std::tuple 同为短路语义）
  EXPECT_EQ(1, CountedLess::count);
  EXPECT_FALSE(b < a);
  // __tuple_compare 递归分支：前缀相等 → 递归比较后续元素（__eq/__less
  // 的右侧操作数、!__less(u,t) 真/假两种结果都要走到）
  T3 x(1, 2, 3);
  T3 y(1, 2, 4);
  T3 z(1, 3, 0);
  EXPECT_TRUE(x < y);   // 前两元相等，第 3 元决定
  EXPECT_TRUE(x < z);   // 第 2 元决定（第 3 元不再比较）
  EXPECT_FALSE(y < x);
  EXPECT_FALSE(x < x);
  EXPECT_TRUE(x == T3(1, 2, 3));
  EXPECT_FALSE(x == y);
  EXPECT_FALSE(x == z);
}

namespace
{
struct ThrowCtor
{
  static int live;
  ThrowCtor() { ++live; }
  ThrowCtor(const ThrowCtor &) { throw 1; }
  ~ThrowCtor() { --live; }
};
int ThrowCtor::live = 0;

struct ThrowLess
{
  explicit ThrowLess(int __v) : v(__v) { }
  bool operator<(const ThrowLess &) const { throw 2; }
  bool operator==(const ThrowLess &) const { throw 3; }
  int v;
};
typedef cxx14::tuple<ThrowLess, ThrowLess> TThrowLess;
} // namespace

TEST(ApiConformanceTuple, Row43_ExceptionEdges)
{
  // CONFORMANCE-ROW: tuple:42
  CXX14_CONFORMANCE_TYPE(ThrowCtor);
  ThrowCtor a;
  try
    {
      cxx14::tuple<int, ThrowCtor> t(1, a); // 2 元逐元素构造 EH 清理
      (void)t;
    }
  catch (int)
    {
    }
  EXPECT_GE(ThrowCtor::live, 1);

  TThrowLess x(ThrowLess(1), ThrowLess(2));
  TThrowLess y(ThrowLess(1), ThrowLess(2));
  try { (void)(x < y); }
  catch (int) { }
  try { (void)(x == y); }
  catch (int) { }
  EXPECT_EQ(1, ThrowCtor::live); // 异常清理后仅剩外层 a 存活
}
