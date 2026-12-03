// ===========================================================================
// cxx14/functional/mem_fn.hpp —— C++98 版 mem_fn / _Mem_fn
//
// 来源：src/third_party/gcc-6.4/include/c++/6/functional（C++14 分支）
//       第 64-68 行 _Mem_fn 前置声明、第 537-676 行 _Mem_fn_traits /
//       _Mem_fn_base / _Mem_fn / mem_fn 的逐段改造。
// C++98 词汇替换：
//   * 变参 _ArgTypes... -> 0~4 元定长特化（任务要求 0~2；这里给到 4 覆盖常见
//     成员函数形态；>4 元为文档化边界）；
//   * 变参参数表在 C++98 无对应语法，_Mem_fn_traits_base 改为
//     <_Res, _Class, _Arity, _Vararg> 四参形态（GCC 原文为
//     _Mem_fn_traits_base<_Res, _Class, _ArgTypes...>，result_type/arity/vararg
//     语义等价；__maybe_type 的 unary/binary_function 继承在 C++98 无实际
//     消费者，按「不可模拟项」跳过，见 docs/cxx14差分-02-STL.md）；
//   * C++11 引用限定符 &/&& 的成员函数指针 -> C++98 无引用限定符，只生成
//     无/const/volatile/const volatile 四种 cv 形态；
//   * auto/decltype 返回类型 -> _Mem_fn_traits::__result_type；
//   * std::__invoke -> cxx14::invoke；noexcept/constexpr 删除。
// ===========================================================================
#ifndef _CXX14_FUNCTIONAL_MEM_FN_HPP
#define _CXX14_FUNCTIONAL_MEM_FN_HPP 1

#include <cstddef>
#include <cxx14/type_traits/type_traits.hpp>
#include <cxx14/functional/invoke.hpp>
#include <cxx14/functional/detail/arity_macros.hpp>

