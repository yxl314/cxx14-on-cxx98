#ifndef CXX14_DETAIL_ALIGNED_BUFFER_HPP
#define CXX14_DETAIL_ALIGNED_BUFFER_HPP 1

#include <cstddef>

#include <cxx14/type_traits/type_traits.hpp>

namespace cxx14
{
namespace detail
{

template <typename _Tp>
struct aligned_buffer
{
	typedef typename ::cxx14::aligned_storage<
	    sizeof(_Tp), ::cxx14::alignment_of<_Tp>::value>::type _Storage;

	_Storage _M_storage;

	void *
	_M_addr()
	{
		return static_cast<void *>(&_M_storage);
	}

	const void *
	_M_addr() const
	{
		return static_cast<const void *>(&_M_storage);
	}

	_Tp *
	_M_ptr()
	{
		return static_cast<_Tp *>(_M_addr());
	}

	const _Tp *
	_M_ptr() const
	{
		return static_cast<const _Tp *>(_M_addr());
	}
};

}
}

#endif
