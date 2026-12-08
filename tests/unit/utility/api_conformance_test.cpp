/* ===========================================================================
 * utility 模块 · 公开接口签名级一致性探针（v8.3 接口级防逃逸）
 *
 * 目的：把 docs/test-contract/utility.md §1 的 A/B 契约行变成「可编译的精确
 * 签名检查 + 真实调用」。行为正确性由 pair_test/get_test/swap/exchange/
 * index_sequence 测试与 oracle 差分保证；本文件锁定接口存在性/签名/重载/
 * 模板实例化（pair 构造族/赋值/tuple 接口/get 三形态/make_pair、swap/exchange
 * 两入口、integer_sequence 族、declval、piecewise_construct_t）。
 *
 * 门禁：tools/conformance_guard.py 强制每条 A/B 行有
 * `// CONFORMANCE-ROW: utility:<行号>` 标记且块内至少一个 CXX14_CONFORMANCE_*
 * 宏；探针文件禁止条件编译。宏全部 C++98 语法。
 * =========================================================================== */

#include <cxx14/utility/utility.hpp>

#include <gtest/gtest.h>

#include <cstddef>
#include <string>
#include <utility>

#include "api_probe/conformance.hpp"

namespace
{

typedef cxx14::pair<int, int> PairII;
typedef cxx14::pair<int, std::string> PairIS;
typedef cxx14::pair<long, long> PairLL;
typedef cxx14::pair<int&, int> PairRefInt;

// 显式转换构造用元素：int 可构造但不可隐式转换到 Exp。
struct Exp
{
  int v;
  explicit Exp(int x) : v(x) { }
};
typedef cxx14::pair<Exp, int> PairExp;

// 可观察 move-only 元素：显式 tag 移动构造 + tag 移动赋值（C++98 的删除用私有拷贝表达）。
struct MoveOnly
{
  int value;
  bool moved_from;
  MoveOnly() : value(0), moved_from(false) { }
  explicit MoveOnly(int v) : value(v), moved_from(false) { }
  explicit MoveOnly(const cxx14::tag<MoveOnly>& t)
      : value(t.get().value), moved_from(false)
  {
    t.get().moved_from = true;
  }
  MoveOnly& operator=(const cxx14::tag<MoveOnly>& t)
  {
    value = t.get().value;
    moved_from = false;
    t.get().moved_from = true;
    return *this;
  }
private:
  MoveOnly(const MoveOnly&);
  MoveOnly& operator=(const MoveOnly&);
};
typedef cxx14::pair<MoveOnly, MoveOnly> PairMv;
typedef cxx14::pair<MoveOnly, int> PairMI;
typedef cxx14::pair<int, MoveOnly> PairIM;

// 序列编码用类型表（3 元素）。
typedef cxx14::typelist<
    cxx14::integral_constant<int, 7>,
    cxx14::typelist<cxx14::integral_constant<int, 8>,
                    cxx14::typelist<cxx14::integral_constant<int, 9> > > >
    TL3I;
typedef cxx14::typelist<
    cxx14::integral_constant<std::size_t, 0>,
    cxx14::typelist<cxx14::integral_constant<std::size_t, 1>,
                    cxx14::typelist<cxx14::integral_constant<std::size_t, 2> > > >
    TL3S;
typedef cxx14::make_index_sequence<3>::type Seq3;
typedef cxx14::integer_sequence<int, TL3I> IntSeq3;
typedef cxx14::index_sequence<TL3S> IdxSeq3;

} // namespace

// #1 pair<T1,T2>（first_type/second_type/first/second）
TEST(ApiConformanceUtility, PairType)
{
  // CONFORMANCE-ROW: utility:1
  CXX14_CONFORMANCE_TYPE(PairIS);
  CXX14_CONFORMANCE_SAME(PairIS::first_type, int);
  CXX14_CONFORMANCE_SAME(PairIS::second_type, std::string);
  PairIS p(1, std::string("a"));
  p.first = 2;
  p.second = std::string("b");
  EXPECT_EQ(2, p.first);
  EXPECT_EQ(std::string("b"), p.second);
}

// #2 pair() 默认构造
TEST(ApiConformanceUtility, PairDefaultCtor)
{
  // CONFORMANCE-ROW: utility:2
  CXX14_CONFORMANCE_TYPE(PairII);
  PairII p;
  EXPECT_EQ(0, p.first);
  EXPECT_EQ(0, p.second);
}

