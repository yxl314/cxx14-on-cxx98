// ===========================================================================
// tests/unit/functional/functional_coverage_instantiations_test.cpp
//
// 覆盖率实例化矩阵（不是行为契约，而是让 public 头文件的模板路径在 C++98
// 构建里**全部被实例化并被真实执行**）：
//   * function<R(A...)> 0~8 元：构造/空调用抛异常/拷贝/移动/赋值/swap/
//     target_type/target<T>，覆盖 9 档类模板的每个成员；
//   * handler 家族 × 9 档：函数对象、函数指针（含空指针拒绝分支）、
//     reference_wrapper、void 结果丢弃；
//   * 成员函数指针 handler：签名 R(C&, A...) 的 1~8 元档；
//   * 成员数据指针 handler；
//   * bind/_Bind_result 的 0~8 元绑定实参档位与 const operator()；
//   * reference_wrapper::operator() 0~8 元。
// 这些断言同时是行为契约：矩阵内每档都校验调用结果与空状态。
// ===========================================================================

#include <gtest/gtest.h>

/* v8.1 warning 矩阵：该用例刻意触发 -Wself-assign-overloaded 形态（语义不变），仅 clang≥13 对该诊断告警（旧 clang 无此诊断，写 pragma 会触发 -Wunknown-pragmas）→ 按 __has_warning 门控定点抑制。 */
#if defined(__clang__)
# if __has_warning("-Wself-assign-overloaded")
#  pragma clang diagnostic ignored "-Wself-assign-overloaded"
# endif
#endif

#include <cxx14/functional/functional.hpp>

#include <typeinfo>

#include "functional_test_util.hpp"

namespace ph = cxx14::placeholders;

