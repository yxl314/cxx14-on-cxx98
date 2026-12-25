#ifndef CXX14_DETAIL_MEMORY_POINTER_TRAITS_HPP
#define CXX14_DETAIL_MEMORY_POINTER_TRAITS_HPP 1


#include <cxx14/detail/platform/compiler/noexcept_spec.hpp>

#include <cstddef>

#include <cxx14/type_traits/type_traits.hpp>
#include <cxx14/detail/memory/traits_probe.hpp>
#include <cxx14/detail/container/memory.hpp>

namespace cxx14
{
namespace detail
{
namespace memory
{

class __undefined;

template<typename _Tp, bool = __has_element_type<_Tp>::value>
struct __pointer_element
{ typedef __undefined type; };

template<typename _Tp>
struct __pointer_element<_Tp, true>
{ typedef typename _Tp::element_type type; };

template<typename _Tp>
struct __make_not_void
{ typedef typename conditional<is_void<_Tp>::value, __undefined, _Tp>::type type; };

template<typename _Tp, bool = __has_difference_type<_Tp>::value>
struct __pointer_difference
{ typedef ::std::ptrdiff_t type; };

template<typename _Tp>
struct __pointer_difference<_Tp, true>
{ typedef typename _Tp::difference_type type; };

template<typename _Ptr, typename _Up, bool = true>
struct __pointer_rebind
{ };

template<typename _Ptr>
struct pointer_traits
{
  typedef _Ptr pointer;
  typedef typename __pointer_element<_Ptr>::type element_type;
  typedef typename __pointer_difference<_Ptr>::type difference_type;

  template<typename _Up>
  struct rebind
  { typedef typename _Ptr::template rebind<_Up>::other other; };

  static pointer
  pointer_to(typename __make_not_void<element_type>::type& __e)
  { return _Ptr::pointer_to(__e); }
};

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
  pointer_to(typename __make_not_void<element_type>::type& __r) CXX14_DETAIL_NOEXCEPT
  { return cxx14::addressof(__r); }
};

template<typename _Ptr, typename _Tp>
struct __ptr_rebind
{ typedef typename pointer_traits<_Ptr>::template rebind<_Tp>::other type; };

}
}

using detail::memory::pointer_traits;
using detail::memory::__ptr_rebind;

}

#endif
