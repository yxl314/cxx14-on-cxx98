#ifndef _CXX14_DETAIL_MEMORY_POINTER_TRAITS_HPP
#define _CXX14_DETAIL_MEMORY_POINTER_TRAITS_HPP 1

// ===========================================================================
// cxx14/detail/memory/pointer_traits.hpp —— pointer_traits（公共 <memory> 面）
//
// 来源：GCC 6.4 libstdc++ `bits/ptr_traits.h`（154 行，C++14 分支）。
// 保留 GCC 的 `__get_first_arg` / `__replace_first_arg` / `__make_not_void` /
// `pointer_traits` / `pointer_traits<T*>` 结构与命名；C++98 无法使用
// 变参模板与别名模板，改用「首参探测 + rebind 结构」等价实现：
//
//   GCC (C++14)                         本库 (C++98)
//   template<T, typename...> __get_first_arg< Template<T,...> >   -> 仅保留
//       对「带 element_type 的指针类」的探测（容器/智能指针实际用法）；
//   using rebind = typename ...            -> template<typename U> struct
//                                             rebind { typedef ... other; }
//   __detected_or_t<...>                   -> 重载探测 + 条件选择
//   __ptr_rebind                           -> 同名结构（::type）
//
// 差异：C++98 不能对任意 `Template<T, Args...>` 做偏特化，故对不提供
// element_type 且非内建指针的「类模板指针」不支持自动取 element_type；
// 标准库/本库用到的指针（T*、智能指针）均覆盖。差异已写入
// docs/memory_allocator_对齐.md。
// ===========================================================================

#include <cstddef>

#include <cxx14/type_traits/type_traits.hpp>
#include <cxx14/detail/container/memory.hpp> // cxx14::addressof（GCC: std::addressof）

namespace cxx14
{
namespace detail
{
namespace memory
{

// GCC: class __undefined;（用于「未探测到 element_type」的占位）
class __undefined;

// ---------------------------------------------------------------------------
// 探测指针类是否提供 element_type / difference_type（GCC: __detected_or_t）
// C++98 用 sizeof 重载探测（不实例化缺失成员）。
// ---------------------------------------------------------------------------
template<typename _Tp>
struct __has_element_type
{
  template<typename _U> static char _S_test(typename _U::element_type*);
  template<typename _U> static char (&_S_test(...))[2];
  enum { value = sizeof(_S_test<_Tp>(0)) == 1 };
};

template<typename _Tp>
struct __has_difference_type
{
  template<typename _U> static char _S_test(typename _U::difference_type*);
  template<typename _U> static char (&_S_test(...))[2];
  enum { value = sizeof(_S_test<_Tp>(0)) == 1 };
};

// GCC: __get_first_arg_t<_Tp>：对指针类给出 element_type（缺失时 __undefined）
template<typename _Tp, bool = __has_element_type<_Tp>::value>
struct __pointer_element
{ typedef __undefined type; };

template<typename _Tp>
struct __pointer_element<_Tp, true>
{ typedef typename _Tp::element_type type; };

// GCC: __make_not_void
template<typename _Tp>
struct __make_not_void
{ typedef _Tp type; };

template<>
struct __make_not_void<void>
{ typedef __undefined type; };

// GCC: __detected_or_t<ptrdiff_t, __difference_type, _Ptr>
template<typename _Tp, bool = __has_difference_type<_Tp>::value>
struct __pointer_difference
{ typedef ::std::ptrdiff_t type; };

template<typename _Tp>
struct __pointer_difference<_Tp, true>
{ typedef typename _Tp::difference_type type; };

// GCC: __replace_first_arg：本库只支持「指针类自身提供 rebind<U>」的形态。
template<typename _Ptr, typename _Up, bool = true>
struct __pointer_rebind
{ };

// ---------------------------------------------------------------------------
// pointer_traits 主模板（GCC: bits/ptr_traits.h 主模板）
// ---------------------------------------------------------------------------
template<typename _Ptr>
struct pointer_traits
{
  /// The pointer type.
  typedef _Ptr pointer;
  /// The type pointed to.
  typedef typename __pointer_element<_Ptr>::type element_type;
  /// The type used to represent the difference between two pointers.
  typedef typename __pointer_difference<_Ptr>::type difference_type;

  /// A pointer to a different type.
  template<typename _Up>
  struct rebind
  { typedef typename _Ptr::template rebind<_Up>::other other; };

  static pointer
  pointer_to(typename __make_not_void<element_type>::type& __e)
  { return _Ptr::pointer_to(__e); }
};

// ---------------------------------------------------------------------------
// pointer_traits<T*> 偏特化（GCC: 内建指针）
// ---------------------------------------------------------------------------
template<typename _Tp>
struct pointer_traits<_Tp*>
{
  typedef _Tp* pointer;
  typedef _Tp  element_type;
  typedef ::std::ptrdiff_t difference_type;

  template<typename _Up>
  struct rebind
  { typedef _Up* other; };

  static pointer
  pointer_to(typename __make_not_void<element_type>::type& __r)
  { return cxx14::addressof(__r); }
};

// GCC: __ptr_rebind（便利别名）
template<typename _Ptr, typename _Tp>
struct __ptr_rebind
{ typedef typename pointer_traits<_Ptr>::template rebind<_Tp>::other type; };

} // namespace memory
} // namespace detail

// 公开面：cxx14::pointer_traits / cxx14::__ptr_rebind
using detail::memory::pointer_traits;
using detail::memory::__ptr_rebind;

} // namespace cxx14

#endif // _CXX14_DETAIL_MEMORY_POINTER_TRAITS_HPP