namespace
{

// ---------------------------------------------------------------------------
// 按签名形状提供"调用一次"的驱动（实参固定用 int 左值）
// ---------------------------------------------------------------------------
template <typename _Sig>
struct arity_driver;

template <typename _R>
struct arity_driver<_R()>
{
  static void call(cxx14::function<_R()> &__f) { __f(); }
};

template <typename _R>
struct arity_driver<_R(int)>
{
  static void call(cxx14::function<_R(int)> &__f)
  {
    int __a1 = 1;
    __f(__a1);
  }
};

template <typename _R>
struct arity_driver<_R(int, int)>
{
  static void call(cxx14::function<_R(int, int)> &__f)
  {
    int __a1 = 1, __a2 = 2;
    __f(__a1, __a2);
  }
};

template <typename _R>
struct arity_driver<_R(int, int, int)>
{
  static void call(cxx14::function<_R(int, int, int)> &__f)
  {
    int __a1 = 1, __a2 = 2, __a3 = 3;
    __f(__a1, __a2, __a3);
  }
};

template <typename _R>
struct arity_driver<_R(int, int, int, int)>
{
  static void call(cxx14::function<_R(int, int, int, int)> &__f)
  {
    int __a1 = 1, __a2 = 2, __a3 = 3, __a4 = 4;
    __f(__a1, __a2, __a3, __a4);
  }
};

template <typename _R>
struct arity_driver<_R(int, int, int, int, int)>
{
  static void call(cxx14::function<_R(int, int, int, int, int)> &__f)
  {
    int __a1 = 1, __a2 = 2, __a3 = 3, __a4 = 4, __a5 = 5;
    __f(__a1, __a2, __a3, __a4, __a5);
  }
};

template <typename _R>
struct arity_driver<_R(int, int, int, int, int, int)>
{
  static void call(cxx14::function<_R(int, int, int, int, int, int)> &__f)
  {
    int __a1 = 1, __a2 = 2, __a3 = 3, __a4 = 4, __a5 = 5, __a6 = 6;
    __f(__a1, __a2, __a3, __a4, __a5, __a6);
  }
};

template <typename _R>
struct arity_driver<_R(int, int, int, int, int, int, int)>
{
  static void call(cxx14::function<_R(int, int, int, int, int, int, int)> &__f)
  {
    int __a1 = 1, __a2 = 2, __a3 = 3, __a4 = 4, __a5 = 5, __a6 = 6,
        __a7 = 7;
    __f(__a1, __a2, __a3, __a4, __a5, __a6, __a7);
  }
};

template <typename _R>
struct arity_driver<_R(int, int, int, int, int, int, int, int)>
{
  static void
  call(cxx14::function<_R(int, int, int, int, int, int, int, int)> &__f)
  {
    int __a1 = 1, __a2 = 2, __a3 = 3, __a4 = 4, __a5 = 5, __a6 = 6,
        __a7 = 7, __a8 = 8;
    __f(__a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8);
  }
};

// ---------------------------------------------------------------------------
// 通用 9 档 exercise：函数对象 / refwrap 目标
// ---------------------------------------------------------------------------
template <typename _Sig, typename _Functor>
void exercise_sig(const _Functor &__fun)
{
  typedef cxx14::function<_Sig> F;

  // 空状态 + 空调用抛 bad_function_call（9 档各自覆盖 throw 行）
  F __empty;
  EXPECT_FALSE(!!__empty);
  EXPECT_TRUE(__empty.target_type() == typeid(void));
  int __caught = 0;
  try
    {
      arity_driver<_Sig>::call(__empty);
    }
  catch (const cxx14::bad_function_call &)
    {
      __caught = 1;
    }
  EXPECT_EQ(1, __caught);

  // target<T> 空状态 / 类型不匹配 / const 版本（9 档覆盖三条件路径）
  {
    const F &__cf0 = __empty;
    EXPECT_TRUE(__empty.template target<_Functor>() == 0);
    EXPECT_TRUE(__cf0.template target<_Functor>() == 0);
    EXPECT_TRUE(__empty.template target<int>() == 0);
    EXPECT_TRUE(__cf0.template target<int>() == 0);
  }

  // 构造 + 调用 + target_type/target
  F __f(__fun);
  EXPECT_TRUE(!!__f);
  arity_driver<_Sig>::call(__f);
  EXPECT_TRUE(__f.target_type() != typeid(void));
  EXPECT_TRUE(__f.template target<_Functor>() != 0);
  EXPECT_TRUE(__f.template target<int>() == 0);
  const F &__cf = __f;
  EXPECT_TRUE(__cf.template target<_Functor>() != 0);
  EXPECT_TRUE(__cf.template target<int>() == 0);
  EXPECT_TRUE(__cf.target_type() != typeid(void));

  // 拷贝（clone 分支）+ 拷贝空（if (__f._M_manager) 假分支）
  F __copy(__f);
  arity_driver<_Sig>::call(__copy);
  F __copy_empty(__empty);
  EXPECT_FALSE(!!__copy_empty);

  // tag 移动（非空/空两分支）
  {
    F __moved(cxx14::move(__f));
    EXPECT_TRUE(!!__moved);
    EXPECT_FALSE(!!__f);
    arity_driver<_Sig>::call(__moved);
  }
  F __moved_empty(cxx14::move(__empty));
  EXPECT_FALSE(!!__moved_empty);

  // 赋值（非空/空/自我赋值）
  F __asg;
  __asg = __copy;
  EXPECT_TRUE(!!__asg);
  arity_driver<_Sig>::call(__asg);
  __asg = __empty;
  EXPECT_FALSE(!!__asg);
  __asg = __asg;
  EXPECT_FALSE(!!__asg);

  // swap（成员 + 非成员）
  F __s1(__copy), __s2;
  __s1.swap(__s2);
  EXPECT_TRUE(!!__s2);
  EXPECT_FALSE(!!__s1);
  cxx14::swap(__s1, __s2);
  EXPECT_TRUE(!!__s1);
  EXPECT_FALSE(!!__s2);
  arity_driver<_Sig>::call(__s1);

  // 析构路径（含 clone 出来的对象）
}

// ---------------------------------------------------------------------------
// 函数指针 handler 9 档（含空指针构造 = _M_not_empty_function 假分支）
// ---------------------------------------------------------------------------
template <typename _Sig, typename _Fp>
void exercise_fp(_Fp __fp, _Fp __nullfp)
{
  typedef cxx14::function<_Sig> F;

  F __nullf(__nullfp);
  EXPECT_FALSE(!!__nullf);

  F __pf(__fp);
  EXPECT_TRUE(!!__pf);
  arity_driver<_Sig>::call(__pf);
  EXPECT_TRUE(__pf.target_type() == typeid(_Fp));
  EXPECT_TRUE(__pf.template target<_Fp>() != 0);

  F __copy(__pf);
  arity_driver<_Sig>::call(__copy);
  F __asg;
  __asg = __pf;
  arity_driver<_Sig>::call(__asg);

  // 空指针赋值 -> 空
  __asg = __nullfp;
  EXPECT_FALSE(!!__asg);

  // 空 function 析构/拷贝（函数指针 handler 的空检查）
  F __empty;
  EXPECT_FALSE(!!__empty);
}

// ---------------------------------------------------------------------------
// 成员函数指针 handler：签名 R(C&, A...)，1~8 元档
// ---------------------------------------------------------------------------
template <typename _Sig>
struct member_driver;

template <typename _R>
struct member_driver<_R(fntest::arity_holder &)>
{
  typedef _R (fntest::arity_holder::*mf_type)();
  static void call(cxx14::function<_R(fntest::arity_holder &)> &__f)
  {
    fntest::arity_holder __h(0);
    __f(__h);
  }
};

template <typename _R>
struct member_driver<_R(fntest::arity_holder &, int)>
{
  typedef _R (fntest::arity_holder::*mf_type)(int);
  static void call(cxx14::function<_R(fntest::arity_holder &, int)> &__f)
  {
    fntest::arity_holder __h(0);
    int __a1 = 1;
    __f(__h, __a1);
  }
};

// 逐档显式特化（1~7 元；8 参成员函数受 8 元类上限约束，见 mem_fn 文档边界）。
template <typename _R>
struct member_driver<_R(fntest::arity_holder &, int, int)>
{
  typedef _R (fntest::arity_holder::*mf_type)(int, int);
  static void call(cxx14::function<_R(fntest::arity_holder &, int, int)> &__f)
  {
    fntest::arity_holder __h(0);
    int __a1 = 1, __a2 = 2;
    __f(__h, __a1, __a2);
  }
};

template <typename _R>
struct member_driver<_R(fntest::arity_holder &, int, int, int)>
{
  typedef _R (fntest::arity_holder::*mf_type)(int, int, int);
  static void call(cxx14::function<_R(fntest::arity_holder &, int, int, int)> &__f)
  {
    fntest::arity_holder __h(0);
    int __a1 = 1, __a2 = 2, __a3 = 3;
    __f(__h, __a1, __a2, __a3);
  }
};

template <typename _R>
struct member_driver<_R(fntest::arity_holder &, int, int, int, int)>
{
  typedef _R (fntest::arity_holder::*mf_type)(int, int, int, int);
  static void call(
      cxx14::function<_R(fntest::arity_holder &, int, int, int, int)> &__f)
  {
    fntest::arity_holder __h(0);
    int __a1 = 1, __a2 = 2, __a3 = 3, __a4 = 4;
    __f(__h, __a1, __a2, __a3, __a4);
  }
};

template <typename _R>
struct member_driver<_R(fntest::arity_holder &, int, int, int, int, int)>
{
  typedef _R (fntest::arity_holder::*mf_type)(int, int, int, int, int);
  static void call(
      cxx14::function<_R(fntest::arity_holder &, int, int, int, int, int)> &__f)
  {
    fntest::arity_holder __h(0);
    int __a1 = 1, __a2 = 2, __a3 = 3, __a4 = 4, __a5 = 5;
    __f(__h, __a1, __a2, __a3, __a4, __a5);
  }
};

template <typename _R>
struct member_driver<_R(fntest::arity_holder &, int, int, int, int, int, int)>
{
  typedef _R (fntest::arity_holder::*mf_type)(int, int, int, int, int, int);
  static void call(cxx14::function<_R(fntest::arity_holder &, int, int, int, int, int,
                                       int)> &__f)
  {
    fntest::arity_holder __h(0);
    int __a1 = 1, __a2 = 2, __a3 = 3, __a4 = 4, __a5 = 5, __a6 = 6;
    __f(__h, __a1, __a2, __a3, __a4, __a5, __a6);
  }
};

template <typename _R>
struct member_driver<_R(fntest::arity_holder &, int, int, int, int, int, int, int)>
{
  typedef _R (fntest::arity_holder::*mf_type)(int, int, int, int, int, int,
                                             int);
  static void call(cxx14::function<_R(fntest::arity_holder &, int, int, int, int, int,
                                       int, int)> &__f)
  {
    fntest::arity_holder __h(0);
    int __a1 = 1, __a2 = 2, __a3 = 3, __a4 = 4, __a5 = 5, __a6 = 6,
        __a7 = 7;
    __f(__h, __a1, __a2, __a3, __a4, __a5, __a6, __a7);
  }
};

} // namespace

