// ===========================================================================
// src/tests/unit/functional/invoke_volatile_pmd_test.cpp
//
// 契约簇：INVOKE(成员数据指针, volatile/const volatile 对象/指针/refwrap)。
// 标准依据：C++14 [func.require]/1——f 为成员数据指针、t1 不满足前两条时
//   `(*t1).*f`；结果类型为「成员类型 cv + 对象 cv」限定的 _Res 左值引用：
//     INVOKE(pmd, volatile C&)        -> volatile R&
//     INVOKE(pmd, const volatile C&)  -> const volatile R&
//     INVOKE(pmd, volatile C*)        -> volatile R&（(*t1).*f）
//     INVOKE(pmd, reference_wrapper<...>) 同对象 cv 合并
// 缺陷背景：A-R4-FUNCTIONAL-002（P3）——invoke.hpp 的 `_Memobj_ref` 只有
//   const 分支，volatile 对象落到未定义的主模板 → invoke/mem_fn/ref(pmd) 硬错；
//   reference_wrapper.hpp 的 `_Refwrap_pmd_cv` 又把 volatile 丢掉。
// 黑盒：只 include 模块聚合头；不写内部类型名。
// ===========================================================================

#include <gtest/gtest.h>

#include <cxx14/functional/functional.hpp>

namespace
{

struct C
{
  int m;
  const int cm;
  int vm;

  C() : m(1), cm(2), vm(3) {}

  int get() const { return vm; }
  int get_volatile() volatile { return vm; }
};

// C++98 无 decltype：由 `T&` 形参反推表达式引用的**精确 cv 类型**，再与
// 期望类型比较（黑盒可用的“结果类型”探针）。
template <typename T>
struct cv_kind
{
  enum
  {
    value = 0 // 未登记
  };
};

template <>
struct cv_kind<int>
{
  enum
  {
    value = 1 // int
  };
};

template <>
struct cv_kind<const int>
{
  enum
  {
    value = 2 // const int
  };
};

template <>
struct cv_kind<volatile int>
{
  enum
  {
    value = 3 // volatile int
  };
};

template <>
struct cv_kind<const volatile int>
{
  enum
  {
    value = 4 // const volatile int
  };
};

template <typename T>
int deduce_cv(T &)
{
  return cv_kind<T>::value;
}

} // namespace

// ---------------------------------------------------------------------------
// invoke(pmd, 对象/指针) 全 cv 形态：结果类型 + 读写语义
// ---------------------------------------------------------------------------
TEST(FunctionalInvokeVolatilePmd, InvokeObjectFormsTypes)
{
  volatile C __vo;
  const volatile C __cvo;
  const C __co;
  C __o;
  int C::*__pmd = &C::m;
  const int C::*__cmp = &C::cm;

  // const / 非 const 回归
  EXPECT_EQ(1, deduce_cv(cxx14::invoke(__pmd, __o)));
  EXPECT_EQ(2, deduce_cv(cxx14::invoke(__pmd, __co)));

  // volatile / const volatile 对象（A-R4-FUNCTIONAL-002 核心）
  EXPECT_EQ(3, deduce_cv(cxx14::invoke(__pmd, __vo)));
  EXPECT_EQ(4, deduce_cv(cxx14::invoke(__cmp, __vo))); // 成员 const + 对象 volatile
  EXPECT_EQ(4, deduce_cv(cxx14::invoke(__pmd, __cvo)));
  EXPECT_EQ(4, deduce_cv(cxx14::invoke(__cmp, __cvo)));

  // 指针形态：(*t1).*f（指针顶层 cv 不参与结果 cv）
  volatile C *__vp = &__vo;
  const volatile C *__cvp = &__cvo;
  const C *__cp = &__co;
  C *__p = &__o;
  EXPECT_EQ(1, deduce_cv(cxx14::invoke(__pmd, __p)));
  EXPECT_EQ(2, deduce_cv(cxx14::invoke(__pmd, __cp)));
  EXPECT_EQ(3, deduce_cv(cxx14::invoke(__pmd, __vp)));
  EXPECT_EQ(4, deduce_cv(cxx14::invoke(__cmp, __vp)));
  EXPECT_EQ(4, deduce_cv(cxx14::invoke(__pmd, __cvp)));
  EXPECT_EQ(4, deduce_cv(cxx14::invoke(__cmp, __cvp)));
}

