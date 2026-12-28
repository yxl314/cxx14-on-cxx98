// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#ifndef CXX14_VARIADIC_HPP
#define CXX14_VARIADIC_HPP 1


#include <cxx14/detail/platform/compiler/noexcept_spec.hpp>

#include <cstddef>
#include <new>

#include <cxx14/variadic/typelist.hpp>

namespace cxx14
{

template <typename T>
class tag;

namespace variadic
{

namespace detail
{

template <typename A>
struct construct_param
{
	typedef const A& type;
};

template <typename A>
struct construct_param<A&>
{
	typedef A& type;
};

template <typename R>
struct construct_param<R()>
{
	typedef R (&type)();
};

template <typename R, typename A1>
struct construct_param<R(A1)>
{
	typedef R (&type)(A1);
};

template <typename R, typename A1, typename A2>
struct construct_param<R(A1, A2)>
{
	typedef R (&type)(A1, A2);
};

template <typename R, typename A1, typename A2, typename A3>
struct construct_param<R(A1, A2, A3)>
{
	typedef R (&type)(A1, A2, A3);
};

template <typename R, typename A1, typename A2, typename A3, typename A4>
struct construct_param<R(A1, A2, A3, A4)>
{
	typedef R (&type)(A1, A2, A3, A4);
};

template <typename R, typename A1, typename A2, typename A3, typename A4,
		  typename A5>
struct construct_param<R(A1, A2, A3, A4, A5)>
{
	typedef R (&type)(A1, A2, A3, A4, A5);
};

template <typename R, typename A1, typename A2, typename A3, typename A4,
		  typename A5, typename A6>
struct construct_param<R(A1, A2, A3, A4, A5, A6)>
{
	typedef R (&type)(A1, A2, A3, A4, A5, A6);
};

template <typename R, typename A1, typename A2, typename A3, typename A4,
		  typename A5, typename A6, typename A7>
struct construct_param<R(A1, A2, A3, A4, A5, A6, A7)>
{
	typedef R (&type)(A1, A2, A3, A4, A5, A6, A7);
};

template <typename R, typename A1, typename A2, typename A3, typename A4,
		  typename A5, typename A6, typename A7, typename A8>
struct construct_param<R(A1, A2, A3, A4, A5, A6, A7, A8)>
{
	typedef R (&type)(A1, A2, A3, A4, A5, A6, A7, A8);
};

template <typename _A, typename _B>
struct same
{
	enum
	{
		value = false
	};
};

template <typename _A>
struct same<_A, _A>
{
	enum
	{
		value = true
	};
};

template <typename _T>
struct remove_ref
{
	typedef _T type;
};

template <typename _T>
struct remove_ref<_T&>
{
	typedef _T type;
};

template <bool _B, typename _T = void>
struct enable_if
{
};

template <typename _T>
struct enable_if<true, _T>
{
	typedef _T type;
};

template <typename _From, typename _To>
struct is_convertible_lvalue_ref
{
	static char _S_test(_To&);
	static char (&_S_test(...))[2];
	static typename detail::remove_ref<_From>::type& _S_from();
	static const bool value = sizeof(_S_test(_S_from())) == 1;
};

template <typename A>
struct construct_param_lvalue
{
	typedef A& type;
};

template <typename A>
struct construct_param_lvalue<A&>
{
	typedef A& type;
};

template <typename A>
struct construct_param_lvalue<A const>
{
	typedef A const& type;
};

template <typename A>
struct construct_param_lvalue<A volatile>
{
	typedef A volatile& type;
};

template <typename A>
struct construct_param_lvalue<A const volatile>
{
	typedef A const volatile& type;
};

}

template <typename T, typename TL>
struct construct;

template <typename T>
struct construct<T, null_type>
{
	typedef T value_type;
	typedef null_type typelist_type;
	enum
	{
		arity = 0
	};

	static T* apply()
	{
		return new T();
	}