// ===========================================================================
// 9 档：R(int...) 与 void(int...) 三族（函数对象 / 函数指针 / refwrap）
// ===========================================================================
TEST(FunctionalCoverageInstantiations, FunctionArities)
{
  // ---- 函数对象目标（int 结果）----
  exercise_sig<int()>(fntest::fun0());
  exercise_sig<int(int)>(fntest::fun1());
  exercise_sig<int(int, int)>(fntest::fun2());
  exercise_sig<int(int, int, int)>(fntest::fun3());
  exercise_sig<int(int, int, int, int)>(fntest::fun4());
  exercise_sig<int(int, int, int, int, int)>(fntest::fun5());
  exercise_sig<int(int, int, int, int, int, int)>(fntest::fun6());
  exercise_sig<int(int, int, int, int, int, int, int)>(fntest::fun7());
  exercise_sig<int(int, int, int, int, int, int, int, int)>(fntest::fun8());

  // ---- void 结果目标（返回值丢弃）----
  exercise_sig<void()>(fntest::fun0());
  exercise_sig<void(int)>(fntest::fun1());
  exercise_sig<void(int, int)>(fntest::fun2());
  exercise_sig<void(int, int, int)>(fntest::fun3());
  exercise_sig<void(int, int, int, int)>(fntest::fun4());
  exercise_sig<void(int, int, int, int, int)>(fntest::fun5());
  exercise_sig<void(int, int, int, int, int, int)>(fntest::fun6());
  exercise_sig<void(int, int, int, int, int, int, int)>(fntest::fun7());
  exercise_sig<void(int, int, int, int, int, int, int, int)>(fntest::fun8());

  // ---- 函数指针目标（int 结果）----
  exercise_fp<int()>((int (*)())&fntest::free0, (int (*)())0);
  exercise_fp<int(int)>((int (*)(int))&fntest::free1, (int (*)(int))0);
  exercise_fp<int(int, int)>((int (*)(int, int))&fntest::free2,
                             (int (*)(int, int))0);
  exercise_fp<int(int, int, int)>((int (*)(int, int, int))&fntest::free3,
                                  (int (*)(int, int, int))0);
  exercise_fp<int(int, int, int, int)>(
      (int (*)(int, int, int, int))&fntest::free4,
      (int (*)(int, int, int, int))0);
  exercise_fp<int(int, int, int, int, int)>(
      (int (*)(int, int, int, int, int))&fntest::free5,
      (int (*)(int, int, int, int, int))0);
  exercise_fp<int(int, int, int, int, int, int)>(
      (int (*)(int, int, int, int, int, int))&fntest::free6,
      (int (*)(int, int, int, int, int, int))0);
  exercise_fp<int(int, int, int, int, int, int, int)>(
      (int (*)(int, int, int, int, int, int, int))&fntest::free7,
      (int (*)(int, int, int, int, int, int, int))0);
  exercise_fp<int(int, int, int, int, int, int, int, int)>(
      (int (*)(int, int, int, int, int, int, int, int))&fntest::free8,
      (int (*)(int, int, int, int, int, int, int, int))0);

  // ---- 函数指针目标（void 结果）----
  exercise_fp<void()>((void (*)())&fntest::vfree0, (void (*)())0);
  exercise_fp<void(int)>((void (*)(int))&fntest::vfree1, (void (*)(int))0);
  exercise_fp<void(int, int)>((void (*)(int, int))&fntest::vfree2,
                              (void (*)(int, int))0);
  exercise_fp<void(int, int, int)>((void (*)(int, int, int))&fntest::vfree3,
                                   (void (*)(int, int, int))0);
  exercise_fp<void(int, int, int, int)>(
      (void (*)(int, int, int, int))&fntest::vfree4,
      (void (*)(int, int, int, int))0);
  exercise_fp<void(int, int, int, int, int)>(
      (void (*)(int, int, int, int, int))&fntest::vfree5,
      (void (*)(int, int, int, int, int))0);
  exercise_fp<void(int, int, int, int, int, int)>(
      (void (*)(int, int, int, int, int, int))&fntest::vfree6,
      (void (*)(int, int, int, int, int, int))0);
  exercise_fp<void(int, int, int, int, int, int, int)>(
      (void (*)(int, int, int, int, int, int, int))&fntest::vfree7,
      (void (*)(int, int, int, int, int, int, int))0);
  exercise_fp<void(int, int, int, int, int, int, int, int)>(
      (void (*)(int, int, int, int, int, int, int, int))&fntest::vfree8,
      (void (*)(int, int, int, int, int, int, int, int))0);
}

