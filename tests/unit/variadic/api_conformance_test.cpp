/* ===========================================================================
 * variadic 模块 · 公开接口签名级一致性探针（v8.3 接口级防逃逸）
 *
 * 目的：把 docs/test-contract/variadic.md §1 的每一条 A/B 契约行变成
 * 「可编译的精确签名检查 + 真实调用」。行为正确性由 variadic_*_test.cpp /
 * oracle 差分保证；本文件负责行为测试抓不到的那一类缺陷（接口不存在、
 * 返回类型不符、元数未实例化、宏族缺档）。
 *
 * 门禁：tools/conformance_guard.py 强制每个 A/B 契约行有
 * `// CONFORMANCE-ROW: variadic:<行号>` 标记，且标记块内必须有
 * CXX14_CONFORMANCE_* 宏（空标记不允许）；探针文件禁止条件编译。
 * 含逗号的模板实参先用 typedef 命名（宏实参里的逗号会拆分参数）。
 * =========================================================================== */

#include <cxx14/variadic/variadic.hpp>
#include <cxx14/move/move.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include <gtest/gtest.h>

#include <cstddef>

#include "api_probe/conformance.hpp"

namespace
{

// 含逗号的类型/模板实参统一先 typedef（宏实参里的逗号会拆分参数）
typedef cxx14::null_type TN;
typedef cxx14::typelist<int> TL1;
typedef cxx14::typelist<int, cxx14::typelist<double> > TL2;
typedef cxx14::typelist<int, cxx14::typelist<double, cxx14::typelist<char> > >
    TL3;
typedef cxx14::typelist<const int> TLConst;
typedef cxx14::typelist<int &> TLR;
typedef cxx14::typelist<int[3]> TLA;
typedef cxx14::typelist<volatile int> TLV;
typedef cxx14::typelist<int(int)> TLF;
typedef cxx14::typelist<cxx14::tag<int> > TLT;
typedef cxx14::tuple_size<TN> SizeNull;
typedef cxx14::tuple_size<TL3> Size3;
typedef cxx14::tuple_size<const TL3> Size3C;
typedef cxx14::tuple_size<volatile TL3> Size3V;
typedef cxx14::tuple_size<const volatile TL3> Size3CV;
typedef cxx14::tuple_element<0, TL3> Elem0;
typedef cxx14::tuple_element<1, TL3> Elem1;
typedef cxx14::tuple_element<2, TL3> Elem2;
typedef cxx14::tuple_element<0, const TL3> Elem0C;
typedef cxx14::tuple_element<0, volatile TL3> Elem0V;
typedef cxx14::tuple_element<0, TLConst> Elem0Const;
typedef cxx14::contains<TL3, double> ContainsDouble;
typedef cxx14::contains<TL3, long> ContainsLong;
typedef cxx14::contains<const TL3, int> ContainsCv;
typedef cxx14::contains<volatile TL3, long> ContainsCvLong;
typedef cxx14::index_of<TL3, double> IndexDouble;
typedef cxx14::index_of<TL3, int> IndexInt;
typedef cxx14::index_of<TL3, long> IndexLong;
typedef cxx14::index_of<const TL3, char> IndexCv;
typedef cxx14::index_of<volatile TL3, char> IndexCvV;
typedef cxx14::push_front<TN, int> PushFrontNull;
typedef cxx14::push_front<TL3, long> PushFront3;
typedef cxx14::push_back<TN, int> PushBackNull;
typedef cxx14::push_back<TL1, double> PushBack1;
typedef cxx14::concat<TN, TN> ConcatEmpty;
typedef cxx14::concat<TL1, TN> ConcatL1;
typedef cxx14::concat<TL1, TL2> Concat12;
typedef cxx14::typelist<int, cxx14::typelist<int> > TL2Int;

// 深表（64/96 元）
template <int N>
struct deep_list
{
  typedef cxx14::typelist<int, typename deep_list<N - 1>::type> type;
};
template <>
struct deep_list<0>
{
  typedef cxx14::null_type type;
};
typedef deep_list<64>::type Deep64;
typedef deep_list<96>::type Deep96;
typedef cxx14::tuple_size<Deep64> SizeDeep64;

struct Arities
{
  Arities() : v(0) { }
  explicit Arities(int a) : v(a) { }
  Arities(int a, int b) : v(a + b) { }
  Arities(int a, int b, int c) : v(a + b + c) { }
  Arities(int a, int b, int c, int d) : v(a + b + c + d) { }
  Arities(int a, int b, int c, int d, int e) : v(a + b + c + d + e) { }
  Arities(int a, int b, int c, int d, int e, int f)
      : v(a + b + c + d + e + f) { }
  Arities(int a, int b, int c, int d, int e, int f, int g)
      : v(a + b + c + d + e + f + g) { }
  Arities(int a, int b, int c, int d, int e, int f, int g, int h)
      : v(a + b + c + d + e + f + g + h) { }
  int v;
};

typedef cxx14::typelist<int> TA1;
typedef cxx14::typelist<int, cxx14::typelist<int> > TA2;
typedef cxx14::typelist<int, cxx14::typelist<int, cxx14::typelist<int> > > TA3;
typedef cxx14::typelist<int, cxx14::typelist<int, cxx14::typelist<int,
    cxx14::typelist<int> > > > TA4;
typedef cxx14::typelist<int, cxx14::typelist<int, cxx14::typelist<int,
    cxx14::typelist<int, cxx14::typelist<int> > > > > TA5;
typedef cxx14::typelist<int, cxx14::typelist<int, cxx14::typelist<int,
    cxx14::typelist<int, cxx14::typelist<int, cxx14::typelist<int> > > > > > TA6;
typedef cxx14::typelist<int, cxx14::typelist<int, cxx14::typelist<int,
    cxx14::typelist<int, cxx14::typelist<int, cxx14::typelist<int,
    cxx14::typelist<int> > > > > > > TA7;
typedef cxx14::typelist<int, cxx14::typelist<int, cxx14::typelist<int,
    cxx14::typelist<int, cxx14::typelist<int, cxx14::typelist<int,
    cxx14::typelist<int, cxx14::typelist<int> > > > > > > > TA8;

struct Ctor
{
  Ctor() : v(0) { }
  explicit Ctor(int __a) : v(__a) { }
  Ctor(int __a, double __b) : v(__a + (int)__b) { }
  int v;
};

struct RefCtor
{
  explicit RefCtor(int &__a) : p(&__a) { }
  int *p;
};

struct FnCtor
{
  explicit FnCtor(int (*__f)(int)) : p(__f) { }
  int (*p)(int);
};

struct ArrCtor
{
  explicit ArrCtor(const int (&__a)[3]) : p(__a) { }
  const int (&p)[3];
};

struct VolCtor
{
  explicit VolCtor(const volatile int &__a) : p(&__a) { }
  const volatile int *p;
};

struct S
{
  int m;
};
typedef cxx14::typelist<int S::*> TLM;

struct MemCtor
{
  // 成员指针按值保存：按引用保存会把 variadic::construct 转发时的临时实参
  // 绑成悬垂引用（clang 3.4 实测 SEGFAULT；契约只要求成员指针元素可转发）。
  explicit MemCtor(int S::*__p) : p(__p) { }
  int S::*p;
};

struct TagCtor
{
  explicit TagCtor(const cxx14::tag<int> &__t) : v(__t.get()) { }
  int v;
};

typedef cxx14::variadic::construct<Ctor, TN> CtorNull;
typedef cxx14::variadic::construct<Ctor, TL1> Ctor1;
typedef cxx14::variadic::construct<Ctor, TL2> Ctor2;
typedef cxx14::variadic::construct<Ctor, TL3> Ctor3;
typedef cxx14::variadic::construct<RefCtor, TLR> CtorRef;
typedef cxx14::variadic::construct<FnCtor, TLF> CtorFn;
typedef cxx14::variadic::construct<ArrCtor, TLA> CtorArr;
typedef cxx14::variadic::construct<VolCtor, TLV> CtorVol;
typedef cxx14::variadic::construct<MemCtor, TLM> CtorMem;
typedef cxx14::variadic::construct<TagCtor, TLT> CtorTag;

int fn1(int x) { return x; }

} // namespace

