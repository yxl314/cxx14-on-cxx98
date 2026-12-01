// ===========================================================================
// cxx14/functional/invoke.hpp —— C++98 版 invoke / __invoke
//
// 来源：src/third_party/gcc-6.4/include/c++/6/functional（C++14 分支）
//       第 187-265 行 __inv_unwrap / __invoke_impl / __invoke；
//       第 254-265 行为 C++17 公开 invoke（C++14 编译器不编译该分支），
//       本移植按任务要求把内部 __invoke 提升为公开 cxx14::invoke（供
//       thread/async/bind/refwrap 使用），类名/调用分派标签逐字保留。
// C++98 词汇替换（见 docs/cxx14差分-02-STL.md）：
//   * 变参 _Args&&... -> 0~8 元定长重载（CXX14_FUNCTIONAL_MAX_ARGS = 8）；
//   * 转发引用 -> 可调用对象按 _Fn& / const _Fn& 两种引用形态，
//     实参按左值引用（C++98 无完美转发，无法绑定右值实参；需要移动时由调用方显式用
//     cxx14::tag/rvalue，调用点与 GCC 的 std::forward 等价语义见文档）；
//   * decltype/result_of 返回类型 -> _Weak_result_type（函数对象需 result_type，
//     函数/成员函数指针由类型本身推导）；
//   * noexcept 删除。
// 分派标签 __invoke_memfun_ref 等与 GCC 6.4 functional/type_traits 同名保留。
// ===========================================================================
#ifndef _CXX14_FUNCTIONAL_INVOKE_HPP
#define _CXX14_FUNCTIONAL_INVOKE_HPP 1

#include <cxx14/type_traits/type_traits.hpp>
#include <cxx14/functional/result_of.hpp>