namespace cxx14
{
namespace detail
{
namespace functional
{

// GCC functional 第 64-68 行：_Mem_fn 前置声明
template <typename _MemberPointer>
class _Mem_fn;

template <typename _Tp, typename _Class>
_Mem_fn<_Tp _Class::*>
mem_fn(_Tp _Class::*);

// GCC functional 第 539-545 行：_Mem_fn_traits_base 的 C++98 定长形态。
template <typename _Res, typename _Class, typename _Arity, typename _Vararg>
struct _Mem_fn_traits_base
{
  typedef _Res __result_type;
  typedef _Arity __arity;
  typedef _Vararg __vararg;
};

// GCC functional 第 537 行
template <typename _Signature>
struct _Mem_fn_traits;

template <typename _Res, typename _Class>
struct _Mem_fn_traits<_Res (_Class::*)()>
    : public _Mem_fn_traits_base<_Res, _Class,
          integral_constant<size_t, 0>, false_type>
{
};

template <typename _Res, typename _Class>
struct _Mem_fn_traits<_Res (_Class::*)(...)>
    : public _Mem_fn_traits_base<_Res, _Class,
          integral_constant<size_t, 0>, true_type>
{
};

template <typename _Res, typename _Class, typename _A1>
struct _Mem_fn_traits<_Res (_Class::*)(_A1)>
    : public _Mem_fn_traits_base<_Res, _Class,
          integral_constant<size_t, 1>, false_type>
{
};

template <typename _Res, typename _Class, typename _A1>
struct _Mem_fn_traits<_Res (_Class::*)(_A1, ...)>
    : public _Mem_fn_traits_base<_Res, _Class,
          integral_constant<size_t, 1>, true_type>
{
};

template <typename _Res, typename _Class, typename _A1, typename _A2>
struct _Mem_fn_traits<_Res (_Class::*)(_A1, _A2)>
    : public _Mem_fn_traits_base<_Res, _Class,
          integral_constant<size_t, 2>, false_type>
{
};

template <typename _Res, typename _Class, typename _A1, typename _A2>
struct _Mem_fn_traits<_Res (_Class::*)(_A1, _A2, ...)>
    : public _Mem_fn_traits_base<_Res, _Class,
          integral_constant<size_t, 2>, true_type>
{
};

template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3>
struct _Mem_fn_traits<_Res (_Class::*)(_A1, _A2, _A3)>
    : public _Mem_fn_traits_base<_Res, _Class,
          integral_constant<size_t, 3>, false_type>
{
};

template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3>
struct _Mem_fn_traits<_Res (_Class::*)(_A1, _A2, _A3, ...)>
    : public _Mem_fn_traits_base<_Res, _Class,
          integral_constant<size_t, 3>, true_type>
{
};

template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4>
struct _Mem_fn_traits<_Res (_Class::*)(_A1, _A2, _A3, _A4)>
    : public _Mem_fn_traits_base<_Res, _Class,
          integral_constant<size_t, 4>, false_type>
{
};

template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4>
struct _Mem_fn_traits<_Res (_Class::*)(_A1, _A2, _A3, _A4, ...)>
    : public _Mem_fn_traits_base<_Res, _Class,
          integral_constant<size_t, 4>, true_type>
{
};

template <typename _Res, typename _Class>
struct _Mem_fn_traits<_Res (_Class::*)() const>
    : public _Mem_fn_traits_base<_Res, _Class,
          integral_constant<size_t, 0>, false_type>
{
};

template <typename _Res, typename _Class>
struct _Mem_fn_traits<_Res (_Class::*)(...) const>
    : public _Mem_fn_traits_base<_Res, _Class,
          integral_constant<size_t, 0>, true_type>
{
};

template <typename _Res, typename _Class, typename _A1>
struct _Mem_fn_traits<_Res (_Class::*)(_A1) const>
    : public _Mem_fn_traits_base<_Res, _Class,
          integral_constant<size_t, 1>, false_type>
{
};

template <typename _Res, typename _Class, typename _A1>
struct _Mem_fn_traits<_Res (_Class::*)(_A1, ...) const>
    : public _Mem_fn_traits_base<_Res, _Class,
          integral_constant<size_t, 1>, true_type>
{
};

template <typename _Res, typename _Class, typename _A1, typename _A2>
struct _Mem_fn_traits<_Res (_Class::*)(_A1, _A2) const>
    : public _Mem_fn_traits_base<_Res, _Class,
          integral_constant<size_t, 2>, false_type>
{
};

template <typename _Res, typename _Class, typename _A1, typename _A2>
struct _Mem_fn_traits<_Res (_Class::*)(_A1, _A2, ...) const>
    : public _Mem_fn_traits_base<_Res, _Class,
          integral_constant<size_t, 2>, true_type>
{
};

template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3>
struct _Mem_fn_traits<_Res (_Class::*)(_A1, _A2, _A3) const>
    : public _Mem_fn_traits_base<_Res, _Class,
          integral_constant<size_t, 3>, false_type>
{
};

template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3>
struct _Mem_fn_traits<_Res (_Class::*)(_A1, _A2, _A3, ...) const>
    : public _Mem_fn_traits_base<_Res, _Class,
          integral_constant<size_t, 3>, true_type>
{
};

template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4>
struct _Mem_fn_traits<_Res (_Class::*)(_A1, _A2, _A3, _A4) const>
    : public _Mem_fn_traits_base<_Res, _Class,
          integral_constant<size_t, 4>, false_type>
{
};

template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4>
struct _Mem_fn_traits<_Res (_Class::*)(_A1, _A2, _A3, _A4, ...) const>
    : public _Mem_fn_traits_base<_Res, _Class,
          integral_constant<size_t, 4>, true_type>
{
};

template <typename _Res, typename _Class>
struct _Mem_fn_traits<_Res (_Class::*)() volatile>
    : public _Mem_fn_traits_base<_Res, _Class,
          integral_constant<size_t, 0>, false_type>
{
};

template <typename _Res, typename _Class>
struct _Mem_fn_traits<_Res (_Class::*)(...) volatile>
    : public _Mem_fn_traits_base<_Res, _Class,
          integral_constant<size_t, 0>, true_type>
{
};

template <typename _Res, typename _Class, typename _A1>
struct _Mem_fn_traits<_Res (_Class::*)(_A1) volatile>
    : public _Mem_fn_traits_base<_Res, _Class,
          integral_constant<size_t, 1>, false_type>
{
};

template <typename _Res, typename _Class, typename _A1>
struct _Mem_fn_traits<_Res (_Class::*)(_A1, ...) volatile>
    : public _Mem_fn_traits_base<_Res, _Class,
          integral_constant<size_t, 1>, true_type>
{
};

template <typename _Res, typename _Class, typename _A1, typename _A2>
struct _Mem_fn_traits<_Res (_Class::*)(_A1, _A2) volatile>
    : public _Mem_fn_traits_base<_Res, _Class,
          integral_constant<size_t, 2>, false_type>
{
};

template <typename _Res, typename _Class, typename _A1, typename _A2>
struct _Mem_fn_traits<_Res (_Class::*)(_A1, _A2, ...) volatile>
    : public _Mem_fn_traits_base<_Res, _Class,
          integral_constant<size_t, 2>, true_type>
{
};

template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3>
struct _Mem_fn_traits<_Res (_Class::*)(_A1, _A2, _A3) volatile>
    : public _Mem_fn_traits_base<_Res, _Class,
          integral_constant<size_t, 3>, false_type>
{
};

template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3>
struct _Mem_fn_traits<_Res (_Class::*)(_A1, _A2, _A3, ...) volatile>
    : public _Mem_fn_traits_base<_Res, _Class,
          integral_constant<size_t, 3>, true_type>
{
};

template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4>
struct _Mem_fn_traits<_Res (_Class::*)(_A1, _A2, _A3, _A4) volatile>
    : public _Mem_fn_traits_base<_Res, _Class,
          integral_constant<size_t, 4>, false_type>
{
};

template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4>
struct _Mem_fn_traits<_Res (_Class::*)(_A1, _A2, _A3, _A4, ...) volatile>
    : public _Mem_fn_traits_base<_Res, _Class,
          integral_constant<size_t, 4>, true_type>
{
};

template <typename _Res, typename _Class>
struct _Mem_fn_traits<_Res (_Class::*)() const volatile>
    : public _Mem_fn_traits_base<_Res, _Class,
          integral_constant<size_t, 0>, false_type>
{
};

template <typename _Res, typename _Class>
struct _Mem_fn_traits<_Res (_Class::*)(...) const volatile>
    : public _Mem_fn_traits_base<_Res, _Class,
          integral_constant<size_t, 0>, true_type>
{
};

template <typename _Res, typename _Class, typename _A1>
struct _Mem_fn_traits<_Res (_Class::*)(_A1) const volatile>
    : public _Mem_fn_traits_base<_Res, _Class,
          integral_constant<size_t, 1>, false_type>
{
};

template <typename _Res, typename _Class, typename _A1>
struct _Mem_fn_traits<_Res (_Class::*)(_A1, ...) const volatile>
    : public _Mem_fn_traits_base<_Res, _Class,
          integral_constant<size_t, 1>, true_type>
{
};

template <typename _Res, typename _Class, typename _A1, typename _A2>
struct _Mem_fn_traits<_Res (_Class::*)(_A1, _A2) const volatile>
    : public _Mem_fn_traits_base<_Res, _Class,
          integral_constant<size_t, 2>, false_type>
{
};

template <typename _Res, typename _Class, typename _A1, typename _A2>
struct _Mem_fn_traits<_Res (_Class::*)(_A1, _A2, ...) const volatile>
    : public _Mem_fn_traits_base<_Res, _Class,
          integral_constant<size_t, 2>, true_type>
{
};

template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3>
struct _Mem_fn_traits<_Res (_Class::*)(_A1, _A2, _A3) const volatile>
    : public _Mem_fn_traits_base<_Res, _Class,
          integral_constant<size_t, 3>, false_type>
{
};

template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3>
struct _Mem_fn_traits<_Res (_Class::*)(_A1, _A2, _A3, ...) const volatile>
    : public _Mem_fn_traits_base<_Res, _Class,
          integral_constant<size_t, 3>, true_type>
{
};

template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4>
struct _Mem_fn_traits<_Res (_Class::*)(_A1, _A2, _A3, _A4) const volatile>
    : public _Mem_fn_traits_base<_Res, _Class,
          integral_constant<size_t, 4>, false_type>
{
};

template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4>
struct _Mem_fn_traits<_Res (_Class::*)(_A1, _A2, _A3, _A4, ...) const volatile>
    : public _Mem_fn_traits_base<_Res, _Class,
          integral_constant<size_t, 4>, true_type>
{
};


// 成员函数指针 traits 的 5~8 元定长补齐（原移植只到 4 元；bind/mem_fn 的
// 0~8 元公开上限需要完整覆盖，BUG-FUNCTIONAL-007 相邻的边界补齐）。
template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
struct _Mem_fn_traits<_Res (_Class::*)(_A1, _A2, _A3, _A4, _A5)>
    : public _Mem_fn_traits_base<_Res, _Class,
          integral_constant<size_t, 5>, false_type>
{
};
template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
struct _Mem_fn_traits<_Res (_Class::*)(_A1, _A2, _A3, _A4, _A5) const>
    : public _Mem_fn_traits_base<_Res, _Class,
          integral_constant<size_t, 5>, false_type>
{
};
template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
struct _Mem_fn_traits<_Res (_Class::*)(_A1, _A2, _A3, _A4, _A5) volatile>
    : public _Mem_fn_traits_base<_Res, _Class,
          integral_constant<size_t, 5>, false_type>
{
};
template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
struct _Mem_fn_traits<_Res (_Class::*)(_A1, _A2, _A3, _A4, _A5) const volatile>
    : public _Mem_fn_traits_base<_Res, _Class,
          integral_constant<size_t, 5>, false_type>
{
};
template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
struct _Mem_fn_traits<_Res (_Class::*)(_A1, _A2, _A3, _A4, _A5, _A6)>
    : public _Mem_fn_traits_base<_Res, _Class,
          integral_constant<size_t, 6>, false_type>
{
};
template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
struct _Mem_fn_traits<_Res (_Class::*)(_A1, _A2, _A3, _A4, _A5, _A6) const>
    : public _Mem_fn_traits_base<_Res, _Class,
          integral_constant<size_t, 6>, false_type>
{
};
template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
struct _Mem_fn_traits<_Res (_Class::*)(_A1, _A2, _A3, _A4, _A5, _A6) volatile>
    : public _Mem_fn_traits_base<_Res, _Class,
          integral_constant<size_t, 6>, false_type>
{
};
template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
struct _Mem_fn_traits<_Res (_Class::*)(_A1, _A2, _A3, _A4, _A5, _A6) const volatile>
    : public _Mem_fn_traits_base<_Res, _Class,
          integral_constant<size_t, 6>, false_type>
{
};
template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
struct _Mem_fn_traits<_Res (_Class::*)(_A1, _A2, _A3, _A4, _A5, _A6, _A7)>
    : public _Mem_fn_traits_base<_Res, _Class,
          integral_constant<size_t, 7>, false_type>
{
};
template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
struct _Mem_fn_traits<_Res (_Class::*)(_A1, _A2, _A3, _A4, _A5, _A6, _A7) const>
    : public _Mem_fn_traits_base<_Res, _Class,
          integral_constant<size_t, 7>, false_type>
{
};
template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
struct _Mem_fn_traits<_Res (_Class::*)(_A1, _A2, _A3, _A4, _A5, _A6, _A7) volatile>
    : public _Mem_fn_traits_base<_Res, _Class,
          integral_constant<size_t, 7>, false_type>
{
};
template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
struct _Mem_fn_traits<_Res (_Class::*)(_A1, _A2, _A3, _A4, _A5, _A6, _A7) const volatile>
    : public _Mem_fn_traits_base<_Res, _Class,
          integral_constant<size_t, 7>, false_type>
{
};
template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
struct _Mem_fn_traits<_Res (_Class::*)(_A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8)>
    : public _Mem_fn_traits_base<_Res, _Class,
          integral_constant<size_t, 8>, false_type>
{
};
template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
struct _Mem_fn_traits<_Res (_Class::*)(_A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8) const>
    : public _Mem_fn_traits_base<_Res, _Class,
          integral_constant<size_t, 8>, false_type>
{
};
template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
struct _Mem_fn_traits<_Res (_Class::*)(_A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8) volatile>
    : public _Mem_fn_traits_base<_Res, _Class,
          integral_constant<size_t, 8>, false_type>
{
};
template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
struct _Mem_fn_traits<_Res (_Class::*)(_A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8) const volatile>
    : public _Mem_fn_traits_base<_Res, _Class,
          integral_constant<size_t, 8>, false_type>
{
};

// 临时/const 对象族（const _Obj&）只接受“类对象”（含智能指针）；指针对象与
// reference_wrapper 对象分别由既有 `_Obj*` / `reference_wrapper<T>` 重载族处理，
// 否则 const 引用绑定会在重载决议中抢走它们并在 _Invoke_obj_get 内硬错。
template <typename _Tp>
struct _Memfn_temp_obj_ok
    : public integral_constant<
          bool,
          !is_pointer<typename remove_cv<_Tp>::type>::value &&
              !_Invoke_is_refwrap<typename remove_cv<_Tp>::type>::value>
{
};

// GCC functional 第 576-625 行 _Mem_fn_base：成员函数指针形态。
template <typename _MemFunPtr,
          bool __is_mem_fn = is_member_function_pointer<_MemFunPtr>::value>
class _Mem_fn_base
{
  typedef _Mem_fn_traits<_MemFunPtr> _Traits;

public:
  typedef typename _Traits::__result_type result_type;

