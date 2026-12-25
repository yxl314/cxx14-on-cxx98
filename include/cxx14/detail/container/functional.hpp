#ifndef CXX14_CONTAINER_FUNCTIONAL_HPP
#define CXX14_CONTAINER_FUNCTIONAL_HPP 1

#include <cxx14/detail/platform/compiler/constexpr_spec.hpp>

namespace cxx14
{

template <typename _Tp = void>
struct less
{
	typedef _Tp first_argument_type;
	typedef _Tp second_argument_type;
	typedef bool result_type;

	CXX14_DETAIL_CONSTEXPR bool
	operator()(const _Tp &__x, const _Tp &__y) const
	{
		return __x < __y;
	}
};

namespace detail
{
namespace container
{

template <typename _Tp>
struct plus
{
	typedef _Tp first_argument_type;
	typedef _Tp second_argument_type;
	typedef _Tp result_type;

	CXX14_DETAIL_CONSTEXPR _Tp
	operator()(const _Tp &__x, const _Tp &__y) const
	{
		return __x + __y;
	}
};

template <typename _Tp>
struct minus
{
	typedef _Tp first_argument_type;
	typedef _Tp second_argument_type;
	typedef _Tp result_type;

	CXX14_DETAIL_CONSTEXPR _Tp
	operator()(const _Tp &__x, const _Tp &__y) const
	{
		return __x - __y;
	}
};

template <typename _Tp>
struct multiplies
{
	typedef _Tp first_argument_type;
	typedef _Tp second_argument_type;
	typedef _Tp result_type;

	CXX14_DETAIL_CONSTEXPR _Tp
	operator()(const _Tp &__x, const _Tp &__y) const
	{
		return __x * __y;
	}
};

template <typename _Tp>
struct divides
{
	typedef _Tp first_argument_type;
	typedef _Tp second_argument_type;
	typedef _Tp result_type;

	CXX14_DETAIL_CONSTEXPR _Tp
	operator()(const _Tp &__x, const _Tp &__y) const
	{
		return __x / __y;
	}
};

template <typename _Tp>
struct modulus
{
	typedef _Tp first_argument_type;
	typedef _Tp second_argument_type;
	typedef _Tp result_type;

	CXX14_DETAIL_CONSTEXPR _Tp
	operator()(const _Tp &__x, const _Tp &__y) const
	{
		return __x % __y;
	}
};

template <typename _Tp>
struct negate
{
	typedef _Tp argument_type;
	typedef _Tp result_type;

	CXX14_DETAIL_CONSTEXPR _Tp
	operator()(const _Tp &__x) const
	{
		return -__x;
	}
};

using ::cxx14::less;

template <typename _Tp = void>
struct greater
{
	typedef _Tp first_argument_type;
	typedef _Tp second_argument_type;
	typedef bool result_type;

	CXX14_DETAIL_CONSTEXPR bool
	operator()(const _Tp &__x, const _Tp &__y) const
	{
		return __x > __y;
	}
};

template <typename _Tp = void>
struct equal_to
{
	typedef _Tp first_argument_type;
	typedef _Tp second_argument_type;
	typedef bool result_type;

	CXX14_DETAIL_CONSTEXPR bool
	operator()(const _Tp &__x, const _Tp &__y) const
	{
		return __x == __y;
	}
};

template <typename _Tp = void>
struct not_equal_to
{
	typedef _Tp first_argument_type;
	typedef _Tp second_argument_type;
	typedef bool result_type;

	CXX14_DETAIL_CONSTEXPR bool
	operator()(const _Tp &__x, const _Tp &__y) const
	{
		return __x != __y;
	}
};

template <typename _Tp = void>
struct greater_equal
{
	typedef _Tp first_argument_type;
	typedef _Tp second_argument_type;
	typedef bool result_type;

	CXX14_DETAIL_CONSTEXPR bool
	operator()(const _Tp &__x, const _Tp &__y) const
	{
		return __x >= __y;
	}
};

template <typename _Tp = void>
struct less_equal
{
	typedef _Tp first_argument_type;
	typedef _Tp second_argument_type;
	typedef bool result_type;

	CXX14_DETAIL_CONSTEXPR bool
	operator()(const _Tp &__x, const _Tp &__y) const
	{
		return __x <= __y;
	}
};

template <typename _Tp = void>
struct logical_and
{
	typedef _Tp first_argument_type;
	typedef _Tp second_argument_type;
	typedef bool result_type;

	CXX14_DETAIL_CONSTEXPR bool
	operator()(const _Tp &__x, const _Tp &__y) const
	{
		return __x && __y;
	}
};

template <typename _Tp = void>
struct logical_or
{
	typedef _Tp first_argument_type;
	typedef _Tp second_argument_type;
	typedef bool result_type;

	CXX14_DETAIL_CONSTEXPR bool
	operator()(const _Tp &__x, const _Tp &__y) const
	{
		return __x || __y;
	}
};

template <typename _Tp = void>
struct logical_not
{
	typedef _Tp argument_type;
	typedef bool result_type;