namespace cxx14
{

// reference_wrapper 的前置声明（定义见 reference_wrapper.hpp）
template <typename _Tp>
class reference_wrapper;

namespace detail
{
namespace functional
{

// GCC 6.4 bits/invoke.h / type_traits 的调用类型标签（同名保留）。
struct __invoke_memfun_ref
{
};
struct __invoke_memfun_deref
{
};
struct __invoke_memobj_ref
{
};
struct __invoke_memobj_deref
{
};

// C++11 的 __inv_unwrap（reference_wrapper -> 左值引用）；C++98 用偏特化。
template <typename _Tp>
struct __inv_unwrap
{
  typedef _Tp type;
};

template <typename _Tp>
struct __inv_unwrap<reference_wrapper<_Tp> >
{
  typedef _Tp& type;
};

// 对象形态归一化：T& / T* / reference_wrapper<T> -> T&（GCC 的 __invoke_impl
// 用 __invfwd/std::forward 完成同等语义）。
template <typename _Tp>
struct __invoke_obj_traits
{
  static _Tp&
  __get(_Tp& __t)
  {
    return __t;
  }
};

template <typename _Tp>
struct __invoke_obj_traits<_Tp*>
{
  static _Tp&
  __get(_Tp* __t)
  {
    return *__t;
  }
};

template <typename _Tp>
struct __invoke_obj_traits<reference_wrapper<_Tp> >
{
  static _Tp&
  __get(reference_wrapper<_Tp> __t);
};

/// Invoke a callable object.（GCC functional 第 243-253 行 __invoke 的 C++98 形态）
template <typename _Fn>
typename _Weak_result_type_or_void<_Fn>::type
invoke(_Fn& __f)
{
  return __f();
}

template <typename _Fn, typename _A1>
typename _Weak_result_type_or_void<_Fn>::type
invoke(_Fn& __f, _A1& __a1)
{
  return __f(__a1);
}

template <typename _Fn, typename _A1, typename _A2>
typename _Weak_result_type_or_void<_Fn>::type
invoke(_Fn& __f, _A1& __a1, _A2& __a2)
{
  return __f(__a1, __a2);
}

template <typename _Fn, typename _A1, typename _A2, typename _A3>
typename _Weak_result_type_or_void<_Fn>::type
invoke(_Fn& __f, _A1& __a1, _A2& __a2, _A3& __a3)
{
  return __f(__a1, __a2, __a3);
}

template <typename _Fn, typename _A1, typename _A2, typename _A3, typename _A4>
typename _Weak_result_type_or_void<_Fn>::type
invoke(_Fn& __f, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4)
{
  return __f(__a1, __a2, __a3, __a4);
}

template <typename _Fn, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
typename _Weak_result_type_or_void<_Fn>::type
invoke(_Fn& __f, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5)
{
  return __f(__a1, __a2, __a3, __a4, __a5);
}

template <typename _Fn, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
typename _Weak_result_type_or_void<_Fn>::type
invoke(_Fn& __f, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6)
{
  return __f(__a1, __a2, __a3, __a4, __a5, __a6);
}

template <typename _Fn, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
typename _Weak_result_type_or_void<_Fn>::type
invoke(_Fn& __f, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7)
{
  return __f(__a1, __a2, __a3, __a4, __a5, __a6, __a7);
}

template <typename _Fn, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
typename _Weak_result_type_or_void<_Fn>::type
invoke(_Fn& __f, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7, _A8& __a8)
{
  return __f(__a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8);
}

template <typename _Fn>
typename _Weak_result_type_or_void<_Fn>::type
invoke(const _Fn& __f)
{
  return __f();
}

template <typename _Fn, typename _A1>
typename _Weak_result_type_or_void<_Fn>::type
invoke(const _Fn& __f, _A1& __a1)
{
  return __f(__a1);
}

template <typename _Fn, typename _A1, typename _A2>
typename _Weak_result_type_or_void<_Fn>::type
invoke(const _Fn& __f, _A1& __a1, _A2& __a2)
{
  return __f(__a1, __a2);
}

template <typename _Fn, typename _A1, typename _A2, typename _A3>
typename _Weak_result_type_or_void<_Fn>::type
invoke(const _Fn& __f, _A1& __a1, _A2& __a2, _A3& __a3)
{
  return __f(__a1, __a2, __a3);
}

template <typename _Fn, typename _A1, typename _A2, typename _A3, typename _A4>
typename _Weak_result_type_or_void<_Fn>::type
invoke(const _Fn& __f, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4)
{
  return __f(__a1, __a2, __a3, __a4);
}

template <typename _Fn, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
typename _Weak_result_type_or_void<_Fn>::type
invoke(const _Fn& __f, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5)
{
  return __f(__a1, __a2, __a3, __a4, __a5);
}

template <typename _Fn, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
typename _Weak_result_type_or_void<_Fn>::type
invoke(const _Fn& __f, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6)
{
  return __f(__a1, __a2, __a3, __a4, __a5, __a6);
}

template <typename _Fn, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
typename _Weak_result_type_or_void<_Fn>::type
invoke(const _Fn& __f, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7)
{
  return __f(__a1, __a2, __a3, __a4, __a5, __a6, __a7);
}

template <typename _Fn, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
typename _Weak_result_type_or_void<_Fn>::type
invoke(const _Fn& __f, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7, _A8& __a8)
{
  return __f(__a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8);
}

template <typename _R, typename _C, typename _Obj>
_R invoke(_R (_C::*__f)(), _Obj& __o)
{
  return (__invoke_obj_traits<_Obj>::__get(__o).*__f)();
}

template <typename _R, typename _C, typename _Obj>
_R invoke(_R (_C::*__f)(), _Obj* __o)
{
  return ((*__o).*__f)();
}

template <typename _R, typename _C, typename _A1, typename _Obj>
_R invoke(_R (_C::*__f)(_A1), _Obj& __o, _A1& __a1)
{
  return (__invoke_obj_traits<_Obj>::__get(__o).*__f)(__a1);
}

template <typename _R, typename _C, typename _A1, typename _Obj>
_R invoke(_R (_C::*__f)(_A1), _Obj* __o, _A1& __a1)
{
  return ((*__o).*__f)(__a1);
}

template <typename _R, typename _C, typename _A1, typename _A2, typename _Obj>
_R invoke(_R (_C::*__f)(_A1, _A2), _Obj& __o, _A1& __a1, _A2& __a2)
{
  return (__invoke_obj_traits<_Obj>::__get(__o).*__f)(__a1, __a2);
}

template <typename _R, typename _C, typename _A1, typename _A2, typename _Obj>
_R invoke(_R (_C::*__f)(_A1, _A2), _Obj* __o, _A1& __a1, _A2& __a2)
{
  return ((*__o).*__f)(__a1, __a2);
}

template <typename _R, typename _C, typename _A1, typename _A2, typename _A3, typename _Obj>
_R invoke(_R (_C::*__f)(_A1, _A2, _A3), _Obj& __o, _A1& __a1, _A2& __a2, _A3& __a3)
{
  return (__invoke_obj_traits<_Obj>::__get(__o).*__f)(__a1, __a2, __a3);
}

template <typename _R, typename _C, typename _A1, typename _A2, typename _A3, typename _Obj>
_R invoke(_R (_C::*__f)(_A1, _A2, _A3), _Obj* __o, _A1& __a1, _A2& __a2, _A3& __a3)
{
  return ((*__o).*__f)(__a1, __a2, __a3);
}

template <typename _R, typename _C, typename _A1, typename _A2, typename _A3, typename _A4, typename _Obj>
_R invoke(_R (_C::*__f)(_A1, _A2, _A3, _A4), _Obj& __o, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4)
{
  return (__invoke_obj_traits<_Obj>::__get(__o).*__f)(__a1, __a2, __a3, __a4);
}

template <typename _R, typename _C, typename _A1, typename _A2, typename _A3, typename _A4, typename _Obj>
_R invoke(_R (_C::*__f)(_A1, _A2, _A3, _A4), _Obj* __o, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4)
{
  return ((*__o).*__f)(__a1, __a2, __a3, __a4);
}

template <typename _R, typename _C, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _Obj>
_R invoke(_R (_C::*__f)(_A1, _A2, _A3, _A4, _A5), _Obj& __o, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5)
{
  return (__invoke_obj_traits<_Obj>::__get(__o).*__f)(__a1, __a2, __a3, __a4, __a5);
}

template <typename _R, typename _C, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _Obj>
_R invoke(_R (_C::*__f)(_A1, _A2, _A3, _A4, _A5), _Obj* __o, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5)
{
  return ((*__o).*__f)(__a1, __a2, __a3, __a4, __a5);
}

template <typename _R, typename _C, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _Obj>
_R invoke(_R (_C::*__f)(_A1, _A2, _A3, _A4, _A5, _A6), _Obj& __o, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6)
{
  return (__invoke_obj_traits<_Obj>::__get(__o).*__f)(__a1, __a2, __a3, __a4, __a5, __a6);
}

template <typename _R, typename _C, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _Obj>
_R invoke(_R (_C::*__f)(_A1, _A2, _A3, _A4, _A5, _A6), _Obj* __o, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6)
{
  return ((*__o).*__f)(__a1, __a2, __a3, __a4, __a5, __a6);
}

template <typename _R, typename _C, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _Obj>
_R invoke(_R (_C::*__f)(_A1, _A2, _A3, _A4, _A5, _A6, _A7), _Obj& __o, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7)
{
  return (__invoke_obj_traits<_Obj>::__get(__o).*__f)(__a1, __a2, __a3, __a4, __a5, __a6, __a7);
}

template <typename _R, typename _C, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _Obj>
_R invoke(_R (_C::*__f)(_A1, _A2, _A3, _A4, _A5, _A6, _A7), _Obj* __o, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7)
{
  return ((*__o).*__f)(__a1, __a2, __a3, __a4, __a5, __a6, __a7);
}

template <typename _R, typename _C, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8, typename _Obj>
_R invoke(_R (_C::*__f)(_A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8), _Obj& __o, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7, _A8& __a8)
{
  return (__invoke_obj_traits<_Obj>::__get(__o).*__f)(__a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8);
}

template <typename _R, typename _C, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8, typename _Obj>
_R invoke(_R (_C::*__f)(_A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8), _Obj* __o, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7, _A8& __a8)
{
  return ((*__o).*__f)(__a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8);
}

template <typename _R, typename _C, typename _Obj>
_R invoke(_R (_C::*__f)() const, _Obj& __o)
{
  return (__invoke_obj_traits<_Obj>::__get(__o).*__f)();
}

template <typename _R, typename _C, typename _Obj>
_R invoke(_R (_C::*__f)() const, _Obj* __o)
{
  return ((*__o).*__f)();
}

template <typename _R, typename _C, typename _A1, typename _Obj>
_R invoke(_R (_C::*__f)(_A1) const, _Obj& __o, _A1& __a1)
{
  return (__invoke_obj_traits<_Obj>::__get(__o).*__f)(__a1);
}

template <typename _R, typename _C, typename _A1, typename _Obj>
_R invoke(_R (_C::*__f)(_A1) const, _Obj* __o, _A1& __a1)
{
  return ((*__o).*__f)(__a1);
}

template <typename _R, typename _C, typename _A1, typename _A2, typename _Obj>
_R invoke(_R (_C::*__f)(_A1, _A2) const, _Obj& __o, _A1& __a1, _A2& __a2)
{
  return (__invoke_obj_traits<_Obj>::__get(__o).*__f)(__a1, __a2);
}

template <typename _R, typename _C, typename _A1, typename _A2, typename _Obj>
_R invoke(_R (_C::*__f)(_A1, _A2) const, _Obj* __o, _A1& __a1, _A2& __a2)
{
  return ((*__o).*__f)(__a1, __a2);
}

template <typename _R, typename _C, typename _A1, typename _A2, typename _A3, typename _Obj>
_R invoke(_R (_C::*__f)(_A1, _A2, _A3) const, _Obj& __o, _A1& __a1, _A2& __a2, _A3& __a3)
{
  return (__invoke_obj_traits<_Obj>::__get(__o).*__f)(__a1, __a2, __a3);
}

template <typename _R, typename _C, typename _A1, typename _A2, typename _A3, typename _Obj>
_R invoke(_R (_C::*__f)(_A1, _A2, _A3) const, _Obj* __o, _A1& __a1, _A2& __a2, _A3& __a3)
{
  return ((*__o).*__f)(__a1, __a2, __a3);
}

template <typename _R, typename _C, typename _A1, typename _A2, typename _A3, typename _A4, typename _Obj>
_R invoke(_R (_C::*__f)(_A1, _A2, _A3, _A4) const, _Obj& __o, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4)
{
  return (__invoke_obj_traits<_Obj>::__get(__o).*__f)(__a1, __a2, __a3, __a4);
}

template <typename _R, typename _C, typename _A1, typename _A2, typename _A3, typename _A4, typename _Obj>
_R invoke(_R (_C::*__f)(_A1, _A2, _A3, _A4) const, _Obj* __o, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4)
{
  return ((*__o).*__f)(__a1, __a2, __a3, __a4);
}

template <typename _R, typename _C, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _Obj>
_R invoke(_R (_C::*__f)(_A1, _A2, _A3, _A4, _A5) const, _Obj& __o, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5)
{
  return (__invoke_obj_traits<_Obj>::__get(__o).*__f)(__a1, __a2, __a3, __a4, __a5);
}

template <typename _R, typename _C, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _Obj>
_R invoke(_R (_C::*__f)(_A1, _A2, _A3, _A4, _A5) const, _Obj* __o, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5)
{
  return ((*__o).*__f)(__a1, __a2, __a3, __a4, __a5);
}

template <typename _R, typename _C, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _Obj>
_R invoke(_R (_C::*__f)(_A1, _A2, _A3, _A4, _A5, _A6) const, _Obj& __o, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6)
{
  return (__invoke_obj_traits<_Obj>::__get(__o).*__f)(__a1, __a2, __a3, __a4, __a5, __a6);
}

template <typename _R, typename _C, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _Obj>
_R invoke(_R (_C::*__f)(_A1, _A2, _A3, _A4, _A5, _A6) const, _Obj* __o, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6)
{
  return ((*__o).*__f)(__a1, __a2, __a3, __a4, __a5, __a6);
}

template <typename _R, typename _C, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _Obj>
_R invoke(_R (_C::*__f)(_A1, _A2, _A3, _A4, _A5, _A6, _A7) const, _Obj& __o, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7)
{
  return (__invoke_obj_traits<_Obj>::__get(__o).*__f)(__a1, __a2, __a3, __a4, __a5, __a6, __a7);
}

template <typename _R, typename _C, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _Obj>
_R invoke(_R (_C::*__f)(_A1, _A2, _A3, _A4, _A5, _A6, _A7) const, _Obj* __o, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7)
{
  return ((*__o).*__f)(__a1, __a2, __a3, __a4, __a5, __a6, __a7);
}

template <typename _R, typename _C, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8, typename _Obj>
_R invoke(_R (_C::*__f)(_A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8) const, _Obj& __o, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7, _A8& __a8)
{
  return (__invoke_obj_traits<_Obj>::__get(__o).*__f)(__a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8);
}

template <typename _R, typename _C, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8, typename _Obj>
_R invoke(_R (_C::*__f)(_A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8) const, _Obj* __o, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7, _A8& __a8)
{
  return ((*__o).*__f)(__a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8);
}

template <typename _R, typename _C, typename _Obj>
_R invoke(_R (_C::*__f)() volatile, _Obj& __o)
{
  return (__invoke_obj_traits<_Obj>::__get(__o).*__f)();
}

template <typename _R, typename _C, typename _Obj>
_R invoke(_R (_C::*__f)() volatile, _Obj* __o)
{
  return ((*__o).*__f)();
}

template <typename _R, typename _C, typename _A1, typename _Obj>
_R invoke(_R (_C::*__f)(_A1) volatile, _Obj& __o, _A1& __a1)
{
  return (__invoke_obj_traits<_Obj>::__get(__o).*__f)(__a1);
}

template <typename _R, typename _C, typename _A1, typename _Obj>
_R invoke(_R (_C::*__f)(_A1) volatile, _Obj* __o, _A1& __a1)
{
  return ((*__o).*__f)(__a1);
}

template <typename _R, typename _C, typename _A1, typename _A2, typename _Obj>
_R invoke(_R (_C::*__f)(_A1, _A2) volatile, _Obj& __o, _A1& __a1, _A2& __a2)
{
  return (__invoke_obj_traits<_Obj>::__get(__o).*__f)(__a1, __a2);
}

template <typename _R, typename _C, typename _A1, typename _A2, typename _Obj>
_R invoke(_R (_C::*__f)(_A1, _A2) volatile, _Obj* __o, _A1& __a1, _A2& __a2)
{
  return ((*__o).*__f)(__a1, __a2);
}

template <typename _R, typename _C, typename _A1, typename _A2, typename _A3, typename _Obj>
_R invoke(_R (_C::*__f)(_A1, _A2, _A3) volatile, _Obj& __o, _A1& __a1, _A2& __a2, _A3& __a3)
{
  return (__invoke_obj_traits<_Obj>::__get(__o).*__f)(__a1, __a2, __a3);
}

template <typename _R, typename _C, typename _A1, typename _A2, typename _A3, typename _Obj>
_R invoke(_R (_C::*__f)(_A1, _A2, _A3) volatile, _Obj* __o, _A1& __a1, _A2& __a2, _A3& __a3)
{
  return ((*__o).*__f)(__a1, __a2, __a3);
}

template <typename _R, typename _C, typename _A1, typename _A2, typename _A3, typename _A4, typename _Obj>
_R invoke(_R (_C::*__f)(_A1, _A2, _A3, _A4) volatile, _Obj& __o, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4)
{
  return (__invoke_obj_traits<_Obj>::__get(__o).*__f)(__a1, __a2, __a3, __a4);
}

template <typename _R, typename _C, typename _A1, typename _A2, typename _A3, typename _A4, typename _Obj>
_R invoke(_R (_C::*__f)(_A1, _A2, _A3, _A4) volatile, _Obj* __o, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4)
{
  return ((*__o).*__f)(__a1, __a2, __a3, __a4);
}

template <typename _R, typename _C, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _Obj>
_R invoke(_R (_C::*__f)(_A1, _A2, _A3, _A4, _A5) volatile, _Obj& __o, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5)
{
  return (__invoke_obj_traits<_Obj>::__get(__o).*__f)(__a1, __a2, __a3, __a4, __a5);
}

template <typename _R, typename _C, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _Obj>
_R invoke(_R (_C::*__f)(_A1, _A2, _A3, _A4, _A5) volatile, _Obj* __o, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5)
{
  return ((*__o).*__f)(__a1, __a2, __a3, __a4, __a5);
}

template <typename _R, typename _C, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _Obj>
_R invoke(_R (_C::*__f)(_A1, _A2, _A3, _A4, _A5, _A6) volatile, _Obj& __o, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6)
{
  return (__invoke_obj_traits<_Obj>::__get(__o).*__f)(__a1, __a2, __a3, __a4, __a5, __a6);
}

template <typename _R, typename _C, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _Obj>
_R invoke(_R (_C::*__f)(_A1, _A2, _A3, _A4, _A5, _A6) volatile, _Obj* __o, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6)
{
  return ((*__o).*__f)(__a1, __a2, __a3, __a4, __a5, __a6);
}

template <typename _R, typename _C, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _Obj>
_R invoke(_R (_C::*__f)(_A1, _A2, _A3, _A4, _A5, _A6, _A7) volatile, _Obj& __o, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7)
{
  return (__invoke_obj_traits<_Obj>::__get(__o).*__f)(__a1, __a2, __a3, __a4, __a5, __a6, __a7);
}

template <typename _R, typename _C, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _Obj>
_R invoke(_R (_C::*__f)(_A1, _A2, _A3, _A4, _A5, _A6, _A7) volatile, _Obj* __o, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7)
{
  return ((*__o).*__f)(__a1, __a2, __a3, __a4, __a5, __a6, __a7);
}

template <typename _R, typename _C, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8, typename _Obj>
_R invoke(_R (_C::*__f)(_A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8) volatile, _Obj& __o, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7, _A8& __a8)
{
  return (__invoke_obj_traits<_Obj>::__get(__o).*__f)(__a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8);
}

template <typename _R, typename _C, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8, typename _Obj>
_R invoke(_R (_C::*__f)(_A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8) volatile, _Obj* __o, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7, _A8& __a8)
{
  return ((*__o).*__f)(__a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8);
}

template <typename _R, typename _C, typename _Obj>
_R invoke(_R (_C::*__f)() const volatile, _Obj& __o)
{
  return (__invoke_obj_traits<_Obj>::__get(__o).*__f)();
}

template <typename _R, typename _C, typename _Obj>
_R invoke(_R (_C::*__f)() const volatile, _Obj* __o)
{
  return ((*__o).*__f)();
}

template <typename _R, typename _C, typename _A1, typename _Obj>
_R invoke(_R (_C::*__f)(_A1) const volatile, _Obj& __o, _A1& __a1)
{
  return (__invoke_obj_traits<_Obj>::__get(__o).*__f)(__a1);
}

template <typename _R, typename _C, typename _A1, typename _Obj>
_R invoke(_R (_C::*__f)(_A1) const volatile, _Obj* __o, _A1& __a1)
{
  return ((*__o).*__f)(__a1);
}

template <typename _R, typename _C, typename _A1, typename _A2, typename _Obj>
_R invoke(_R (_C::*__f)(_A1, _A2) const volatile, _Obj& __o, _A1& __a1, _A2& __a2)
{
  return (__invoke_obj_traits<_Obj>::__get(__o).*__f)(__a1, __a2);
}

template <typename _R, typename _C, typename _A1, typename _A2, typename _Obj>
_R invoke(_R (_C::*__f)(_A1, _A2) const volatile, _Obj* __o, _A1& __a1, _A2& __a2)
{
  return ((*__o).*__f)(__a1, __a2);
}

template <typename _R, typename _C, typename _A1, typename _A2, typename _A3, typename _Obj>
_R invoke(_R (_C::*__f)(_A1, _A2, _A3) const volatile, _Obj& __o, _A1& __a1, _A2& __a2, _A3& __a3)
{
  return (__invoke_obj_traits<_Obj>::__get(__o).*__f)(__a1, __a2, __a3);
}

template <typename _R, typename _C, typename _A1, typename _A2, typename _A3, typename _Obj>
_R invoke(_R (_C::*__f)(_A1, _A2, _A3) const volatile, _Obj* __o, _A1& __a1, _A2& __a2, _A3& __a3)
{
  return ((*__o).*__f)(__a1, __a2, __a3);
}

template <typename _R, typename _C, typename _A1, typename _A2, typename _A3, typename _A4, typename _Obj>
_R invoke(_R (_C::*__f)(_A1, _A2, _A3, _A4) const volatile, _Obj& __o, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4)
{
  return (__invoke_obj_traits<_Obj>::__get(__o).*__f)(__a1, __a2, __a3, __a4);
}

template <typename _R, typename _C, typename _A1, typename _A2, typename _A3, typename _A4, typename _Obj>
_R invoke(_R (_C::*__f)(_A1, _A2, _A3, _A4) const volatile, _Obj* __o, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4)
{
  return ((*__o).*__f)(__a1, __a2, __a3, __a4);
}

template <typename _R, typename _C, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _Obj>
_R invoke(_R (_C::*__f)(_A1, _A2, _A3, _A4, _A5) const volatile, _Obj& __o, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5)
{
  return (__invoke_obj_traits<_Obj>::__get(__o).*__f)(__a1, __a2, __a3, __a4, __a5);
}

template <typename _R, typename _C, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _Obj>
_R invoke(_R (_C::*__f)(_A1, _A2, _A3, _A4, _A5) const volatile, _Obj* __o, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5)
{
  return ((*__o).*__f)(__a1, __a2, __a3, __a4, __a5);
}

template <typename _R, typename _C, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _Obj>
_R invoke(_R (_C::*__f)(_A1, _A2, _A3, _A4, _A5, _A6) const volatile, _Obj& __o, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6)
{
  return (__invoke_obj_traits<_Obj>::__get(__o).*__f)(__a1, __a2, __a3, __a4, __a5, __a6);
}

template <typename _R, typename _C, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _Obj>
_R invoke(_R (_C::*__f)(_A1, _A2, _A3, _A4, _A5, _A6) const volatile, _Obj* __o, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6)
{
  return ((*__o).*__f)(__a1, __a2, __a3, __a4, __a5, __a6);
}

template <typename _R, typename _C, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _Obj>
_R invoke(_R (_C::*__f)(_A1, _A2, _A3, _A4, _A5, _A6, _A7) const volatile, _Obj& __o, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7)
{
  return (__invoke_obj_traits<_Obj>::__get(__o).*__f)(__a1, __a2, __a3, __a4, __a5, __a6, __a7);
}

template <typename _R, typename _C, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _Obj>
_R invoke(_R (_C::*__f)(_A1, _A2, _A3, _A4, _A5, _A6, _A7) const volatile, _Obj* __o, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7)
{
  return ((*__o).*__f)(__a1, __a2, __a3, __a4, __a5, __a6, __a7);
}

template <typename _R, typename _C, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8, typename _Obj>
_R invoke(_R (_C::*__f)(_A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8) const volatile, _Obj& __o, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7, _A8& __a8)
{
  return (__invoke_obj_traits<_Obj>::__get(__o).*__f)(__a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8);
}

template <typename _R, typename _C, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8, typename _Obj>
_R invoke(_R (_C::*__f)(_A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8) const volatile, _Obj* __o, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7, _A8& __a8)
{
  return ((*__o).*__f)(__a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8);
}

template <typename _R, typename _C, typename _Obj>
_R&
invoke(_R _C::*__f, _Obj& __o)
{
  return __invoke_obj_traits<_Obj>::__get(__o).*__f;
}

template <typename _R, typename _C, typename _Obj>
const _R&
invoke(_R _C::*__f, const _Obj& __o)
{
  return __invoke_obj_traits<const _Obj>::__get(__o).*__f;
}

template <typename _R, typename _C, typename _Obj>
_R&
invoke(_R _C::*__f, _Obj* __o)
{
  return (*__o).*__f;
}

template <typename _Fn>
typename _Weak_result_type_or_void<_Fn>::type
__invoke(_Fn& __f)
{
  return invoke(__f);
}

template <typename _Fn, typename _A1>
typename _Weak_result_type_or_void<_Fn>::type
__invoke(_Fn& __f, _A1& __a1)
{
  return invoke(__f, __a1);
}

template <typename _Fn, typename _A1, typename _A2>
typename _Weak_result_type_or_void<_Fn>::type
__invoke(_Fn& __f, _A1& __a1, _A2& __a2)
{
  return invoke(__f, __a1, __a2);
}

template <typename _Fn, typename _A1, typename _A2, typename _A3>
typename _Weak_result_type_or_void<_Fn>::type
__invoke(_Fn& __f, _A1& __a1, _A2& __a2, _A3& __a3)
{
  return invoke(__f, __a1, __a2, __a3);
}

template <typename _Fn, typename _A1, typename _A2, typename _A3, typename _A4>
typename _Weak_result_type_or_void<_Fn>::type
__invoke(_Fn& __f, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4)
{
  return invoke(__f, __a1, __a2, __a3, __a4);
}

template <typename _Fn, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
typename _Weak_result_type_or_void<_Fn>::type
__invoke(_Fn& __f, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5)
{
  return invoke(__f, __a1, __a2, __a3, __a4, __a5);
}

template <typename _Fn, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
typename _Weak_result_type_or_void<_Fn>::type
__invoke(_Fn& __f, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6)
{
  return invoke(__f, __a1, __a2, __a3, __a4, __a5, __a6);
}

template <typename _Fn, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
typename _Weak_result_type_or_void<_Fn>::type
__invoke(_Fn& __f, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7)
{
  return invoke(__f, __a1, __a2, __a3, __a4, __a5, __a6, __a7);
}

template <typename _Fn, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
typename _Weak_result_type_or_void<_Fn>::type
__invoke(_Fn& __f, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7, _A8& __a8)
{
  return invoke(__f, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8);
}


} // namespace functional
} // namespace detail

/// Invoke a callable object.（C++14 内部 __invoke 的公开等价物）
using detail::functional::invoke;

} // namespace cxx14

#endif // _CXX14_FUNCTIONAL_INVOKE_HPP
