#ifndef CXX14_DETAIL_SMART_PTR_DEFAULT_DELETE_HPP
#define CXX14_DETAIL_SMART_PTR_DEFAULT_DELETE_HPP 1


#include <cxx14/detail/platform/compiler/noexcept_spec.hpp>

#include <cstddef>
#include <new>

#include <cxx14/type_traits/type_traits.hpp>
#include <cxx14/detail/platform/compiler/type_traits_language.hpp>

namespace cxx14
{
namespace detail
{
namespace memory
{

  template<typename _Tp>
    struct default_delete
    {
#if CXX14_TT_CXX11
      CXX14_DETAIL_CONSTEXPR default_delete() CXX14_DETAIL_NOEXCEPT = default;
#else
      CXX14_DETAIL_CONSTEXPR default_delete() CXX14_DETAIL_NOEXCEPT { }
#endif

      template<typename _Up, typename = typename
	       enable_if<is_convertible<_Up*, _Tp*>::value>::type>
	struct _Conv_enable
	{ typedef void type; };

      template<typename _Up>
        default_delete(const default_delete<_Up>&,
		       typename _Conv_enable<_Up>::type* = 0) CXX14_DETAIL_NOEXCEPT { }

      void
      operator()(_Tp* __ptr) const
      {
	CXX14_STATIC_ASSERT_DEPENDENT((!is_void<_Tp>::value), uptr_no_void);
	CXX14_STATIC_ASSERT_DEPENDENT((sizeof(_Tp) > 0), uptr_size_of);
	delete __ptr;
      }
    };

  template<typename _Tp>
    struct default_delete<_Tp[]>
    {
    public:
#if CXX14_TT_CXX11
      CXX14_DETAIL_CONSTEXPR default_delete() CXX14_DETAIL_NOEXCEPT = default;
#else
      CXX14_DETAIL_CONSTEXPR default_delete() CXX14_DETAIL_NOEXCEPT { }
#endif

      template<typename _Up, typename = typename
	       enable_if<is_convertible<_Up(*)[], _Tp(*)[]>::value>::type>
	struct _Conv_enable
	{ typedef void type; };

      template<typename _Up>
        default_delete(const default_delete<_Up[]>&,
		       typename _Conv_enable<_Up>::type* = 0) CXX14_DETAIL_NOEXCEPT { }

      template<typename _Up>
      typename enable_if<is_convertible<_Up(*)[], _Tp(*)[]>::value>::type
	operator()(_Up* __ptr) const
      {
	CXX14_STATIC_ASSERT_DEPENDENT((sizeof(_Tp) > 0), uptr_size_of_arr);
	delete [] __ptr;
      }
    };

}
}

namespace memory
{
using detail::memory::default_delete;
}

using detail::memory::default_delete;

}

#endif