TEST(FunctionalInvokeVolatilePmd, InvokeObjectFormsReadWrite)
{
  volatile C __vo;
  int C::*__pmd = &C::m;

  // 结果可绑定到 volatile int& 并可读写（访问语义正确的可观察证据）
  volatile int &__r = cxx14::invoke(__pmd, __vo);
  EXPECT_EQ(1, (int)__r);
  __r = 42;
  EXPECT_EQ(42, (int)__vo.m);

  cxx14::invoke(__pmd, __vo) = 43;
  EXPECT_EQ(43, (int)__vo.m);

  // const volatile：只读
  const volatile C __cvo;
  const volatile int &__cr = cxx14::invoke(__pmd, __cvo);
  EXPECT_EQ(1, (int)__cr);
}

// ---------------------------------------------------------------------------
// mem_fn(pmd) 数据分支：对象 / 指针 / refwrap 临时对象
// ---------------------------------------------------------------------------
TEST(FunctionalInvokeVolatilePmd, MemFnDataVolatileForms)
{
  volatile C __vo;
  const volatile C __cvo;
  const C __co;
  C __o;
  int C::*__pmd = &C::m;

  EXPECT_EQ(1, deduce_cv(cxx14::mem_fn(__pmd)(__o)));
  EXPECT_EQ(2, deduce_cv(cxx14::mem_fn(__pmd)(__co)));
  EXPECT_EQ(3, deduce_cv(cxx14::mem_fn(__pmd)(__vo)));
  EXPECT_EQ(4, deduce_cv(cxx14::mem_fn(__pmd)(__cvo)));

  volatile C *__vp = &__vo;
  const volatile C *__cvp = &__cvo;
  EXPECT_EQ(3, deduce_cv(cxx14::mem_fn(__pmd)(__vp)));
  EXPECT_EQ(4, deduce_cv(cxx14::mem_fn(__pmd)(__cvp)));

  EXPECT_EQ(3, deduce_cv(cxx14::mem_fn(__pmd)(cxx14::ref(__vo))));
  EXPECT_EQ(4, deduce_cv(cxx14::mem_fn(__pmd)(cxx14::cref(__cvo))));

  // 读写语义
  cxx14::mem_fn(__pmd)(__vo) = 7;
  EXPECT_EQ(7, (int)__vo.m);
}

// ---------------------------------------------------------------------------
// ref(pmd)（reference_wrapper<PMD>）的 volatile / const volatile 形态
// ---------------------------------------------------------------------------
TEST(FunctionalInvokeVolatilePmd, ReferenceWrapperPmdVolatileForms)
{
  volatile C __vo;
  const volatile C __cvo;
  const C __co;
  C __o;
  int C::*__pmd = &C::m;
  const int C::*__cmp = &C::cm;

  // 具名与临时 wrapper 都用
  cxx14::reference_wrapper<int C::*> __rp(__pmd);
  EXPECT_EQ(1, deduce_cv(__rp(__o)));
  EXPECT_EQ(2, deduce_cv(__rp(__co)));
  EXPECT_EQ(3, deduce_cv(__rp(__vo)));
  EXPECT_EQ(4, deduce_cv(__rp(__cvo)));
  EXPECT_EQ(3, deduce_cv(cxx14::ref(__pmd)(__vo)));
  EXPECT_EQ(4, deduce_cv(cxx14::ref(__pmd)(__cvo)));
  EXPECT_EQ(4, deduce_cv(cxx14::ref(__cmp)(__vo)));
  EXPECT_EQ(4, deduce_cv(cxx14::ref(__cmp)(__cvo)));

  volatile C *__vp = &__vo;
  const volatile C *__cvp = &__cvo;
  EXPECT_EQ(3, deduce_cv(cxx14::ref(__pmd)(__vp)));
  EXPECT_EQ(4, deduce_cv(cxx14::ref(__pmd)(__cvp)));

  // 读写语义（ref(pmd)(volatile C&) 可写）
  cxx14::ref(__pmd)(__vo) = 11;
  EXPECT_EQ(11, (int)__vo.m);
}

// ---------------------------------------------------------------------------
// volatile 成员函数：invoke/mem_fn 对 volatile 对象的 PMF 分派不回归
// ---------------------------------------------------------------------------
TEST(FunctionalInvokeVolatilePmd, VolatileMemberFunction)
{
  volatile C __vo;
  int (C::*__vpmf)() volatile = &C::get_volatile;
  EXPECT_EQ(3, cxx14::invoke(__vpmf, __vo));
  EXPECT_EQ(3, cxx14::mem_fn(__vpmf)(__vo));
  EXPECT_EQ(3, cxx14::ref(__vpmf)(__vo));
}
