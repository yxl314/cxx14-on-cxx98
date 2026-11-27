#ifndef _CXX14_CONTAINER_ALLOCATOR_HPP
#define _CXX14_CONTAINER_ALLOCATOR_HPP 1

// ===========================================================================
// cxx14/detail/container/allocator.hpp —— 容器支撑层：分配器与 allocator_traits
//
// 来源（GCC 6.4 libstdc++，third_party 只读参考）：
//   - bits/allocator.h      （std::allocator、allocator<void>、比较运算）
//   - bits/alloc_traits.h   （std::allocator_traits、__alloc_rebind）
//   - ext/new_allocator.h   （std::__gnu_cxx::new_allocator —— **参考树中缺失**，
//                            本头按 GCC 6.4 语义重写 C++98 子集，见文档）
//
// C++98 改造约定（与全库一致）：
//   - namespace std → cxx14::detail::container（**刻意不放到 cxx14 顶层**：
//     smart_ptr 的兼容层 ext_shim.hpp 已经在 cxx14 命名空间定义了
//     cxx14::allocator / cxx14::allocator_traits / cxx14::__allocated_ptr，
//     放顶层会重复定义；容器任务统一用 detail::container::*，整合时由 lead
//     决定是否平移到 cxx14。冲突点见 docs/容器基础设施.md §6。）
//   - C++11 的 `template<typename... _Args> construct(...)` → 0~8 元固定重载，
//     转发用 cxx14::variadic::construct<...>::in_place（引用实参由
//     construct_param 正确折叠，见 variadic 模块）。
//   - C++17 废弃接口**不实现**：allocator::construct/destroy/address/
//     pointer/const_pointer/reference/const_reference 等成员、allocator<void>。
//     分配器只需提供 value_type/rebind/allocate/deallocate/max_size 五件套。
//   - 简化契约（C++98 无表达式 SFINAE，无法探测 allocator 的可选成员）：
//     allocator_traits 一律直接调用 Alloc 的五件套；select_on_container_copy_
//     construction 恒返回 same allocator；propagate_on_container_* 恒 false；
//     is_always_equal 用 cxx14::is_empty 近似（与 GCC 6.4 默认一致）。
// ===========================================================================

#include <cstddef>
#include <new>

#include <cxx14/type_traits/type_traits.hpp>
#include <cxx14/variadic/variadic.hpp>

namespace cxx14
{
namespace detail
{
namespace container
{

// ---------------------------------------------------------------------------
// new_allocator（GCC: ext/new_allocator.h；参考树缺该文件，按 GCC 6.4 语义重写）
// ---------------------------------------------------------------------------
template <typename _Tp>
class new_allocator
{
  public:
	typedef std::size_t size_type;
	typedef std::ptrdiff_t difference_type;
	typedef _Tp *pointer;
	typedef const _Tp *const_pointer;
	typedef _Tp &reference;
	typedef const _Tp &const_reference;
	typedef _Tp value_type;

	template <typename _Tp1>
	struct rebind
	{
		typedef new_allocator<_Tp1> other;
	};

	new_allocator() throw() {}
	new_allocator(const new_allocator &) throw() {}
	template <typename _Tp1>
	new_allocator(const new_allocator<_Tp1> &) throw() {}
	~new_allocator() throw() {}

	pointer
	allocate(size_type __n, const void * = 0)
	{
		if (__n > max_size())
			throw std::bad_alloc();
		return static_cast<pointer>(::operator new(__n * sizeof(_Tp)));
	}

	void
	deallocate(pointer __p, size_type)
	{
		::operator delete(__p);
	}

	size_type
	max_size() const throw()
	{
		return size_type(-1) / sizeof(_Tp);
	}

	// GCC: pointer address(reference) / const_pointer address(const_reference)
	// —— C++17 已从 allocator 删除（改 std::addressof），按约定不实现。
	// GCC: void construct(pointer, ...) / destroy(pointer)
	// —— C++17 已删除，构造统一走 allocator_traits::construct（见下）。
};

// ---------------------------------------------------------------------------
// allocator（GCC: bits/allocator.h 的 C++14 公开面，去掉 C++17 废弃成员）
// ---------------------------------------------------------------------------
template <typename _Tp>
class allocator : public new_allocator<_Tp>
{
  public:
	typedef std::size_t size_type;
	typedef std::ptrdiff_t difference_type;
	typedef _Tp *pointer;
	typedef const _Tp *const_pointer;
	typedef _Tp &reference;
	typedef const _Tp &const_reference;
	typedef _Tp value_type;