	static T* in_place(void* storage)
	{
		return ::new (storage) T();
	}
};

template <typename T, typename A1>
struct construct<T, typelist<A1, null_type> >
{
	typedef T value_type;
	typedef typelist<A1, null_type> typelist_type;
	enum
	{
		arity = 1
	};

	typedef typename detail::construct_param<A1>::type param1;

	static T* apply(param1 a1)
	{
		return new T(a1);
	}

	static T* in_place(void* storage, param1 a1)
	{
		return ::new (storage) T(a1);
	}

	typedef typename detail::construct_param_lvalue<A1>::type lparam1;

private:
	template <typename _P1>
	struct _M_lvalue_ok
	{
		enum
		{
			value = detail::is_convertible_lvalue_ref<_P1, typename detail::remove_ref<lparam1>::type>::value
		};
	};

public:

	template <typename _P1>
	static typename detail::enable_if<
		_M_lvalue_ok<_P1>::value, T*>::type
	apply(_P1& a1)
	{
		return new T(a1);
	}

	template <typename _P1>
	static typename detail::enable_if<
		_M_lvalue_ok<_P1>::value, T*>::type
	in_place(void* storage, _P1& a1)
	{
		return ::new (storage) T(a1);
	}
};

template <typename T, typename A1, typename A2>
struct construct<T, typelist<A1, typelist<A2, null_type> > >
{
	typedef T value_type;
	typedef typelist<A1, typelist<A2, null_type> > typelist_type;
	enum
	{
		arity = 2
	};

	typedef typename detail::construct_param<A1>::type param1;
	typedef typename detail::construct_param<A2>::type param2;

	static T* apply(param1 a1, param2 a2)
	{
		return new T(a1, a2);
	}

	static T* in_place(void* storage, param1 a1, param2 a2)
	{
		return ::new (storage) T(a1, a2);
	}

	typedef typename detail::construct_param_lvalue<A1>::type lparam1;
	typedef typename detail::construct_param_lvalue<A2>::type lparam2;

private:
	template <typename _P1, typename _P2>
	struct _M_lvalue_ok
	{
		enum
		{
			value = detail::is_convertible_lvalue_ref<_P1, typename detail::remove_ref<lparam1>::type>::value && detail::is_convertible_lvalue_ref<_P2, typename detail::remove_ref<lparam2>::type>::value
		};
	};

public:

	template <typename _P1, typename _P2>
	static typename detail::enable_if<
		_M_lvalue_ok<_P1, _P2>::value, T*>::type
	apply(_P1& a1, _P2& a2)
	{
		return new T(a1, a2);
	}

