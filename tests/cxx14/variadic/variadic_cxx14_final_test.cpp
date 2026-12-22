// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// variadic · C++14 标准模式测试（1.1.7 virtual / override / final 审查）
//
// 1.1.7 审计结论（证据见 docs/验证/1.1.7/variadic.md）：
//   * 无公开多态类/虚函数/虚析构/纯虚/override/final 站点：
//     `grep -rnE "virtual|override|final" include/cxx14/variadic/` 0 命中；
//     construct 各元数特化、类型表与 trait 均非 final、非多态、无用户声明析构。
//     目标类型 T 由调用方指定：construct 只做 `new T(args...)`/placement new +
//     构造函数调用，不继承 T、不做 EBO、不要求 T 可派生，故 T 为 final 类
//     （含带虚函数/虚析构的 final 多态类）或 final 派生类均成立。
//   * 模块内唯一继承面：typelist.hpp 的 cv 转发特化
//     （:108/:113/:118、:189/:194/:199、:253/:258/:263），public 继承同类非 cv
//     特化；基类是无虚函数/无虚析构的纯类型 trait，不构成多态层次，
//     `-Wsuggest-override` 探针 0 告警（variadic-only 与伞头，g++/clang++）。
//   * 访问控制：construct 1~8 元特化的左值族 SFINAE 判定器 `_M_lvalue_ok` 为
//     private（1.1.3 访问控制修复；公开面仅 paramN/lparamN/apply/in_place）；
//     双档负向 neg_variadic_private_lvalue_detector[_cxx14].cpp 锁定外部不可达。
//   * 析构：construct 只负责构造（堆 new 或 placement new 返回 T*），不管理销毁；
//     销毁由调用方负责（经基类指针 delete 时目标须 virtual 析构；本 TU 以
//     final 派生类的 override 虚析构验证该调用方可观察语义）。
//
// 对拍口径：只断言标准强制且各实现一致的语言/标准库可观察语义（trait 值、虚派发
// 目标、虚析构计数、对象取值）；不写宿主 std 实现定义差异断言，不引用内部名
// （CXX14_DETAIL_* / cxx14::detail::），只经公开聚合头 <cxx14/variadic/variadic.hpp>
// （tag 形态另含 <cxx14/move/move.hpp>）。
// 分类行来源：docs/test-contract/variadic.md §1（A 行 #3/#4/#5/#6/#7/#8/#9/#11/
// #18/#19/#20；B 行 #27）。
//
// 编译标准：-std=c++14（tests/CMakeLists.txt 对 `cxx14/*/*_test.cpp` 追加源文件级
// `-std=c++14`；旧编译器不注册本目录，见 tests/cxx14/README.md）。

#include <cxx14/move/move.hpp>
#include <cxx14/variadic/variadic.hpp>

#include <gtest/gtest.h>

#include <cstddef>
#include <new>
#include <type_traits>

