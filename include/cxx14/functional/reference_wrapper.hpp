// cxx14/functional/reference_wrapper.hpp —— C++98 版 reference_wrapper / ref / cref
//
// 来源：third_party/gcc-6.4/include/c++/6/functional（C++14 分支）的
// reference_wrapper 类、ref/cref 重载与 _Reference_wrapper_base 的弱结果类型部分。
// C++98 词汇替换：构造/赋值 = default 删除 -> 普通成员；reference_wrapper(_Tp&&)
// = delete -> 不实现（C++98 无右值引用）；operator() 变参 + forward -> 0~8 元定长
// 重载（实参按值，与 invoke 一致）；std::invoke -> cxx14::invoke。
//
// 本类为全库唯一 reference_wrapper 定义（detail/ext_shim.hpp 的最小版已删除）。
// 为保持 GCC 原文 __shared_count(unique_ptr&&) 的引用删除器路径（实参经 allocator
// construct 后为 const 引用），额外提供 const _Tp& 构造（内部 const_cast）。
#ifndef CXX14_FUNCTIONAL_REFERENCE_WRAPPER_HPP
#define CXX14_FUNCTIONAL_REFERENCE_WRAPPER_HPP 1

#include <cxx14/iterator/iterator.hpp>
#include <cxx14/type_traits/type_traits.hpp>
#include <cxx14/functional/result_of.hpp>
#include <cxx14/functional/invoke.hpp>
#include <cxx14/functional/detail/arity_macros.hpp>