// #3 pair(param(T1), param(T2)) 二参构造（引用元素折叠为 A&）
TEST(ApiConformanceUtility, PairTwoArgCtor)
{
  // CONFORMANCE-ROW: utility:3
  CXX14_CONFORMANCE_CTOR(PairII, (1, 2));
  PairII p(1, 2);
  EXPECT_EQ(3, p.first + p.second);
  int x = 5;
  CXX14_CONFORMANCE_CTOR(PairRefInt, (x, 2));
  PairRefInt pr(x, 6);
  pr.first = 7; // 引用元素写穿原对象
  EXPECT_EQ(7, x);
}

// #4 pair(const pair&) 拷贝构造
TEST(ApiConformanceUtility, PairCopyCtor)
{
  // CONFORMANCE-ROW: utility:4
  PairIS src(1, std::string("a"));
  CXX14_CONFORMANCE_CTOR(PairIS, (src));
  PairIS copied(src);
  EXPECT_EQ(1, copied.first);
  EXPECT_EQ(std::string("a"), copied.second);
}

// #5 隐式转换构造
TEST(ApiConformanceUtility, PairImplicitConvertCtor)
{
  // CONFORMANCE-ROW: utility:5
  CXX14_CONFORMANCE_IMPLICIT(PairLL, PairII(1, 2));
  PairLL p = PairII(1, 2);
  EXPECT_EQ(1L, p.first);
  EXPECT_EQ(2L, p.second);
}

// #6 explicit 转换构造（可构造但不可隐式转换）
TEST(ApiConformanceUtility, PairExplicitConvertCtor)
{
  // CONFORMANCE-ROW: utility:6
  CXX14_CONFORMANCE_CTOR(PairExp, (PairII(3, 4)));
  PairExp p(PairII(3, 4));
  EXPECT_EQ(3, p.first.v);
  EXPECT_EQ(4, p.second);
}

// #7 pair& operator=(const pair&)
TEST(ApiConformanceUtility, PairCopyAssign)
{
  // CONFORMANCE-ROW: utility:7
  CXX14_CONFORMANCE_MEMBER(PairIS, PairIS&, operator=, (const PairIS&));
  PairIS a(1, std::string("a"));
  PairIS b(2, std::string("b"));
  PairIS& r = (b = a);
  EXPECT_EQ(&r, &b);
  EXPECT_EQ(1, b.first);
  int x = 0;
  int y = 2;
  PairRefInt rx(x, 1);
  PairRefInt ry(y, 2);
  rx = ry; // 引用元素写穿所指对象
  EXPECT_EQ(2, x);
}

// #8 template pair& operator=(const pair<U1,U2>&)
TEST(ApiConformanceUtility, PairConvertAssign)
{
  // CONFORMANCE-ROW: utility:8
  // 旧编译器（gcc4.4/clang3.4）无法对受 enable_if 约束的成员函数模板取址；
  // 用「显式模板实参的 operator= 调用」锁定模板存在性 + 返回类型 + 实参形态
  // （gcc4.4/clang3.4 均支持该调用写法，实测通过）。
  typedef cxx14::pair<long, long> PairLL;
  CXX14_CONFORMANCE_TYPE(PairLL);
  PairLL p(0, 0);
  cxx14::pair<int, int> src(9, 10);
  PairLL& r = p.operator=<int, int>(src);
  EXPECT_EQ(&r, &p);
  EXPECT_EQ(9, p.first);
  EXPECT_EQ(10, p.second);
}

// #9 pair(const tag<U1>&, const tag<U2>&) tag 转发构造
TEST(ApiConformanceUtility, PairTagTagCtor)
{
  // CONFORMANCE-ROW: utility:9
  MoveOnly a(1);
  MoveOnly b(2);
  CXX14_CONFORMANCE_CTOR(PairMv, (cxx14::move(a), cxx14::move(b)));
  PairMv p(cxx14::move(a), cxx14::move(b));
  EXPECT_EQ(1, p.first.value);
  EXPECT_EQ(2, p.second.value);
  EXPECT_TRUE(a.moved_from);
  EXPECT_TRUE(b.moved_from);
}

