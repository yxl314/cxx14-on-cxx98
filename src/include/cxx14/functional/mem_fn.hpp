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

private:
  _MemFunPtr _M_pmf;
};

// GCC functional 第 608-625 行：成员对象指针形态。
// C++98 无 auto/decltype：用 _Memobj_ref 从成员指针类型 + 对象 const 性
// 推导引用类型（对应 GCC 原文 __invoke 的返回类型推导）。
template <typename _MemObjPtr, typename _Obj>
struct _Memobj_ref;

template <typename _R, typename _C, typename _Obj>
struct _Memobj_ref<_R _C::*, _Obj>
{
  typedef _R& type;
};

template <typename _R, typename _C, typename _Obj>
struct _Memobj_ref<_R _C::*, const _Obj>
{
  typedef const _R& type;
};

template <typename _MemObjPtr>
class _Mem_fn_base<_MemObjPtr, false>
{
  typedef integral_constant<size_t, 0> _Arity;
  typedef false_type _Varargs;

public:
  explicit _Mem_fn_base(_MemObjPtr __pm) : _M_pm(__pm) { }

  template <typename _Tp>
  typename _Memobj_ref<_MemObjPtr, _Tp>::type
  operator()(_Tp& __obj) const
  {
    return ::cxx14::invoke(_M_pm, __obj);
  }

  template <typename _Tp>
  typename _Memobj_ref<_MemObjPtr, _Tp>::type
  operator()(_Tp* __obj) const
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