	CXX14_DETAIL_CONSTEXPR bool
	operator()(const _Tp &__x) const
	{
		return !__x;
	}
};

template <typename _Tp>
struct bit_and
{
	typedef _Tp first_argument_type;
	typedef _Tp second_argument_type;
	typedef _Tp result_type;

	CXX14_DETAIL_CONSTEXPR _Tp
	operator()(const _Tp &__x, const _Tp &__y) const
	{
		return __x & __y;
	}
};

template <typename _Tp>
struct bit_or
{
	typedef _Tp first_argument_type;
	typedef _Tp second_argument_type;
	typedef _Tp result_type;

	CXX14_DETAIL_CONSTEXPR _Tp
	operator()(const _Tp &__x, const _Tp &__y) const
	{
		return __x | __y;
	}
};

template <typename _Tp>
struct bit_xor
{
	typedef _Tp first_argument_type;
	typedef _Tp second_argument_type;
	typedef _Tp result_type;

	CXX14_DETAIL_CONSTEXPR _Tp
	operator()(const _Tp &__x, const _Tp &__y) const
	{
		return __x ^ __y;
	}
};

template <typename _Tp>
struct bit_not
{
	typedef _Tp argument_type;
	typedef _Tp result_type;

	CXX14_DETAIL_CONSTEXPR _Tp
	operator()(const _Tp &__x) const
	{
		return ~__x;
	}
};

template <typename _Tp>
struct identity
{
	typedef _Tp argument_type;
	typedef _Tp result_type;

	CXX14_DETAIL_CONSTEXPR const _Tp &
	operator()(const _Tp &__x) const
	{
		return __x;
	}
};

struct __is_transparent;

template <>
struct greater<void>
{
	typedef __is_transparent is_transparent;

	template <typename _Tp, typename _Up>
	CXX14_DETAIL_CONSTEXPR bool
	operator()(const _Tp &__t, const _Up &__u) const
	{
		return __t > __u;
	}
};

template <>
struct equal_to<void>
{
	typedef __is_transparent is_transparent;

	template <typename _Tp, typename _Up>
	CXX14_DETAIL_CONSTEXPR bool
	operator()(const _Tp &__t, const _Up &__u) const
	{
		return __t == __u;
	}
};

template <>
struct not_equal_to<void>
{
	typedef __is_transparent is_transparent;

	template <typename _Tp, typename _Up>
	CXX14_DETAIL_CONSTEXPR bool
	operator()(const _Tp &__t, const _Up &__u) const
	{
		return __t != __u;
	}
};

template <>
struct less_equal<void>
{
	typedef __is_transparent is_transparent;

	template <typename _Tp, typename _Up>
	CXX14_DETAIL_CONSTEXPR bool
	operator()(const _Tp &__t, const _Up &__u) const
	{
		return __t <= __u;
	}
};

template <>
struct greater_equal<void>
{
	typedef __is_transparent is_transparent;

	template <typename _Tp, typename _Up>
	CXX14_DETAIL_CONSTEXPR bool
	operator()(const _Tp &__t, const _Up &__u) const
	{
		return __t >= __u;
	}
};

template <>
struct logical_and<void>
{
	typedef __is_transparent is_transparent;

	template <typename _Tp, typename _Up>
	CXX14_DETAIL_CONSTEXPR bool
	operator()(const _Tp &__t, const _Up &__u) const
	{
		return __t && __u;
	}
};

template <>
struct logical_or<void>
{
	typedef __is_transparent is_transparent;

	template <typename _Tp, typename _Up>
	CXX14_DETAIL_CONSTEXPR bool
	operator()(const _Tp &__t, const _Up &__u) const
	{
		return __t || __u;
	}
};

template <>
struct logical_not<void>
{
	typedef __is_transparent is_transparent;

	template <typename _Tp>
	CXX14_DETAIL_CONSTEXPR bool
	operator()(const _Tp &__t) const
	{
		return !__t;
	}
};

}
}

template <>
struct less<void>
{
	typedef detail::container::__is_transparent is_transparent;

	template <typename _Tp, typename _Up>
	CXX14_DETAIL_CONSTEXPR bool
	operator()(const _Tp &__t, const _Up &__u) const
	{
		return __t < __u;
	}
};

using detail::container::bit_and;
using detail::container::bit_not;
using detail::container::bit_or;
using detail::container::bit_xor;
using detail::container::divides;
using detail::container::equal_to;
using detail::container::greater;
using detail::container::greater_equal;
using detail::container::identity;
using detail::container::less_equal;
using detail::container::logical_and;
using detail::container::logical_not;
using detail::container::logical_or;
using detail::container::minus;
using detail::container::modulus;
using detail::container::multiplies;
using detail::container::negate;
using detail::container::not_equal_to;
using detail::container::plus;

}

#endif