// #10 pair(const tag<U1>&, param(T2))
TEST(ApiConformanceUtility, PairTagValueCtor)
{
  // CONFORMANCE-ROW: utility:10
  MoveOnly a(3);
  int b = 4;
  CXX14_CONFORMANCE_CTOR(PairMI, (cxx14::move(a), b));
  PairMI p(cxx14::move(a), b);
  EXPECT_EQ(3, p.first.value);
  EXPECT_EQ(4, p.second);
  EXPECT_TRUE(a.moved_from);
}

// #11 pair(param(T1), const tag<U2>&)
TEST(ApiConformanceUtility, PairValueTagCtor)
{
  // CONFORMANCE-ROW: utility:11
  int a = 5;
  MoveOnly b(6);
  CXX14_CONFORMANCE_CTOR(PairIM, (a, cxx14::move(b)));
  PairIM p(a, cxx14::move(b));
  EXPECT_EQ(5, p.first);
  EXPECT_EQ(6, p.second.value);
  EXPECT_TRUE(b.moved_from);
}

// #12 pair(const std::pair<U1,U2>&) std::pair 互操作构造
TEST(ApiConformanceUtility, PairStdPairInteropCtor)
{
  // CONFORMANCE-ROW: utility:12
  std::pair<int, std::string> sp = std::make_pair(1, std::string("s"));
  CXX14_CONFORMANCE_CTOR(PairIS, (std::make_pair(1, std::string("s"))));
  PairIS p(sp);
  EXPECT_EQ(1, p.first);
  EXPECT_EQ(std::string("s"), p.second);
}

// #13 void pair::swap(pair&)
TEST(ApiConformanceUtility, PairMemberSwap)
{
  // CONFORMANCE-ROW: utility:13
  CXX14_CONFORMANCE_MEMBER(PairIS, void, swap, (PairIS&));
  PairIS a(1, std::string("a"));
  PairIS b(2, std::string("b"));
  a.swap(b);
  EXPECT_EQ(2, a.first);
  EXPECT_EQ(1, b.first);
}

// #14 cxx14::swap(pair&, pair&) 非成员
TEST(ApiConformanceUtility, PairFreeSwap)
{
  // CONFORMANCE-ROW: utility:14
  CXX14_CONFORMANCE_FUNC_T(void, cxx14::swap, <PairIS>, (PairIS&, PairIS&));
  PairIS a(1, std::string("a"));
  PairIS b(2, std::string("b"));
  cxx14::swap(a, b);
  EXPECT_EQ(2, a.first);
  EXPECT_EQ(1, b.first);
}

// #15 tuple_size<pair>::value == 2
TEST(ApiConformanceUtility, PairTupleSize)
{
  // CONFORMANCE-ROW: utility:15
  CXX14_CONFORMANCE_TYPE(cxx14::tuple_size<PairIS>);
  EXPECT_EQ(2u, (unsigned)cxx14::tuple_size<PairIS>::value);
}

// #16 tuple_element<0/1, pair>::type
TEST(ApiConformanceUtility, PairTupleElement)
{
  // CONFORMANCE-ROW: utility:16
  typedef cxx14::tuple_element<0, PairIS>::type TE0;
  typedef cxx14::tuple_element<1, PairIS>::type TE1;
  CXX14_CONFORMANCE_SAME(TE0, int);
  CXX14_CONFORMANCE_SAME(TE1, std::string);
  EXPECT_EQ(sizeof(int), sizeof(TE0));
}

// #17 get<I>(pair&)
TEST(ApiConformanceUtility, PairGetMutable)
{
  // CONFORMANCE-ROW: utility:17
  CXX14_CONFORMANCE_FUNC(int&, cxx14::get<0>, (PairIS&));
  CXX14_CONFORMANCE_FUNC(std::string&, cxx14::get<1>, (PairIS&));
  PairIS p(1, std::string("a"));
  cxx14::get<0>(p) = 2;
  cxx14::get<1>(p) = std::string("b");
  EXPECT_EQ(2, p.first);
  EXPECT_EQ(std::string("b"), p.second);
}

// #18 get<I>(const pair&)
TEST(ApiConformanceUtility, PairGetConst)
{
  // CONFORMANCE-ROW: utility:18
  CXX14_CONFORMANCE_FUNC(const int&, cxx14::get<0>, (const PairIS&));
  CXX14_CONFORMANCE_FUNC(const std::string&, cxx14::get<1>, (const PairIS&));
  const PairIS p(3, std::string("c"));
  const int& f = cxx14::get<0>(p);
  EXPECT_EQ(3, f);
  const std::string& s = cxx14::get<1>(p);
  EXPECT_EQ(std::string("c"), s);
}

