#ifndef CXX14_CONTAINER_ALLOCATED_PTR_HPP
#define CXX14_CONTAINER_ALLOCATED_PTR_HPP 1


#include <cxx14/detail/platform/compiler/noexcept_spec.hpp>

#include <cstddef>

#include <cxx14/detail/container/allocator.hpp>
CXX14_DIAGNOSTIC_PUSH_MSVC()
CXX14_DIAGNOSTIC_IGNORE_MSVC(4702)
CXX14_DIAGNOSTIC_IGNORE_MSVC(4244)
CXX14_DIAGNOSTIC_IGNORE_MSVC(4121)
CXX14_DIAGNOSTIC_IGNORE_MSVC(4290)

namespace cxx14
{
namespace detail
{
namespace container
{

template <typename _Alloc>
class __allocated_ptr
{
  public:
	typedef typename _Alloc::value_type value_type;
	typedef value_type *pointer;

	__allocated_ptr(_Alloc &__a, pointer __ptr) CXX14_DETAIL_NOEXCEPT
		: _M_alloc(&__a), _M_ptr(__ptr)
	{
	}

	template <typename _Ptr>
	__allocated_ptr(_Alloc &__a, _Ptr __ptr)
		: _M_alloc(&__a), _M_ptr(__ptr)
	{
	}

	__allocated_ptr(const __allocated_ptr &__o) CXX14_DETAIL_NOEXCEPT
		: _M_alloc(__o._M_alloc), _M_ptr(__o._M_ptr)
	{
		const_cast<__allocated_ptr &>(__o)._M_ptr = 0;
	}

	~__allocated_ptr()
	{
		if (_M_ptr != 0)
			_S_deallocate(_M_alloc, _M_ptr, 1);
	}

	value_type *
	get() const
	{
		return _M_ptr;
	}

	value_type *
	release()
	{
		value_type *__ptr = _M_ptr;
		_M_ptr = 0;
		return __ptr;
	}

	void
	reset(value_type *__p = 0)
	{
		if (_M_ptr != 0)
			_S_deallocate(_M_alloc, _M_ptr, 1);
		_M_ptr = __p;
	}

  private:
	__allocated_ptr &operator=(const __allocated_ptr &);

	static void
	_S_deallocate(_Alloc *__a, value_type *__p, ::std::size_t __n)
	{
		__a->deallocate(__p, __n);
	}

	_Alloc *_M_alloc;
	value_type *_M_ptr;
};

template <typename _Alloc>
inline __allocated_ptr<_Alloc>
__allocate_guarded(_Alloc &__a)
{
	return __allocated_ptr<_Alloc>(__a, __a.allocate(1));
}

}
}
}

CXX14_DIAGNOSTIC_POP_MSVC()
#endif