  explicit _Mem_fn_base(_MemFunPtr __pmf) : _M_pmf(__pmf) { }

#define CXX14_FUNCTIONAL_MEMFN_OP(n)                                          \
  template <CXX14_FUNCTIONAL_TEMPLATE_PARAMS_##n>                             \
  typename _Traits::__result_type                                             \
  operator()(CXX14_FUNCTIONAL_REF_PARAMS_##n) const                          \
  {                                                                           \
    return ::cxx14::invoke(_M_pmf, CXX14_FUNCTIONAL_ARG_NAMES_##n);           \
  }

  typename _Traits::__result_type
  operator()() const
  {
    return ::cxx14::invoke(_M_pmf);
  }

  CXX14_FUNCTIONAL_MEMFN_OP(1)
  CXX14_FUNCTIONAL_MEMFN_OP(2)
  CXX14_FUNCTIONAL_MEMFN_OP(3)
  CXX14_FUNCTIONAL_MEMFN_OP(4)
  CXX14_FUNCTIONAL_MEMFN_OP(5)
  CXX14_FUNCTIONAL_MEMFN_OP(6)
  CXX14_FUNCTIONAL_MEMFN_OP(7)
  CXX14_FUNCTIONAL_MEMFN_OP(8)

#undef CXX14_FUNCTIONAL_MEMFN_OP

// 对象为指针（右值 &obj 也可）时的重载：C++98 无转发引用，指针对象单独
// 提供按值形参（GCC 原文靠 _Args&& 转发统一处理）。
#define CXX14_FUNCTIONAL_MEMFN_PTR_OP(n)                                      \
  template <typename _Obj, CXX14_FUNCTIONAL_TEMPLATE_PARAMS_##n>              \
  typename _Traits::__result_type                                             \
  operator()(_Obj* __o, CXX14_FUNCTIONAL_REF_PARAMS_##n) const                \
  {                                                                           \
    return ::cxx14::invoke(_M_pmf, __o, CXX14_FUNCTIONAL_ARG_NAMES_##n);      \
  }

  template <typename _Obj>
  typename _Traits::__result_type
  operator()(_Obj* __o) const
  {
    return ::cxx14::invoke(_M_pmf, __o);
  }

  CXX14_FUNCTIONAL_MEMFN_PTR_OP(1)
  CXX14_FUNCTIONAL_MEMFN_PTR_OP(2)
  CXX14_FUNCTIONAL_MEMFN_PTR_OP(3)
  CXX14_FUNCTIONAL_MEMFN_PTR_OP(4)
  CXX14_FUNCTIONAL_MEMFN_PTR_OP(5)
  CXX14_FUNCTIONAL_MEMFN_PTR_OP(6)
  CXX14_FUNCTIONAL_MEMFN_PTR_OP(7)

#undef CXX14_FUNCTIONAL_MEMFN_PTR_OP

// 对象为 reference_wrapper（std::ref/cref，含**临时** wrapper）时的重载：
// C++98 无转发引用，prvalue wrapper 绑不到 _A1&，故按值单列（BUG-FUNCTIONAL-005）。
#define CXX14_FUNCTIONAL_MEMFN_REF_OP(n)                                        template <typename _Tp, CXX14_FUNCTIONAL_TEMPLATE_PARAMS_##n>                 typename _Traits::__result_type                                               operator()(reference_wrapper<_Tp> __o, CXX14_FUNCTIONAL_REF_PARAMS_##n)           const                                                                     {                                                                               return ::cxx14::invoke(_M_pmf, __o, CXX14_FUNCTIONAL_ARG_NAMES_##n);        }

  template <typename _Tp>
  typename _Traits::__result_type
  operator()(reference_wrapper<_Tp> __o) const
  {
    return ::cxx14::invoke(_M_pmf, __o);
  }

  CXX14_FUNCTIONAL_MEMFN_REF_OP(1)
  CXX14_FUNCTIONAL_MEMFN_REF_OP(2)
  CXX14_FUNCTIONAL_MEMFN_REF_OP(3)
  CXX14_FUNCTIONAL_MEMFN_REF_OP(4)
  CXX14_FUNCTIONAL_MEMFN_REF_OP(5)
  CXX14_FUNCTIONAL_MEMFN_REF_OP(6)
  CXX14_FUNCTIONAL_MEMFN_REF_OP(7)

#undef CXX14_FUNCTIONAL_MEMFN_REF_OP

// ---------------------------------------------------------------------------
// [复合验证残留 R2 修复] mem_fn 右值/临时量实参重载（const 左值引用族）
//
// C++14 std::mem_fn 的 operator() 用转发引用（_Args&&...）接收实参，右值/临时量
// 实参合法：`mem_fn(&C::m)(sp, 5)`、`mem_fn(&C::add)(C(), 2)`。C++98 无完美
// 转发，原实现只有 `_A&` 形参 → 右值实参无法绑定（`cannot bind non-const
// lvalue reference to rvalue`）。
//
// 本组补 const 左值引用族（0~8 元，成员函数分支全部对象形态 + 数据分支临时
// 对象），与 call_once 的 BUG-CONCURRENCY-002 修法同形：
//   * 非 const 左值实参：原 `_A&` 重载更特化（精确匹配），引用语义不变；
//     只有含 const 左值/右值实参的调用才落到本组（_A& 组不可行或更差）；
//   * 目标为成员函数指针，const 引用实参按形参类型正常绑定：按值/const 引用
//     形参可用；若形参为非 const 左值引用则仍硬错（与 C++14 一致）；
//   * 对象侧补 `const _Obj&`（临时/const 对象）与 const 引用实参族；
//     **非 const 成员函数作用于临时对象**因 C++98 无法在重载决议区分
//     “const 左值 vs 右值”而仍是边界（std C++14 允许；见修复报告）。
// 实参直接按成员函数形参绑定，不引入额外拷贝/转换，也不改 invoke 重载集
// （对象归一化复用 invoke.hpp 的 _Invoke_obj_get，语义与 `obj.*pmf` 一致）。
// ---------------------------------------------------------------------------

  // 族 A（2 元）：对象左值/智能指针左值 + const 引用实参（右值实参可用）
  template <typename _Obj, typename _A1>
  typename _Traits::__result_type
  operator()(_Obj& __o, const _A1& __a1) const
  {
    return ((_Invoke_obj_get<_Obj, typename _Memobj_class<_MemFunPtr>::type>::__get(__o)).*_M_pmf)(__a1);
  }

  // 族 B（2 元）：对象指针 + const 引用实参
  template <typename _Obj, typename _A1>
  typename _Traits::__result_type
  operator()(_Obj* __o, const _A1& __a1) const
  {
    return ((_Invoke_obj_get<_Obj*, typename _Memobj_class<_MemFunPtr>::type>::__get(__o)).*_M_pmf)(__a1);
  }

  // 族 C（2 元）：reference_wrapper 对象 + const 引用实参
  template <typename _Tp, typename _A1>
  typename _Traits::__result_type
  operator()(reference_wrapper<_Tp> __o, const _A1& __a1) const
  {
    return ((_Invoke_obj_get<reference_wrapper<_Tp>, typename _Memobj_class<_MemFunPtr>::type>::__get(__o)).*_M_pmf)(__a1);
  }

  // 族 D（2 元）：const/临时对象 + 非 const 左值引用实参（保持引用语义）
  template <typename _Obj, typename _A1>
  typename enable_if<_Memfn_temp_obj_ok<_Obj>::value,
                     typename _Traits::__result_type>::type
  operator()(const _Obj& __o, _A1& __a1) const
  {
    return ((_Invoke_obj_get<const _Obj, typename _Memobj_class<_MemFunPtr>::type>::__get(__o)).*_M_pmf)(__a1);
  }

  // 族 E（2 元）：const/临时对象 + const 引用实参
  template <typename _Obj, typename _A1>
  typename enable_if<_Memfn_temp_obj_ok<_Obj>::value,
                     typename _Traits::__result_type>::type
  operator()(const _Obj& __o, const _A1& __a1) const
  {
    return ((_Invoke_obj_get<const _Obj, typename _Memobj_class<_MemFunPtr>::type>::__get(__o)).*_M_pmf)(__a1);
  }

  // 族 A（3 元）：对象左值/智能指针左值 + const 引用实参（右值实参可用）
  template <typename _Obj, typename _A1, typename _A2>
  typename _Traits::__result_type
  operator()(_Obj& __o, const _A1& __a1, const _A2& __a2) const
  {
    return ((_Invoke_obj_get<_Obj, typename _Memobj_class<_MemFunPtr>::type>::__get(__o)).*_M_pmf)(__a1, __a2);
  }

  // 族 B（3 元）：对象指针 + const 引用实参
  template <typename _Obj, typename _A1, typename _A2>
  typename _Traits::__result_type
  operator()(_Obj* __o, const _A1& __a1, const _A2& __a2) const
  {
    return ((_Invoke_obj_get<_Obj*, typename _Memobj_class<_MemFunPtr>::type>::__get(__o)).*_M_pmf)(__a1, __a2);
  }

  // 族 C（3 元）：reference_wrapper 对象 + const 引用实参
  template <typename _Tp, typename _A1, typename _A2>
  typename _Traits::__result_type
  operator()(reference_wrapper<_Tp> __o, const _A1& __a1, const _A2& __a2) const
  {
    return ((_Invoke_obj_get<reference_wrapper<_Tp>, typename _Memobj_class<_MemFunPtr>::type>::__get(__o)).*_M_pmf)(__a1, __a2);
  }

  // 族 D（3 元）：const/临时对象 + 非 const 左值引用实参（保持引用语义）
  template <typename _Obj, typename _A1, typename _A2>
  typename enable_if<_Memfn_temp_obj_ok<_Obj>::value,
                     typename _Traits::__result_type>::type
  operator()(const _Obj& __o, _A1& __a1, _A2& __a2) const
  {
    return ((_Invoke_obj_get<const _Obj, typename _Memobj_class<_MemFunPtr>::type>::__get(__o)).*_M_pmf)(__a1, __a2);
  }

  // 族 E（3 元）：const/临时对象 + const 引用实参
  template <typename _Obj, typename _A1, typename _A2>
  typename enable_if<_Memfn_temp_obj_ok<_Obj>::value,
                     typename _Traits::__result_type>::type
  operator()(const _Obj& __o, const _A1& __a1, const _A2& __a2) const
  {
    return ((_Invoke_obj_get<const _Obj, typename _Memobj_class<_MemFunPtr>::type>::__get(__o)).*_M_pmf)(__a1, __a2);
  }

  // 族 A（4 元）：对象左值/智能指针左值 + const 引用实参（右值实参可用）
  template <typename _Obj, typename _A1, typename _A2, typename _A3>
  typename _Traits::__result_type
  operator()(_Obj& __o, const _A1& __a1, const _A2& __a2, const _A3& __a3) const
  {
    return ((_Invoke_obj_get<_Obj, typename _Memobj_class<_MemFunPtr>::type>::__get(__o)).*_M_pmf)(__a1, __a2, __a3);
  }

  // 族 B（4 元）：对象指针 + const 引用实参
  template <typename _Obj, typename _A1, typename _A2, typename _A3>
  typename _Traits::__result_type
  operator()(_Obj* __o, const _A1& __a1, const _A2& __a2, const _A3& __a3) const
  {
    return ((_Invoke_obj_get<_Obj*, typename _Memobj_class<_MemFunPtr>::type>::__get(__o)).*_M_pmf)(__a1, __a2, __a3);
  }

  // 族 C（4 元）：reference_wrapper 对象 + const 引用实参
  template <typename _Tp, typename _A1, typename _A2, typename _A3>
  typename _Traits::__result_type
  operator()(reference_wrapper<_Tp> __o, const _A1& __a1, const _A2& __a2, const _A3& __a3) const
  {
    return ((_Invoke_obj_get<reference_wrapper<_Tp>, typename _Memobj_class<_MemFunPtr>::type>::__get(__o)).*_M_pmf)(__a1, __a2, __a3);
  }

  // 族 D（4 元）：const/临时对象 + 非 const 左值引用实参（保持引用语义）
  template <typename _Obj, typename _A1, typename _A2, typename _A3>
  typename enable_if<_Memfn_temp_obj_ok<_Obj>::value,
                     typename _Traits::__result_type>::type
  operator()(const _Obj& __o, _A1& __a1, _A2& __a2, _A3& __a3) const
  {
    return ((_Invoke_obj_get<const _Obj, typename _Memobj_class<_MemFunPtr>::type>::__get(__o)).*_M_pmf)(__a1, __a2, __a3);
  }

  // 族 E（4 元）：const/临时对象 + const 引用实参
  template <typename _Obj, typename _A1, typename _A2, typename _A3>
  typename enable_if<_Memfn_temp_obj_ok<_Obj>::value,
                     typename _Traits::__result_type>::type
  operator()(const _Obj& __o, const _A1& __a1, const _A2& __a2, const _A3& __a3) const
  {
    return ((_Invoke_obj_get<const _Obj, typename _Memobj_class<_MemFunPtr>::type>::__get(__o)).*_M_pmf)(__a1, __a2, __a3);
  }

  // 族 A（5 元）：对象左值/智能指针左值 + const 引用实参（右值实参可用）
  template <typename _Obj, typename _A1, typename _A2, typename _A3, typename _A4>
  typename _Traits::__result_type
  operator()(_Obj& __o, const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4) const
  {
    return ((_Invoke_obj_get<_Obj, typename _Memobj_class<_MemFunPtr>::type>::__get(__o)).*_M_pmf)(__a1, __a2, __a3, __a4);
  }

  // 族 B（5 元）：对象指针 + const 引用实参
  template <typename _Obj, typename _A1, typename _A2, typename _A3, typename _A4>
  typename _Traits::__result_type
  operator()(_Obj* __o, const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4) const
  {
    return ((_Invoke_obj_get<_Obj*, typename _Memobj_class<_MemFunPtr>::type>::__get(__o)).*_M_pmf)(__a1, __a2, __a3, __a4);
  }

  // 族 C（5 元）：reference_wrapper 对象 + const 引用实参
  template <typename _Tp, typename _A1, typename _A2, typename _A3, typename _A4>
  typename _Traits::__result_type
  operator()(reference_wrapper<_Tp> __o, const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4) const
  {
    return ((_Invoke_obj_get<reference_wrapper<_Tp>, typename _Memobj_class<_MemFunPtr>::type>::__get(__o)).*_M_pmf)(__a1, __a2, __a3, __a4);
  }

  // 族 D（5 元）：const/临时对象 + 非 const 左值引用实参（保持引用语义）
  template <typename _Obj, typename _A1, typename _A2, typename _A3, typename _A4>
  typename enable_if<_Memfn_temp_obj_ok<_Obj>::value,
                     typename _Traits::__result_type>::type
  operator()(const _Obj& __o, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4) const
  {
    return ((_Invoke_obj_get<const _Obj, typename _Memobj_class<_MemFunPtr>::type>::__get(__o)).*_M_pmf)(__a1, __a2, __a3, __a4);
  }

  // 族 E（5 元）：const/临时对象 + const 引用实参
  template <typename _Obj, typename _A1, typename _A2, typename _A3, typename _A4>
  typename enable_if<_Memfn_temp_obj_ok<_Obj>::value,
                     typename _Traits::__result_type>::type
  operator()(const _Obj& __o, const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4) const
  {
    return ((_Invoke_obj_get<const _Obj, typename _Memobj_class<_MemFunPtr>::type>::__get(__o)).*_M_pmf)(__a1, __a2, __a3, __a4);
  }

  // 族 A（6 元）：对象左值/智能指针左值 + const 引用实参（右值实参可用）
  template <typename _Obj, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
  typename _Traits::__result_type
  operator()(_Obj& __o, const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5) const
  {
    return ((_Invoke_obj_get<_Obj, typename _Memobj_class<_MemFunPtr>::type>::__get(__o)).*_M_pmf)(__a1, __a2, __a3, __a4, __a5);
  }

  // 族 B（6 元）：对象指针 + const 引用实参
  template <typename _Obj, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
  typename _Traits::__result_type
  operator()(_Obj* __o, const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5) const
  {
    return ((_Invoke_obj_get<_Obj*, typename _Memobj_class<_MemFunPtr>::type>::__get(__o)).*_M_pmf)(__a1, __a2, __a3, __a4, __a5);
  }

  // 族 C（6 元）：reference_wrapper 对象 + const 引用实参
  template <typename _Tp, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
  typename _Traits::__result_type
  operator()(reference_wrapper<_Tp> __o, const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5) const
  {
    return ((_Invoke_obj_get<reference_wrapper<_Tp>, typename _Memobj_class<_MemFunPtr>::type>::__get(__o)).*_M_pmf)(__a1, __a2, __a3, __a4, __a5);
  }

  // 族 D（6 元）：const/临时对象 + 非 const 左值引用实参（保持引用语义）
  template <typename _Obj, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
  typename enable_if<_Memfn_temp_obj_ok<_Obj>::value,
                     typename _Traits::__result_type>::type
  operator()(const _Obj& __o, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5) const
  {
    return ((_Invoke_obj_get<const _Obj, typename _Memobj_class<_MemFunPtr>::type>::__get(__o)).*_M_pmf)(__a1, __a2, __a3, __a4, __a5);
  }

  // 族 E（6 元）：const/临时对象 + const 引用实参
  template <typename _Obj, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
  typename enable_if<_Memfn_temp_obj_ok<_Obj>::value,
                     typename _Traits::__result_type>::type
  operator()(const _Obj& __o, const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5) const
  {
    return ((_Invoke_obj_get<const _Obj, typename _Memobj_class<_MemFunPtr>::type>::__get(__o)).*_M_pmf)(__a1, __a2, __a3, __a4, __a5);
  }

  // 族 A（7 元）：对象左值/智能指针左值 + const 引用实参（右值实参可用）
  template <typename _Obj, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
  typename _Traits::__result_type
  operator()(_Obj& __o, const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6) const
  {
    return ((_Invoke_obj_get<_Obj, typename _Memobj_class<_MemFunPtr>::type>::__get(__o)).*_M_pmf)(__a1, __a2, __a3, __a4, __a5, __a6);
  }

  // 族 B（7 元）：对象指针 + const 引用实参
  template <typename _Obj, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
  typename _Traits::__result_type
  operator()(_Obj* __o, const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6) const
  {
    return ((_Invoke_obj_get<_Obj*, typename _Memobj_class<_MemFunPtr>::type>::__get(__o)).*_M_pmf)(__a1, __a2, __a3, __a4, __a5, __a6);
  }

  // 族 C（7 元）：reference_wrapper 对象 + const 引用实参
  template <typename _Tp, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
  typename _Traits::__result_type
  operator()(reference_wrapper<_Tp> __o, const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6) const
  {
    return ((_Invoke_obj_get<reference_wrapper<_Tp>, typename _Memobj_class<_MemFunPtr>::type>::__get(__o)).*_M_pmf)(__a1, __a2, __a3, __a4, __a5, __a6);
  }

  // 族 D（7 元）：const/临时对象 + 非 const 左值引用实参（保持引用语义）
  template <typename _Obj, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
  typename enable_if<_Memfn_temp_obj_ok<_Obj>::value,
                     typename _Traits::__result_type>::type
  operator()(const _Obj& __o, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6) const
  {
    return ((_Invoke_obj_get<const _Obj, typename _Memobj_class<_MemFunPtr>::type>::__get(__o)).*_M_pmf)(__a1, __a2, __a3, __a4, __a5, __a6);
  }

  // 族 E（7 元）：const/临时对象 + const 引用实参
  template <typename _Obj, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
  typename enable_if<_Memfn_temp_obj_ok<_Obj>::value,
                     typename _Traits::__result_type>::type
  operator()(const _Obj& __o, const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6) const
  {
    return ((_Invoke_obj_get<const _Obj, typename _Memobj_class<_MemFunPtr>::type>::__get(__o)).*_M_pmf)(__a1, __a2, __a3, __a4, __a5, __a6);
  }

  // 族 A（8 元）：对象左值/智能指针左值 + const 引用实参（右值实参可用）
  template <typename _Obj, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
  typename _Traits::__result_type
  operator()(_Obj& __o, const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6, const _A7& __a7) const
  {
    return ((_Invoke_obj_get<_Obj, typename _Memobj_class<_MemFunPtr>::type>::__get(__o)).*_M_pmf)(__a1, __a2, __a3, __a4, __a5, __a6, __a7);
  }

  // 族 B（8 元）：对象指针 + const 引用实参
  template <typename _Obj, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
  typename _Traits::__result_type
  operator()(_Obj* __o, const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6, const _A7& __a7) const
  {
    return ((_Invoke_obj_get<_Obj*, typename _Memobj_class<_MemFunPtr>::type>::__get(__o)).*_M_pmf)(__a1, __a2, __a3, __a4, __a5, __a6, __a7);
  }

  // 族 C（8 元）：reference_wrapper 对象 + const 引用实参
  template <typename _Tp, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
  typename _Traits::__result_type
  operator()(reference_wrapper<_Tp> __o, const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6, const _A7& __a7) const
  {
    return ((_Invoke_obj_get<reference_wrapper<_Tp>, typename _Memobj_class<_MemFunPtr>::type>::__get(__o)).*_M_pmf)(__a1, __a2, __a3, __a4, __a5, __a6, __a7);
  }

  // 族 D（8 元）：const/临时对象 + 非 const 左值引用实参（保持引用语义）
  template <typename _Obj, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
  typename enable_if<_Memfn_temp_obj_ok<_Obj>::value,
                     typename _Traits::__result_type>::type
  operator()(const _Obj& __o, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7) const
  {
    return ((_Invoke_obj_get<const _Obj, typename _Memobj_class<_MemFunPtr>::type>::__get(__o)).*_M_pmf)(__a1, __a2, __a3, __a4, __a5, __a6, __a7);
  }

  // 族 E（8 元）：const/临时对象 + const 引用实参
  template <typename _Obj, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
  typename enable_if<_Memfn_temp_obj_ok<_Obj>::value,
                     typename _Traits::__result_type>::type
  operator()(const _Obj& __o, const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6, const _A7& __a7) const
  {
    return ((_Invoke_obj_get<const _Obj, typename _Memobj_class<_MemFunPtr>::type>::__get(__o)).*_M_pmf)(__a1, __a2, __a3, __a4, __a5, __a6, __a7);
  }

  // 族 D/E 的 1 元形态：const/临时对象、无额外实参（const 成员函数可用）
  template <typename _Obj>
  typename enable_if<_Memfn_temp_obj_ok<_Obj>::value,
                     typename _Traits::__result_type>::type
  operator()(const _Obj& __o) const
  {
    return ((_Invoke_obj_get<const _Obj, typename _Memobj_class<_MemFunPtr>::type>::__get(__o)).*_M_pmf)();
  }

private:
  _MemFunPtr _M_pmf;
};

// 数据成员分支的“临时/const 类对象”标签：仅当对象不是指针/reference_wrapper
// 时提供 type（惰性求值，避免为不适用对象实例化 _Memobj_ref_result 而硬错）。
template <typename _MemObjPtr, typename _Obj,
          bool = _Memfn_temp_obj_ok<_Obj>::value>
struct _Memfn_data_temp_result
{
};

template <typename _MemObjPtr, typename _Obj>
struct _Memfn_data_temp_result<_MemObjPtr, _Obj, true>
{
  typedef typename _Memobj_ref_result<_MemObjPtr, const _Obj>::type type;
};

// GCC functional 第 608-625 行：成员对象指针形态。
// C++98 无 auto/decltype：_Memobj_ref/_Memobj_ref_result（invoke.hpp）从
// 成员指针类型 + 对象形态（含 const / 智能指针）推导引用类型。
template <typename _MemObjPtr>
class _Mem_fn_base<_MemObjPtr, false>
{
  typedef integral_constant<size_t, 0> _Arity;
  typedef false_type _Varargs;

public:
  // BUG-FUNCTIONAL-009：GCC 的 _Mem_fn 数据分支无 result_type，而其 C++14
  // 版 operator() 用 decltype 推导返回类型，故 std::bind(&C::m, _1)(obj)
  // 返回 R&。C++98 无法按调用推导弱结果类型，这里补充 R& 让 bind 可用；
  // 代价：const 对象调用需 const R&（此时返回类型不符，见修复报告已知限制）。
  typedef typename _Memobj_result<_MemObjPtr>::type result_type;

  explicit _Mem_fn_base(_MemObjPtr __pm) : _M_pm(__pm) { }

  template <typename _Tp>
  typename _Memobj_ref_result<_MemObjPtr, _Tp>::type
  operator()(_Tp& __obj) const
  {
    return ::cxx14::invoke(_M_pm, __obj);
  }

  template <typename _Tp>
  typename _Memobj_ref_result<_MemObjPtr, _Tp>::type
  operator()(_Tp* __obj) const
  {
    return ::cxx14::invoke(_M_pm, __obj);
  }

  // 临时 reference_wrapper 对象（BUG-FUNCTIONAL-005）
  template <typename _Tp>
  typename _Memobj_ref_result<_MemObjPtr, reference_wrapper<_Tp> >::type
  operator()(reference_wrapper<_Tp> __obj) const
  {
    return ::cxx14::invoke(_M_pm, __obj);
  }

  // [R2] 临时/const 对象（std::mem_fn(&C::m)(C()) 合法）：对象按 const 左值绑定，
  // 返回 const R&（std C++14 对右值对象为 R&&；值语义一致，引用 const 性更严格）。
  template <typename _Tp>
  typename _Memfn_data_temp_result<_MemObjPtr, _Tp>::type
  operator()(const _Tp& __obj) const
  {
    return ::cxx14::invoke(_M_pm, __obj);
  }

private:
  _MemObjPtr _M_pm;
};

// GCC functional 第 631-638 行
template <typename _Res, typename _Class>
class _Mem_fn<_Res _Class::*> : public _Mem_fn_base<_Res _Class::*>
{
 public:
  _Mem_fn(_Res _Class::*__pm) : _Mem_fn_base<_Res _Class::*>(__pm) { }
};

} // namespace functional
} // namespace detail

// GCC functional 第 662-676 行
template <typename _Tp, typename _Class>
inline detail::functional::_Mem_fn<_Tp _Class::*>
mem_fn(_Tp _Class::*__pm)
{
  return detail::functional::_Mem_fn<_Tp _Class::*>(__pm);
}

} // namespace cxx14

#endif // _CXX14_FUNCTIONAL_MEM_FN_HPP
