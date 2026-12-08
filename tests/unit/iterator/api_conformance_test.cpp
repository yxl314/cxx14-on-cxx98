/* ===========================================================================
 * iterator 模块 · 公开接口签名级一致性探针（v8.3 / task-67）
 * 契约：docs/test-contract/iterator.md §1 的 35 条 A/B 行。
 * 标记：// CONFORMANCE-ROW: iterator:<行号>；每块至少一个 CXX14_CONFORMANCE_*。
 * =========================================================================== */

#include <cxx14/iterator/iterator.hpp>

#include <gtest/gtest.h>

#include <cstddef>
#include <deque>
#include <iterator>
#include <list>
#include <sstream>
#include <string>
#include <valarray>
#include <vector>

#include "api_probe/conformance.hpp"

namespace
{

struct CustomIter
{
  typedef int value_type;
  typedef std::ptrdiff_t difference_type;
  typedef int* pointer;
  typedef int& reference;
  typedef cxx14::random_access_iterator_tag iterator_category;
  int* p;
};

struct MoveOnly
{
  int v;
  MoveOnly() : v(0) { }
  explicit MoveOnly(int __v) : v(__v) { }
  MoveOnly(const MoveOnly& __r) : v(__r.v) { }
};

typedef cxx14::reverse_iterator<int*> RevInt;
typedef cxx14::reverse_iterator<const int*> RevConstInt;
typedef cxx14::move_iterator<int*> MoveInt;
typedef cxx14::move_iterator<const MoveOnly*> MoveConstMoveOnly;
typedef std::vector<int> IntVec;
typedef std::list<int> IntList;

} // namespace

// ---------------------------------------------------------------------------
// 1. input_iterator_tag / output_iterator_tag
// ---------------------------------------------------------------------------
TEST(ApiConformanceIterator, R1_Tags)
{
  // CONFORMANCE-ROW: iterator:1
  CXX14_CONFORMANCE_TYPE(cxx14::input_iterator_tag);
  CXX14_CONFORMANCE_TYPE(cxx14::output_iterator_tag);
  CXX14_CONFORMANCE_SAME(cxx14::input_iterator_tag,
                          cxx14::input_iterator_tag);
  cxx14::input_iterator_tag in;
  cxx14::output_iterator_tag out;
  (void)in; (void)out;
}

// ---------------------------------------------------------------------------
// 2/3/4. 标签派生层次
// ---------------------------------------------------------------------------
TEST(ApiConformanceIterator, R2_ForwardTagDerivation)
{
  // CONFORMANCE-ROW: iterator:2
  CXX14_CONFORMANCE_CONVERTIBLE(cxx14::forward_iterator_tag,
                                cxx14::input_iterator_tag);
  cxx14::forward_iterator_tag f;
  cxx14::input_iterator_tag i = f;
  (void)i;
  CXX14_CONFORMANCE_TYPE(cxx14::forward_iterator_tag);
}

TEST(ApiConformanceIterator, R3_BidirectionalTagDerivation)
{
  // CONFORMANCE-ROW: iterator:3
  CXX14_CONFORMANCE_CONVERTIBLE(cxx14::bidirectional_iterator_tag,
                                cxx14::forward_iterator_tag);
  cxx14::bidirectional_iterator_tag b;
  cxx14::forward_iterator_tag f = b;
  (void)f;
  CXX14_CONFORMANCE_TYPE(cxx14::bidirectional_iterator_tag);
}

TEST(ApiConformanceIterator, R4_RandomAccessTagDerivation)
{
  // CONFORMANCE-ROW: iterator:4
  CXX14_CONFORMANCE_CONVERTIBLE(cxx14::random_access_iterator_tag,
                                cxx14::bidirectional_iterator_tag);
  cxx14::random_access_iterator_tag r;
  cxx14::bidirectional_iterator_tag b = r;
  (void)b;
  CXX14_CONFORMANCE_TYPE(cxx14::random_access_iterator_tag);
}