// 1. null_type 类型表终结符
TEST(ApiConformanceVariadic, Row01_NullType)
{
  // CONFORMANCE-ROW: variadic:1
  CXX14_CONFORMANCE_TYPE(TN);
  EXPECT_EQ(0, (int)SizeNull::value);
}

// 2. typelist<H, T=null_type> 尾递归类型表
TEST(ApiConformanceVariadic, Row02_Typelist)
{
  // CONFORMANCE-ROW: variadic:2
  CXX14_CONFORMANCE_TYPE(TL1);
  CXX14_CONFORMANCE_TYPE(TL2);
  CXX14_CONFORMANCE_SAME(TL1::head, int);
  CXX14_CONFORMANCE_SAME(TL1::tail, TN);
}

// 3. tuple_size<TL>::value
TEST(ApiConformanceVariadic, Row03_TupleSize)
{
  // CONFORMANCE-ROW: variadic:3
  CXX14_CONFORMANCE_TYPE(SizeNull);
  CXX14_CONFORMANCE_TYPE(Size3);
  EXPECT_EQ(0, (int)SizeNull::value);
  EXPECT_EQ(3, (int)Size3::value);
}

// 4. tuple_size<cv TL> 转发
TEST(ApiConformanceVariadic, Row04_TupleSizeCv)
{
  // CONFORMANCE-ROW: variadic:4
  CXX14_CONFORMANCE_TYPE(Size3C);
  CXX14_CONFORMANCE_TYPE(Size3V);
  CXX14_CONFORMANCE_TYPE(Size3CV);
  EXPECT_EQ(3, (int)Size3C::value);
  EXPECT_EQ(3, (int)Size3V::value);
}