namespace cxx14
{

namespace detail
{
namespace functional
{
// _Reference_wrapper_base 在 C++98 下只需
// 弱结果类型（result_type）传播；嵌套 argument_type 探测依赖表达式 SFINAE，
// C++98 无该能力，按「不可模拟项」跳过（见 docs/cxx14差分-02-STL.md）。
template <typename _Tp>
struct _Reference_wrapper_base : public _Weak_result_type<_Tp>
{
};

// operator() 返回类型：对函数模板参数 _Arg 依赖，避免类实例化时急切求值
// （C++98 无 decltype/auto 返回类型，这是 std::result_of 的等价定长形态）。

// reference_wrapper<PMD> 的 operator() 返回类型必须随**对象实参 cv** 变化
// （C++14 [func.require]/1：INVOKE(PMD, obj) 的结果类型是“成员类型 cv + 对象 cv”
// 限定的 _Res 左值引用）：对象为 const 时得 const _Res&，volatile 对象附加
// volatile，PMD 指向 const 成员时恒含 const。
// _Weak_result_type_impl<_Res _Class::*> 只有可调用体类型、看不到实参 cv，故在带
// _Arg 的 _Refwrap_result 层分派（纯 traits，无表达式 SFINAE，老平台可编译）。
template <typename _Functor>
struct _Refwrap_pmd_member;

template <typename _Res, typename _Class>
struct _Refwrap_pmd_member<_Res _Class::*>
{
  typedef _Res type;
};

// 归一“对象类型”：类/派生对象保持 cv；指针取指向物 cv（顶层 const 属指针本身）；
// reference_wrapper 取底层类型 cv。统一去引用。
template <typename _Arg>
struct _Refwrap_pmd_obj
{
  typedef _Arg type;
};

template <typename _Tp>
struct _Refwrap_pmd_obj<_Tp *>
{
  typedef _Tp type;
};
template <typename _Tp>
struct _Refwrap_pmd_obj<_Tp *const>
{
  typedef _Tp type;
};
template <typename _Tp>
struct _Refwrap_pmd_obj<_Tp *volatile>
{
  typedef _Tp type;
};
template <typename _Tp>
struct _Refwrap_pmd_obj<_Tp *const volatile>
{
  typedef _Tp type;
};
template <typename _Tp>
struct _Refwrap_pmd_obj<reference_wrapper<_Tp> >
{
  typedef _Tp type;
};
template <typename _Tp>
struct _Refwrap_pmd_obj<const reference_wrapper<_Tp> >
{
  typedef _Tp type;
};
template <typename _Tp>
struct _Refwrap_pmd_obj<volatile reference_wrapper<_Tp> >
{
  typedef _Tp type;
};
template <typename _Tp>
struct _Refwrap_pmd_obj<const volatile reference_wrapper<_Tp> >
{
  typedef _Tp type;
};

// 把对象 cv 合并到 _Res 上（4 种组合全特化，避免 conditional 的引用病态）。
template <typename _Res, typename _Obj, bool _C = is_const<_Obj>::value,
          bool _V = is_volatile<_Obj>::value>
struct _Refwrap_pmd_cv;

template <typename _Res, typename _Obj>
struct _Refwrap_pmd_cv<_Res, _Obj, false, false>
{
  typedef _Res type;
};
template <typename _Res, typename _Obj>
struct _Refwrap_pmd_cv<_Res, _Obj, true, false>
{
  typedef typename add_const<_Res>::type type;
};
// volatile / const volatile 对象实参的返回引用传播 volatile（C++14
// [func.require]/1；与 invoke.hpp 的 _Memobj_ref volatile 特化一致）。
template <typename _Res, typename _Obj>
struct _Refwrap_pmd_cv<_Res, _Obj, false, true>
{
  typedef typename add_volatile<_Res>::type type;
};
template <typename _Res, typename _Obj>
struct _Refwrap_pmd_cv<_Res, _Obj, true, true>
{
  typedef typename add_cv<_Res>::type type;
};

template <typename _Res, typename _Arg>
struct _Refwrap_pmd_result
{
  typedef typename remove_reference<_Arg>::type _Arg0;
  typedef typename _Refwrap_pmd_obj<_Arg0>::type _Obj;
  typedef typename _Refwrap_pmd_cv<_Res, _Obj>::type _ResCv;
  typedef _ResCv &type;
};

// 选择器：仅“成员数据指针”走 PMD 分派，其余保持弱结果类型（PMF 等不受影响）。
template <typename _Functor, typename _Arg,
          bool = is_member_object_pointer<_Functor>::value>
struct _Refwrap_result_select
{
  typedef typename _Weak_result_type_or_void<_Functor>::type type;
};

template <typename _Functor, typename _Arg>
struct _Refwrap_result_select<_Functor, _Arg, true>
    : public _Refwrap_pmd_result<
          typename _Refwrap_pmd_member<_Functor>::type, _Arg>
{
};


template <typename _Functor, typename _Arg>
struct _Refwrap_result : public _Refwrap_result_select<_Functor, _Arg>
{
};

// reference_wrapper 构造用 addressof：
//   * 普通对象类型/const 对象类型都绕过重载 operator&（C++98 无 std::addressof，
//     用 cxx14::addressof；const 档由 const_cast 保持 _Tp 的 cv 语义）——不能直接
//     写 `&__r`，重载 operator& 会返回诱饵指针；
//   * 函数类型（reference_wrapper<R(A...)>）直接用 `&__r` 取函数指针（函数类型
//     不能 reinterpret_cast 成 char&，且函数没有重载 operator&）。
template <typename _Tp, bool = is_function<_Tp>::value,
          bool = is_const<_Tp>::value>
struct _Refwrap_addressof;

template <typename _Tp>
struct _Refwrap_addressof<_Tp, false, false>
{
  // 普通对象档调唯一实现 cxx14::addressof（绕过重载 operator&）；const 档用
  // const_cast 保持原语义（addressof 对 const T 返回 const T*）。
  static _Tp*
  get(_Tp& __r)
  {
    return ::cxx14::addressof(__r);
  }