	template <typename _Tp1>
	struct rebind
	{
		typedef allocator<_Tp1> other;
	};

	allocator() throw() {}
	allocator(const allocator &__a) throw()
		: new_allocator<_Tp>(__a)
	{
	}
	template <typename _Tp1>
	allocator(const allocator<_Tp1> &) throw()
	{
	}
	~allocator() throw() {}
};

// 注：GCC 6.4 还有 allocator<void> 特化；C++17 已弃用、容器也用不到
// （allocator_traits 直接按 value_type 工作），按约定不实现。

template <typename _T1, typename _T2>
inline bool
operator==(const allocator<_T1> &, const allocator<_T2> &) throw()
{
	return true;
}

template <typename _Tp>
inline bool
operator==(const allocator<_Tp> &, const allocator<_Tp> &) throw()
{
	return true;
}

template <typename _T1, typename _T2>
inline bool
operator!=(const allocator<_T1> &, const allocator<_T2> &) throw()
{
	return false;
}

template <typename _Tp>
inline bool
operator!=(const allocator<_Tp> &, const allocator<_Tp> &) throw()
{
	return false;
}

// ---------------------------------------------------------------------------
// __alloc_rebind（GCC: bits/alloc_traits.h）
// ---------------------------------------------------------------------------
template <typename _Alloc, typename _Up>
struct __alloc_rebind
{
	typedef typename _Alloc::template rebind<_Up>::other type;
};

// ---------------------------------------------------------------------------
// allocator_traits（GCC: bits/alloc_traits.h，C++98 简化契约）
// ---------------------------------------------------------------------------
template <typename _Alloc>
struct allocator_traits
{
	typedef _Alloc allocator_type;
	typedef typename _Alloc::value_type value_type;
	typedef typename _Alloc::pointer pointer;
	typedef typename _Alloc::const_pointer const_pointer;
	typedef void *void_pointer;
	typedef const void *const_void_pointer;
	typedef typename _Alloc::difference_type difference_type;
	typedef typename _Alloc::size_type size_type;

	// GCC 用 __detected_or_t 探测；C++98 走简化契约：默认不传播、无状态即相等。
	typedef cxx14::false_type propagate_on_container_copy_assignment;
	typedef cxx14::false_type propagate_on_container_move_assignment;
	typedef cxx14::false_type propagate_on_container_swap;

	// GCC: is_always_equal 默认 is_empty<Alloc>（C++14 语义）。
	template <typename _A>
	struct _Is_always_equal
	{
		static const bool value = cxx14::is_empty<_A>::value;
	};
	typedef cxx14::integral_constant<bool, _Is_always_equal<_Alloc>::value>
		is_always_equal;

	static pointer
	allocate(_Alloc &__a, size_type __n)
	{
		return __a.allocate(__n);
	}

	// GCC 另有 allocate(__a, __n, const_void_pointer) 探测；C++98 简化契约只
	// 调用两参版本（容器也不依赖 hint 重载）。
	static void
	deallocate(_Alloc &__a, pointer __p, size_type __n)
	{
		__a.deallocate(__p, __n);
	}

	static size_type
	max_size(const _Alloc &__a) throw()
	{
		return __a.max_size();
	}

	static _Alloc
	select_on_container_copy_construction(const _Alloc &__a)
	{
		return __a;
	}

	// GCC: template<typename _Up, typename... _Args> construct(alloc, p, args...)
	// C++98 → 0~8 元固定重载；转发走 variadic::construct::in_place（引用实参
	// 由 construct_param 正确折叠，值实参 const& 零拷贝）。
	template <typename _Up>
	static void
	construct(_Alloc &, _Up *__p)
	{
		::new (static_cast<void *>(__p)) _Up();
	}

	template <typename _Up, typename _A1>
	static void
	construct(_Alloc &, _Up *__p, const _A1 &__a1)
	{
		typedef cxx14::variadic::construct<_Up, CXX14_TYPELIST_1(_A1)> _C;
		_C::in_place(static_cast<void *>(__p), __a1);
	}

	template <typename _Up, typename _A1, typename _A2>
	static void
	construct(_Alloc &, _Up *__p, const _A1 &__a1, const _A2 &__a2)
	{
		typedef cxx14::variadic::construct<_Up, CXX14_TYPELIST_2(_A1, _A2)> _C;
		_C::in_place(static_cast<void *>(__p), __a1, __a2);
	}