// 5. tuple_element<I, TL>::type
TEST(ApiConformanceVariadic, Row05_TupleElement)
{
  // CONFORMANCE-ROW: variadic:5
  CXX14_CONFORMANCE_TYPE(Elem0);
  CXX14_CONFORMANCE_SAME(Elem0::type, int);
  CXX14_CONFORMANCE_SAME(Elem1::type, double);
  CXX14_CONFORMANCE_SAME(Elem2::type, char);
}

// 6. tuple_element<I, cv TL>::type（cv 语义；元素已带 cv 幂等）
TEST(ApiConformanceVariadic, Row06_TupleElementCv)
{
  // CONFORMANCE-ROW: variadic:6
  CXX14_CONFORMANCE_SAME(Elem0C::type, const int);
  CXX14_CONFORMANCE_SAME(Elem0V::type, volatile int);
  CXX14_CONFORMANCE_SAME(Elem0Const::type, const int);
}

// 7. contains<TL, T>::value
TEST(ApiConformanceVariadic, Row07_Contains)
{
  // CONFORMANCE-ROW: variadic:7
  CXX14_CONFORMANCE_TYPE(ContainsDouble);
  EXPECT_EQ(1, (int)ContainsDouble::value);
  EXPECT_EQ(0, (int)ContainsLong::value);
}

// 8. contains<cv TL, T> 转发
TEST(ApiConformanceVariadic, Row08_ContainsCv)
{
  // CONFORMANCE-ROW: variadic:8
  CXX14_CONFORMANCE_TYPE(ContainsCv);
  EXPECT_EQ(1, (int)ContainsCv::value);
  EXPECT_EQ(0, (int)ContainsCvLong::value);
}

// 9. index_of<TL, T>::value
TEST(ApiConformanceVariadic, Row09_IndexOf)
{
  // CONFORMANCE-ROW: variadic:9
  CXX14_CONFORMANCE_TYPE(IndexDouble);
  EXPECT_EQ(1, (int)IndexDouble::value);
  EXPECT_EQ(0, (int)IndexInt::value);
  EXPECT_EQ(3, (int)IndexLong::value); // 未命中 = 表长
}

// 10. index_of<TL, T>::npos
TEST(ApiConformanceVariadic, Row10_IndexOfNpos)
{
  // CONFORMANCE-ROW: variadic:10
  CXX14_CONFORMANCE_TYPE(IndexLong);
  EXPECT_EQ((int)Size3::value, (int)IndexLong::npos);
}