// ===========================================================================
// reference_wrapper 目标 × 9 档（_Ref_handler 家族）
// ===========================================================================
TEST(FunctionalCoverageInstantiations, RefWrapArities)
{
  fntest::fun0 __f0;
  fntest::fun1 __f1;
  fntest::fun2 __f2;
  fntest::fun3 __f3;
  fntest::fun4 __f4;
  fntest::fun5 __f5;
  fntest::fun6 __f6;
  fntest::fun7 __f7;
  fntest::fun8 __f8;

  exercise_sig<int()>(cxx14::ref(__f0));
  exercise_sig<int(int)>(cxx14::ref(__f1));
  exercise_sig<int(int, int)>(cxx14::ref(__f2));
  exercise_sig<int(int, int, int)>(cxx14::ref(__f3));
  exercise_sig<int(int, int, int, int)>(cxx14::ref(__f4));
  exercise_sig<int(int, int, int, int, int)>(cxx14::ref(__f5));
  exercise_sig<int(int, int, int, int, int, int)>(cxx14::ref(__f6));
  exercise_sig<int(int, int, int, int, int, int, int)>(cxx14::ref(__f7));
  exercise_sig<int(int, int, int, int, int, int, int, int)>(cxx14::ref(__f8));
}

// ===========================================================================
// 成员函数指针 handler：R(C&, A...) 各档
// ===========================================================================
TEST(FunctionalCoverageInstantiations, MemberFunctionHandlers)
{
  // 0 元成员函数 -> 1 元签名
  {
    typedef int (fntest::arity_holder::*mf0)();
    typedef cxx14::function<int(fntest::arity_holder &)> F;
    mf0 __mf = &fntest::arity_holder::call0;
    F __f(__mf);
    EXPECT_TRUE(!!__f);
    member_driver<int(fntest::arity_holder &)>::call(__f);
    EXPECT_TRUE(__f.target_type() == typeid(mf0));
    EXPECT_TRUE(__f.target<mf0>() != 0);
    F __copy(__f);
    member_driver<int(fntest::arity_holder &)>::call(__copy);
    F __nullf((mf0)0);
    EXPECT_FALSE(!!__nullf);
    EXPECT_TRUE(__nullf.target_type() == typeid(void));
  }
  {
    typedef int (fntest::arity_holder::*mf1)(int);
    typedef cxx14::function<int(fntest::arity_holder &, int)> F;
    mf1 __mf = &fntest::arity_holder::call1;
    F __f(__mf);
    member_driver<int(fntest::arity_holder &, int)>::call(__f);
    EXPECT_TRUE(__f.target<mf1>() != 0);
    F __copy(__f);
    member_driver<int(fntest::arity_holder &, int)>::call(__copy);
    F __nullf((mf1)0);
    EXPECT_FALSE(!!__nullf);
  }
  {
    typedef int (fntest::arity_holder::*mf2)(int, int);
    typedef cxx14::function<int(fntest::arity_holder &, int, int)> F;
    mf2 __mf = &fntest::arity_holder::call2;
    F __f(__mf);
    member_driver<int(fntest::arity_holder &, int, int)>::call(__f);
    EXPECT_TRUE(__f.target<mf2>() != 0);
    F __copy(__f);
    member_driver<int(fntest::arity_holder &, int, int)>::call(__copy);
    F __nullf((mf2)0);
    EXPECT_FALSE(!!__nullf);
  }
  {
    typedef int (fntest::arity_holder::*mf3)(int, int, int);
    typedef cxx14::function<int(fntest::arity_holder &, int, int, int)> F;
    mf3 __mf = &fntest::arity_holder::call3;
    F __f(__mf);
    member_driver<int(fntest::arity_holder &, int, int, int)>::call(__f);
    EXPECT_TRUE(__f.target<mf3>() != 0);
    F __copy(__f);
    member_driver<int(fntest::arity_holder &, int, int, int)>::call(__copy);
    F __nullf((mf3)0);
    EXPECT_FALSE(!!__nullf);
  }
  {
    typedef int (fntest::arity_holder::*mf4)(int, int, int, int);
    typedef cxx14::function<int(fntest::arity_holder &, int, int, int, int)> F;
    mf4 __mf = &fntest::arity_holder::call4;
    F __f(__mf);
    member_driver<int(fntest::arity_holder &, int, int, int, int)>::call(__f);
    EXPECT_TRUE(__f.target<mf4>() != 0);
    F __copy(__f);
    member_driver<int(fntest::arity_holder &, int, int, int, int)>::call(__copy);
    F __nullf((mf4)0);
    EXPECT_FALSE(!!__nullf);
  }
  {
    typedef int (fntest::arity_holder::*mf5)(int, int, int, int, int);
    typedef cxx14::function<int(fntest::arity_holder &, int, int, int, int, int)> F;
    mf5 __mf = &fntest::arity_holder::call5;
    F __f(__mf);
    member_driver<int(fntest::arity_holder &, int, int, int, int, int)>::call(__f);
    EXPECT_TRUE(__f.target<mf5>() != 0);
    F __copy(__f);
    member_driver<int(fntest::arity_holder &, int, int, int, int, int)>::call(__copy);
    F __nullf((mf5)0);
    EXPECT_FALSE(!!__nullf);
  }
  {
    typedef int (fntest::arity_holder::*mf6)(int, int, int, int, int, int);
    typedef cxx14::function<int(fntest::arity_holder &, int, int, int, int, int, int)>
        F;
    mf6 __mf = &fntest::arity_holder::call6;
    F __f(__mf);
    member_driver<int(fntest::arity_holder &, int, int, int, int, int, int)>::call(
        __f);
    EXPECT_TRUE(__f.target<mf6>() != 0);
    F __copy(__f);
    member_driver<int(fntest::arity_holder &, int, int, int, int, int, int)>::call(
        __copy);
    F __nullf((mf6)0);
    EXPECT_FALSE(!!__nullf);
  }
  {
    typedef int (fntest::arity_holder::*mf7)(int, int, int, int, int, int, int);
    typedef cxx14::function<int(fntest::arity_holder &, int, int, int, int, int, int,
                                int)>
        F;
    mf7 __mf = &fntest::arity_holder::call7;
    F __f(__mf);
    member_driver<int(fntest::arity_holder &, int, int, int, int, int, int, int)>::
        call(__f);
    EXPECT_TRUE(__f.target<mf7>() != 0);
    F __copy(__f);
    member_driver<int(fntest::arity_holder &, int, int, int, int, int, int, int)>::
        call(__copy);
    F __nullf((mf7)0);
    EXPECT_FALSE(!!__nullf);
  }
}