	template <typename _P1, typename _P2>
	static typename detail::enable_if<
		_M_lvalue_ok<_P1, _P2>::value, T*>::type
	in_place(void* storage, _P1& a1, _P2& a2)
	{
		return ::new (storage) T(a1, a2);
	}
};

template <typename T, typename A1, typename A2, typename A3>
struct construct<
	T, typelist<A1, typelist<A2, typelist<A3, null_type> > > >
{
	typedef T value_type;
	typedef typelist<A1, typelist<A2, typelist<A3, null_type> > > typelist_type;
	enum
	{
		arity = 3
	};

	typedef typename detail::construct_param<A1>::type param1;
	typedef typename detail::construct_param<A2>::type param2;
	typedef typename detail::construct_param<A3>::type param3;

	static T* apply(param1 a1, param2 a2, param3 a3)
	{
		return new T(a1, a2, a3);
	}

	static T* in_place(void* storage, param1 a1, param2 a2, param3 a3)
	{
		return ::new (storage) T(a1, a2, a3);
	}

	typedef typename detail::construct_param_lvalue<A1>::type lparam1;
	typedef typename detail::construct_param_lvalue<A2>::type lparam2;
	typedef typename detail::construct_param_lvalue<A3>::type lparam3;

private:
	template <typename _P1, typename _P2, typename _P3>
	struct _M_lvalue_ok
	{
		enum
		{
			value = detail::is_convertible_lvalue_ref<_P1, typename detail::remove_ref<lparam1>::type>::value && detail::is_convertible_lvalue_ref<_P2, typename detail::remove_ref<lparam2>::type>::value && detail::is_convertible_lvalue_ref<_P3, typename detail::remove_ref<lparam3>::type>::value
		};
	};

public:

	template <typename _P1, typename _P2, typename _P3>
	static typename detail::enable_if<
		_M_lvalue_ok<_P1, _P2, _P3>::value, T*>::type
	apply(_P1& a1, _P2& a2, _P3& a3)
	{
		return new T(a1, a2, a3);
	}

	template <typename _P1, typename _P2, typename _P3>
	static typename detail::enable_if<
		_M_lvalue_ok<_P1, _P2, _P3>::value, T*>::type
	in_place(void* storage, _P1& a1, _P2& a2, _P3& a3)
	{
		return ::new (storage) T(a1, a2, a3);
	}
};

template <typename T, typename A1, typename A2, typename A3, typename A4>
struct construct<
	T, typelist<A1, typelist<A2, typelist<A3, typelist<A4, null_type> > > > >
{
	typedef T value_type;
	typedef typelist<A1, typelist<A2, typelist<A3, typelist<A4, null_type> > > >
		typelist_type;
	enum
	{
		arity = 4
	};

	typedef typename detail::construct_param<A1>::type param1;
	typedef typename detail::construct_param<A2>::type param2;
	typedef typename detail::construct_param<A3>::type param3;
	typedef typename detail::construct_param<A4>::type param4;

	static T* apply(param1 a1, param2 a2, param3 a3, param4 a4)
	{
		return new T(a1, a2, a3, a4);
	}

	static T* in_place(void* storage, param1 a1, param2 a2, param3 a3,
					   param4 a4)
	{
		return ::new (storage) T(a1, a2, a3, a4);
	}

	typedef typename detail::construct_param_lvalue<A1>::type lparam1;
	typedef typename detail::construct_param_lvalue<A2>::type lparam2;
	typedef typename detail::construct_param_lvalue<A3>::type lparam3;
	typedef typename detail::construct_param_lvalue<A4>::type lparam4;

private:
	template <typename _P1, typename _P2, typename _P3, typename _P4>
	struct _M_lvalue_ok
	{
		enum
		{
			value = detail::is_convertible_lvalue_ref<_P1, typename detail::remove_ref<lparam1>::type>::value && detail::is_convertible_lvalue_ref<_P2, typename detail::remove_ref<lparam2>::type>::value && detail::is_convertible_lvalue_ref<_P3, typename detail::remove_ref<lparam3>::type>::value && detail::is_convertible_lvalue_ref<_P4, typename detail::remove_ref<lparam4>::type>::value
		};
	};

public:

	template <typename _P1, typename _P2, typename _P3, typename _P4>
	static typename detail::enable_if<
		_M_lvalue_ok<_P1, _P2, _P3, _P4>::value, T*>::type
	apply(_P1& a1, _P2& a2, _P3& a3, _P4& a4)
	{
		return new T(a1, a2, a3, a4);
	}

	template <typename _P1, typename _P2, typename _P3, typename _P4>
	static typename detail::enable_if<
		_M_lvalue_ok<_P1, _P2, _P3, _P4>::value, T*>::type
	in_place(void* storage, _P1& a1, _P2& a2, _P3& a3, _P4& a4)
	{
		return ::new (storage) T(a1, a2, a3, a4);
	}
};

template <typename T, typename A1, typename A2, typename A3, typename A4,
		  typename A5>
struct construct<
	T, typelist<A1, typelist<A2, typelist<A3, typelist<A4,
			 typelist<A5, null_type> > > > > >
{
	typedef T value_type;
	typedef typelist<A1, typelist<A2, typelist<A3, typelist<A4,
			 typelist<A5, null_type> > > > > typelist_type;
	enum
	{
		arity = 5
	};

	typedef typename detail::construct_param<A1>::type param1;
	typedef typename detail::construct_param<A2>::type param2;
	typedef typename detail::construct_param<A3>::type param3;
	typedef typename detail::construct_param<A4>::type param4;
	typedef typename detail::construct_param<A5>::type param5;

	static T* apply(param1 a1, param2 a2, param3 a3, param4 a4,
					param5 a5)
	{
		return new T(a1, a2, a3, a4, a5);
	}

	static T* in_place(void* storage, param1 a1, param2 a2, param3 a3,
					   param4 a4, param5 a5)
	{
		return ::new (storage) T(a1, a2, a3, a4, a5);
	}

	typedef typename detail::construct_param_lvalue<A1>::type lparam1;
	typedef typename detail::construct_param_lvalue<A2>::type lparam2;
	typedef typename detail::construct_param_lvalue<A3>::type lparam3;
	typedef typename detail::construct_param_lvalue<A4>::type lparam4;
	typedef typename detail::construct_param_lvalue<A5>::type lparam5;

private:
	template <typename _P1, typename _P2, typename _P3, typename _P4, typename _P5>
	struct _M_lvalue_ok
	{
		enum
		{
			value = detail::is_convertible_lvalue_ref<_P1, typename detail::remove_ref<lparam1>::type>::value && detail::is_convertible_lvalue_ref<_P2, typename detail::remove_ref<lparam2>::type>::value && detail::is_convertible_lvalue_ref<_P3, typename detail::remove_ref<lparam3>::type>::value && detail::is_convertible_lvalue_ref<_P4, typename detail::remove_ref<lparam4>::type>::value && detail::is_convertible_lvalue_ref<_P5, typename detail::remove_ref<lparam5>::type>::value
		};
	};

public:

	template <typename _P1, typename _P2, typename _P3, typename _P4, typename _P5>
	static typename detail::enable_if<
		_M_lvalue_ok<_P1, _P2, _P3, _P4, _P5>::value, T*>::type
	apply(_P1& a1, _P2& a2, _P3& a3, _P4& a4, _P5& a5)
	{
		return new T(a1, a2, a3, a4, a5);
	}

	template <typename _P1, typename _P2, typename _P3, typename _P4, typename _P5>
	static typename detail::enable_if<
		_M_lvalue_ok<_P1, _P2, _P3, _P4, _P5>::value, T*>::type
	in_place(void* storage, _P1& a1, _P2& a2, _P3& a3, _P4& a4, _P5& a5)
	{
		return ::new (storage) T(a1, a2, a3, a4, a5);
	}
};

template <typename T, typename A1, typename A2, typename A3, typename A4,
		  typename A5, typename A6>
struct construct<
	T, typelist<A1, typelist<A2, typelist<A3, typelist<A4,
			 typelist<A5, typelist<A6, null_type> > > > > > >
{
	typedef T value_type;
	typedef typelist<A1, typelist<A2, typelist<A3, typelist<A4,
			 typelist<A5, typelist<A6, null_type> > > > > > typelist_type;
	enum
	{
		arity = 6
	};

	typedef typename detail::construct_param<A1>::type param1;
	typedef typename detail::construct_param<A2>::type param2;
	typedef typename detail::construct_param<A3>::type param3;
	typedef typename detail::construct_param<A4>::type param4;
	typedef typename detail::construct_param<A5>::type param5;
	typedef typename detail::construct_param<A6>::type param6;

	static T* apply(param1 a1, param2 a2, param3 a3, param4 a4,
					param5 a5, param6 a6)
	{
		return new T(a1, a2, a3, a4, a5, a6);
	}

	static T* in_place(void* storage, param1 a1, param2 a2, param3 a3,
					   param4 a4, param5 a5, param6 a6)
	{
		return ::new (storage) T(a1, a2, a3, a4, a5, a6);
	}

	typedef typename detail::construct_param_lvalue<A1>::type lparam1;
	typedef typename detail::construct_param_lvalue<A2>::type lparam2;
	typedef typename detail::construct_param_lvalue<A3>::type lparam3;
	typedef typename detail::construct_param_lvalue<A4>::type lparam4;
	typedef typename detail::construct_param_lvalue<A5>::type lparam5;
	typedef typename detail::construct_param_lvalue<A6>::type lparam6;

private:
	template <typename _P1, typename _P2, typename _P3, typename _P4, typename _P5, typename _P6>
	struct _M_lvalue_ok
	{
		enum
		{
			value = detail::is_convertible_lvalue_ref<_P1, typename detail::remove_ref<lparam1>::type>::value && detail::is_convertible_lvalue_ref<_P2, typename detail::remove_ref<lparam2>::type>::value && detail::is_convertible_lvalue_ref<_P3, typename detail::remove_ref<lparam3>::type>::value && detail::is_convertible_lvalue_ref<_P4, typename detail::remove_ref<lparam4>::type>::value && detail::is_convertible_lvalue_ref<_P5, typename detail::remove_ref<lparam5>::type>::value && detail::is_convertible_lvalue_ref<_P6, typename detail::remove_ref<lparam6>::type>::value
		};
	};

public:

	template <typename _P1, typename _P2, typename _P3, typename _P4, typename _P5, typename _P6>
	static typename detail::enable_if<
		_M_lvalue_ok<_P1, _P2, _P3, _P4, _P5, _P6>::value, T*>::type
	apply(_P1& a1, _P2& a2, _P3& a3, _P4& a4, _P5& a5, _P6& a6)
	{
		return new T(a1, a2, a3, a4, a5, a6);
	}

	template <typename _P1, typename _P2, typename _P3, typename _P4, typename _P5, typename _P6>
	static typename detail::enable_if<
		_M_lvalue_ok<_P1, _P2, _P3, _P4, _P5, _P6>::value, T*>::type
	in_place(void* storage, _P1& a1, _P2& a2, _P3& a3, _P4& a4, _P5& a5, _P6& a6)
	{
		return ::new (storage) T(a1, a2, a3, a4, a5, a6);
	}
};

template <typename T, typename A1, typename A2, typename A3, typename A4,
		  typename A5, typename A6, typename A7>
struct construct<
	T, typelist<A1, typelist<A2, typelist<A3, typelist<A4,
			 typelist<A5, typelist<A6, typelist<A7, null_type> > > > > > > >
{
	typedef T value_type;
	typedef typelist<A1, typelist<A2, typelist<A3, typelist<A4,
			 typelist<A5, typelist<A6, typelist<A7, null_type> > > > > > >
		typelist_type;
	enum
	{
		arity = 7
	};

	typedef typename detail::construct_param<A1>::type param1;
	typedef typename detail::construct_param<A2>::type param2;
	typedef typename detail::construct_param<A3>::type param3;
	typedef typename detail::construct_param<A4>::type param4;
	typedef typename detail::construct_param<A5>::type param5;
	typedef typename detail::construct_param<A6>::type param6;
	typedef typename detail::construct_param<A7>::type param7;

	static T* apply(param1 a1, param2 a2, param3 a3, param4 a4,
					param5 a5, param6 a6, param7 a7)
	{
		return new T(a1, a2, a3, a4, a5, a6, a7);
	}

	static T* in_place(void* storage, param1 a1, param2 a2, param3 a3,
					   param4 a4, param5 a5, param6 a6, param7 a7)
	{
		return ::new (storage) T(a1, a2, a3, a4, a5, a6, a7);
	}

	typedef typename detail::construct_param_lvalue<A1>::type lparam1;
	typedef typename detail::construct_param_lvalue<A2>::type lparam2;
	typedef typename detail::construct_param_lvalue<A3>::type lparam3;
	typedef typename detail::construct_param_lvalue<A4>::type lparam4;
	typedef typename detail::construct_param_lvalue<A5>::type lparam5;
	typedef typename detail::construct_param_lvalue<A6>::type lparam6;
	typedef typename detail::construct_param_lvalue<A7>::type lparam7;

private:
	template <typename _P1, typename _P2, typename _P3, typename _P4, typename _P5, typename _P6, typename _P7>
	struct _M_lvalue_ok
	{
		enum
		{
			value = detail::is_convertible_lvalue_ref<_P1, typename detail::remove_ref<lparam1>::type>::value && detail::is_convertible_lvalue_ref<_P2, typename detail::remove_ref<lparam2>::type>::value && detail::is_convertible_lvalue_ref<_P3, typename detail::remove_ref<lparam3>::type>::value && detail::is_convertible_lvalue_ref<_P4, typename detail::remove_ref<lparam4>::type>::value && detail::is_convertible_lvalue_ref<_P5, typename detail::remove_ref<lparam5>::type>::value && detail::is_convertible_lvalue_ref<_P6, typename detail::remove_ref<lparam6>::type>::value && detail::is_convertible_lvalue_ref<_P7, typename detail::remove_ref<lparam7>::type>::value
		};
	};

public:

	template <typename _P1, typename _P2, typename _P3, typename _P4, typename _P5, typename _P6, typename _P7>
	static typename detail::enable_if<
		_M_lvalue_ok<_P1, _P2, _P3, _P4, _P5, _P6, _P7>::value, T*>::type
	apply(_P1& a1, _P2& a2, _P3& a3, _P4& a4, _P5& a5, _P6& a6, _P7& a7)
	{
		return new T(a1, a2, a3, a4, a5, a6, a7);
	}

	template <typename _P1, typename _P2, typename _P3, typename _P4, typename _P5, typename _P6, typename _P7>
	static typename detail::enable_if<
		_M_lvalue_ok<_P1, _P2, _P3, _P4, _P5, _P6, _P7>::value, T*>::type
	in_place(void* storage, _P1& a1, _P2& a2, _P3& a3, _P4& a4, _P5& a5, _P6& a6, _P7& a7)
	{
		return ::new (storage) T(a1, a2, a3, a4, a5, a6, a7);
	}
};

template <typename T, typename A1, typename A2, typename A3, typename A4,
		  typename A5, typename A6, typename A7, typename A8>
struct construct<
	T, typelist<A1, typelist<A2, typelist<A3, typelist<A4,
			 typelist<A5, typelist<A6, typelist<A7,
			 typelist<A8, null_type> > > > > > > > >
{
	typedef T value_type;
	typedef typelist<A1, typelist<A2, typelist<A3, typelist<A4,
			 typelist<A5, typelist<A6, typelist<A7,
			 typelist<A8, null_type> > > > > > > > typelist_type;
	enum
	{
		arity = 8
	};

	typedef typename detail::construct_param<A1>::type param1;
	typedef typename detail::construct_param<A2>::type param2;
	typedef typename detail::construct_param<A3>::type param3;
	typedef typename detail::construct_param<A4>::type param4;
	typedef typename detail::construct_param<A5>::type param5;
	typedef typename detail::construct_param<A6>::type param6;
	typedef typename detail::construct_param<A7>::type param7;
	typedef typename detail::construct_param<A8>::type param8;

	static T* apply(param1 a1, param2 a2, param3 a3, param4 a4,
					param5 a5, param6 a6, param7 a7, param8 a8)
	{
		return new T(a1, a2, a3, a4, a5, a6, a7, a8);
	}

	static T* in_place(void* storage, param1 a1, param2 a2, param3 a3,
					   param4 a4, param5 a5, param6 a6, param7 a7,
					   param8 a8)
	{
		return ::new (storage) T(a1, a2, a3, a4, a5, a6, a7, a8);
	}

	typedef typename detail::construct_param_lvalue<A1>::type lparam1;
	typedef typename detail::construct_param_lvalue<A2>::type lparam2;
	typedef typename detail::construct_param_lvalue<A3>::type lparam3;
	typedef typename detail::construct_param_lvalue<A4>::type lparam4;
	typedef typename detail::construct_param_lvalue<A5>::type lparam5;
	typedef typename detail::construct_param_lvalue<A6>::type lparam6;
	typedef typename detail::construct_param_lvalue<A7>::type lparam7;
	typedef typename detail::construct_param_lvalue<A8>::type lparam8;

private:
	template <typename _P1, typename _P2, typename _P3, typename _P4, typename _P5, typename _P6, typename _P7, typename _P8>
	struct _M_lvalue_ok
	{
		enum
		{
			value = detail::is_convertible_lvalue_ref<_P1, typename detail::remove_ref<lparam1>::type>::value && detail::is_convertible_lvalue_ref<_P2, typename detail::remove_ref<lparam2>::type>::value && detail::is_convertible_lvalue_ref<_P3, typename detail::remove_ref<lparam3>::type>::value && detail::is_convertible_lvalue_ref<_P4, typename detail::remove_ref<lparam4>::type>::value && detail::is_convertible_lvalue_ref<_P5, typename detail::remove_ref<lparam5>::type>::value && detail::is_convertible_lvalue_ref<_P6, typename detail::remove_ref<lparam6>::type>::value && detail::is_convertible_lvalue_ref<_P7, typename detail::remove_ref<lparam7>::type>::value && detail::is_convertible_lvalue_ref<_P8, typename detail::remove_ref<lparam8>::type>::value
		};
	};

public:

	template <typename _P1, typename _P2, typename _P3, typename _P4, typename _P5, typename _P6, typename _P7, typename _P8>
	static typename detail::enable_if<
		_M_lvalue_ok<_P1, _P2, _P3, _P4, _P5, _P6, _P7, _P8>::value, T*>::type
	apply(_P1& a1, _P2& a2, _P3& a3, _P4& a4, _P5& a5, _P6& a6, _P7& a7, _P8& a8)
	{
		return new T(a1, a2, a3, a4, a5, a6, a7, a8);
	}

	template <typename _P1, typename _P2, typename _P3, typename _P4, typename _P5, typename _P6, typename _P7, typename _P8>
	static typename detail::enable_if<
		_M_lvalue_ok<_P1, _P2, _P3, _P4, _P5, _P6, _P7, _P8>::value, T*>::type
	in_place(void* storage, _P1& a1, _P2& a2, _P3& a3, _P4& a4, _P5& a5, _P6& a6, _P7& a7, _P8& a8)
	{
		return ::new (storage) T(a1, a2, a3, a4, a5, a6, a7, a8);
	}
};

}

}

