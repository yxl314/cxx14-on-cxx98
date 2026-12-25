#ifndef CXX14_CONTAINER_STRING_HASH_HPP
#define CXX14_CONTAINER_STRING_HASH_HPP 1


#include <cxx14/detail/platform/compiler/noexcept_spec.hpp>

#include <cstddef>
#include <string>

#include <cxx14/detail/container/functional_hash.hpp>

namespace cxx14
{

template <typename _Alloc>
struct hash< ::std::basic_string<char, ::std::char_traits<char>, _Alloc> >
	: public detail::container::__hash_base<
		  ::std::size_t,
		  ::std::basic_string<char, ::std::char_traits<char>, _Alloc> >
{
	typedef ::std::basic_string<char, ::std::char_traits<char>, _Alloc>
		argument_type;
	typedef ::std::size_t result_type;

	::std::size_t
	operator()(const argument_type &__s) const CXX14_DETAIL_NOEXCEPT
	{
		return __s.empty()
			       ? 0
			       : detail::container::_Hash_impl::hash(
					 __s.data(),
					 __s.length() * sizeof(char));
	}
};

template <typename _Alloc>
struct hash< ::std::basic_string<wchar_t, ::std::char_traits<wchar_t>, _Alloc> >
	: public detail::container::__hash_base<
		  ::std::size_t,
		  ::std::basic_string<wchar_t, ::std::char_traits<wchar_t>, _Alloc> >
{
	typedef ::std::basic_string<wchar_t, ::std::char_traits<wchar_t>, _Alloc>
		argument_type;
	typedef ::std::size_t result_type;

	::std::size_t
	operator()(const argument_type &__s) const CXX14_DETAIL_NOEXCEPT
	{
		return __s.empty()
			       ? 0
			       : detail::container::_Hash_impl::hash(
					 __s.data(),
					 __s.length() * sizeof(wchar_t));
	}
};

}

#endif