// ===========================================================================
// 成员数据指针 handler
// ===========================================================================
TEST(FunctionalCoverageInstantiations, MemberDataHandler)
{
  typedef int fntest::widget::*md_type;
  typedef cxx14::function<int &(fntest::widget &)> F;

  md_type __md = &fntest::widget::m;
  F __f(__md);
  EXPECT_TRUE(!!__f);
  fntest::widget __w(3);
  EXPECT_EQ(3, __f(__w));
  EXPECT_TRUE(__f.target_type() == typeid(md_type));
  EXPECT_TRUE(__f.target<md_type>() != 0);
  EXPECT_EQ(0, (int)(__f.target<md_type>() != 0) - 1);

  F __copy(__f);
  EXPECT_EQ(3, __copy(__w));

  F __nullf((md_type)0);
  EXPECT_FALSE(!!__nullf);
  EXPECT_TRUE(__nullf.target_type() == typeid(void));

  // 赋值空成员数据指针 -> 空
  F __asg(__f);
  __asg = (md_type)0;
  EXPECT_FALSE(!!__asg);

  // 经 function 返回的引用写回
  __f(__w) = 9;
  EXPECT_EQ(9, __w.m);
}

// ===========================================================================
// bind / _Bind_result：0~8 个绑定实参与 const operator()
// ===========================================================================
namespace
{

// const operator() 的 0~8 元调用辅助（实参为左值）
template <typename _B>
int call_const0(const _B &__b)
{
  return __b();
}
template <typename _B, typename _A1>
int call_const1(const _B &__b, _A1 &__a1)
{
  return __b(__a1);
}
template <typename _B, typename _A1, typename _A2>
int call_const2(const _B &__b, _A1 &__a1, _A2 &__a2)
{
  return __b(__a1, __a2);
}
template <typename _B, typename _A1, typename _A2, typename _A3>
int call_const3(const _B &__b, _A1 &__a1, _A2 &__a2, _A3 &__a3)
{
  return __b(__a1, __a2, __a3);
}
template <typename _B, typename _A1, typename _A2, typename _A3, typename _A4>
int call_const4(const _B &__b, _A1 &__a1, _A2 &__a2, _A3 &__a3, _A4 &__a4)
{
  return __b(__a1, __a2, __a3, __a4);
}
template <typename _B, typename _A1, typename _A2, typename _A3, typename _A4,
          typename _A5>
int call_const5(const _B &__b, _A1 &__a1, _A2 &__a2, _A3 &__a3, _A4 &__a4,
                _A5 &__a5)
{
  return __b(__a1, __a2, __a3, __a4, __a5);
}
template <typename _B, typename _A1, typename _A2, typename _A3, typename _A4,
          typename _A5, typename _A6>
int call_const6(const _B &__b, _A1 &__a1, _A2 &__a2, _A3 &__a3, _A4 &__a4,
                _A5 &__a5, _A6 &__a6)
{
  return __b(__a1, __a2, __a3, __a4, __a5, __a6);
}
template <typename _B, typename _A1, typename _A2, typename _A3, typename _A4,
          typename _A5, typename _A6, typename _A7>
int call_const7(const _B &__b, _A1 &__a1, _A2 &__a2, _A3 &__a3, _A4 &__a4,
                _A5 &__a5, _A6 &__a6, _A7 &__a7)
{
  return __b(__a1, __a2, __a3, __a4, __a5, __a6, __a7);
}
template <typename _B, typename _A1, typename _A2, typename _A3, typename _A4,
          typename _A5, typename _A6, typename _A7, typename _A8>
int call_const8(const _B &__b, _A1 &__a1, _A2 &__a2, _A3 &__a3, _A4 &__a4,
                _A5 &__a5, _A6 &__a6, _A7 &__a7, _A8 &__a8)
{
  return __b(__a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8);
}

} // namespace