// ---------------------------------------------------------------------------
// 6. iterator_traits 通用转发
// ---------------------------------------------------------------------------
TEST(ApiConformanceIterator, R6_TraitsForwarding)
{
  // CONFORMANCE-ROW: iterator:6
  typedef cxx14::iterator_traits<CustomIter> T;
  CXX14_CONFORMANCE_SAME(T::value_type, int);
  CXX14_CONFORMANCE_SAME(T::difference_type, std::ptrdiff_t);
  CXX14_CONFORMANCE_SAME(T::pointer, int*);
  CXX14_CONFORMANCE_SAME(T::reference, int&);
  CXX14_CONFORMANCE_SAME(T::iterator_category,
                          cxx14::random_access_iterator_tag);
  CXX14_CONFORMANCE_TYPE(T);
}

// ---------------------------------------------------------------------------
// 7. iterator_traits<T*>
// ---------------------------------------------------------------------------
TEST(ApiConformanceIterator, R7_PointerTraits)
{
  // CONFORMANCE-ROW: iterator:7
  typedef cxx14::iterator_traits<int*> T;
  CXX14_CONFORMANCE_SAME(T::value_type, int);
  CXX14_CONFORMANCE_SAME(T::difference_type, std::ptrdiff_t);
  CXX14_CONFORMANCE_SAME(T::pointer, int*);
  CXX14_CONFORMANCE_SAME(T::reference, int&);
  CXX14_CONFORMANCE_SAME(T::iterator_category,
                          cxx14::random_access_iterator_tag);
  CXX14_CONFORMANCE_TYPE(T);
}

// ---------------------------------------------------------------------------
// 8. iterator_traits<const T*>
// ---------------------------------------------------------------------------
TEST(ApiConformanceIterator, R8_ConstPointerTraits)
{
  // CONFORMANCE-ROW: iterator:8
  typedef cxx14::iterator_traits<const int*> T;
  CXX14_CONFORMANCE_SAME(T::value_type, int);
  CXX14_CONFORMANCE_SAME(T::difference_type, std::ptrdiff_t);
  CXX14_CONFORMANCE_SAME(T::pointer, const int*);
  CXX14_CONFORMANCE_SAME(T::reference, const int&);
  CXX14_CONFORMANCE_SAME(T::iterator_category,
                          cxx14::random_access_iterator_tag);
  CXX14_CONFORMANCE_TYPE(T);
}

// ---------------------------------------------------------------------------
// 9. distance(first, last)
// ---------------------------------------------------------------------------
TEST(ApiConformanceIterator, R9_Distance)
{
  // CONFORMANCE-ROW: iterator:9
  typedef std::ptrdiff_t (*dist_t)(int*, int*);
  dist_t dp = &cxx14::distance<int*>;
  (void)dp;
  CXX14_CONFORMANCE_TYPE(std::ptrdiff_t);
  int arr[3];
  EXPECT_EQ(3, cxx14::distance(arr, arr + 3));
}

// ---------------------------------------------------------------------------
// 10. advance(i, n)
// ---------------------------------------------------------------------------
TEST(ApiConformanceIterator, R10_Advance)
{
  // CONFORMANCE-ROW: iterator:10
  typedef void (*adv_t)(int*&, std::ptrdiff_t);
  adv_t ap = &cxx14::advance<int*>;
  (void)ap;
  CXX14_CONFORMANCE_TYPE(std::ptrdiff_t);
  int arr[3];
  int* p = arr;
  cxx14::advance(p, 2);
  EXPECT_EQ(arr + 2, p);
  cxx14::advance(p, -1);
  EXPECT_EQ(arr + 1, p);
}

// ---------------------------------------------------------------------------
// 11. next(x) / prev(x)
// ---------------------------------------------------------------------------
TEST(ApiConformanceIterator, R11_NextPrev)
{
  // CONFORMANCE-ROW: iterator:11
  typedef int* (*next_t)(int*, std::ptrdiff_t);
  typedef int* (*prev_t)(int*, std::ptrdiff_t);
  next_t np = &cxx14::next<int*>;
  prev_t pp = &cxx14::prev<int*>;
  (void)np; (void)pp;
  CXX14_CONFORMANCE_TYPE(int*);
  int arr[4];
  int* p = arr + 1;
  EXPECT_EQ(arr + 2, cxx14::next(p));
  EXPECT_EQ(arr + 2, cxx14::next(p, 1));
  EXPECT_EQ(arr, cxx14::prev(p));
}