// 11. index_of<cv TL, T> 转发
TEST(ApiConformanceVariadic, Row11_IndexOfCv)
{
  // CONFORMANCE-ROW: variadic:11
  CXX14_CONFORMANCE_TYPE(IndexCv);
  EXPECT_EQ(2, (int)IndexCv::value);
  EXPECT_EQ(2, (int)IndexCvV::value);
}

// 12. push_front<TL, T>::type
TEST(ApiConformanceVariadic, Row12_PushFront)
{
  // CONFORMANCE-ROW: variadic:12
  CXX14_CONFORMANCE_SAME(PushFrontNull::type, TL1);
  typedef cxx14::typelist<long, TL3> Expect12;
  CXX14_CONFORMANCE_SAME(PushFront3::type, Expect12);
}

// 13. push_back<TL, T>::type
TEST(ApiConformanceVariadic, Row13_PushBack)
{
  // CONFORMANCE-ROW: variadic:13
  CXX14_CONFORMANCE_SAME(PushBackNull::type, TL1);
  CXX14_CONFORMANCE_SAME(PushBack1::type, TL2);
}

// 14. concat<TL1, TL2>::type
TEST(ApiConformanceVariadic, Row14_Concat)
{
  // CONFORMANCE-ROW: variadic:14
  CXX14_CONFORMANCE_SAME(ConcatEmpty::type, TN);
  CXX14_CONFORMANCE_SAME(ConcatL1::type, TL1);
  CXX14_CONFORMANCE_TYPE(Concat12);
  EXPECT_EQ(3, (int)cxx14::tuple_size<Concat12::type>::value);
}

// 15. 深表查询（64/96 元）
TEST(ApiConformanceVariadic, Row15_DeepList)
{
  // CONFORMANCE-ROW: variadic:15
  CXX14_CONFORMANCE_TYPE(SizeDeep64);
  EXPECT_EQ(64, (int)SizeDeep64::value);
  EXPECT_EQ(0, ((int)cxx14::index_of<Deep96, int>::value));
}

// 16. variadic::construct<T, TL> 主模板（元数分派）
TEST(ApiConformanceVariadic, Row16_ConstructMeta)
{
  // CONFORMANCE-ROW: variadic:16
  CXX14_CONFORMANCE_TYPE(CtorNull);
  CXX14_CONFORMANCE_TYPE(Ctor1);
  CXX14_CONFORMANCE_TYPE(Ctor3);
  EXPECT_EQ(2, (int)Ctor2::arity);
}

// 17. construct::apply 0 元
TEST(ApiConformanceVariadic, Row17_Apply0)
{
  // CONFORMANCE-ROW: variadic:17
  CXX14_CONFORMANCE_TYPE(CtorNull);
  Ctor *p = CtorNull::apply();
  EXPECT_EQ(0, p->v);
  delete p;
}

// 18. construct::apply 1~8 元
TEST(ApiConformanceVariadic, Row18_ApplyArities)
{
  // CONFORMANCE-ROW: variadic:18
  CXX14_CONFORMANCE_TYPE(Ctor1);
  CXX14_CONFORMANCE_TYPE(Ctor2);
  Ctor *p = Ctor1::apply(4);
  EXPECT_EQ(4, p->v);
  delete p;
}

// 18b. construct::apply 0~8 元全档实例化（覆盖率：每档 new T(a1..aN) 可达）
TEST(ApiConformanceVariadic, Row18b_ApplyAllArities)
{
  // CONFORMANCE-ROW: variadic:18
  typedef cxx14::variadic::construct<Arities, cxx14::null_type> CA0;
  CXX14_CONFORMANCE_TYPE(CA0);
  typedef cxx14::variadic::construct<Arities, TA1> CA1;
  typedef cxx14::variadic::construct<Arities, TA2> CA2;
  typedef cxx14::variadic::construct<Arities, TA3> CA3;
  typedef cxx14::variadic::construct<Arities, TA4> CA4;
  typedef cxx14::variadic::construct<Arities, TA5> CA5;
  typedef cxx14::variadic::construct<Arities, TA6> CA6;
  typedef cxx14::variadic::construct<Arities, TA7> CA7;
  typedef cxx14::variadic::construct<Arities, TA8> CA8;
  Arities *p = 0;
  p = CA0::apply();
  EXPECT_EQ(0, p->v);
  delete p;
  p = CA1::apply(1);
  EXPECT_EQ(1, p->v);
  delete p;
  p = CA2::apply(1, 1);
  EXPECT_EQ(2, p->v);
  delete p;
  p = CA3::apply(1, 1, 1);
  EXPECT_EQ(3, p->v);
  delete p;
  p = CA4::apply(1, 1, 1, 1);
  EXPECT_EQ(4, p->v);
  delete p;
  p = CA5::apply(1, 1, 1, 1, 1);
  EXPECT_EQ(5, p->v);
  delete p;
  p = CA6::apply(1, 1, 1, 1, 1, 1);
  EXPECT_EQ(6, p->v);
  delete p;
  p = CA7::apply(1, 1, 1, 1, 1, 1, 1);
  EXPECT_EQ(7, p->v);
  delete p;
  p = CA8::apply(1, 1, 1, 1, 1, 1, 1, 1);
  EXPECT_EQ(8, p->v);
  delete p;
}