// #19 get<I>(const tag<pair>&) → tag<元素>
TEST(ApiConformanceUtility, PairGetTag)
{
  // CONFORMANCE-ROW: utility:19
  CXX14_CONFORMANCE_FUNC(cxx14::tag<int>, cxx14::get<0>,
                         (const cxx14::tag<PairIS>&));
  CXX14_CONFORMANCE_FUNC(cxx14::tag<std::string>, cxx14::get<1>,
                         (const cxx14::tag<PairIS>&));
  PairIS p(4, std::string("d"));
  cxx14::tag<PairIS> tp(p);
  cxx14::tag<int> t0 = cxx14::get<0>(tp);
  cxx14::tag<std::string> t1 = cxx14::get<1>(tp);
  t0.get() = 5;  // 写穿原元素
  EXPECT_EQ(5, p.first);
  EXPECT_EQ(std::string("d"), t1.get());
}

// #20 pair 比较（==/!=/</>/<=/>=）
TEST(ApiConformanceUtility, PairComparisons)
{
  // CONFORMANCE-ROW: utility:20
  CXX14_CONFORMANCE_FUNC(bool, cxx14::operator==, (const PairIS&, const PairIS&));
  CXX14_CONFORMANCE_FUNC(bool, cxx14::operator!=, (const PairIS&, const PairIS&));
  CXX14_CONFORMANCE_FUNC(bool, cxx14::operator<, (const PairIS&, const PairIS&));
  CXX14_CONFORMANCE_FUNC(bool, cxx14::operator>, (const PairIS&, const PairIS&));
  CXX14_CONFORMANCE_FUNC(bool, cxx14::operator<=, (const PairIS&, const PairIS&));
  CXX14_CONFORMANCE_FUNC(bool, cxx14::operator>=, (const PairIS&, const PairIS&));
  PairIS a(1, std::string("a"));
  PairIS a2(1, std::string("a"));
  PairIS b(2, std::string("b"));
  EXPECT_TRUE(a == a2);
  EXPECT_TRUE(a != b);
  EXPECT_TRUE(a < b);
  EXPECT_TRUE(b > a);
  EXPECT_TRUE(a <= b);
  EXPECT_TRUE(b >= a);
}

// #21 cxx14::make_pair
TEST(ApiConformanceUtility, MakePair)
{
  // CONFORMANCE-ROW: utility:21
  typedef cxx14::pair<int, int> (*(cxx14_probe_make_pair_t))(int, int);
  cxx14_probe_make_pair_t f =
      static_cast<cxx14_probe_make_pair_t>(&cxx14::make_pair);
  (void)f;
  CXX14_CONFORMANCE_TYPE(PairII);
  PairII p = cxx14::make_pair(1, 2);
  EXPECT_EQ(1, p.first);
  EXPECT_EQ(2, p.second);
  typedef cxx14::pair<const char*, int> PairC;
  PairC pc = cxx14::make_pair("ab", 3); // 数组 decay 到指针
  EXPECT_EQ(3, pc.second);
}

// #22 piecewise_construct_t / piecewise_construct
TEST(ApiConformanceUtility, PiecewiseConstructType)
{
  // CONFORMANCE-ROW: utility:22
  CXX14_CONFORMANCE_TYPE(cxx14::piecewise_construct_t);
  cxx14::piecewise_construct_t pc2; // 默认构造（explicit 默认构造可写）
  (void)pc2;
  const cxx14::piecewise_construct_t& pc = cxx14::piecewise_construct;
  EXPECT_EQ(sizeof(cxx14::piecewise_construct_t), sizeof(pc));
}

// #23 pair piecewise 构造（C 类，不提供）——负向用例固定。

// #24 cxx14::exchange(T&, const T&)
TEST(ApiConformanceUtility, ExchangeCopy)
{
  // CONFORMANCE-ROW: utility:24
  CXX14_CONFORMANCE_FUNC_T(PairIS, cxx14::exchange, <PairIS>,
                           (PairIS&, const PairIS&));
  PairIS obj(1, std::string("a"));
  PairIS nv(2, std::string("b"));
  PairIS old = cxx14::exchange(obj, nv);
  EXPECT_EQ(1, old.first);
  EXPECT_EQ(2, obj.first);
}