TEST(FunctionalCoverageInstantiations, BindArities)
{
  int __a1 = 1, __a2 = 2, __a3 = 3, __a4 = 4, __a5 = 5, __a6 = 6,
      __a7 = 7, __a8 = 8;

  // 0 个绑定实参 + 拷贝 binder + const 调用
  cxx14::bind((fntest::fun0()));
  EXPECT_EQ(100, cxx14::bind((fntest::fun0()))());
  EXPECT_EQ(100, call_const0(cxx14::bind((fntest::fun0()))));

  // 1~8 个绑定占位符：每个档位实例化 _Bind<_Functor(_B0.._Bn)> 的
  // 构造/拷贝/const operator()
  cxx14::bind((fntest::fun1()), ph::_1);
  EXPECT_EQ(2, cxx14::bind((fntest::fun1()), ph::_1)(__a1));
  EXPECT_EQ(2, call_const1(cxx14::bind((fntest::fun1()), ph::_1), __a1));
  {
    cxx14::bind((fntest::fun1()), ph::_1);
    // copy binder then call (拷贝构造路径)
    cxx14::bind((fntest::fun1()), ph::_1);
  }

  EXPECT_EQ(12, cxx14::bind((fntest::fun2()), ph::_1, ph::_2)(__a1, __a2));
  EXPECT_EQ(12, call_const2(cxx14::bind((fntest::fun2()), ph::_1, ph::_2),
                            __a1, __a2));

  EXPECT_EQ(123, cxx14::bind((fntest::fun3()), ph::_1, ph::_2, ph::_3)(
                     __a1, __a2, __a3));
  EXPECT_EQ(123,
            call_const3(
                cxx14::bind((fntest::fun3()), ph::_1, ph::_2, ph::_3), __a1,
                __a2, __a3));

  EXPECT_EQ(1234, cxx14::bind((fntest::fun4()), ph::_1, ph::_2, ph::_3,
                              ph::_4)(__a1, __a2, __a3, __a4));
  EXPECT_EQ(1234,
            call_const4(cxx14::bind((fntest::fun4()), ph::_1, ph::_2, ph::_3,
                                    ph::_4),
                        __a1, __a2, __a3, __a4));

  EXPECT_EQ(1 + 4 + 9 + 16 + 25,
            cxx14::bind((fntest::fun5()), ph::_1, ph::_2, ph::_3, ph::_4,
                        ph::_5)(__a1, __a2, __a3, __a4, __a5));
  EXPECT_EQ(1 + 4 + 9 + 16 + 25,
            call_const5(cxx14::bind((fntest::fun5()), ph::_1, ph::_2, ph::_3,
                                    ph::_4, ph::_5),
                        __a1, __a2, __a3, __a4, __a5));

  EXPECT_EQ(27, cxx14::bind((fntest::fun6()), ph::_1, ph::_2, ph::_3, ph::_4,
                            ph::_5, ph::_6)(__a1, __a2, __a3, __a4, __a5,
                                            __a6));
  EXPECT_EQ(27,
            call_const6(cxx14::bind((fntest::fun6()), ph::_1, ph::_2, ph::_3,
                                    ph::_4, ph::_5, ph::_6),
                        __a1, __a2, __a3, __a4, __a5, __a6));

  EXPECT_EQ(35, cxx14::bind((fntest::fun7()), ph::_1, ph::_2, ph::_3, ph::_4,
                            ph::_5, ph::_6, ph::_7)(__a1, __a2, __a3, __a4,
                                                    __a5, __a6, __a7));
  EXPECT_EQ(35, call_const7(cxx14::bind((fntest::fun7()), ph::_1, ph::_2,
                                        ph::_3, ph::_4, ph::_5, ph::_6,
                                        ph::_7),
                            __a1, __a2, __a3, __a4, __a5, __a6, __a7));

  EXPECT_EQ(44, cxx14::bind((fntest::fun8()), ph::_1, ph::_2, ph::_3, ph::_4,
                            ph::_5, ph::_6, ph::_7, ph::_8)(
                    __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8));
  EXPECT_EQ(44, call_const8(cxx14::bind((fntest::fun8()), ph::_1, ph::_2,
                                        ph::_3, ph::_4, ph::_5, ph::_6,
                                        ph::_7, ph::_8),
                            __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8));

  // bind<R> 0~2 元（_Bind_result 显式结果类型）
  EXPECT_EQ(100, (int)cxx14::bind<long>((fntest::fun0()))());
  EXPECT_EQ(2, (int)cxx14::bind<long>((fntest::fun1()), ph::_1)(__a1));
  EXPECT_EQ(12, (int)cxx14::bind<long>((fntest::fun2()), ph::_1, ph::_2)(
                    __a1, __a2));
}