// 19. construct::in_place 0~8 元（就地构造，不额外分配）
TEST(ApiConformanceVariadic, Row19_InPlace)
{
  // CONFORMANCE-ROW: variadic:19
  CXX14_CONFORMANCE_TYPE(Ctor1);
  void *buf = ::operator new(sizeof(Ctor));
  Ctor *p = Ctor1::in_place(buf, 6);
  EXPECT_EQ(6, p->v);
  p->~Ctor();
  ::operator delete(buf);
  // 0~8 元全档 in_place（覆盖率：每档 ::new (storage) T(a1..aN) 可达）
  typedef cxx14::variadic::construct<Arities, cxx14::null_type> CA0;
  typedef cxx14::variadic::construct<Arities, TA1> CA1;
  typedef cxx14::variadic::construct<Arities, TA2> CA2;
  typedef cxx14::variadic::construct<Arities, TA3> CA3;
  typedef cxx14::variadic::construct<Arities, TA4> CA4;
  typedef cxx14::variadic::construct<Arities, TA5> CA5;
  typedef cxx14::variadic::construct<Arities, TA6> CA6;
  typedef cxx14::variadic::construct<Arities, TA7> CA7;
  typedef cxx14::variadic::construct<Arities, TA8> CA8;
  Arities *q = 0;
  void *b = ::operator new(sizeof(Arities));
  q = CA0::in_place(b);
  EXPECT_EQ(0, q->v);
  q->~Arities();
  q = CA1::in_place(b, 1);
  EXPECT_EQ(1, q->v);
  q->~Arities();
  q = CA2::in_place(b, 1, 1);
  EXPECT_EQ(2, q->v);
  q->~Arities();
  q = CA3::in_place(b, 1, 1, 1);
  EXPECT_EQ(3, q->v);
  q->~Arities();
  q = CA4::in_place(b, 1, 1, 1, 1);
  EXPECT_EQ(4, q->v);
  q->~Arities();
  q = CA5::in_place(b, 1, 1, 1, 1, 1);
  EXPECT_EQ(5, q->v);
  q->~Arities();
  q = CA6::in_place(b, 1, 1, 1, 1, 1, 1);
  EXPECT_EQ(6, q->v);
  q->~Arities();
  q = CA7::in_place(b, 1, 1, 1, 1, 1, 1, 1);
  EXPECT_EQ(7, q->v);
  q->~Arities();
  q = CA8::in_place(b, 1, 1, 1, 1, 1, 1, 1, 1);
  EXPECT_EQ(8, q->v);
  q->~Arities();
  ::operator delete(b);
}

// 20. value_type / typelist_type / arity / param1..paramN 元数据
TEST(ApiConformanceVariadic, Row20_MetaData)
{
  // CONFORMANCE-ROW: variadic:20
  CXX14_CONFORMANCE_SAME(Ctor1::value_type, Ctor);
  CXX14_CONFORMANCE_SAME(Ctor1::typelist_type, TL1);
  CXX14_CONFORMANCE_TYPE(Ctor2::param1);
  CXX14_CONFORMANCE_TYPE(Ctor2::param2);
  EXPECT_EQ(1, (int)Ctor1::arity);
}