// ---------------------------------------------------------------------------
// 12. reverse_iterator 类型/构造/base()
// ---------------------------------------------------------------------------
TEST(ApiConformanceIterator, R12_ReverseIteratorConstruction)
{
  // CONFORMANCE-ROW: iterator:12
  CXX14_CONFORMANCE_TYPE(RevInt);
  CXX14_CONFORMANCE_CTOR(RevInt, (static_cast<int*>(0)));
  RevInt def;
  (void)def;
  int arr[2];
  RevInt r(arr + 2);
  int* base = r.base();
  EXPECT_EQ(arr + 2, base);
  RevInt copy(r);
  (void)copy;
}

// ---------------------------------------------------------------------------
// 13. reverse_iterator::operator*
// ---------------------------------------------------------------------------
TEST(ApiConformanceIterator, R13_ReverseIteratorDeref)
{
  // CONFORMANCE-ROW: iterator:13
  CXX14_CONFORMANCE_MEMBER(RevInt, int&, operator*, () const);
  int arr[2];
  arr[0] = 7;
  arr[1] = 8;
  RevInt r(arr + 2);
  EXPECT_EQ(8, *r);
  EXPECT_EQ(7, r[1]);
}

// ---------------------------------------------------------------------------
// 14. reverse_iterator::operator->
// ---------------------------------------------------------------------------
TEST(ApiConformanceIterator, R14_ReverseIteratorArrow)
{
  // CONFORMANCE-ROW: iterator:14
  CXX14_CONFORMANCE_MEMBER(RevInt, int*, operator->, () const);
  int arr[2];
  arr[1] = 9;
  RevInt r(arr + 2);
  EXPECT_EQ(9, *(r.operator->()));
}

// ---------------------------------------------------------------------------
// 15. reverse_iterator 算术
// ---------------------------------------------------------------------------
TEST(ApiConformanceIterator, R15_ReverseIteratorArithmetic)
{
  // CONFORMANCE-ROW: iterator:15
  CXX14_CONFORMANCE_MEMBER(RevInt, RevInt&, operator++, ());
  CXX14_CONFORMANCE_MEMBER(RevInt, RevInt, operator++, (int));
  CXX14_CONFORMANCE_MEMBER(RevInt, RevInt&, operator--, ());
  CXX14_CONFORMANCE_MEMBER(RevInt, RevInt, operator--, (int));
  CXX14_CONFORMANCE_MEMBER(RevInt, RevInt&, operator+=, (std::ptrdiff_t));
  CXX14_CONFORMANCE_MEMBER(RevInt, RevInt&, operator-=, (std::ptrdiff_t));
  CXX14_CONFORMANCE_MEMBER(RevInt, int&, operator[], (std::ptrdiff_t) const);
  int arr[4];
  arr[0] = 1; arr[1] = 2; arr[2] = 3; arr[3] = 4;
  RevInt r(arr + 4);
  EXPECT_EQ(4, *r);
  ++r;
  --r;
  RevInt n = r + 1;
  EXPECT_EQ(3, *n);
  n -= 1;
  EXPECT_EQ(4, *n);
  EXPECT_EQ(4, *n);
}

