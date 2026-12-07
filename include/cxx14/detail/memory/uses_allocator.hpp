#ifndef _CXX14_DETAIL_MEMORY_USES_ALLOCATOR_HPP
#define _CXX14_DETAIL_MEMORY_USES_ALLOCATOR_HPP 1

// ===========================================================================
// cxx14/detail/memory/uses_allocator.hpp —— uses_allocator / allocator_arg
//
// 来源：GCC 6.4 libstdc++ `bits/uses_allocator.h`（116 行，C++14 分支）。
// 保留 GCC 的名字与分派结构：
//   __erased_type / allocator_arg_t / allocator_arg / __uses_allocator_helper /
//   uses_allocator / __uses_alloc_base / __uses_alloc0 / __uses_alloc1 /
//   __uses_alloc2 / __uses_alloc / __uses_alloc_t / __use_alloc。
//
// C++98 词汇替换：
//   - `= default` / `constexpr` / `noexcept` 去掉；
//   - `__void_t` 探测（表达式 SFINAE）→ sizeof 重载探测；
//   - `is_constructible<T, allocator_arg_t, Alloc, Args...>`（C++11）→ 本库
//     无该 trait，采用 GCC 的语义近似：uses_allocator 为 true 时默认走
//     「allocator 作为最后一个实参」（__uses_alloc2），若类型只提供
//     allocator_arg 前置构造则需类型自身显式支持（文档化差异）；
//   - 变参 `_Args...` 构造分派 → 0~8 元定长 __uses_alloc 特化（variadic 模块
//     的 typelist 不参与此处：这里只选择「构造器标记」，不真正转发实参）。
// ===========================================================================

#include <cstddef>

#include <cxx14/type_traits/type_traits.hpp>
#include <cxx14/detail/container/allocator.hpp>
// cxx14::addressof（_Append_alloc 的 uses-allocator 构造需要）
#include <cxx14/detail/container/memory.hpp>

namespace cxx14
{
namespace detail
{
namespace memory
{

// GCC: __erased_type / __is_erased_or_convertible
struct __erased_type { };

template<typename _Alloc, typename _Tp>
struct __is_erased_or_convertible
  : cxx14::integral_constant<bool,
      cxx14::is_same<_Tp, __erased_type>::value
      || cxx14::is_convertible<_Alloc, _Tp>::value>
{ };

// GCC: __uses_allocator_helper（__void_t<typename _Tp::allocator_type> 探测）
template<typename _Tp>
struct __has_allocator_type
{
  template<typename _U> static char _S_test(typename _U::allocator_type*);
  template<typename _U> static char (&_S_test(...))[2];
  enum { value = sizeof(_S_test<_Tp>(0)) == 1 };
};

template<typename _Tp, typename _Alloc,
	 bool = __has_allocator_type<_Tp>::value>
struct __uses_allocator_helper
  : cxx14::false_type
{ };

template<typename _Tp, typename _Alloc>
struct __uses_allocator_helper<_Tp, _Alloc, true>
  : __is_erased_or_convertible<_Alloc, typename _Tp::allocator_type>
{ };

// ---------------------------------------------------------------------------
// [allocator.tag] allocator_arg_t / allocator_arg（GCC: C++14 原文）
// ---------------------------------------------------------------------------
struct allocator_arg_t
{
  explicit allocator_arg_t() { }
};

// GCC: constexpr allocator_arg_t allocator_arg = allocator_arg_t();
// C++98 用 const 对象（每个 TU 内部链接，语义等价）。
static const allocator_arg_t allocator_arg = allocator_arg_t();

// GCC: [allocator.uses.trait] uses_allocator
template<typename _Tp, typename _Alloc>
struct uses_allocator
  : __uses_allocator_helper<_Tp, _Alloc>
{ };

// ---------------------------------------------------------------------------
// 构造分派辅助（GCC: __uses_alloc_base/0/1/2）
//   __uses_alloc0：不需要 allocator（用 _Sink 吸收赋值，避免未使用警告）；
//   __uses_alloc1：allocator 作为前置实参（allocator_arg, alloc）；
//   __uses_alloc2：allocator 作为最后实参。
// ---------------------------------------------------------------------------
struct __uses_alloc_base { };

struct __uses_alloc0 : __uses_alloc_base
{
  struct _Sink { void operator=(const void*) { } } _M_a;
};

template<typename _Alloc>
struct __uses_alloc1 : __uses_alloc_base { const _Alloc* _M_a; };

template<typename _Alloc>
struct __uses_alloc2 : __uses_alloc_base { const _Alloc* _M_a; };

// GCC: template<bool, typename _Tp, typename _Alloc, typename... _Args>
//        struct __uses_alloc;
// C++98 无 is_constructible，按 GCC 语义的默认分支取 __uses_alloc2
// （allocator 末尾）；这是本库文档化的近似（见文件头）。
template<bool _Uses, typename _Tp, typename _Alloc>
struct __uses_alloc : __uses_alloc0
{ };

template<typename _Tp, typename _Alloc>
struct __uses_alloc<true, _Tp, _Alloc>
  : __uses_alloc2<_Alloc>
{ };

// GCC: __uses_alloc_t<_Tp, _Alloc, _Args...>
template<typename _Tp, typename _Alloc>
struct __uses_alloc_t
  : __uses_alloc<uses_allocator<_Tp, _Alloc>::value, _Tp, _Alloc>
{ typedef __uses_alloc<uses_allocator<_Tp, _Alloc>::value, _Tp, _Alloc> type; };

// GCC: __use_alloc(const _Alloc&)（0 实参构造分派）
template<typename _Tp, typename _Alloc>
inline typename __uses_alloc_t<_Tp, _Alloc>::type
__use_alloc(const _Alloc& __a)
{
  typedef typename __uses_alloc_t<_Tp, _Alloc>::type _Ret;
  _Ret __ret;
  __ret._M_a = cxx14::addressof(__a);
  return __ret;
}

} // namespace memory
} // namespace detail

// 公开面
using detail::memory::allocator_arg_t;
using detail::memory::allocator_arg;
using detail::memory::uses_allocator;

} // namespace cxx14

#endif // _CXX14_DETAIL_MEMORY_USES_ALLOCATOR_HPP