// #25 cxx14::exchange(T&, const tag<T>&)（含 pair 支持）
TEST(ApiConformanceUtility, ExchangeTag)
{
  // CONFORMANCE-ROW: utility:25
  CXX14_CONFORMANCE_FUNC_T(cxx14::rvalue<PairMI>, cxx14::exchange, <PairMI>,
                           (PairMI&, const cxx14::tag<PairMI>&));
  MoveOnly m1(1);
  MoveOnly m2(3);
  PairMI obj(cxx14::move(m1), 10);
  PairMI nv(cxx14::move(m2), 30);
  cxx14::rvalue<PairMI> old = cxx14::exchange(obj, cxx14::move(nv));
  EXPECT_EQ(1, old.get().first.value); // move-only 元素经载体交付
  EXPECT_EQ(3, obj.first.value);
}

// #26 cxx14::move(T&) 族
TEST(ApiConformanceUtility, MoveFamilyReachable)
{
  // CONFORMANCE-ROW: utility:26
  CXX14_CONFORMANCE_FUNC_T(int, cxx14::move, <int>, (int&));
  int a = 2;
  int b = cxx14::move(a);
  EXPECT_EQ(2, b);
  PairIS p(1, std::string("a"));
  cxx14::tag<PairIS> t = cxx14::move(p);
  EXPECT_EQ(&p, &t.get());
}

// #27 cxx14::move_if_noexcept(T&)
TEST(ApiConformanceUtility, MoveIfNoexceptReachable)
{
  // CONFORMANCE-ROW: utility:27
  CXX14_CONFORMANCE_FUNC_T(const int&, cxx14::move_if_noexcept, <int>,
                           (int&));
  int p = 1;
  const int& r = cxx14::move_if_noexcept(p); // 无 tag 入口 → 拷贝回退
  EXPECT_EQ(&p, &r);
}

// #28 cxx14::forward<T>(...)
TEST(ApiConformanceUtility, ForwardReachable)
{
  // CONFORMANCE-ROW: utility:28
  CXX14_CONFORMANCE_FUNC_T(const PairIS&, cxx14::forward, <PairIS>,
                           (const PairIS&));
  PairIS p(1, std::string("a"));
  const PairIS& r = cxx14::forward(p);
  EXPECT_EQ(&p, &r);
}

// #29 cxx14::declval<T>()
TEST(ApiConformanceUtility, Declval)
{
  // CONFORMANCE-ROW: utility:29
  // declval 只声明不定义（标准如此）：取地址会 odr-use → -O0 链接失败，
  // 故用未求值 sizeof 锁存在性/返回类型宽度（返回 T& 由 sizeof 语义锁定，
  // void 形态不可 sizeof，由 type_traits 测试的返回类型探针覆盖）。
  CXX14_CONFORMANCE_TYPE(int);
  EXPECT_EQ(sizeof(int), sizeof(cxx14::declval<int>()));
  EXPECT_EQ(sizeof(int), sizeof(cxx14::declval<int&>())); // 引用类型剥引用再加 &
}

// #30 cxx14::swap(T&,T&)（类/联合）
TEST(ApiConformanceUtility, SwapClassReachable)
{
  // CONFORMANCE-ROW: utility:30
  CXX14_CONFORMANCE_FUNC_T(void, cxx14::swap, <PairIS>, (PairIS&, PairIS&));
  PairIS a(1, std::string("a"));
  PairIS b(2, std::string("b"));
  cxx14::swap(a, b);
  EXPECT_EQ(2, a.first);
}

// #31 cxx14::swap(T(&)[N], T(&)[N])
TEST(ApiConformanceUtility, SwapArrayReachable)
{
  // CONFORMANCE-ROW: utility:31
  typedef void (*cxx14_probe_swap_arr_t)(int (&)[3], int (&)[3]);
  cxx14_probe_swap_arr_t f =
      static_cast<cxx14_probe_swap_arr_t>(&cxx14::swap<int, 3>);
  (void)f;
  CXX14_CONFORMANCE_TYPE(int[3]);
  int a[3] = {1, 2, 3};
  int b[3] = {4, 5, 6};
  cxx14::swap(a, b);
  EXPECT_EQ(4, a[0]);
  EXPECT_EQ(1, b[0]);
}