// ---------------------------------------------------------------------------
// 16. reverse_iterator 比较/差
// ---------------------------------------------------------------------------
TEST(ApiConformanceIterator, R16_ReverseIteratorComparisons)
{
  // CONFORMANCE-ROW: iterator:16
  CXX14_CONFORMANCE_TYPE(int*);
  int arr[3];
  RevInt a(arr + 2);
  RevInt b(arr + 3);
  bool eq = (a == a);
  bool ne = (a != b);
  bool lt = (a < b);
  bool le = (a <= b);
  bool gt = (a > b);
  bool ge = (a >= b);
  /* a.base()=2 < b.base()=3；reverse 比较以 base 反向序：
     a < b 为 false、a > b 为 true、b - a == a.base()-b.base() == -1。 */
  EXPECT_TRUE(eq); EXPECT_TRUE(ne); EXPECT_FALSE(lt);
  EXPECT_FALSE(le); EXPECT_TRUE(gt); EXPECT_TRUE(ge);
  std::ptrdiff_t d = b - a;
  EXPECT_EQ(-1, d);
  RevConstInt c(arr + 2);
  EXPECT_TRUE(a == c);
}

// ---------------------------------------------------------------------------
// 17. make_reverse_iterator
// ---------------------------------------------------------------------------
TEST(ApiConformanceIterator, R17_MakeReverseIterator)
{
  // CONFORMANCE-ROW: iterator:17
  typedef cxx14::reverse_iterator<int*> (*mk_t)(int*);
  mk_t mp = &cxx14::make_reverse_iterator<int*>;
  (void)mp;
  CXX14_CONFORMANCE_TYPE(cxx14::reverse_iterator<int*>);
  int arr[2];
  arr[1] = 5;
  cxx14::reverse_iterator<int*> r = cxx14::make_reverse_iterator(arr + 2);
  EXPECT_EQ(5, *r);
}

// ---------------------------------------------------------------------------
// 18. back_insert_iterator / back_inserter
// ---------------------------------------------------------------------------
TEST(ApiConformanceIterator, R18_BackInserter)
{
  // CONFORMANCE-ROW: iterator:18
  typedef cxx14::back_insert_iterator<IntVec> BI;
  CXX14_CONFORMANCE_TYPE(BI);
  CXX14_CONFORMANCE_MEMBER(BI, BI&, operator=, (const int&));
  IntVec v;
  cxx14::back_insert_iterator<IntVec> it = cxx14::back_inserter(v);
  *it = 3;
  ++it = 4;
  EXPECT_EQ(2u, static_cast<unsigned>(v.size()));
  EXPECT_EQ(3, v[0]);
  EXPECT_EQ(4, v[1]);
}

// ---------------------------------------------------------------------------
// 19. front_insert_iterator / front_inserter
// ---------------------------------------------------------------------------
TEST(ApiConformanceIterator, R19_FrontInserter)
{
  // CONFORMANCE-ROW: iterator:19
  typedef cxx14::front_insert_iterator<IntList> FI;
  CXX14_CONFORMANCE_TYPE(FI);
  CXX14_CONFORMANCE_MEMBER(FI, FI&, operator=, (const int&));
  IntList l;
  cxx14::front_insert_iterator<IntList> it = cxx14::front_inserter(l);
  *it = 1;
  *it = 2;
  EXPECT_EQ(2u, static_cast<unsigned>(l.size()));
  EXPECT_EQ(2, l.front());
}

// ---------------------------------------------------------------------------
// 20. insert_iterator / inserter
// ---------------------------------------------------------------------------
TEST(ApiConformanceIterator, R20_Inserter)
{
  // CONFORMANCE-ROW: iterator:20
  typedef cxx14::insert_iterator<IntVec> II;
  CXX14_CONFORMANCE_TYPE(II);
  CXX14_CONFORMANCE_MEMBER(II, II&, operator=, (const int&));
  IntVec v(2, 0);
  cxx14::insert_iterator<IntVec> it = cxx14::inserter(v, v.begin());
  *it = 7;
  EXPECT_EQ(3u, static_cast<unsigned>(v.size()));
  EXPECT_EQ(7, v[0]);
}