#define CXX14_TYPELIST_1(T1) cxx14::typelist<T1, cxx14::null_type>
#define CXX14_TYPELIST_2(T1, T2) cxx14::typelist<T1, CXX14_TYPELIST_1(T2)>
#define CXX14_TYPELIST_3(T1, T2, T3)                                           \
	cxx14::typelist<T1, CXX14_TYPELIST_2(T2, T3)>
#define CXX14_TYPELIST_4(T1, T2, T3, T4)                                       \
	cxx14::typelist<T1, CXX14_TYPELIST_3(T2, T3, T4)>
#define CXX14_TYPELIST_5(T1, T2, T3, T4, T5)                                   \
	cxx14::typelist<T1, CXX14_TYPELIST_4(T2, T3, T4, T5)>
#define CXX14_TYPELIST_6(T1, T2, T3, T4, T5, T6)                               \
	cxx14::typelist<T1, CXX14_TYPELIST_5(T2, T3, T4, T5, T6)>
#define CXX14_TYPELIST_7(T1, T2, T3, T4, T5, T6, T7)                           \
	cxx14::typelist<T1, CXX14_TYPELIST_6(T2, T3, T4, T5, T6, T7)>
#define CXX14_TYPELIST_8(T1, T2, T3, T4, T5, T6, T7, T8)                       \
	cxx14::typelist<T1, CXX14_TYPELIST_7(T2, T3, T4, T5, T6, T7, T8)>


#include <cxx14/variadic/detail/variadic_pp_include.hpp>

#endif