	template <typename _Up, typename _A1, typename _A2, typename _A3>
	static void
	construct(_Alloc &, _Up *__p, const _A1 &__a1, const _A2 &__a2,
			  const _A3 &__a3)
	{
		typedef cxx14::variadic::construct<_Up,
										  CXX14_TYPELIST_3(_A1, _A2, _A3)>
			_C;
		_C::in_place(static_cast<void *>(__p), __a1, __a2, __a3);
	}

	template <typename _Up, typename _A1, typename _A2, typename _A3,
			  typename _A4>
	static void
	construct(_Alloc &, _Up *__p, const _A1 &__a1, const _A2 &__a2,
			  const _A3 &__a3, const _A4 &__a4)
	{
		typedef cxx14::variadic::construct<_Up,
										  CXX14_TYPELIST_4(_A1, _A2, _A3, _A4)>
			_C;
		_C::in_place(static_cast<void *>(__p), __a1, __a2, __a3, __a4);
	}

	template <typename _Up, typename _A1, typename _A2, typename _A3,
			  typename _A4, typename _A5>
	static void
	construct(_Alloc &, _Up *__p, const _A1 &__a1, const _A2 &__a2,
			  const _A3 &__a3, const _A4 &__a4, const _A5 &__a5)
	{
		typedef cxx14::variadic::construct<
			_Up, CXX14_TYPELIST_5(_A1, _A2, _A3, _A4, _A5)>
			_C;
		_C::in_place(static_cast<void *>(__p), __a1, __a2, __a3, __a4, __a5);
	}

	template <typename _Up, typename _A1, typename _A2, typename _A3,
			  typename _A4, typename _A5, typename _A6>
	static void
	construct(_Alloc &, _Up *__p, const _A1 &__a1, const _A2 &__a2,
			  const _A3 &__a3, const _A4 &__a4, const _A5 &__a5,
			  const _A6 &__a6)
	{
		typedef cxx14::variadic::construct<
			_Up, CXX14_TYPELIST_6(_A1, _A2, _A3, _A4, _A5, _A6)>
			_C;
		_C::in_place(static_cast<void *>(__p), __a1, __a2, __a3, __a4, __a5,
					 __a6);
	}

	template <typename _Up, typename _A1, typename _A2, typename _A3,
			  typename _A4, typename _A5, typename _A6, typename _A7>
	static void
	construct(_Alloc &, _Up *__p, const _A1 &__a1, const _A2 &__a2,
			  const _A3 &__a3, const _A4 &__a4, const _A5 &__a5,
			  const _A6 &__a6, const _A7 &__a7)
	{
		typedef cxx14::variadic::construct<
			_Up, CXX14_TYPELIST_7(_A1, _A2, _A3, _A4, _A5, _A6, _A7)>
			_C;
		_C::in_place(static_cast<void *>(__p), __a1, __a2, __a3, __a4, __a5,
					 __a6, __a7);
	}

	template <typename _Up, typename _A1, typename _A2, typename _A3,
			  typename _A4, typename _A5, typename _A6, typename _A7,
			  typename _A8>
	static void
	construct(_Alloc &, _Up *__p, const _A1 &__a1, const _A2 &__a2,
			  const _A3 &__a3, const _A4 &__a4, const _A5 &__a5,
			  const _A6 &__a6, const _A7 &__a7, const _A8 &__a8)
	{
		typedef cxx14::variadic::construct<
			_Up,
			CXX14_TYPELIST_8(_A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8)>
			_C;
		_C::in_place(static_cast<void *>(__p), __a1, __a2, __a3, __a4, __a5,
					 __a6, __a7, __a8);
	}

	template <typename _Up>
	static void
	destroy(_Alloc &, _Up *__p)
	{
		__p->~_Up();
	}
};

// GCC: __gnu_cxx::__alloc_traits（容器源码里用 _Tp_alloc_type 的 traits 别名）。
// 本库的 C++98 简化契约下它就是 allocator_traits，保留别名便于源码对照。
template <typename _Alloc>
struct __alloc_traits : public allocator_traits<_Alloc>
{
};

// GCC: allocator_traits<A>::rebind_traits<U>（shared_ptr 里用到；容器亦可能用）。
template <typename _Alloc, typename _Up>
struct __alloc_rebind_traits
	: public allocator_traits<typename __alloc_rebind<_Alloc, _Up>::type>
{
};

} // namespace container
} // namespace detail
} // namespace cxx14

#endif // _CXX14_CONTAINER_ALLOCATOR_HPP