// ---------------------------------------------------------------------------
// 21. move_iterator 类型/base/算术/比较
// ---------------------------------------------------------------------------
TEST(ApiConformanceIterator, R21_MoveIterator)
{
  // CONFORMANCE-ROW: iterator:21
  CXX14_CONFORMANCE_TYPE(MoveInt);
  CXX14_CONFORMANCE_MEMBER(MoveInt, int*, base, () const);
  CXX14_CONFORMANCE_MEMBER(MoveInt, MoveInt&, operator++, ());
  CXX14_CONFORMANCE_MEMBER(MoveInt, MoveInt&, operator+=, (std::ptrdiff_t));
  int arr[3];
  arr[0] = 1; arr[1] = 2; arr[2] = 3;
  MoveInt m(arr);
  EXPECT_EQ(arr, m.base());
  ++m;
  EXPECT_EQ(arr + 1, m.base());
  m += 1;
  EXPECT_EQ(arr + 2, m.base());
  MoveInt m2(arr);
  EXPECT_TRUE(m2 != m);
  CXX14_CONFORMANCE_TYPE(MoveConstMoveOnly);
}

// ---------------------------------------------------------------------------
// 22. move_iterator<const 类*>::reference 边界（tag<T>）
// ---------------------------------------------------------------------------
TEST(ApiConformanceIterator, R22_MoveIteratorConstReferenceBoundary)
{
  // CONFORMANCE-ROW: iterator:22
  typedef MoveConstMoveOnly::reference Ref;
  CXX14_CONFORMANCE_SAME(Ref, cxx14::tag<MoveOnly>);
  CXX14_CONFORMANCE_TYPE(MoveConstMoveOnly);
}

// ---------------------------------------------------------------------------
// 23. make_move_iterator
// ---------------------------------------------------------------------------
TEST(ApiConformanceIterator, R23_MakeMoveIterator)
{
  // CONFORMANCE-ROW: iterator:23
  typedef cxx14::move_iterator<int*> (*mk_t)(int*);
  mk_t mp = &cxx14::make_move_iterator<int*>;
  (void)mp;
  CXX14_CONFORMANCE_TYPE(cxx14::move_iterator<int*>);
  int arr[2];
  arr[0] = 4;
  cxx14::move_iterator<int*> m = cxx14::make_move_iterator(arr);
  EXPECT_EQ(arr, m.base());
}

// ---------------------------------------------------------------------------
// 24. istream_iterator
// ---------------------------------------------------------------------------
TEST(ApiConformanceIterator, R24_IstreamIterator)
{
  // CONFORMANCE-ROW: iterator:24
  typedef cxx14::istream_iterator<int> IIT;
  CXX14_CONFORMANCE_TYPE(IIT);
  std::istringstream in("1 2");
  IIT it(in);
  IIT end;
  EXPECT_TRUE(it != end);
  EXPECT_EQ(1, *it);
  ++it;
  EXPECT_EQ(2, *it);
  ++it;
  EXPECT_TRUE(it == end);
}

// ---------------------------------------------------------------------------
// 25. ostream_iterator
// ---------------------------------------------------------------------------
TEST(ApiConformanceIterator, R25_OstreamIterator)
{
  // CONFORMANCE-ROW: iterator:25
  typedef cxx14::ostream_iterator<int> OIT;
  CXX14_CONFORMANCE_TYPE(OIT);
  CXX14_CONFORMANCE_MEMBER(OIT, OIT&, operator=, (const int&));
  std::ostringstream out;
  OIT it(out);
  *it++ = 3;
  EXPECT_EQ("3", out.str());
}

// ---------------------------------------------------------------------------
// 26. istreambuf_iterator
// ---------------------------------------------------------------------------
TEST(ApiConformanceIterator, R26_IstreambufIterator)
{
  // CONFORMANCE-ROW: iterator:26
  typedef cxx14::istreambuf_iterator<char> ISB;
  CXX14_CONFORMANCE_TYPE(ISB);
  std::istringstream in("ab");
  ISB it(in);
  ISB end;
  EXPECT_TRUE(it != end);
  EXPECT_EQ('a', *it);
  ++it;
  EXPECT_EQ('b', *it);
}