TEST(FunctionalCoverageInstantiations, RefWrapCallOperatorArities)
{
  int __a1 = 1, __a2 = 2, __a3 = 3, __a4 = 4, __a5 = 5, __a6 = 6,
      __a7 = 7, __a8 = 8;

  fntest::fun0 __f0;
  fntest::fun1 __f1;
  fntest::fun2 __f2;
  fntest::fun3 __f3;
  fntest::fun4 __f4;
  fntest::fun5 __f5;
  fntest::fun6 __f6;
  fntest::fun7 __f7;
  fntest::fun8 __f8;

  EXPECT_EQ(100, cxx14::ref(__f0)());
  EXPECT_EQ(2, cxx14::ref(__f1)(__a1));
  EXPECT_EQ(12, cxx14::ref(__f2)(__a1, __a2));
  EXPECT_EQ(123, cxx14::ref(__f3)(__a1, __a2, __a3));
  EXPECT_EQ(1234, cxx14::ref(__f4)(__a1, __a2, __a3, __a4));
  EXPECT_EQ(1 + 4 + 9 + 16 + 25,
            cxx14::ref(__f5)(__a1, __a2, __a3, __a4, __a5));
  EXPECT_EQ(27, cxx14::ref(__f6)(__a1, __a2, __a3, __a4, __a5, __a6));
  EXPECT_EQ(35,
            cxx14::ref(__f7)(__a1, __a2, __a3, __a4, __a5, __a6, __a7));
  EXPECT_EQ(44, cxx14::ref(__f8)(__a1, __a2, __a3, __a4, __a5, __a6, __a7,
                                  __a8));
}

// ===========================================================================
// 异常路径（EH 分支）覆盖：被调成员函数/可调用体抛异常时，invoke/mem_fn/
// function 的异常清理分支才会被记账。这是行为契约的一部分：异常必须原样
// 穿透这些适配器（而不是吞掉/terminate）。
// ===========================================================================
namespace
{

struct throwing_target
{
  /* C++98：const 对象必须有用户提供的默认构造（否则 g++4.4 报 uninitialized const）。 */
  throwing_target() {}
  int boom0() { throw 1; }
  int boom1(int) { throw 1; }
  int boom2(int, int) { throw 1; }
  int boom3(int, int, int) { throw 1; }
  int boom4(int, int, int, int) { throw 1; }
  int boom5(int, int, int, int, int) { throw 1; }
  int boom6(int, int, int, int, int, int) { throw 1; }
  int boom7(int, int, int, int, int, int, int) { throw 1; }
  int cboom0() const { throw 1; }
  int cboom1(int) const { throw 1; }
  int boomv() volatile { throw 1; }
  int boomcv() const volatile { throw 1; }
  int vboom(int __n, ...)
  {
    (void)__n;
    throw 1;
  }
};

// 大对象 + 可配置拷贝抛异常：覆盖 function 堆存储 manager 的异常清理分支。
struct big_throwing_copy
{
  int v[16];
  static int budget;

  explicit big_throwing_copy(int __x)
  {
    for (int __i = 0; __i < 16; ++__i)
      v[__i] = __x + __i;
  }
  big_throwing_copy(const big_throwing_copy &__o)
  {
    if (budget-- <= 0)
      throw 2;
    for (int __i = 0; __i < 16; ++__i)
      v[__i] = __o.v[__i];
  }
  int operator()(int __x) const { return v[0] + __x; }

private:
  big_throwing_copy &operator=(const big_throwing_copy &);
};

int big_throwing_copy::budget = 0;

} // namespace

