#ifndef CXX14_DETAIL_PLATFORM_SUPPORT_ADDRESSOF_HPP
#define CXX14_DETAIL_PLATFORM_SUPPORT_ADDRESSOF_HPP 1


#include <cxx14/detail/platform/compiler/noexcept_spec.hpp>

namespace cxx14
{

template <typename _Tp>
inline _Tp *
addressof(_Tp &__r) CXX14_DETAIL_NOEXCEPT
{
	return reinterpret_cast<_Tp *>(
		&const_cast<char &>(reinterpret_cast<const volatile char &>(__r)));
}

}

#endif