namespace
{

// ---------------------------------------------------------------------------
// 1. 用户目标类型：final 值类 / final 多态类 / 多态基类 + final 派生类
// ---------------------------------------------------------------------------

struct FinalValue final
{
  FinalValue() : a(0), b(0) {}
  explicit FinalValue(int x) : a(x), b(0) {}
  FinalValue(int x, int y) : a(x), b(y) {}
  int a;
  int b;
};

struct FinalEight final
{
  FinalEight(int a1, int a2, int a3, int a4, int a5, int a6, int a7, int a8)
    : sum(a1 + a2 + a3 + a4 + a5 + a6 + a7 + a8) {}
  int sum;
};

struct FinalArray final
{
  explicit FinalArray(const int (&xs)[3]) : sum(xs[0] + xs[1] + xs[2]) {}
  int sum;
};

struct FinalRef final
{
  explicit FinalRef(int& r) : ref(r) {}
  int& ref;
};

struct FinalPayload
{
  FinalPayload() : value(0) {}
  int value;
};

struct FinalTagTarget final
{
  explicit FinalTagTarget(const cxx14::tag<FinalPayload>& t)
    : value(t.get().value) {}
  int value;
};

struct PolyBase
{
  PolyBase() : id_(0) {}
  explicit PolyBase(int id) : id_(id) {}
  virtual ~PolyBase() { ++base_dtor_count; }
  virtual int kind() const { return 0; }
  virtual const char* label() const { return "base"; }
  int id_;
  static int base_dtor_count;
};

int PolyBase::base_dtor_count = 0;

struct PolyDerived final : public PolyBase
{
  explicit PolyDerived(int id = 0) : PolyBase(id) {}
  ~PolyDerived() override { ++derived_dtor_count; }
  int kind() const override { return 1; }
  const char* label() const override { return "derived"; }
  static int derived_dtor_count;
};

int PolyDerived::derived_dtor_count = 0;

typedef cxx14::typelist<int, cxx14::typelist<const char*,
                                             cxx14::typelist<volatile long,
                                                             cxx14::null_type> > >
  CvList;

// ---------------------------------------------------------------------------
// 2. 模块公开类型面：非多态、无虚析构、非 final（1.1.7 编译期证据）
// ---------------------------------------------------------------------------

typedef cxx14::variadic::construct<FinalValue,
                                   cxx14::typelist<int, cxx14::null_type> >
  Construct1;
typedef cxx14::variadic::construct<FinalValue,
                                   cxx14::typelist<int,
                                                   cxx14::typelist<int,
                                                                   cxx14::null_type> > >
  Construct2;

static_assert(std::is_class<Construct1>::value,
              "construct<...> 是类类型（类模板特化）");
static_assert(!std::is_final<Construct1>::value,
              "construct 元数特化不加 final（允许库内/用户按需特化，GCC 6.4 同形）");
static_assert(!std::is_polymorphic<Construct1>::value,
              "construct 无虚函数/虚析构，不构成多态层次");
static_assert(!std::has_virtual_destructor<Construct1>::value,
              "construct 无虚析构");
static_assert(!std::is_polymorphic<cxx14::null_type>::value,
              "null_type 非多态");
static_assert(!std::has_virtual_destructor<cxx14::null_type>::value,
              "null_type 无虚析构");
static_assert(!std::is_final<cxx14::null_type>::value,
              "null_type 不加 final");
static_assert(!std::is_polymorphic<CvList>::value, "typelist 非多态");
static_assert(!std::has_virtual_destructor<CvList>::value,
              "typelist 无虚析构");
static_assert(!std::is_final<CvList>::value, "typelist 不加 final");
static_assert(!std::is_polymorphic<cxx14::tuple_size<CvList> >::value,
              "tuple_size 非多态");
static_assert(!std::has_virtual_destructor<cxx14::tuple_size<CvList> >::value,
              "tuple_size 无虚析构");
static_assert(!std::is_polymorphic<cxx14::contains<CvList, int> >::value,
              "contains 非多态");
static_assert(!std::is_polymorphic<cxx14::index_of<CvList, int> >::value,
              "index_of 非多态");
static_assert(!std::is_polymorphic<CvList>::value &&
                !std::is_polymorphic<cxx14::tuple_element<0, CvList> >::value,
              "tuple_element 非多态");

// ---------------------------------------------------------------------------
// 3. cv 转发特化：公开继承、纯类型 trait、非多态（唯一继承面）
// ---------------------------------------------------------------------------

static_assert(std::is_base_of<cxx14::tuple_size<CvList>,
                              cxx14::tuple_size<const CvList> >::value,
              "tuple_size<const TL> 公开继承 tuple_size<TL>（cv 转发）");
static_assert(std::is_base_of<cxx14::tuple_size<CvList>,
                              cxx14::tuple_size<volatile CvList> >::value,
              "tuple_size<volatile TL> 公开继承 tuple_size<TL>");
static_assert(std::is_base_of<cxx14::tuple_size<CvList>,
                              cxx14::tuple_size<const volatile CvList> >::value,
              "tuple_size<const volatile TL> 公开继承 tuple_size<TL>");
static_assert(std::is_base_of<cxx14::contains<CvList, int>,
                              cxx14::contains<const CvList, int> >::value,
              "contains<const TL, T> 公开继承 contains<TL, T>");
static_assert(std::is_base_of<cxx14::contains<CvList, int>,
                              cxx14::contains<volatile CvList, int> >::value,
              "contains<volatile TL, T> 公开继承 contains<TL, T>");
static_assert(std::is_base_of<cxx14::index_of<CvList, int>,
                              cxx14::index_of<const CvList, int> >::value,
              "index_of<const TL, T> 公开继承 index_of<TL, T>");
static_assert(std::is_base_of<cxx14::index_of<CvList, int>,
                              cxx14::index_of<const volatile CvList, int> >::value,
              "index_of<const volatile TL, T> 公开继承 index_of<TL, T>");
static_assert(!std::is_final<cxx14::tuple_size<const CvList> >::value,
              "cv 转发特化不加 final（保持可派生性，GCC 6.4 std 特化同形）");
static_assert(!std::is_final<cxx14::contains<const CvList, int> >::value,
              "contains cv 特化不加 final");
static_assert(!std::is_final<cxx14::index_of<volatile CvList, int> >::value,
              "index_of cv 特化不加 final");

// cv 转发语义（公开 trait 值 + 元素顶层 cv 幂等/并集）
static_assert(cxx14::tuple_size<CvList>::value == 3,
              "tuple_size<CvList> == 3");
static_assert(cxx14::tuple_size<const CvList>::value == 3,
              "tuple_size<const CvList> == 3");
static_assert(cxx14::tuple_size<volatile CvList>::value == 3,
              "tuple_size<volatile CvList> == 3");
static_assert(cxx14::tuple_size<const volatile CvList>::value == 3,
              "tuple_size<const volatile CvList> == 3");
static_assert(cxx14::contains<const CvList, int>::value,
              "contains<const CvList, int> == true");
static_assert(!cxx14::contains<const CvList, double>::value,
              "contains<const CvList, double> == false");
static_assert(cxx14::index_of<volatile CvList, volatile long>::value == 2,
              "index_of<volatile CvList, volatile long> == 2");
static_assert(cxx14::index_of<const volatile CvList, const char*>::value == 1,
              "index_of<const volatile CvList, const char*> == 1");
static_assert(cxx14::index_of<const CvList, double>::value == 3,
              "index_of<const CvList, double> == 3（哨兵=表长）");
static_assert(
  std::is_same<cxx14::tuple_element<0, const CvList>::type, const int>::value,
  "tuple_element<0, const CvList> == const int");
static_assert(
  std::is_same<cxx14::tuple_element<1, const CvList>::type,
               const char* const>::value,
  "tuple_element<1, const CvList> == const char* const");
static_assert(
  std::is_same<cxx14::tuple_element<2, volatile CvList>::type,
               volatile long>::value,
  "tuple_element<2, volatile CvList> == volatile long（顶层 cv 幂等）");
static_assert(
  std::is_same<cxx14::tuple_element<1, const volatile CvList>::type,
               const char* const volatile>::value,
  "tuple_element<1, const volatile CvList> == const char* const volatile");

// 公开类型/trait 面：arcity、value_type、typelist_type、paramN/lparamN 均可外部访问
static_assert(Construct1::arity == 1, "construct 1 元特化 arity == 1");
static_assert(Construct2::arity == 2, "construct 2 元特化 arity == 2");
static_assert(cxx14::variadic::construct<FinalValue, cxx14::null_type>::arity == 0,
              "construct 0 元特化 arity == 0");
static_assert(std::is_same<Construct2::value_type, FinalValue>::value,
              "value_type == 目标类型");
static_assert(
  std::is_same<Construct2::typelist_type,
               cxx14::typelist<int, cxx14::typelist<int, cxx14::null_type> > >::value,
  "typelist_type == 实参类型表");
static_assert(std::is_same<Construct2::param1, const int&>::value,
              "值元素 param1 == const int&");
static_assert(std::is_same<Construct2::param2, const int&>::value,
              "值元素 param2 == const int&");
static_assert(std::is_same<Construct2::lparam1, int&>::value,
              "左值族 lparam1 == int&");
static_assert(std::is_same<Construct2::lparam2, int&>::value,
              "左值族 lparam2 == int&");

// typelist 公开变换（非多态结果类型）
static_assert(std::is_same<cxx14::push_front<CvList, double>::type,
                           cxx14::typelist<double, CvList> >::value,
              "push_front 公开结果类型");
static_assert(std::is_same<cxx14::push_back<CvList, double>::type,
                           cxx14::typelist<int,
                                           cxx14::typelist<const char*,
                                                           cxx14::typelist<volatile long,
                                                                           cxx14::typelist<double,
                                                                                           cxx14::null_type> > > > >::value,
              "push_back 公开结果类型");
static_assert(std::is_same<cxx14::concat<CvList, cxx14::typelist<double> >::type,
                           cxx14::typelist<int,
                                           cxx14::typelist<const char*,
                                                           cxx14::typelist<volatile long,
                                                                           cxx14::typelist<double,
                                                                                           cxx14::null_type> > > > >::value,
              "concat 公开结果类型");

// ---------------------------------------------------------------------------
// 4. 运行期：final/多态目标构造、虚派发与虚析构（调用方销毁契约）
// ---------------------------------------------------------------------------

// CONTRACT: variadic:18 —— apply 1 元
// CONTRACT: variadic:19 —— in_place 1 元
TEST(VariadicFinal, FinalAndPolymorphicTargets)
{
  // final 非多态目标：new + 构造函数调用
  static_assert(std::is_final<FinalValue>::value, "FinalValue 是 final 类");
  static_assert(!std::is_polymorphic<FinalValue>::value,
                "FinalValue 非多态（无虚函数）");
  static_assert(!std::has_virtual_destructor<FinalValue>::value,
                "FinalValue 无虚析构");
  FinalValue* fv =
    cxx14::variadic::construct<FinalValue,
                               cxx14::typelist<int, cxx14::null_type> >::
      apply(3);
  ASSERT_TRUE(fv != 0);
  EXPECT_EQ(3, fv->a);
  EXPECT_EQ(0, fv->b);
  delete fv;

  // 多态基类 + final 派生类：override 覆盖签名 + 经基类指针虚派发/多态删除
  static_assert(!std::is_final<PolyBase>::value, "PolyBase 非 final（可派生）");
  static_assert(std::is_final<PolyDerived>::value, "PolyDerived 是 final 类");
  static_assert(std::is_polymorphic<PolyDerived>::value,
                "PolyDerived 经 PolyBase 多态");
  static_assert(std::has_virtual_destructor<PolyDerived>::value,
                "PolyDerived 继承虚析构");
  int base_before = PolyBase::base_dtor_count;
  int derived_before = PolyDerived::derived_dtor_count;
  PolyBase* b =
    cxx14::variadic::construct<PolyDerived,
                               cxx14::typelist<int, cxx14::null_type> >::
      apply(7);
  ASSERT_TRUE(b != 0);
  EXPECT_EQ(7, b->id_);
  EXPECT_EQ(1, b->kind());
  EXPECT_STREQ("derived", b->label());
  delete b;
  EXPECT_EQ(derived_before + 1, PolyDerived::derived_dtor_count);
  EXPECT_EQ(base_before + 1, PolyBase::base_dtor_count);

  // in_place 构造 final 派生类，经基类指针显式虚析构
  base_before = PolyBase::base_dtor_count;
  derived_before = PolyDerived::derived_dtor_count;
  alignas(PolyDerived) unsigned char derived_storage[sizeof(PolyDerived)];
  PolyDerived* d =
    cxx14::variadic::construct<PolyDerived,
                               cxx14::typelist<int, cxx14::null_type> >::
      in_place(static_cast<void*>(derived_storage), 9);
  ASSERT_TRUE(d != 0);
  PolyBase* b2 = d;
  EXPECT_EQ(9, b2->id_);
  EXPECT_EQ(1, b2->kind());
  b2->~PolyBase();
  EXPECT_EQ(derived_before + 1, PolyDerived::derived_dtor_count);
  EXPECT_EQ(base_before + 1, PolyBase::base_dtor_count);
}

// CONTRACT: variadic:17 —— apply 0 元
// CONTRACT: variadic:18 —— apply 1~8 元（含左值族）
// CONTRACT: variadic:19 —— in_place 0~8 元
// CONTRACT: variadic:22 —— 引用元素 A&
// CONTRACT: variadic:24 —— 数组元素 A[N]
// CONTRACT: variadic:27 —— tag<X> 透传
TEST(VariadicFinal, FinalTargetsArityMatrix)
{
  // 0 元：final 默认构造目标（apply + in_place）
  static_assert(std::is_final<FinalValue>::value, "FinalValue final");
  FinalValue* f0 =
    cxx14::variadic::construct<FinalValue, cxx14::null_type>::apply();
  ASSERT_TRUE(f0 != 0);
  EXPECT_EQ(0, f0->a);
  delete f0;
  alignas(FinalValue) unsigned char s0[sizeof(FinalValue)];
  FinalValue* f0p =
    cxx14::variadic::construct<FinalValue, cxx14::null_type>::in_place(
      static_cast<void*>(s0));
  ASSERT_TRUE(f0p != 0);
  EXPECT_EQ(0, f0p->b);
  f0p->~FinalValue();

  // 1 元：右值族（const int&）与左值族（int&）均落到 final 目标构造
  FinalValue* f1r =
    cxx14::variadic::construct<FinalValue,
                               cxx14::typelist<int, cxx14::null_type> >::
      apply(5);
  ASSERT_TRUE(f1r != 0);
  EXPECT_EQ(5, f1r->a);
  delete f1r;
  int lv = 6;
  FinalValue* f1l =
    cxx14::variadic::construct<FinalValue,
                               cxx14::typelist<int, cxx14::null_type> >::
      apply(lv);
  ASSERT_TRUE(f1l != 0);
  EXPECT_EQ(6, f1l->a);
  delete f1l;

  // 2 元：final 目标多参构造
  FinalValue* f2 =
    cxx14::variadic::construct<FinalValue,
                               cxx14::typelist<int,
                                               cxx14::typelist<int,
                                                               cxx14::null_type> > >::
      apply(4, 5);
  ASSERT_TRUE(f2 != 0);
  EXPECT_EQ(4, f2->a);
  EXPECT_EQ(5, f2->b);
  delete f2;

  // 8 元：final 目标上界元数（apply + in_place）
  static_assert(std::is_final<FinalEight>::value, "FinalEight final");
  FinalEight* f8 =
    cxx14::variadic::construct<FinalEight,
                               CXX14_TYPELIST_8(int, int, int, int, int, int, int,
                                                int)>::apply(1, 2, 3, 4, 5, 6, 7, 8);
  ASSERT_TRUE(f8 != 0);
  EXPECT_EQ(36, f8->sum);
  delete f8;
  alignas(FinalEight) unsigned char s8[sizeof(FinalEight)];
  FinalEight* f8p =
    cxx14::variadic::construct<FinalEight,
                               CXX14_TYPELIST_8(int, int, int, int, int, int, int,
                                                int)>::in_place(
      static_cast<void*>(s8), 8, 7, 6, 5, 4, 3, 2, 1);
  ASSERT_TRUE(f8p != 0);
  EXPECT_EQ(36, f8p->sum);
  f8p->~FinalEight();

  // 数组元素（const A(&)[N]）：final 目标绑定原数组、不拷贝
  static_assert(std::is_final<FinalArray>::value, "FinalArray final");
  int arr[3] = {2, 3, 4};
  FinalArray* fa =
    cxx14::variadic::construct<FinalArray,
                               cxx14::typelist<int[3]> >::apply(arr);
  ASSERT_TRUE(fa != 0);
  EXPECT_EQ(9, fa->sum);
  delete fa;

  // 引用元素（A&）：final 目标绑定原对象、写穿可见
  static_assert(std::is_final<FinalRef>::value, "FinalRef final");
  int r = 7;
  FinalRef* fr =
    cxx14::variadic::construct<FinalRef,
                               cxx14::typelist<int&> >::apply(r);
  ASSERT_TRUE(fr != 0);
  fr->ref = 12;
  EXPECT_EQ(12, r);
  ASSERT_EQ(&r, &fr->ref);
  delete fr;

  // tag 元素（const tag<X>&）：final 目标消费 tag.get() 原位读取
  static_assert(std::is_final<FinalTagTarget>::value,
                "FinalTagTarget final");
  FinalPayload payload;
  payload.value = 42;
  FinalTagTarget* ft =
    cxx14::variadic::construct<FinalTagTarget,
                               cxx14::typelist<cxx14::tag<FinalPayload> > >::
      apply(cxx14::move(payload));
  ASSERT_TRUE(ft != 0);
  EXPECT_EQ(42, ft->value);
  EXPECT_EQ(42, payload.value);
  delete ft;
}

// CONTRACT: variadic:3 —— tuple_size 值
// CONTRACT: variadic:4 —— tuple_size cv 转发
// CONTRACT: variadic:5 —— tuple_element
// CONTRACT: variadic:6 —— tuple_element cv
// CONTRACT: variadic:7 —— contains
// CONTRACT: variadic:8 —— contains cv 转发
// CONTRACT: variadic:9 —— index_of
// CONTRACT: variadic:11 —— index_of cv 转发
TEST(VariadicFinal, TypelistCvForwardingNonPolymorphic)
{
  // 编译期断言见文件前部；运行期只读公开常量表达式，锁定 cv 转发非多态面可用。
  const std::size_t n = cxx14::tuple_size<const volatile CvList>::value;
  EXPECT_EQ(3u, n);
  EXPECT_TRUE((cxx14::contains<const CvList, int>::value));
  EXPECT_FALSE((cxx14::contains<volatile CvList, double>::value));
  EXPECT_EQ(2u, (cxx14::index_of<volatile CvList, volatile long>::value));
  EXPECT_EQ(3u, (cxx14::index_of<const volatile CvList, double>::value));
  EXPECT_FALSE(std::is_polymorphic<cxx14::tuple_size<const CvList> >::value);
  EXPECT_FALSE(std::has_virtual_destructor<cxx14::tuple_size<const CvList> >::value);
  EXPECT_TRUE(
    (std::is_base_of<cxx14::tuple_size<CvList>,
                     cxx14::tuple_size<const CvList> >::value));
}

// CONTRACT: variadic:20 —— construct 元信息（arity/value_type/typelist_type/paramN）
// CONTRACT: variadic:12 —— push_front
// CONTRACT: variadic:13 —— push_back
// CONTRACT: variadic:14 —— concat
TEST(VariadicFinal, PublicAccessSurface)
{
  // 公开面：arity/value_type/typelist_type/paramN/lparamN + apply/in_place 可用
  EXPECT_EQ(0, (cxx14::variadic::construct<FinalValue, cxx14::null_type>::arity));
  EXPECT_EQ(1, Construct1::arity);
  EXPECT_EQ(2, Construct2::arity);
  EXPECT_TRUE((std::is_same<Construct2::value_type, FinalValue>::value));
  EXPECT_TRUE((std::is_same<Construct2::param1, const int&>::value));
  EXPECT_TRUE((std::is_same<Construct2::lparam1, int&>::value));

  // 左值族经公开 apply 调用：结果与右值族一致，且不要求目标可派生/final 之外的属性
  int a = 21;
  int b = 22;
  FinalValue* p =
    cxx14::variadic::construct<FinalValue,
                               cxx14::typelist<int,
                                               cxx14::typelist<int,
                                                               cxx14::null_type> > >::
      apply(a, b);
  ASSERT_TRUE(p != 0);
  EXPECT_EQ(21, p->a);
  EXPECT_EQ(22, p->b);
  delete p;

  // typelist 公开变换可用（push_front/push_back/concat 的 ::type 公开）
  typedef cxx14::push_back<CvList, double>::type Pushed;
  typedef cxx14::concat<CvList, cxx14::typelist<double> >::type Joined;
  EXPECT_EQ(4u, cxx14::tuple_size<Pushed>::value);
  EXPECT_EQ(4u, cxx14::tuple_size<Joined>::value);
  EXPECT_TRUE((std::is_same<
               cxx14::tuple_element<3, Pushed>::type, double>::value));
  EXPECT_TRUE((std::is_same<
               cxx14::tuple_element<3, Joined>::type, double>::value));

  // 非多态/无虚析构 trait 在运行期再次可读（同一公开 trait 面）
  EXPECT_FALSE(std::is_polymorphic<Construct2>::value);
  EXPECT_FALSE(std::has_virtual_destructor<Construct2>::value);
  EXPECT_FALSE(std::is_final<Construct2>::value);
}

} // namespace