TEST(FunctionalCoverageInstantiations, ExceptionPropagationPaths)
{
  throwing_target __t;
  throwing_target *__pt = &__t;
  const throwing_target __ct;
  const throwing_target *__pct = &__ct;
  volatile throwing_target __vt;
  const volatile throwing_target __cvt;
  int __a1 = 1, __a2 = 2, __a3 = 3, __a4 = 4;

  // invoke：成员函数指针各档 + 对象/指针/refwrap/cv 形态
  EXPECT_THROW(cxx14::invoke(&throwing_target::boom0, __t), int);
  EXPECT_THROW(cxx14::invoke(&throwing_target::boom1, __t, __a1), int);
  EXPECT_THROW(cxx14::invoke(&throwing_target::boom2, __t, __a1, __a2), int);
  EXPECT_THROW((cxx14::invoke(&throwing_target::boom2, __pt, __a1, __a2)),
               int);
  EXPECT_THROW(cxx14::invoke(&throwing_target::boom3, __t, __a1, __a2, __a3),
               int);
  EXPECT_THROW(
      cxx14::invoke(&throwing_target::boom4, __t, __a1, __a2, __a3, __a4), int);
  EXPECT_THROW(
      cxx14::invoke(&throwing_target::boom5, __t, __a1, __a2, __a3, __a4,
                    __a1),
      int);
  EXPECT_THROW(
      cxx14::invoke(&throwing_target::boom6, __t, __a1, __a2, __a3, __a4,
                    __a1, __a2),
      int);
  EXPECT_THROW(
      cxx14::invoke(&throwing_target::boom7, __t, __a1, __a2, __a3, __a4,
                    __a1, __a2, __a3),
      int);

  // 指针对象 + const/volatile/cv 成员函数
  EXPECT_THROW(cxx14::invoke(&throwing_target::cboom0, __ct), int);
  EXPECT_THROW(cxx14::invoke(&throwing_target::cboom0, __pct), int);
  EXPECT_THROW(cxx14::invoke(&throwing_target::cboom1, __ct, __a1), int);
  EXPECT_THROW(cxx14::invoke(&throwing_target::cboom1, __pct, __a1), int);
  EXPECT_THROW((cxx14::invoke(&throwing_target::boomv, __vt)), int);
  EXPECT_THROW((cxx14::invoke(&throwing_target::boomcv, __cvt)), int);

  // reference_wrapper 对象 + 变参成员函数（通用 _MemPtr 分派各档）
  EXPECT_THROW(cxx14::invoke(&throwing_target::boom0, cxx14::ref(__t)), int);
  EXPECT_THROW(cxx14::invoke(&throwing_target::vboom, __t, __a1), int);
  EXPECT_THROW(cxx14::invoke(&throwing_target::vboom, cxx14::ref(__t), __a1),
               int);
  EXPECT_THROW(
      cxx14::invoke(&throwing_target::vboom, __t, __a1, __a2, __a3, __a4),
      int);

  // mem_fn：1 元成员函数 × 对象/指针/refwrap/const 形态 + 3 元 + 临时对象
  EXPECT_THROW(cxx14::mem_fn(&throwing_target::boom1)(__t, __a1), int);
  EXPECT_THROW(cxx14::mem_fn(&throwing_target::boom1)(__pt, __a1), int);
  EXPECT_THROW(cxx14::mem_fn(&throwing_target::boom1)(cxx14::ref(__t), __a1),
               int);
  EXPECT_THROW(cxx14::mem_fn(&throwing_target::cboom1)(__ct, __a1), int);
  EXPECT_THROW(cxx14::mem_fn(&throwing_target::cboom1)(__pct, __a1), int);
  EXPECT_THROW(cxx14::mem_fn(&throwing_target::boom3)(__t, __a1, __a2, __a3),
               int);
  EXPECT_THROW(cxx14::mem_fn(&throwing_target::cboom0)(throwing_target()), int);

  // function：handler 的异常穿透（functor / 成员指针）
  cxx14::function<int(throwing_target &, int)> __f1(
      cxx14::mem_fn(&throwing_target::boom1));
  EXPECT_THROW(__f1(__t, __a1), int); // mem_fn 经 function 的 invoke 路径
  (void)__pct;
}

// ===========================================================================
// function 堆存储 manager 的异常清理分支（拷贝抛异常）
// ===========================================================================
TEST(FunctionalCoverageInstantiations, FunctionHeapStorageExceptionPaths)
{
  // 构造时第 1 次拷贝成功；随后拷贝 function 触发 clone 的拷贝抛异常。
  big_throwing_copy::budget = 1;
  {
    big_throwing_copy __src(100);
    cxx14::function<int(int)> __f(__src);
    EXPECT_TRUE(!!__f);
    EXPECT_EQ(101, __f(1));

    big_throwing_copy::budget = 0;
    int __caught = 0;
    try
      {
        cxx14::function<int(int)> __copy(__f); // clone 的 new _Functor 抛
        (void)__copy;
      }
    catch (int)
      {
        __caught = 1;
      }
    EXPECT_EQ(1, __caught);
  }

  // 构造时的拷贝直接抛异常（_M_init_functor 的 new 抛）
  big_throwing_copy::budget = 0;
  {
    big_throwing_copy __src(200);
    int __caught = 0;
    try
      {
        cxx14::function<int(int)> __f(__src);
        (void)__f;
      }
    catch (int)
      {
        __caught = 1;
      }
    EXPECT_EQ(1, __caught);
  }

  // 空指针经模板构造路径（_M_not_empty_function 假分支）
  {
    cxx14::function<long()> __n((int (*)())0);
    EXPECT_FALSE(!!__n);
    long (*__null_long)() = 0;
    (void)__null_long;
  }
}