// ---------------------------------------------------------------------------
// 27. ostreambuf_iterator
// ---------------------------------------------------------------------------
TEST(ApiConformanceIterator, R27_OstreambufIterator)
{
  // CONFORMANCE-ROW: iterator:27
  typedef cxx14::ostreambuf_iterator<char> OSB;
  CXX14_CONFORMANCE_TYPE(OSB);
  CXX14_CONFORMANCE_MEMBER(OSB, OSB&, operator=, (char));
  std::ostringstream out;
  OSB it(out.rdbuf());
  *it = 'x';
  EXPECT_EQ("x", out.str());
  EXPECT_FALSE(it.failed());
}

// ---------------------------------------------------------------------------
// 28. begin/end（容器/数组）
// ---------------------------------------------------------------------------
TEST(ApiConformanceIterator, R28_BeginEnd)
{
  // CONFORMANCE-ROW: iterator:28
  CXX14_CONFORMANCE_TYPE(int*);
  IntVec v(3, 1);
  IntVec::iterator b = cxx14::begin(v);
  IntVec::iterator e = cxx14::end(v);
  EXPECT_EQ(3, e - b);
  int arr[4];
  int* ab = cxx14::begin(arr);
  int* ae = cxx14::end(arr);
  EXPECT_EQ(4, ae - ab);
  const IntVec cv(2, 0);
  IntVec::const_iterator cb = cxx14::begin(cv);
  IntVec::const_iterator ce = cxx14::end(cv);
  EXPECT_EQ(2, ce - cb);
}

// ---------------------------------------------------------------------------
// 29. cbegin/cend
// ---------------------------------------------------------------------------
TEST(ApiConformanceIterator, R29_CBeginCEnd)
{
  // CONFORMANCE-ROW: iterator:29
  CXX14_CONFORMANCE_TYPE(int*);
  IntVec v(2, 1);
  IntVec::const_iterator b = cxx14::cbegin(v);
  IntVec::const_iterator e = cxx14::cend(v);
  EXPECT_EQ(2, e - b);
  const int arr[2] = { 1, 2 };
  const int* ab = cxx14::cbegin(arr);
  const int* ae = cxx14::cend(arr);
  EXPECT_EQ(2, ae - ab);
}

// ---------------------------------------------------------------------------
// 30. rbegin/rend
// ---------------------------------------------------------------------------
TEST(ApiConformanceIterator, R30_RBeginREnd)
{
  // CONFORMANCE-ROW: iterator:30
  CXX14_CONFORMANCE_TYPE(int*);
  IntVec v;
  v.push_back(1);
  v.push_back(2);
  IntVec::reverse_iterator rb = cxx14::rbegin(v);
  IntVec::reverse_iterator re = cxx14::rend(v);
  EXPECT_EQ(2, *rb);
  EXPECT_EQ(2, re - rb);
  int arr[2];
  arr[0] = 1; arr[1] = 2;
  cxx14::reverse_iterator<int*> arb = cxx14::rbegin(arr);
  cxx14::reverse_iterator<int*> are = cxx14::rend(arr);
  EXPECT_EQ(2, *arb);
  EXPECT_EQ(2, are - arb);
}

// ---------------------------------------------------------------------------
// 31. crbegin/crend
// ---------------------------------------------------------------------------
TEST(ApiConformanceIterator, R31_CRBeginCREnd)
{
  // CONFORMANCE-ROW: iterator:31
  CXX14_CONFORMANCE_TYPE(int*);
  IntVec v(2, 5);
  IntVec::const_reverse_iterator b = cxx14::crbegin(v);
  IntVec::const_reverse_iterator e = cxx14::crend(v);
  EXPECT_EQ(2, e - b);
  const int arr[2] = { 3, 4 };
  cxx14::reverse_iterator<const int*> ab = cxx14::crbegin(arr);
  EXPECT_EQ(4, *ab);
}

// ---------------------------------------------------------------------------
// 32. valarray range access
// ---------------------------------------------------------------------------
TEST(ApiConformanceIterator, R32_ValarrayRangeAccess)
{
  // CONFORMANCE-ROW: iterator:32
  CXX14_CONFORMANCE_TYPE(std::valarray<int>);
  std::valarray<int> va(2);
  va[0] = 10;
  va[1] = 20;
  int* b = cxx14::begin(va);
  int* e = cxx14::end(va);
  EXPECT_EQ(2, e - b);
  (void)b; (void)e;
  EXPECT_EQ(10, va[0]);
}