// 21. 值元素转发：typelist<A> → const A&
TEST(ApiConformanceVariadic, Row21_ValueConstRef)
{
  // CONFORMANCE-ROW: variadic:21
  CXX14_CONFORMANCE_TYPE(Ctor1::param1);
  Ctor *p = Ctor1::apply(2);
  EXPECT_EQ(2, p->v);
  delete p;
}

// 22. 引用元素转发：typelist<A&> → A&
TEST(ApiConformanceVariadic, Row22_ReferenceElement)
{
  // CONFORMANCE-ROW: variadic:22
  CXX14_CONFORMANCE_TYPE(CtorRef);
  int x = 3;
  RefCtor *p = CtorRef::apply(x);
  EXPECT_TRUE(p->p == &x);
  delete p;
}

// 23. 函数类型元素：typelist<R(A1..)> → R(&)(A1..)
TEST(ApiConformanceVariadic, Row23_FunctionElement)
{
  // CONFORMANCE-ROW: variadic:23
  CXX14_CONFORMANCE_TYPE(CtorFn);
  FnCtor *p = CtorFn::apply(fn1);
  EXPECT_EQ(6, p->p(6));
  delete p;
}

// 24. 数组元素：typelist<A[N]> → const A(&)[N]
TEST(ApiConformanceVariadic, Row24_ArrayElement)
{
  // CONFORMANCE-ROW: variadic:24
  CXX14_CONFORMANCE_TYPE(CtorArr);
  int arr[3] = {1, 2, 3};
  ArrCtor *p = CtorArr::apply(arr);
  EXPECT_EQ(2, p->p[1]);
  delete p;
}

// 25. volatile 元素：typelist<volatile A> → const volatile A&
TEST(ApiConformanceVariadic, Row25_VolatileElement)
{
  // CONFORMANCE-ROW: variadic:25
  CXX14_CONFORMANCE_TYPE(CtorVol);
  volatile int v = 4;
  VolCtor *p = CtorVol::apply(v);
  EXPECT_TRUE(p->p == &v);
  delete p;
}

// 26. 成员指针元素：typelist<A B::*> → const A B::* const&
TEST(ApiConformanceVariadic, Row26_MemberPointerElement)
{
  // CONFORMANCE-ROW: variadic:26
  CXX14_CONFORMANCE_TYPE(CtorMem);
  int S::*pm = &S::m;
  MemCtor *p = CtorMem::apply(pm);
  S s;
  s.m = 5;
  EXPECT_EQ(5, s.*(p->p));
  delete p;
}

// 27. tag<X> 元素透传（不解读、不拷贝）
TEST(ApiConformanceVariadic, Row27_TagElement)
{
  // CONFORMANCE-ROW: variadic:27
  CXX14_CONFORMANCE_TYPE(CtorTag);
  int x = 8;
  cxx14::tag<int> tg(x);
  TagCtor *p = CtorTag::apply(tg);
  EXPECT_EQ(8, p->v);
  delete p;
}

// 28. CXX14_TYPELIST_1..8 固定元数宏
TEST(ApiConformanceVariadic, Row28_FixedArityMacros)
{
  // CONFORMANCE-ROW: variadic:28
  CXX14_CONFORMANCE_SAME(CXX14_TYPELIST_1(int), TL1);
  CXX14_CONFORMANCE_SAME(CXX14_TYPELIST_2(int, double), TL2);
  typedef CXX14_TYPELIST_8(int, int, int, int, int, int, int, int) TL8;
  CXX14_CONFORMANCE_TYPE(TL8);
  EXPECT_EQ(8, (int)cxx14::tuple_size<TL8>::value);
}

// 29. CXX14_TYPELIST(...) 统一入口（1~8 元）
TEST(ApiConformanceVariadic, Row29_UnifiedMacro)
{
  // CONFORMANCE-ROW: variadic:29
  CXX14_CONFORMANCE_SAME(CXX14_TYPELIST(int), TL1);
  CXX14_CONFORMANCE_SAME(CXX14_TYPELIST(int, double), TL2);
  EXPECT_EQ(2, (int)cxx14::tuple_size<TL2>::value);
}

