#ifndef CXX14_CONTAINER_FUNCTIONAL_HASH_HPP
#define CXX14_CONTAINER_FUNCTIONAL_HASH_HPP 1


#include <cxx14/detail/platform/compiler/noexcept_spec.hpp>
#include <cxx14/detail/platform/compiler/attributes.hpp>

#include <cstddef>

#include <cxx14/type_traits/type_traits.hpp>

namespace cxx14
{
namespace detail
{
namespace container
{

template <typename _Result, typename _Arg>
struct __hash_base
{
	typedef _Result result_type;
	typedef _Arg argument_type;
};

inline ::std::size_t
_hash_prime()
{
	return sizeof(::std::size_t) > 4
		? (((static_cast< ::std::size_t>(0x00000100UL) << 16) << 16)
		   | static_cast< ::std::size_t>(0x000001b3UL))
		: static_cast< ::std::size_t>(0x01000193UL);
}

struct _Hash_impl
{
	static ::std::size_t
	hash(const void *__ptr, ::std::size_t __clength,
		 ::std::size_t __seed = static_cast< ::std::size_t>(0xc70f6907UL))
	{
		const unsigned char *__p = static_cast<const unsigned char *>(__ptr);
		const ::std::size_t __prime = _hash_prime();
		::std::size_t __h = __seed;
		for (::std::size_t __i = 0; __i < __clength; ++__i)
		{
			__h ^= static_cast< ::std::size_t>(__p[__i]);
			__h *= __prime;
		}
		return __h;
	}

	template <typename _Tp>
	static ::std::size_t
	hash(const _Tp &__val)
	{
		return hash(&__val, sizeof(__val));
	}
};

inline ::std::size_t
_hash_bytes(const void *__ptr, ::std::size_t __clength)
{
	return _Hash_impl::hash(__ptr, __clength);
}

}
}

namespace detail
{
namespace container
{
template <typename _Tp>
struct __hash_enabled
{
	static const bool value =
		(::cxx14::is_enum<_Tp>::value
		 || (::cxx14::is_integral<_Tp>::value
		     && !::cxx14::is_const<_Tp>::value
		     && !::cxx14::is_volatile<_Tp>::value));
};

template <typename _Tp,
          bool = __hash_enabled<_Tp>::value>
struct __hash_primary
{
private:
#if CXX14_TT_CXX11
	__hash_primary(__hash_primary &&);
#else
	__hash_primary(__hash_primary &);
#endif
	~__hash_primary();
};

template <typename _Tp>
struct __hash_primary<_Tp, true>
	: public __hash_base< ::std::size_t, _Tp>
{
	::std::size_t
	operator()(_Tp __val) const CXX14_DETAIL_NOEXCEPT
	{
		return static_cast< ::std::size_t>(__val);
	}
};
}
}

CXX14_DIAGNOSTIC_PUSH_MSVC()
CXX14_DIAGNOSTIC_IGNORE_MSVC(4624)
template <typename _Tp>
struct hash : public detail::container::__hash_primary<_Tp>
{
};
CXX14_DIAGNOSTIC_POP_MSVC()

template <typename _Tp>
struct hash<_Tp*> : public detail::container::__hash_base< ::std::size_t, _Tp*>
{
	::std::size_t
	operator()(_Tp* __p) const CXX14_DETAIL_NOEXCEPT
	{
		return reinterpret_cast< ::std::size_t>(__p);
	}
};

#define CXX14_DETAIL_CONTAINER_TRIVIAL_HASH(_Tp)                     \
	template <>                                                       \
	struct hash<_Tp> : public detail::container::__hash_base<         \
						  ::std::size_t, _Tp>                          \
	{                                                                 \
		::std::size_t                                                   \
		operator()(_Tp __val) const CXX14_DETAIL_NOEXCEPT                                   \
		{                                                             \
			return static_cast< ::std::size_t>(__val);                   \
		}                                                             \
	};

CXX14_DETAIL_CONTAINER_TRIVIAL_HASH(bool)
CXX14_DETAIL_CONTAINER_TRIVIAL_HASH(char)
CXX14_DETAIL_CONTAINER_TRIVIAL_HASH(signed char)
CXX14_DETAIL_CONTAINER_TRIVIAL_HASH(unsigned char)
CXX14_DETAIL_CONTAINER_TRIVIAL_HASH(wchar_t)
CXX14_DETAIL_CONTAINER_TRIVIAL_HASH(short)
CXX14_DETAIL_CONTAINER_TRIVIAL_HASH(unsigned short)
CXX14_DETAIL_CONTAINER_TRIVIAL_HASH(int)
CXX14_DETAIL_CONTAINER_TRIVIAL_HASH(unsigned int)
CXX14_DETAIL_CONTAINER_TRIVIAL_HASH(long)
CXX14_DETAIL_CONTAINER_TRIVIAL_HASH(unsigned long)

#undef CXX14_DETAIL_CONTAINER_TRIVIAL_HASH

template <>
struct hash<float> : public detail::container::__hash_base< ::std::size_t, float>
{
	::std::size_t
	operator()(float __val) const CXX14_DETAIL_NOEXCEPT
	{
		return __val != 0.0f ? detail::container::_Hash_impl::hash(__val) : 0;
	}
};

template <>
struct hash<double>
	: public detail::container::__hash_base< ::std::size_t, double>
{
	::std::size_t
	operator()(double __val) const CXX14_DETAIL_NOEXCEPT
	{
		return __val != 0.0 ? detail::container::_Hash_impl::hash(__val) : 0;
	}
};

template <>
struct hash<long double>
	: public detail::container::__hash_base< ::std::size_t, long double>
{
	::std::size_t
	operator()(long double __val) const CXX14_DETAIL_NOEXCEPT
	{
		return __val != 0.0L ? detail::container::_Hash_impl::hash(__val) : 0;
	}
};

}

#endif