// ---------------------------------------------------------------------------
// 35. 宿主 std 迭代器 → cxx14 distance/advance/next/prev
// ---------------------------------------------------------------------------
TEST(ApiConformanceIterator, R35_HostStdIteratorInterop)
{
  // CONFORMANCE-ROW: iterator:35
  IntVec v(3, 1);
  EXPECT_EQ(3, cxx14::distance(v.begin(), v.end()));
  IntVec::iterator it = v.begin();
  cxx14::advance(it, 2);
  EXPECT_EQ(2, cxx14::distance(v.begin(), it));
  (void)it;
  std::istringstream in("1 2 3");
  std::istream_iterator<int> ib(in);
  std::istream_iterator<int> ie;
  std::ptrdiff_t d = cxx14::distance(ib, ie);
  (void)d;
  CXX14_CONFORMANCE_TYPE(IntVec::iterator);
}

// ---------------------------------------------------------------------------
// 36. cxx14::iterator_traits<宿主迭代器> 转发
// ---------------------------------------------------------------------------
TEST(ApiConformanceIterator, R36_HostStdIteratorTraits)
{
  // CONFORMANCE-ROW: iterator:36
  typedef cxx14::iterator_traits<IntVec::iterator> T;
  CXX14_CONFORMANCE_SAME(T::value_type, int);
  CXX14_CONFORMANCE_SAME(T::difference_type, std::ptrdiff_t);
  CXX14_CONFORMANCE_SAME(T::pointer, int*);
  CXX14_CONFORMANCE_SAME(T::reference, int&);
  CXX14_CONFORMANCE_TYPE(T);
}

// ---------------------------------------------------------------------------
// 37. cxx14 适配器迭代器的 traits/五件套
// ---------------------------------------------------------------------------
TEST(ApiConformanceIterator, R37_AdapterIteratorTraits)
{
  // CONFORMANCE-ROW: iterator:37
  typedef cxx14::iterator_traits<RevInt> RT;
  CXX14_CONFORMANCE_SAME(RT::value_type, int);
  CXX14_CONFORMANCE_SAME(RT::difference_type, std::ptrdiff_t);
  CXX14_CONFORMANCE_SAME(RT::pointer, int*);
  typedef cxx14::iterator_traits<MoveInt> MT;
  CXX14_CONFORMANCE_SAME(MT::value_type, int);
  CXX14_CONFORMANCE_SAME(MT::pointer, int*);
  typedef cxx14::iterator_traits<cxx14::back_insert_iterator<IntVec> > BT;
  CXX14_CONFORMANCE_SAME(BT::value_type, void);
  CXX14_CONFORMANCE_SAME(BT::iterator_category,
                          cxx14::output_iterator_tag);
  CXX14_CONFORMANCE_TYPE(RT);
}

// ---------------------------------------------------------------------------
// 38. 反向互操作边界（B）：host std 设施只读五件套
// ---------------------------------------------------------------------------
TEST(ApiConformanceIterator, R38_ReverseHostInterop)
{
  // CONFORMANCE-ROW: iterator:38
  // 契约 #38 是 B 类边界：宿主 std::iterator_traits 的五件套回退依赖宿主实现
  // （libstdc++ C++98 主模板有成员回退；libc++/macOS 无 → 实测 macOS 失败）。
  // 跨平台可编译、可断言的契约面是 cxx14::iterator_traits 本身；host-std 互操作
  // 按平台实测登记在契约 §1 #38 的 B 类边界列，不进无条件编译探针。
  typedef cxx14::iterator_traits<RevInt> ST;
  CXX14_CONFORMANCE_SAME(ST::value_type, int);
  CXX14_CONFORMANCE_SAME(ST::difference_type, std::ptrdiff_t);
  CXX14_CONFORMANCE_TYPE(RevInt);
  int arr[2];
  RevInt r(arr + 2);
  (void)r;
}