// #32 integer_sequence<T, TL>
TEST(ApiConformanceUtility, IntegerSequence)
{
  // CONFORMANCE-ROW: utility:32
  CXX14_CONFORMANCE_TYPE(IntSeq3);
  CXX14_CONFORMANCE_SAME(IntSeq3::value_type, int);
  EXPECT_EQ(3u, (unsigned)IntSeq3::size);
}

// #33 make_integer_sequence<T, N>
TEST(ApiConformanceUtility, MakeIntegerSequence)
{
  // CONFORMANCE-ROW: utility:33
  typedef cxx14::make_integer_sequence<int, 3> MIS3;
  CXX14_CONFORMANCE_TYPE(MIS3);
  typedef cxx14::make_integer_sequence<int, 3>::type SeqT;
  typedef cxx14::make_integer_sequence<int, 3>::__type SeqT2;
  CXX14_CONFORMANCE_SAME(SeqT, SeqT2);
  EXPECT_EQ(std::size_t(3), (std::size_t)cxx14::tuple_size<SeqT>::value);
}

// #34 index_sequence<TL>
TEST(ApiConformanceUtility, IndexSequence)
{
  // CONFORMANCE-ROW: utility:34
  CXX14_CONFORMANCE_TYPE(IdxSeq3);
  CXX14_CONFORMANCE_SAME(IdxSeq3::value_type, std::size_t);
  EXPECT_EQ(std::size_t(3), (std::size_t)IdxSeq3::size);
}

// #35 make_index_sequence<N>
TEST(ApiConformanceUtility, MakeIndexSequence)
{
  // CONFORMANCE-ROW: utility:35
  CXX14_CONFORMANCE_TYPE(cxx14::make_index_sequence<3>);
  typedef cxx14::make_index_sequence<3>::type SeqT;
  typedef cxx14::make_index_sequence<3>::__type SeqT2;
  CXX14_CONFORMANCE_SAME(SeqT, SeqT2);
  EXPECT_EQ(std::size_t(3), (std::size_t)cxx14::tuple_size<SeqT>::value);
  EXPECT_EQ(std::size_t(0), ((std::size_t)cxx14::seq_at<SeqT, 0>::value));
  EXPECT_EQ(std::size_t(2), ((std::size_t)cxx14::seq_at<SeqT, 2>::value));
}

// #36 index_sequence_for<TL>
TEST(ApiConformanceUtility, IndexSequenceFor)
{
  // CONFORMANCE-ROW: utility:36
  CXX14_CONFORMANCE_TYPE(cxx14::index_sequence_for<TL3I>);
  typedef cxx14::index_sequence_for<TL3I>::type SeqT;
  typedef cxx14::index_sequence_for<TL3I>::__type SeqT2;
  CXX14_CONFORMANCE_SAME(SeqT, SeqT2);
  EXPECT_EQ(std::size_t(3), (std::size_t)cxx14::tuple_size<SeqT>::value);
}

// #37 seq_at<TL, I>::value
TEST(ApiConformanceUtility, SeqAt)
{
  // CONFORMANCE-ROW: utility:37
  typedef cxx14::seq_at<TL3I, 0> SA0;
  CXX14_CONFORMANCE_TYPE(SA0);
  EXPECT_EQ(7, ((int)cxx14::seq_at<TL3I, 0>::value));
  EXPECT_EQ(8, ((int)cxx14::seq_at<TL3I, 1>::value));
  EXPECT_EQ(9, ((int)cxx14::seq_at<TL3I, 2>::value));
}

// #38 tuple_size/tuple_element for 序列编码
TEST(ApiConformanceUtility, SequenceTupleInterface)
{
  // CONFORMANCE-ROW: utility:38
  CXX14_CONFORMANCE_TYPE(cxx14::tuple_size<Seq3>);
  typedef cxx14::tuple_element<1, Seq3>::type E1;
  CXX14_CONFORMANCE_SAME(E1::value_type, std::size_t);
  EXPECT_EQ(std::size_t(1), (std::size_t)E1::value);
}

// #39 make_index_sequence<N> 大 N 可编译性
TEST(ApiConformanceUtility, LargeIndexSequence)
{
  // CONFORMANCE-ROW: utility:39
  CXX14_CONFORMANCE_TYPE(cxx14::make_index_sequence<16384>);
  typedef cxx14::make_index_sequence<16384>::type SeqBig;
  EXPECT_EQ(std::size_t(16384), (std::size_t)cxx14::tuple_size<SeqBig>::value);
}

// #40 rel_ops（D 类，不提供）——负向用例固定。