  static _Tp*
  get(const _Tp& __r)
  {
    return const_cast<_Tp*>(::cxx14::addressof(__r));
  }
};

template <typename _Tp>
struct _Refwrap_addressof<_Tp, false, true>
{
  static _Tp*
  get(_Tp& __r)
  {
    // _Tp 本身已是 const 限定：addressof 返回 const 指针，const_cast 仅为匹配
    // _Tp* 返回类型（去掉的是 addressof 实现内部的 const volatile，不是对象的 const）。
    return const_cast<_Tp*>(::cxx14::addressof(__r));
  }
};

template <typename _Tp>
struct _Refwrap_addressof<_Tp, true, false>
{
  static _Tp*
  get(_Tp& __r)
  {
    return &__r;
  }
};

} // namespace functional
} // namespace detail

template <typename _Tp>
class reference_wrapper
    : public detail::functional::_Reference_wrapper_base<typename remove_cv<_Tp>::type>
{
  _Tp* _M_data;

public:
  typedef _Tp type;

  reference_wrapper(_Tp& __indata)
      : _M_data(detail::functional::_Refwrap_addressof<_Tp>::get(__indata))
  {
  }

  // 内部路径（allocator construct 中转）传入 const 引用；底层对象非 const 时仍以
  // 非 const 左值转发。用模板 + enable_if 限定同类型且非函数类型，避免函数类型时
  // 与上面的 _Tp& 构造重定义（C++98 无 = delete / requires）。
  template <typename _Up>
  reference_wrapper(
      const _Up& __indata,
      typename enable_if<is_same<_Tp, _Up>::value && !is_function<_Tp>::value,
                         int>::type = 0)
      : _M_data(detail::functional::_Refwrap_addressof<_Tp>::get(__indata))
  {
  }

  reference_wrapper(const reference_wrapper& __inref)
      : _M_data(__inref._M_data)
  {
  }

  reference_wrapper&
  operator=(const reference_wrapper& __inref)
  {
    _M_data = __inref._M_data;
    return *this;
  }

  operator _Tp&() const { return this->get(); }

  _Tp&
  get() const
  {
    return *_M_data;
  }

  // reference_wrapper 可调用：GCC 原文 operator() 变参 + forward -> 0~8 元定长。
  typename detail::functional::_Refwrap_result<
      typename remove_cv<_Tp>::type, _Tp>::type
  operator()() const
  {
    return ::cxx14::invoke(this->get());
  }

#define CXX14_FUNCTIONAL_REFWRAP_OP(n)                                        \
  template <CXX14_FUNCTIONAL_TEMPLATE_PARAMS_##n>                             \
  typename detail::functional::_Refwrap_result<                               \
      typename remove_cv<_Tp>::type, _A1>::type                               \
  operator()(CXX14_FUNCTIONAL_REF_PARAMS_##n) const                          \
  {                                                                           \
    return ::cxx14::invoke(this->get(), CXX14_FUNCTIONAL_ARG_NAMES_##n);      \
  }

  CXX14_FUNCTIONAL_REFWRAP_OP(1)
  CXX14_FUNCTIONAL_REFWRAP_OP(2)
  CXX14_FUNCTIONAL_REFWRAP_OP(3)
  CXX14_FUNCTIONAL_REFWRAP_OP(4)
  CXX14_FUNCTIONAL_REFWRAP_OP(5)
  CXX14_FUNCTIONAL_REFWRAP_OP(6)
  CXX14_FUNCTIONAL_REFWRAP_OP(7)
  CXX14_FUNCTIONAL_REFWRAP_OP(8)


private:
};

template <typename _Tp>
inline reference_wrapper<_Tp>
ref(_Tp& __t)
{
  return reference_wrapper<_Tp>(__t);
}

template <typename _Tp>
inline reference_wrapper<const _Tp>
cref(const _Tp& __t)
{
  return reference_wrapper<const _Tp>(__t);
}


template <typename _Tp>
inline reference_wrapper<_Tp>
ref(reference_wrapper<_Tp> __t)
{
  return __t;
}


template <typename _Tp>
inline reference_wrapper<const _Tp>
cref(reference_wrapper<_Tp> __t)
{
  return cref(__t.get());
}


} // namespace cxx14

#endif // CXX14_FUNCTIONAL_REFERENCE_WRAPPER_HPP