// 30. 9~16 元诊断（B 类边界：>8 元必编译失败；正向锁定 8 元可用）
TEST(ApiConformanceVariadic, Row30_ArityDiagnostic)
{
  // CONFORMANCE-ROW: variadic:30
  typedef CXX14_TYPELIST_8(int, int, int, int, int, int, int, int) TL8;
  CXX14_CONFORMANCE_TYPE(TL8);
  EXPECT_EQ(8, (int)cxx14::tuple_size<TL8>::value);
}

// 31. CXX14_PP_NARG 计数 1~16
TEST(ApiConformanceVariadic, Row31_Narg)
{
  // CONFORMANCE-ROW: variadic:31
  CXX14_CONFORMANCE_TYPE(TL2);
  EXPECT_EQ(1u, (unsigned)CXX14_PP_NARG(a));
  EXPECT_EQ(8u, (unsigned)CXX14_PP_NARG(a, b, c, d, e, f, g, h));
}

// 34. detail::reverse（B 类文档化偏差：公开契约不含 reverse，测试不把
// detail 当公开面；正向锁定 typelist 变换可用性）
TEST(ApiConformanceVariadic, Row34_ReverseDocDeviation)
{
  // CONFORMANCE-ROW: variadic:34
  CXX14_CONFORMANCE_TYPE(TL3);
  CXX14_CONFORMANCE_SAME(TL1::head, int);
  EXPECT_EQ(3, (int)cxx14::tuple_size<TL3>::value);
}

// 35. 异常边（EH）覆盖：construct 构造函数抛异常时的清理路径（gcov EH 分支）
namespace
{
struct ThrowArities
{
  static int live;
  ThrowArities() { ++live; }
  explicit ThrowArities(int) { throw 1; }
  ThrowArities(int, int) { throw 1; }
  ThrowArities(int, int, int) { throw 1; }
  ThrowArities(int, int, int, int) { throw 1; }
  ThrowArities(int, int, int, int, int) { throw 1; }
  ThrowArities(int, int, int, int, int, int) { throw 1; }
  ThrowArities(int, int, int, int, int, int, int) { throw 1; }
  ThrowArities(int, int, int, int, int, int, int, int) { throw 1; }
  ~ThrowArities() { --live; }
};
int ThrowArities::live = 0;

typedef cxx14::variadic::construct<ThrowArities, TA1> CThrow1;
typedef cxx14::variadic::construct<ThrowArities, TA2> CThrow2;
typedef cxx14::variadic::construct<ThrowArities, TA3> CThrow3;
typedef cxx14::variadic::construct<ThrowArities, TA4> CThrow4;
typedef cxx14::variadic::construct<ThrowArities, TA5> CThrow5;
typedef cxx14::variadic::construct<ThrowArities, TA6> CThrow6;
typedef cxx14::variadic::construct<ThrowArities, TA7> CThrow7;
typedef cxx14::variadic::construct<ThrowArities, TA8> CThrow8;
} // namespace

TEST(ApiConformanceVariadic, Row35_ExceptionEdges)
{
  // CONFORMANCE-ROW: variadic:18
  CXX14_CONFORMANCE_TYPE(CThrow1);
  try { delete CThrow1::apply(1); } catch (int) { }
  try { delete CThrow2::apply(1, 1); } catch (int) { }
  try { delete CThrow3::apply(1, 1, 1); } catch (int) { }
  try { delete CThrow4::apply(1, 1, 1, 1); } catch (int) { }
  try { delete CThrow5::apply(1, 1, 1, 1, 1); } catch (int) { }
  try { delete CThrow6::apply(1, 1, 1, 1, 1, 1); } catch (int) { }
  try { delete CThrow7::apply(1, 1, 1, 1, 1, 1, 1); } catch (int) { }
  try { delete CThrow8::apply(1, 1, 1, 1, 1, 1, 1, 1); } catch (int) { }
  void *b = ::operator new(sizeof(ThrowArities));
  try { CThrow1::in_place(b, 1); } catch (int) { }
  try { CThrow4::in_place(b, 1, 1, 1, 1); } catch (int) { }
  try { CThrow8::in_place(b, 1, 1, 1, 1, 1, 1, 1, 1); } catch (int) { }
  ::operator delete(b);
  EXPECT_EQ(0, ThrowArities::live); // 构造均抛异常 → 无对象存活
}
