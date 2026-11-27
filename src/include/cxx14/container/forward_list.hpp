// ===========================================================================
// cxx14/container/forward_list.hpp —— C++98 版 std::forward_list
//
// 来源：src/third_party/gcc-6.4/include/c++/6/bits/forward_list.h（1420 行）
//       + bits/forward_list.tcc（499 行）。GCC 6.4 的 forward_list 是 C++11
//       专用头（无 __cplusplus 回退分支），故按本库「容器支撑层」约定整体
//       改造为 C++98：
//   * namespace std -> cxx14；迭代器/节点/基类/成员名与 GCC 源码一致
//     （_Fwd_list_node_base / _Fwd_list_node / _Fwd_list_iterator /
//      _Fwd_list_base / _Fwd_list_impl / before_begin / insert_after /
//      erase_after / splice_after ...）；
//   * 右值引用 -> cxx14::tag<T> 重载；std::forward -> 定长参数直接转发；
//     variadic emplace -> 0~8 元定长重载（cxx14::variadic::construct）；
//   * allocator_traits 走支撑层；__gnu_cxx::__aligned_buffer -> 本库对齐存储
//     （cxx14::aligned_storage）；
//   * initializer_list、C++17 废弃接口不实现；constexpr/noexcept/= delete/
//     using/auto/decltype/size_t 写法按 C++98 改写；
//   * 单链表节点、before-begin 哨兵、splice_after 三种形式（含自拼接边界）、
//     merge/sort/reverse/unique/remove 的控制流与 GCC 源码一致；
//   * 迭代器稳定性：除被删除元素外，指向元素的迭代器在插入/拼接/排序后仍有效
//     （sort 通过重连节点实现，不移动元素值）。
// ===========================================================================
#ifndef _CXX14_CONTAINER_FORWARD_LIST_HPP
#define _CXX14_CONTAINER_FORWARD_LIST_HPP 1

#include <cstddef>
#include <new>

#include <cxx14/type_traits/type_traits.hpp>
#include <cxx14/variadic/variadic.hpp>
#include <cxx14/move/move.hpp>
#include <cxx14/detail/container/allocator.hpp>
#include <cxx14/detail/container/memory.hpp>
#include <cxx14/detail/container/iterator.hpp>
#include <cxx14/detail/container/algorithm.hpp>
#include <cxx14/detail/container/functional.hpp>

// GCC 异常宏（与 list.hpp 相同；用 #ifndef 防止组合包含时重复定义）
#ifndef __try
# ifdef __EXCEPTIONS
#  define __try try
#  define __catch(X) catch (X)
#  define __throw_exception_again throw
# else
#  define __try if (true)
#  define __catch(X) if (false)
#  define __throw_exception_again
# endif
#endif

namespace cxx14
{
namespace __detail
{

// 支撑层 allocator_traits 补 GCC __alloc_traits 的兼容面（rebind 等）。
template <typename _Alloc>
struct __fwd_list_alloc_traits
	: public cxx14::detail::container::allocator_traits<_Alloc>
{
	typedef cxx14::detail::container::allocator_traits<_Alloc> _Base;
	typedef typename _Base::pointer pointer;
	typedef typename _Base::const_pointer const_pointer;
	typedef typename _Base::size_type size_type;
	typedef typename _Base::difference_type difference_type;
	typedef typename _Base::value_type value_type;
	typedef value_type &reference;
	typedef const value_type &const_reference;

	template <typename _Up>
	struct rebind
	{
		typedef typename cxx14::detail::container::__alloc_rebind<_Alloc, _Up>::type other;
	};

	static _Alloc _S_select_on_copy(const _Alloc &__a)
	{
		return _Base::select_on_container_copy_construction(__a);
	}

	static void _S_on_swap(_Alloc &, _Alloc &) { }
};

template <typename _Tp>
struct __fwd_is_integer
{
	typedef cxx14::false_type __type;
};
#define CXX14_DETAIL_FWD_INTEGRAL(_Tp) \
	template <>                         \
	struct __fwd_is_integer<_Tp>        \
	{                                   \
		typedef cxx14::true_type __type; \
	};
CXX14_DETAIL_FWD_INTEGRAL(bool)
CXX14_DETAIL_FWD_INTEGRAL(char)
CXX14_DETAIL_FWD_INTEGRAL(signed char)
CXX14_DETAIL_FWD_INTEGRAL(unsigned char)
CXX14_DETAIL_FWD_INTEGRAL(wchar_t)
CXX14_DETAIL_FWD_INTEGRAL(short)
CXX14_DETAIL_FWD_INTEGRAL(unsigned short)
CXX14_DETAIL_FWD_INTEGRAL(int)
CXX14_DETAIL_FWD_INTEGRAL(unsigned int)
CXX14_DETAIL_FWD_INTEGRAL(long)
CXX14_DETAIL_FWD_INTEGRAL(unsigned long)
#undef CXX14_DETAIL_FWD_INTEGRAL

} // namespace __detail
} // namespace cxx14

namespace cxx14
{

/// 单链表节点基类：只有 _M_next 指针（无头节点数据）。
struct _Fwd_list_node_base
{
	_Fwd_list_node_base() : _M_next(0) { }

	_Fwd_list_node_base *_M_next;

	// 把 [begin->_M_next, end) 之后的节点段整体挪到本节点之后。
	_Fwd_list_node_base *
	_M_transfer_after(_Fwd_list_node_base *__begin, _Fwd_list_node_base *__end)
	{
		_Fwd_list_node_base *__keep = __begin->_M_next;
		if (__end)
		{
			__begin->_M_next = __end->_M_next;
			__end->_M_next = _M_next;
		}
		else
			__begin->_M_next = 0;
		_M_next = __keep;
		return __end;
	}

	// 反转本节点之后的整个链表。
	void
	_M_reverse_after()
	{
		_Fwd_list_node_base *__tail = _M_next;
		if (!__tail)
			return;
		while (_Fwd_list_node_base *__temp = __tail->_M_next)
		{
			_Fwd_list_node_base *__keep = _M_next;
			_M_next = __temp;
			__tail->_M_next = __temp->_M_next;
			_M_next->_M_next = __keep;
		}
	}
};

/// 实际节点：基类 _M_next + 对齐存储的 T。
template <typename _Tp>
struct _Fwd_list_node : public _Fwd_list_node_base
{
	_Fwd_list_node() : _Fwd_list_node_base() { }

	// GCC 6.4 用 __gnu_cxx::__aligned_buffer<_Tp>；本库用 aligned_storage。
	typedef typename cxx14::aligned_storage<
		sizeof(_Tp), cxx14::alignment_of<_Tp>::value>::type _Storage;
	_Storage _M_storage;

	_Tp *
	_M_valptr()
	{
		return reinterpret_cast<_Tp *>(&_M_storage);
	}

	const _Tp *
	_M_valptr() const
	{
		return reinterpret_cast<const _Tp *>(&_M_storage);
	}
};

/// forward_list 迭代器（GCC: _Fwd_list_iterator）。
template <typename _Tp>
struct _Fwd_list_iterator
{
	typedef _Fwd_list_iterator<_Tp> _Self;
	typedef _Fwd_list_node<_Tp> _Node;

	typedef _Tp value_type;
	typedef _Tp *pointer;
	typedef _Tp &reference;
	typedef ptrdiff_t difference_type;
	typedef cxx14::forward_iterator_tag iterator_category;

	_Fwd_list_iterator()
		: _M_node() { }

	explicit
	_Fwd_list_iterator(_Fwd_list_node_base *__n)
		: _M_node(__n) { }

	reference
	operator*() const
	{
		return *static_cast<_Node *>(this->_M_node)->_M_valptr();
	}

	pointer
	operator->() const
	{
		return static_cast<_Node *>(this->_M_node)->_M_valptr();
	}

	_Self &
	operator++()
	{
		_M_node = _M_node->_M_next;
		return *this;
	}

	_Self
	operator++(int)
	{
		_Self __tmp(*this);
		_M_node = _M_node->_M_next;
		return __tmp;
	}

	bool
	operator==(const _Self &__x) const
	{
		return _M_node == __x._M_node;
	}

	bool
	operator!=(const _Self &__x) const
	{
		return _M_node != __x._M_node;
	}

	_Self
	_M_next() const
	{
		if (_M_node)
			return _Fwd_list_iterator(_M_node->_M_next);
		else
			return _Fwd_list_iterator(0);
	}

	_Fwd_list_node_base *_M_node;
};

/// forward_list 常量迭代器（GCC: _Fwd_list_const_iterator）。
template <typename _Tp>
struct _Fwd_list_const_iterator
{
	typedef _Fwd_list_const_iterator<_Tp> _Self;
	typedef const _Fwd_list_node<_Tp> _Node;
	typedef _Fwd_list_iterator<_Tp> iterator;

	typedef _Tp value_type;
	typedef const _Tp *pointer;
	typedef const _Tp &reference;
	typedef ptrdiff_t difference_type;
	typedef cxx14::forward_iterator_tag iterator_category;

	_Fwd_list_const_iterator()
		: _M_node() { }

	explicit
	_Fwd_list_const_iterator(const _Fwd_list_node_base *__n)
		: _M_node(__n) { }

	_Fwd_list_const_iterator(const iterator &__iter)
		: _M_node(__iter._M_node) { }

	reference
	operator*() const
	{
		return *static_cast<_Node *>(this->_M_node)->_M_valptr();
	}

	pointer
	operator->() const
	{
		return static_cast<_Node *>(this->_M_node)->_M_valptr();
	}

	_Self &
	operator++()
	{
		_M_node = _M_node->_M_next;
		return *this;
	}

	_Self
	operator++(int)
	{
		_Self __tmp(*this);
		_M_node = _M_node->_M_next;
		return __tmp;
	}

	bool
	operator==(const _Self &__x) const
	{
		return _M_node == __x._M_node;
	}

	bool
	operator!=(const _Self &__x) const
	{
		return _M_node != __x._M_node;
	}

	_Self
	_M_next() const
	{
		if (this->_M_node)
			return _Fwd_list_const_iterator(_M_node->_M_next);
		else
			return _Fwd_list_const_iterator(0);
	}

	const _Fwd_list_node_base *_M_node;
};

template <typename _Tp>
inline bool
operator==(const _Fwd_list_iterator<_Tp> &__x,
		   const _Fwd_list_const_iterator<_Tp> &__y)
{
	return __x._M_node == __y._M_node;
}

template <typename _Tp>
inline bool
operator!=(const _Fwd_list_iterator<_Tp> &__x,
		   const _Fwd_list_const_iterator<_Tp> &__y)
{
	return __x._M_node != __y._M_node;
}

/// forward_list 的基类：分配器 + before-begin 哨兵（GCC: _Fwd_list_base）。
template <typename _Tp, typename _Alloc>
struct _Fwd_list_base
{
protected:
	typedef typename cxx14::detail::container::__alloc_rebind<_Alloc, _Tp>::type
		_Tp_alloc_type;
	typedef typename cxx14::detail::container::__alloc_rebind<
		_Alloc, _Fwd_list_node<_Tp> >::type _Node_alloc_type;
	typedef cxx14::__detail::__fwd_list_alloc_traits<_Node_alloc_type>
		_Node_alloc_traits;
	typedef cxx14::__detail::__fwd_list_alloc_traits<_Tp_alloc_type>
		_Tp_alloc_traits;

	struct _Fwd_list_impl : public _Node_alloc_type
	{
		_Fwd_list_node_base _M_head;

		_Fwd_list_impl()
			: _Node_alloc_type(), _M_head() { }

		_Fwd_list_impl(const _Node_alloc_type &__a)
			: _Node_alloc_type(__a), _M_head() { }
	};

	_Fwd_list_impl _M_impl;

public:
	typedef _Fwd_list_iterator<_Tp> iterator;
	typedef _Fwd_list_const_iterator<_Tp> const_iterator;
	typedef _Fwd_list_node<_Tp> _Node;

	_Node_alloc_type &
	_M_get_Node_allocator()
	{
		return this->_M_impl;
	}

	const _Node_alloc_type &
	_M_get_Node_allocator() const
	{
		return this->_M_impl;
	}

	_Fwd_list_base()
		: _M_impl() { }

	_Fwd_list_base(const _Node_alloc_type &__a)
		: _M_impl(__a) { }

	~_Fwd_list_base()
	{
		this->_M_erase_after(&this->_M_impl._M_head, 0);
	}

protected:
	_Node *
	_M_get_node()
	{
		typename _Node_alloc_traits::pointer __ptr =
			_Node_alloc_traits::allocate(this->_M_get_Node_allocator(), 1);
		return cxx14::addressof(*__ptr);
	}

	_Node *
	_M_create_node()
	{
		_Node *__node = this->_M_get_node();
		__try
		{
			_Tp_alloc_type __a(this->_M_get_Node_allocator());
			::new (static_cast<void *>(__node)) _Node;
			_Tp_alloc_traits::construct(__a, __node->_M_valptr());
		}
		__catch(...)
		{
			this->_M_put_node(__node);
			__throw_exception_again;
		}
		return __node;
	}

	_Node *
	_M_create_node(const cxx14::tag<_Tp> &__x)
	{
		_Node *__node = this->_M_get_node();
		__try
		{
			_Tp_alloc_type __a(this->_M_get_Node_allocator());
			::new (static_cast<void *>(__node)) _Node;
			_Tp_alloc_traits::construct(__a, __node->_M_valptr(), __x);
		}
		__catch(...)
		{
			this->_M_put_node(__node);
			__throw_exception_again;
		}
		return __node;
	}

#define CXX14_FWD_NODE_1(_A1)                                                          \
	template <typename _A1>                                                            \
	_Node *_M_create_node(const _A1 &__a1)                                             \
	{                                                                                  \
		_Node *__node = this->_M_get_node();                                           \
		__try                                                                          \
		{                                                                              \
			_Tp_alloc_type __a(this->_M_get_Node_allocator());                         \
			::new (static_cast<void *>(__node)) _Node;                                 \
			_Tp_alloc_traits::construct(__a, __node->_M_valptr(), __a1);               \
		}                                                                              \
		__catch(...)                                                                   \
		{                                                                              \
			this->_M_put_node(__node);                                                 \
			__throw_exception_again;                                                   \
		}                                                                              \
		return __node;                                                                 \
	}
#define CXX14_FWD_NODE_2(_A1, _A2)                                                     \
	template <typename _A1, typename _A2>                                              \
	_Node *_M_create_node(const _A1 &__a1, const _A2 &__a2)                            \
	{                                                                                  \
		_Node *__node = this->_M_get_node();                                           \
		__try                                                                          \
		{                                                                              \
			_Tp_alloc_type __a(this->_M_get_Node_allocator());                         \
			::new (static_cast<void *>(__node)) _Node;                                 \
			_Tp_alloc_traits::construct(__a, __node->_M_valptr(), __a1, __a2);         \
		}                                                                              \
		__catch(...)                                                                   \
		{                                                                              \
			this->_M_put_node(__node);                                                 \
			__throw_exception_again;                                                   \
		}                                                                              \
		return __node;                                                                 \
	}
#define CXX14_FWD_NODE_3(_A1, _A2, _A3)                                                \
	template <typename _A1, typename _A2, typename _A3>                                \
	_Node *_M_create_node(const _A1 &__a1, const _A2 &__a2, const _A3 &__a3)           \
	{                                                                                  \
		_Node *__node = this->_M_get_node();                                           \
		__try                                                                          \
		{                                                                              \
			_Tp_alloc_type __a(this->_M_get_Node_allocator());                         \
			::new (static_cast<void *>(__node)) _Node;                                 \
			_Tp_alloc_traits::construct(__a, __node->_M_valptr(), __a1, __a2, __a3);   \
		}                                                                              \
		__catch(...)                                                                   \
		{                                                                              \
			this->_M_put_node(__node);                                                 \
			__throw_exception_again;                                                   \
		}                                                                              \
		return __node;                                                                 \
	}
#define CXX14_FWD_NODE_4(_A1, _A2, _A3, _A4)                                           \
	template <typename _A1, typename _A2, typename _A3, typename _A4>                  \
	_Node *_M_create_node(const _A1 &__a1, const _A2 &__a2, const _A3 &__a3,           \
						  const _A4 &__a4)                                         \
	{                                                                                  \
		_Node *__node = this->_M_get_node();                                           \
		__try                                                                          \
		{                                                                              \
			_Tp_alloc_type __a(this->_M_get_Node_allocator());                         \
			::new (static_cast<void *>(__node)) _Node;                                 \
			_Tp_alloc_traits::construct(__a, __node->_M_valptr(), __a1, __a2, __a3,    \
										__a4);                                             \
		}                                                                              \
		__catch(...)                                                                   \
		{                                                                              \
			this->_M_put_node(__node);                                                 \
			__throw_exception_again;                                                   \
		}                                                                              \
		return __node;                                                                 \
	}
#define CXX14_FWD_NODE_5(_A1, _A2, _A3, _A4, _A5)                                      \
	template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>    \
	_Node *_M_create_node(const _A1 &__a1, const _A2 &__a2, const _A3 &__a3,           \
						  const _A4 &__a4, const _A5 &__a5)                        \
	{                                                                                  \
		_Node *__node = this->_M_get_node();                                           \
		__try                                                                          \
		{                                                                              \
			_Tp_alloc_type __a(this->_M_get_Node_allocator());                         \
			::new (static_cast<void *>(__node)) _Node;                                 \
			_Tp_alloc_traits::construct(__a, __node->_M_valptr(), __a1, __a2, __a3,    \
										__a4, __a5);                                       \
		}                                                                              \
		__catch(...)                                                                   \
		{                                                                              \
			this->_M_put_node(__node);                                                 \
			__throw_exception_again;                                                   \
		}                                                                              \
		return __node;                                                                 \
	}
#define CXX14_FWD_NODE_6(_A1, _A2, _A3, _A4, _A5, _A6)                                 \
	template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5,    \
			  typename _A6>                                                            \
	_Node *_M_create_node(const _A1 &__a1, const _A2 &__a2, const _A3 &__a3,           \
						  const _A4 &__a4, const _A5 &__a5, const _A6 &__a6)       \
	{                                                                                  \
		_Node *__node = this->_M_get_node();                                           \
		__try                                                                          \
		{                                                                              \
			_Tp_alloc_type __a(this->_M_get_Node_allocator());                         \
			::new (static_cast<void *>(__node)) _Node;                                 \
			_Tp_alloc_traits::construct(__a, __node->_M_valptr(), __a1, __a2, __a3,    \
										__a4, __a5, __a6);                                 \
		}                                                                              \
		__catch(...)                                                                   \
		{                                                                              \
			this->_M_put_node(__node);                                                 \
			__throw_exception_again;                                                   \
		}                                                                              \
		return __node;                                                                 \
	}
#define CXX14_FWD_NODE_7(_A1, _A2, _A3, _A4, _A5, _A6, _A7)                            \
	template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5,    \
			  typename _A6, typename _A7>                                              \
	_Node *_M_create_node(const _A1 &__a1, const _A2 &__a2, const _A3 &__a3,           \
						  const _A4 &__a4, const _A5 &__a5, const _A6 &__a6,       \
						  const _A7 &__a7)                                         \
	{                                                                                  \
		_Node *__node = this->_M_get_node();                                           \
		__try                                                                          \
		{                                                                              \
			_Tp_alloc_type __a(this->_M_get_Node_allocator());                         \
			::new (static_cast<void *>(__node)) _Node;                                 \
			_Tp_alloc_traits::construct(__a, __node->_M_valptr(), __a1, __a2, __a3,    \
										__a4, __a5, __a6, __a7);                           \
		}                                                                              \
		__catch(...)                                                                   \
		{                                                                              \
			this->_M_put_node(__node);                                                 \
			__throw_exception_again;                                                   \
		}                                                                              \
		return __node;                                                                 \
	}
#define CXX14_FWD_NODE_8(_A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8)                       \
	template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5,    \
			  typename _A6, typename _A7, typename _A8>                                \
	_Node *_M_create_node(const _A1 &__a1, const _A2 &__a2, const _A3 &__a3,           \
						  const _A4 &__a4, const _A5 &__a5, const _A6 &__a6,       \
						  const _A7 &__a7, const _A8 &__a8)                        \
	{                                                                                  \
		_Node *__node = this->_M_get_node();                                           \
		__try                                                                          \
		{                                                                              \
			_Tp_alloc_type __a(this->_M_get_Node_allocator());                         \
			::new (static_cast<void *>(__node)) _Node;                                 \
			_Tp_alloc_traits::construct(__a, __node->_M_valptr(), __a1, __a2, __a3,    \
										__a4, __a5, __a6, __a7, __a8);                     \
		}                                                                              \
		__catch(...)                                                                   \
		{                                                                              \
			this->_M_put_node(__node);                                                 \
			__throw_exception_again;                                                   \
		}                                                                              \
		return __node;                                                                 \
	}
CXX14_FWD_NODE_1(_A1)
CXX14_FWD_NODE_2(_A1, _A2)
CXX14_FWD_NODE_3(_A1, _A2, _A3)
CXX14_FWD_NODE_4(_A1, _A2, _A3, _A4)
CXX14_FWD_NODE_5(_A1, _A2, _A3, _A4, _A5)
CXX14_FWD_NODE_6(_A1, _A2, _A3, _A4, _A5, _A6)
CXX14_FWD_NODE_7(_A1, _A2, _A3, _A4, _A5, _A6, _A7)
CXX14_FWD_NODE_8(_A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8)
#undef CXX14_FWD_NODE_1
#undef CXX14_FWD_NODE_2
#undef CXX14_FWD_NODE_3
#undef CXX14_FWD_NODE_4
#undef CXX14_FWD_NODE_5
#undef CXX14_FWD_NODE_6
#undef CXX14_FWD_NODE_7
#undef CXX14_FWD_NODE_8

	_Fwd_list_node_base *
	_M_insert_after(const_iterator __pos)
	{
		_Fwd_list_node_base *__to = const_cast<_Fwd_list_node_base *>(__pos._M_node);
		_Node *__thing = this->_M_create_node();
		__thing->_M_next = __to->_M_next;
		__to->_M_next = __thing;
		return __to->_M_next;
	}

	_Fwd_list_node_base *
	_M_insert_after(const_iterator __pos, const cxx14::tag<_Tp> &__x)
	{
		_Fwd_list_node_base *__to = const_cast<_Fwd_list_node_base *>(__pos._M_node);
		_Node *__thing = this->_M_create_node(__x);
		__thing->_M_next = __to->_M_next;
		__to->_M_next = __thing;
		return __to->_M_next;
	}

#define CXX14_FWD_INSERT_1(_A1)                                                        \
	template <typename _A1>                                                            \
	_Fwd_list_node_base *_M_insert_after(const_iterator __pos, const _A1 &__a1)        \
	{                                                                                  \
		_Fwd_list_node_base *__to = const_cast<_Fwd_list_node_base *>(__pos._M_node);  \
		_Node *__thing = this->_M_create_node(__a1);                                   \
		__thing->_M_next = __to->_M_next;                                              \
		__to->_M_next = __thing;                                                       \
		return __to->_M_next;                                                          \
	}
#define CXX14_FWD_INSERT_2(_A1, _A2)                                                   \
	template <typename _A1, typename _A2>                                              \
	_Fwd_list_node_base *_M_insert_after(const_iterator __pos, const _A1 &__a1,        \
										 const _A2 &__a2)                              \
	{                                                                                  \
		_Fwd_list_node_base *__to = const_cast<_Fwd_list_node_base *>(__pos._M_node);  \
		_Node *__thing = this->_M_create_node(__a1, __a2);                             \
		__thing->_M_next = __to->_M_next;                                              \
		__to->_M_next = __thing;                                                       \
		return __to->_M_next;                                                          \
	}
#define CXX14_FWD_INSERT_3(_A1, _A2, _A3)                                              \
	template <typename _A1, typename _A2, typename _A3>                                \
	_Fwd_list_node_base *_M_insert_after(const_iterator __pos, const _A1 &__a1,        \
										 const _A2 &__a2, const _A3 &__a3)              \
	{                                                                                  \
		_Fwd_list_node_base *__to = const_cast<_Fwd_list_node_base *>(__pos._M_node);  \
		_Node *__thing = this->_M_create_node(__a1, __a2, __a3);                       \
		__thing->_M_next = __to->_M_next;                                              \
		__to->_M_next = __thing;                                                       \
		return __to->_M_next;                                                          \
	}
#define CXX14_FWD_INSERT_4(_A1, _A2, _A3, _A4)                                         \
	template <typename _A1, typename _A2, typename _A3, typename _A4>                  \
	_Fwd_list_node_base *_M_insert_after(const_iterator __pos, const _A1 &__a1,        \
										 const _A2 &__a2, const _A3 &__a3,              \
										 const _A4 &__a4)                               \
	{                                                                                  \
		_Fwd_list_node_base *__to = const_cast<_Fwd_list_node_base *>(__pos._M_node);  \
		_Node *__thing = this->_M_create_node(__a1, __a2, __a3, __a4);                 \
		__thing->_M_next = __to->_M_next;                                              \
		__to->_M_next = __thing;                                                       \
		return __to->_M_next;                                                          \
	}
#define CXX14_FWD_INSERT_5(_A1, _A2, _A3, _A4, _A5)                                    \
	template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>    \
	_Fwd_list_node_base *_M_insert_after(const_iterator __pos, const _A1 &__a1,        \
										 const _A2 &__a2, const _A3 &__a3,              \
										 const _A4 &__a4, const _A5 &__a5)              \
	{                                                                                  \
		_Fwd_list_node_base *__to = const_cast<_Fwd_list_node_base *>(__pos._M_node);  \
		_Node *__thing = this->_M_create_node(__a1, __a2, __a3, __a4, __a5);           \
		__thing->_M_next = __to->_M_next;                                              \
		__to->_M_next = __thing;                                                       \
		return __to->_M_next;                                                          \
	}
#define CXX14_FWD_INSERT_6(_A1, _A2, _A3, _A4, _A5, _A6)                               \
	template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5,    \
			  typename _A6>                                                            \
	_Fwd_list_node_base *_M_insert_after(const_iterator __pos, const _A1 &__a1,        \
										 const _A2 &__a2, const _A3 &__a3,              \
										 const _A4 &__a4, const _A5 &__a5,              \
										 const _A6 &__a6)                               \
	{                                                                                  \
		_Fwd_list_node_base *__to = const_cast<_Fwd_list_node_base *>(__pos._M_node);  \
		_Node *__thing = this->_M_create_node(__a1, __a2, __a3, __a4, __a5, __a6);    \
		__thing->_M_next = __to->_M_next;                                              \
		__to->_M_next = __thing;                                                       \
		return __to->_M_next;                                                          \
	}
#define CXX14_FWD_INSERT_7(_A1, _A2, _A3, _A4, _A5, _A6, _A7)                          \
	template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5,    \
			  typename _A6, typename _A7>                                              \
	_Fwd_list_node_base *_M_insert_after(const_iterator __pos, const _A1 &__a1,        \
										 const _A2 &__a2, const _A3 &__a3,              \
										 const _A4 &__a4, const _A5 &__a5,              \
										 const _A6 &__a6, const _A7 &__a7)              \
	{                                                                                  \
		_Fwd_list_node_base *__to = const_cast<_Fwd_list_node_base *>(__pos._M_node);  \
		_Node *__thing = this->_M_create_node(__a1, __a2, __a3, __a4, __a5, __a6,      \
											  __a7);                                   \
		__thing->_M_next = __to->_M_next;                                              \
		__to->_M_next = __thing;                                                       \
		return __to->_M_next;                                                          \
	}
#define CXX14_FWD_INSERT_8(_A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8)                     \
	template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5,    \
			  typename _A6, typename _A7, typename _A8>                                \
	_Fwd_list_node_base *_M_insert_after(const_iterator __pos, const _A1 &__a1,        \
										 const _A2 &__a2, const _A3 &__a3,              \
										 const _A4 &__a4, const _A5 &__a5,              \
										 const _A6 &__a6, const _A7 &__a7,              \
										 const _A8 &__a8)                               \
	{                                                                                  \
		_Fwd_list_node_base *__to = const_cast<_Fwd_list_node_base *>(__pos._M_node);  \
		_Node *__thing = this->_M_create_node(__a1, __a2, __a3, __a4, __a5, __a6,      \
											  __a7, __a8);                             \
		__thing->_M_next = __to->_M_next;                                              \
		__to->_M_next = __thing;                                                       \
		return __to->_M_next;                                                          \
	}
CXX14_FWD_INSERT_1(_A1)
CXX14_FWD_INSERT_2(_A1, _A2)
CXX14_FWD_INSERT_3(_A1, _A2, _A3)
CXX14_FWD_INSERT_4(_A1, _A2, _A3, _A4)
CXX14_FWD_INSERT_5(_A1, _A2, _A3, _A4, _A5)
CXX14_FWD_INSERT_6(_A1, _A2, _A3, _A4, _A5, _A6)
CXX14_FWD_INSERT_7(_A1, _A2, _A3, _A4, _A5, _A6, _A7)
CXX14_FWD_INSERT_8(_A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8)
#undef CXX14_FWD_INSERT_1
#undef CXX14_FWD_INSERT_2
#undef CXX14_FWD_INSERT_3
#undef CXX14_FWD_INSERT_4
#undef CXX14_FWD_INSERT_5
#undef CXX14_FWD_INSERT_6
#undef CXX14_FWD_INSERT_7
#undef CXX14_FWD_INSERT_8

	void
	_M_put_node(_Node *__p)
	{
		_Node_alloc_traits::deallocate(this->_M_get_Node_allocator(), __p, 1);
	}

	_Fwd_list_node_base *
	_M_erase_after(_Fwd_list_node_base *__pos)
	{
		_Node *__curr = static_cast<_Node *>(__pos->_M_next);
		__pos->_M_next = __curr->_M_next;
		_Tp_alloc_type __a(this->_M_get_Node_allocator());
		_Tp_alloc_traits::destroy(__a, __curr->_M_valptr());
		__curr->~_Node();
		this->_M_put_node(__curr);
		return __pos->_M_next;
	}

	_Fwd_list_node_base *
	_M_erase_after(_Fwd_list_node_base *__pos, _Fwd_list_node_base *__last)
	{
		_Node *__curr = static_cast<_Node *>(__pos->_M_next);
		while (__curr != __last)
		{
			_Node *__temp = __curr;
			__curr = static_cast<_Node *>(__curr->_M_next);
			_Tp_alloc_type __a(this->_M_get_Node_allocator());
			_Tp_alloc_traits::destroy(__a, __temp->_M_valptr());
			__temp->~_Node();
			this->_M_put_node(__temp);
		}
		__pos->_M_next = __last;
		return __last;
	}
};

/// 单链表容器（GCC: forward_list）。
template <typename _Tp, typename _Alloc = cxx14::detail::container::allocator<_Tp> >
class forward_list : private _Fwd_list_base<_Tp, _Alloc>
{
private:
	typedef _Fwd_list_base<_Tp, _Alloc> _Base;
	typedef _Fwd_list_node<_Tp> _Node;
	typedef _Fwd_list_node_base _Node_base;
	typedef typename _Base::_Tp_alloc_type _Tp_alloc_type;
	typedef typename _Base::_Node_alloc_type _Node_alloc_type;
	typedef typename _Base::_Node_alloc_traits _Node_alloc_traits;
	typedef cxx14::__detail::__fwd_list_alloc_traits<_Tp_alloc_type> _Tp_alloc_traits;

public:
	typedef _Tp value_type;
	typedef typename _Tp_alloc_traits::pointer pointer;
	typedef typename _Tp_alloc_traits::const_pointer const_pointer;
	typedef value_type &reference;
	typedef const value_type &const_reference;

	typedef _Fwd_list_iterator<_Tp> iterator;
	typedef _Fwd_list_const_iterator<_Tp> const_iterator;
	typedef size_t size_type;
	typedef ptrdiff_t difference_type;
	typedef _Alloc allocator_type;

	// [forward_list.cons] 构造族
	forward_list()
		: _Base() { }

	explicit
	forward_list(const _Alloc &__al)
		: _Base(_Node_alloc_type(__al)) { }

	forward_list(const forward_list &__list, const _Alloc &__al)
		: _Base(_Node_alloc_type(__al))
	{
		_M_range_initialize(__list.begin(), __list.end());
	}

	explicit
	forward_list(size_type __n, const _Alloc &__al = _Alloc())
		: _Base(_Node_alloc_type(__al))
	{
		_M_default_initialize(__n);
	}

	forward_list(size_type __n, const _Tp &__value,
				 const _Alloc &__al = _Alloc())
		: _Base(_Node_alloc_type(__al))
	{
		_M_fill_initialize(__n, __value);
	}

	template <typename _InputIterator>
	forward_list(_InputIterator __first, _InputIterator __last,
				 const _Alloc &__al = _Alloc())
		: _Base(_Node_alloc_type(__al))
	{
		_M_initialize_dispatch(__first, __last,
							   typename cxx14::__detail::__fwd_is_integer<_InputIterator>::__type());
	}

	forward_list(const forward_list &__list)
		: _Base(_Node_alloc_type(__list._M_get_Node_allocator()))
	{
		_M_range_initialize(__list.begin(), __list.end());
	}

	// C++98 扩展：tag 移动构造（窃取节点，O(1)，源为空）
	forward_list(const cxx14::tag<forward_list> &__list)
		: _Base(_Node_alloc_type(__list.get()._M_get_Node_allocator()))
	{
		this->_M_impl._M_head._M_next = __list.get()._M_impl._M_head._M_next;
		__list.get()._M_impl._M_head._M_next = 0;
	}

	~forward_list() { }

	// [forward_list.assign]
	forward_list &
	operator=(const forward_list &__list)
	{
		if (this != &__list)
			assign(__list.cbegin(), __list.cend());
		return *this;
	}

	// C++98 扩展：tag 移动赋值（O(1)，源为空）
	forward_list &
	operator=(const cxx14::tag<forward_list> &__list)
	{
		if (this != &__list.get())
		{
			clear();
			this->_M_impl._M_head._M_next = __list.get()._M_impl._M_head._M_next;
			__list.get()._M_impl._M_head._M_next = 0;
		}
		return *this;
	}

	template <typename _InputIterator>
	void
	assign(_InputIterator __first, _InputIterator __last)
	{
		_M_assign_dispatch(__first, __last,
						   typename cxx14::__detail::__fwd_is_integer<_InputIterator>::__type());
	}

	void
	assign(size_type __n, const _Tp &__val)
	{
		_M_assign_n_true(__n, __val);
	}

	allocator_type
	get_allocator() const
	{
		return allocator_type(this->_M_get_Node_allocator());
	}

	// [forward_list.iterators]
	iterator
	before_begin()
	{
		return iterator(&this->_M_impl._M_head);
	}

	const_iterator
	before_begin() const
	{
		return const_iterator(&this->_M_impl._M_head);
	}

	const_iterator
	cbefore_begin() const
	{
		return const_iterator(&this->_M_impl._M_head);
	}

	iterator
	begin()
	{
		return iterator(this->_M_impl._M_head._M_next);
	}

	const_iterator
	begin() const
	{
		return const_iterator(this->_M_impl._M_head._M_next);
	}

	iterator
	end()
	{
		return iterator(0);
	}

	const_iterator
	end() const
	{
		return const_iterator(0);
	}

	const_iterator
	cbegin() const
	{
		return const_iterator(this->_M_impl._M_head._M_next);
	}

	const_iterator
	cend() const
	{
		return const_iterator(0);
	}

	// [forward_list.capacity]
	bool
	empty() const
	{
		return this->_M_impl._M_head._M_next == 0;
	}

	size_type
	max_size() const
	{
		return _Node_alloc_traits::max_size(this->_M_get_Node_allocator());
	}

	// [forward_list.access]
	reference
	front()
	{
		_Node *__front = static_cast<_Node *>(this->_M_impl._M_head._M_next);
		return *__front->_M_valptr();
	}

	const_reference
	front() const
	{
		_Node *__front = static_cast<_Node *>(this->_M_impl._M_head._M_next);
		return *__front->_M_valptr();
	}

	// [forward_list.modifiers]
	// C++98 扩展：定长 emplace_front（0~8 元）
#define CXX14_FWD_EMPLACE_FRONT_0()                                                    \
	void emplace_front()                                                               \
	{                                                                                  \
		this->_M_insert_after(cbefore_begin());                                        \
	}
#define CXX14_FWD_EMPLACE_FRONT_1(_A1)                                                 \
	template <typename _A1>                                                            \
	void emplace_front(const _A1 &__a1)                                                \
	{                                                                                  \
		this->_M_insert_after(cbefore_begin(), __a1);                                  \
	}
#define CXX14_FWD_EMPLACE_FRONT_2(_A1, _A2)                                            \
	template <typename _A1, typename _A2>                                              \
	void emplace_front(const _A1 &__a1, const _A2 &__a2)                               \
	{                                                                                  \
		this->_M_insert_after(cbefore_begin(), __a1, __a2);                            \
	}
#define CXX14_FWD_EMPLACE_FRONT_3(_A1, _A2, _A3)                                       \
	template <typename _A1, typename _A2, typename _A3>                                \
	void emplace_front(const _A1 &__a1, const _A2 &__a2, const _A3 &__a3)              \
	{                                                                                  \
		this->_M_insert_after(cbefore_begin(), __a1, __a2, __a3);                      \
	}
#define CXX14_FWD_EMPLACE_FRONT_4(_A1, _A2, _A3, _A4)                                  \
	template <typename _A1, typename _A2, typename _A3, typename _A4>                  \
	void emplace_front(const _A1 &__a1, const _A2 &__a2, const _A3 &__a3,              \
					   const _A4 &__a4)                                                 \
	{                                                                                  \
		this->_M_insert_after(cbefore_begin(), __a1, __a2, __a3, __a4);                \
	}
#define CXX14_FWD_EMPLACE_FRONT_5(_A1, _A2, _A3, _A4, _A5)                             \
	template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>    \
	void emplace_front(const _A1 &__a1, const _A2 &__a2, const _A3 &__a3,              \
					   const _A4 &__a4, const _A5 &__a5)                                \
	{                                                                                  \
		this->_M_insert_after(cbefore_begin(), __a1, __a2, __a3, __a4, __a5);          \
	}
#define CXX14_FWD_EMPLACE_FRONT_6(_A1, _A2, _A3, _A4, _A5, _A6)                        \
	template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5,    \
			  typename _A6>                                                            \
	void emplace_front(const _A1 &__a1, const _A2 &__a2, const _A3 &__a3,              \
					   const _A4 &__a4, const _A5 &__a5, const _A6 &__a6)               \
	{                                                                                  \
		this->_M_insert_after(cbefore_begin(), __a1, __a2, __a3, __a4, __a5, __a6);   \
	}
#define CXX14_FWD_EMPLACE_FRONT_7(_A1, _A2, _A3, _A4, _A5, _A6, _A7)                   \
	template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5,    \
			  typename _A6, typename _A7>                                              \
	void emplace_front(const _A1 &__a1, const _A2 &__a2, const _A3 &__a3,              \
					   const _A4 &__a4, const _A5 &__a5, const _A6 &__a6,               \
					   const _A7 &__a7)                                                 \
	{                                                                                  \
		this->_M_insert_after(cbefore_begin(), __a1, __a2, __a3, __a4, __a5, __a6,     \
							  __a7);                                                   \
	}
#define CXX14_FWD_EMPLACE_FRONT_8(_A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8)              \
	template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5,    \
			  typename _A6, typename _A7, typename _A8>                                \
	void emplace_front(const _A1 &__a1, const _A2 &__a2, const _A3 &__a3,              \
					   const _A4 &__a4, const _A5 &__a5, const _A6 &__a6,               \
					   const _A7 &__a7, const _A8 &__a8)                                \
	{                                                                                  \
		this->_M_insert_after(cbefore_begin(), __a1, __a2, __a3, __a4, __a5, __a6,     \
							  __a7, __a8);                                             \
	}
CXX14_FWD_EMPLACE_FRONT_0()
CXX14_FWD_EMPLACE_FRONT_1(_A1)
CXX14_FWD_EMPLACE_FRONT_2(_A1, _A2)
CXX14_FWD_EMPLACE_FRONT_3(_A1, _A2, _A3)
CXX14_FWD_EMPLACE_FRONT_4(_A1, _A2, _A3, _A4)
CXX14_FWD_EMPLACE_FRONT_5(_A1, _A2, _A3, _A4, _A5)
CXX14_FWD_EMPLACE_FRONT_6(_A1, _A2, _A3, _A4, _A5, _A6)
CXX14_FWD_EMPLACE_FRONT_7(_A1, _A2, _A3, _A4, _A5, _A6, _A7)
CXX14_FWD_EMPLACE_FRONT_8(_A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8)
#undef CXX14_FWD_EMPLACE_FRONT_0
#undef CXX14_FWD_EMPLACE_FRONT_1
#undef CXX14_FWD_EMPLACE_FRONT_2
#undef CXX14_FWD_EMPLACE_FRONT_3
#undef CXX14_FWD_EMPLACE_FRONT_4
#undef CXX14_FWD_EMPLACE_FRONT_5
#undef CXX14_FWD_EMPLACE_FRONT_6
#undef CXX14_FWD_EMPLACE_FRONT_7
#undef CXX14_FWD_EMPLACE_FRONT_8

	void
	push_front(const _Tp &__val)
	{
		this->_M_insert_after(cbefore_begin(), __val);
	}

	// C++98 扩展：tag 版 push_front（移动构造元素）
	void
	push_front(const cxx14::tag<_Tp> &__val)
	{
		this->_M_insert_after(cbefore_begin(), __val);
	}

	void
	pop_front()
	{
		this->_M_erase_after(&this->_M_impl._M_head);
	}

	// C++98 扩展：定长 emplace_after（0~8 元）
#define CXX14_FWD_EMPLACE_AFTER_0()                                                    \
	iterator emplace_after(const_iterator __pos)                                       \
	{                                                                                  \
		return iterator(this->_M_insert_after(__pos));                                 \
	}
#define CXX14_FWD_EMPLACE_AFTER_1(_A1)                                                 \
	template <typename _A1>                                                            \
	iterator emplace_after(const_iterator __pos, const _A1 &__a1)                      \
	{                                                                                  \
		return iterator(this->_M_insert_after(__pos, __a1));                           \
	}
#define CXX14_FWD_EMPLACE_AFTER_2(_A1, _A2)                                            \
	template <typename _A1, typename _A2>                                              \
	iterator emplace_after(const_iterator __pos, const _A1 &__a1, const _A2 &__a2)     \
	{                                                                                  \
		return iterator(this->_M_insert_after(__pos, __a1, __a2));                     \
	}
#define CXX14_FWD_EMPLACE_AFTER_3(_A1, _A2, _A3)                                       \
	template <typename _A1, typename _A2, typename _A3>                                \
	iterator emplace_after(const_iterator __pos, const _A1 &__a1, const _A2 &__a2,     \
						   const _A3 &__a3)                                             \
	{                                                                                  \
		return iterator(this->_M_insert_after(__pos, __a1, __a2, __a3));               \
	}
#define CXX14_FWD_EMPLACE_AFTER_4(_A1, _A2, _A3, _A4)                                  \
	template <typename _A1, typename _A2, typename _A3, typename _A4>                  \
	iterator emplace_after(const_iterator __pos, const _A1 &__a1, const _A2 &__a2,     \
						   const _A3 &__a3, const _A4 &__a4)                            \
	{                                                                                  \
		return iterator(this->_M_insert_after(__pos, __a1, __a2, __a3, __a4));         \
	}
#define CXX14_FWD_EMPLACE_AFTER_5(_A1, _A2, _A3, _A4, _A5)                             \
	template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>    \
	iterator emplace_after(const_iterator __pos, const _A1 &__a1, const _A2 &__a2,     \
						   const _A3 &__a3, const _A4 &__a4, const _A5 &__a5)           \
	{                                                                                  \
		return iterator(this->_M_insert_after(__pos, __a1, __a2, __a3, __a4, __a5));   \
	}
#define CXX14_FWD_EMPLACE_AFTER_6(_A1, _A2, _A3, _A4, _A5, _A6)                        \
	template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5,    \
			  typename _A6>                                                            \
	iterator emplace_after(const_iterator __pos, const _A1 &__a1, const _A2 &__a2,     \
						   const _A3 &__a3, const _A4 &__a4, const _A5 &__a5,           \
						   const _A6 &__a6)                                             \
	{                                                                                  \
		return iterator(this->_M_insert_after(__pos, __a1, __a2, __a3, __a4, __a5,     \
											  __a6));                                          \
	}
#define CXX14_FWD_EMPLACE_AFTER_7(_A1, _A2, _A3, _A4, _A5, _A6, _A7)                   \
	template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5,    \
			  typename _A6, typename _A7>                                              \
	iterator emplace_after(const_iterator __pos, const _A1 &__a1, const _A2 &__a2,     \
						   const _A3 &__a3, const _A4 &__a4, const _A5 &__a5,           \
						   const _A6 &__a6, const _A7 &__a7)                             \
	{                                                                                  \
		return iterator(this->_M_insert_after(__pos, __a1, __a2, __a3, __a4, __a5,     \
											  __a6, __a7));                                    \
	}
#define CXX14_FWD_EMPLACE_AFTER_8(_A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8)              \
	template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5,    \
			  typename _A6, typename _A7, typename _A8>                                \
	iterator emplace_after(const_iterator __pos, const _A1 &__a1, const _A2 &__a2,     \
						   const _A3 &__a3, const _A4 &__a4, const _A5 &__a5,           \
						   const _A6 &__a6, const _A7 &__a7, const _A8 &__a8)           \
	{                                                                                  \
		return iterator(this->_M_insert_after(__pos, __a1, __a2, __a3, __a4, __a5,     \
											  __a6, __a7, __a8));                               \
	}
CXX14_FWD_EMPLACE_AFTER_0()
CXX14_FWD_EMPLACE_AFTER_1(_A1)
CXX14_FWD_EMPLACE_AFTER_2(_A1, _A2)
CXX14_FWD_EMPLACE_AFTER_3(_A1, _A2, _A3)
CXX14_FWD_EMPLACE_AFTER_4(_A1, _A2, _A3, _A4)
CXX14_FWD_EMPLACE_AFTER_5(_A1, _A2, _A3, _A4, _A5)
CXX14_FWD_EMPLACE_AFTER_6(_A1, _A2, _A3, _A4, _A5, _A6)
CXX14_FWD_EMPLACE_AFTER_7(_A1, _A2, _A3, _A4, _A5, _A6, _A7)
CXX14_FWD_EMPLACE_AFTER_8(_A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8)
#undef CXX14_FWD_EMPLACE_AFTER_0
#undef CXX14_FWD_EMPLACE_AFTER_1
#undef CXX14_FWD_EMPLACE_AFTER_2
#undef CXX14_FWD_EMPLACE_AFTER_3
#undef CXX14_FWD_EMPLACE_AFTER_4
#undef CXX14_FWD_EMPLACE_AFTER_5
#undef CXX14_FWD_EMPLACE_AFTER_6
#undef CXX14_FWD_EMPLACE_AFTER_7
#undef CXX14_FWD_EMPLACE_AFTER_8

	iterator
	insert_after(const_iterator __pos, const _Tp &__val)
	{
		return iterator(this->_M_insert_after(__pos, __val));
	}

	// C++98 扩展：tag 版 insert_after（移动构造元素）
	iterator
	insert_after(const_iterator __pos, const cxx14::tag<_Tp> &__val)
	{
		return iterator(this->_M_insert_after(__pos, __val));
	}

	iterator
	insert_after(const_iterator __pos, size_type __n, const _Tp &__val)
	{
		if (__n)
		{
			forward_list __tmp(__n, __val, get_allocator());
			return _M_splice_after(__pos, __tmp.before_begin(), __tmp.end());
		}
		else
			return iterator(const_cast<_Node_base *>(__pos._M_node));
	}

	template <typename _InputIterator>
	iterator
	insert_after(const_iterator __pos, _InputIterator __first, _InputIterator __last)
	{
		return _M_insert_after_dispatch(
			__pos, __first, __last,
			typename cxx14::__detail::__fwd_is_integer<_InputIterator>::__type());
	}

	iterator
	erase_after(const_iterator __pos)
	{
		return iterator(this->_M_erase_after(const_cast<_Node_base *>(__pos._M_node)));
	}

	iterator
	erase_after(const_iterator __pos, const_iterator __last)
	{
		return iterator(this->_M_erase_after(
			const_cast<_Node_base *>(__pos._M_node),
			const_cast<_Node_base *>(__last._M_node)));
	}

	void
	swap(forward_list &__list)
	{
		_Node_base *__tmp = this->_M_impl._M_head._M_next;
		this->_M_impl._M_head._M_next = __list._M_impl._M_head._M_next;
		__list._M_impl._M_head._M_next = __tmp;
	}

	void
	resize(size_type __sz);

	void
	resize(size_type __sz, const value_type &__val);

	void
	clear()
	{
		this->_M_erase_after(&this->_M_impl._M_head, 0);
	}

	// [forward_list.ops] splice_after（整表 / 单元素 / 区间；含自拼接边界检查）
	void
	splice_after(const_iterator __pos, forward_list &__list)
	{
		if (!__list.empty())
			_M_splice_after(__pos, __list.before_begin(), __list.end());
	}

	void
	splice_after(const_iterator __pos, forward_list &, const_iterator __i)
	{
		const_iterator __j = __i;
		++__j;

		// i 是末元素（没有后继）时无可搬元素 → no-op（std 前置条件要求
		// ++i 可解引用；这里对越界输入做防御，避免把目标表清空）。
		if (__j._M_node == 0)
			return;

		if (__pos == __i || __pos == __j)
			return;

		_Node_base *__tmp = const_cast<_Node_base *>(__pos._M_node);
		__tmp->_M_transfer_after(const_cast<_Node_base *>(__i._M_node),
								 const_cast<_Node_base *>(__j._M_node));
	}

	void
	splice_after(const_iterator __pos, forward_list &,
				 const_iterator __before, const_iterator __last)
	{
		_M_splice_after(__pos, __before, __last);
	}

	// C++98 扩展：tag 版 splice_after（语义与 std::move 版本一致：仅重连节点）
	void splice_after(const_iterator __pos, const cxx14::tag<forward_list> &__list)
	{
		splice_after(__pos, __list.get());
	}

	void splice_after(const_iterator __pos, const cxx14::tag<forward_list> &__list,
					  const_iterator __i)
	{
		splice_after(__pos, __list.get(), __i);
	}

	void splice_after(const_iterator __pos, const cxx14::tag<forward_list> &__list,
					  const_iterator __before, const_iterator __last)
	{
		splice_after(__pos, __list.get(), __before, __last);
	}

	void
	remove(const _Tp &__val);

	template <typename _Pred>
	void
	remove_if(_Pred __pred);

	void
	unique()
	{
		unique(cxx14::detail::container::equal_to<_Tp>());
	}

	template <typename _BinPred>
	void
	unique(_BinPred __binary_pred);

	void
	merge(forward_list &__list)
	{
		merge(__list, cxx14::detail::container::less<_Tp>());
	}

	// C++98 扩展：tag 版 merge（仅重连节点）
	void merge(const cxx14::tag<forward_list> &__list)
	{
		merge(__list.get());
	}

	template <typename _Comp>
	void
	merge(forward_list &__list, _Comp __comp);

	template <typename _Comp>
	void merge(const cxx14::tag<forward_list> &__list, _Comp __comp)
	{
		merge(__list.get(), __comp);
	}

	void
	sort()
	{
		sort(cxx14::detail::container::less<_Tp>());
	}

	template <typename _Comp>
	void
	sort(_Comp __comp);

	void
	reverse()
	{
		this->_M_impl._M_head._M_reverse_after();
	}

private:
	template <typename _InputIterator>
	void
	_M_range_initialize(_InputIterator __first, _InputIterator __last);

	void
	_M_fill_initialize(size_type __n, const value_type &__value);

	void
	_M_default_initialize(size_type __n);

	void
	_M_initialize_dispatch(size_type __n, const value_type &__value,
						   cxx14::true_type)
	{
		_M_fill_initialize(__n, __value);
	}

	template <typename _InputIterator>
	void
	_M_initialize_dispatch(_InputIterator __first, _InputIterator __last,
						   cxx14::false_type)
	{
		_M_range_initialize(__first, __last);
	}

	void
	_M_assign_dispatch(size_type __n, const value_type &__val, cxx14::true_type)
	{
		_M_assign_n_true(__n, __val);
	}

	template <typename _InputIterator>
	void
	_M_assign_dispatch(_InputIterator __first, _InputIterator __last,
					   cxx14::false_type)
	{
		// 与 GCC _M_assign(true_type) 相同：先逐元素赋值，多余/不足再插入删除。
		iterator __prev = before_begin();
		iterator __curr = begin();
		iterator __end = end();
		while (__curr != __end && __first != __last)
		{
			*__curr = *__first;
			++__prev;
			++__curr;
			++__first;
		}
		if (__first != __last)
			insert_after(__prev, __first, __last);
		else if (__curr != __end)
			erase_after(__prev, __end);
	}

	void
	_M_assign_n_true(size_type __n, const _Tp &__val)
	{
		iterator __prev = before_begin();
		iterator __curr = begin();
		iterator __end = end();
		while (__curr != __end && __n > 0)
		{
			*__curr = __val;
			++__prev;
			++__curr;
			--__n;
		}
		if (__n > 0)
			insert_after(__prev, __n, __val);
		else if (__curr != __end)
			erase_after(__prev, __end);
	}

	template <typename _InputIterator>
	iterator
	_M_insert_after_dispatch(const_iterator __pos, _InputIterator __first,
							 _InputIterator __last, cxx14::false_type)
	{
		forward_list __tmp(__first, __last, get_allocator());
		if (!__tmp.empty())
			return _M_splice_after(__pos, __tmp.before_begin(), __tmp.end());
		else
			return iterator(const_cast<_Node_base *>(__pos._M_node));
	}

	iterator
	_M_insert_after_dispatch(const_iterator __pos, size_type __n,
							 const value_type &__val, cxx14::true_type)
	{
		return insert_after(__pos, __n, __val);
	}

	iterator
	_M_splice_after(const_iterator __pos, const_iterator __before,
					const_iterator __last);

	void
	_M_default_insert_after(const_iterator __pos, size_type __n);
};

// ---- 类外定义（GCC: forward_list.tcc） ----

template <typename _Tp, typename _Alloc>
template <typename _InputIterator>
void
forward_list<_Tp, _Alloc>::_M_range_initialize(_InputIterator __first,
											   _InputIterator __last)
{
	_Node_base *__to = &this->_M_impl._M_head;
	for (; __first != __last; ++__first)
	{
		__to->_M_next = this->_M_create_node(*__first);
		__to = __to->_M_next;
	}
}

template <typename _Tp, typename _Alloc>
void
forward_list<_Tp, _Alloc>::_M_fill_initialize(size_type __n,
											  const value_type &__value)
{
	_Node_base *__to = &this->_M_impl._M_head;
	for (; __n; --__n)
	{
		__to->_M_next = this->_M_create_node(__value);
		__to = __to->_M_next;
	}
}

template <typename _Tp, typename _Alloc>
void
forward_list<_Tp, _Alloc>::_M_default_initialize(size_type __n)
{
	_Node_base *__to = &this->_M_impl._M_head;
	for (; __n; --__n)
	{
		__to->_M_next = this->_M_create_node();
		__to = __to->_M_next;
	}
}

template <typename _Tp, typename _Alloc>
void
forward_list<_Tp, _Alloc>::_M_default_insert_after(const_iterator __pos,
												   size_type __n)
{
	const_iterator __saved_pos = __pos;
	__try
	{
		for (; __n; --__n)
			__pos = emplace_after(__pos);
	}
	__catch(...)
	{
		erase_after(__saved_pos, ++__pos);
		__throw_exception_again;
	}
}

template <typename _Tp, typename _Alloc>
void
forward_list<_Tp, _Alloc>::resize(size_type __sz)
{
	iterator __k = before_begin();

	size_type __len = 0;
	while (__k._M_next() != end() && __len < __sz)
	{
		++__k;
		++__len;
	}
	if (__len == __sz)
		erase_after(__k, end());
	else
		_M_default_insert_after(__k, __sz - __len);
}

template <typename _Tp, typename _Alloc>
void
forward_list<_Tp, _Alloc>::resize(size_type __sz, const value_type &__val)
{
	iterator __k = before_begin();

	size_type __len = 0;
	while (__k._M_next() != end() && __len < __sz)
	{
		++__k;
		++__len;
	}
	if (__len == __sz)
		erase_after(__k, end());
	else
		insert_after(__k, __sz - __len, __val);
}

template <typename _Tp, typename _Alloc>
typename forward_list<_Tp, _Alloc>::iterator
forward_list<_Tp, _Alloc>::_M_splice_after(const_iterator __pos,
										   const_iterator __before,
										   const_iterator __last)
{
	_Node_base *__tmp = const_cast<_Node_base *>(__pos._M_node);
	_Node_base *__b = const_cast<_Node_base *>(__before._M_node);
	_Node_base *__end = __b;

	while (__end && __end->_M_next != __last._M_node)
		__end = __end->_M_next;

	if (__b != __end)
		return iterator(__tmp->_M_transfer_after(__b, __end));
	else
		return iterator(__tmp);
}

template <typename _Tp, typename _Alloc>
void
forward_list<_Tp, _Alloc>::remove(const _Tp &__val)
{
	_Node_base *__curr = &this->_M_impl._M_head;
	_Node_base *__extra = 0;

	while (_Node *__tmp = static_cast<_Node *>(__curr->_M_next))
	{
		if (*__tmp->_M_valptr() == __val)
		{
			if (__tmp->_M_valptr() != cxx14::addressof(__val))
			{
				this->_M_erase_after(__curr);
				continue;
			}
			else
				__extra = __curr;
		}
		__curr = __curr->_M_next;
	}

	if (__extra)
		this->_M_erase_after(__extra);
}

template <typename _Tp, typename _Alloc>
template <typename _Pred>
void
forward_list<_Tp, _Alloc>::remove_if(_Pred __pred)
{
	_Node_base *__curr = &this->_M_impl._M_head;
	while (_Node *__tmp = static_cast<_Node *>(__curr->_M_next))
	{
		if (__pred(*__tmp->_M_valptr()))
			this->_M_erase_after(__curr);
		else
			__curr = __curr->_M_next;
	}
}

template <typename _Tp, typename _Alloc>
template <typename _BinPred>
void
forward_list<_Tp, _Alloc>::unique(_BinPred __binary_pred)
{
	iterator __first = begin();
	iterator __last = end();
	if (__first == __last)
		return;
	iterator __next = __first;
	while (++__next != __last)
	{
		if (__binary_pred(*__first, *__next))
			erase_after(__first);
		else
			__first = __next;
		__next = __first;
	}
}

template <typename _Tp, typename _Alloc>
template <typename _Comp>
void
forward_list<_Tp, _Alloc>::merge(forward_list &__list, _Comp __comp)
{
	_Node_base *__node = &this->_M_impl._M_head;
	while (__node->_M_next && __list._M_impl._M_head._M_next)
	{
		if (__comp(*static_cast<_Node *>(__list._M_impl._M_head._M_next)->_M_valptr(),
				   *static_cast<_Node *>(__node->_M_next)->_M_valptr()))
			__node->_M_transfer_after(&__list._M_impl._M_head,
									  __list._M_impl._M_head._M_next);
		__node = __node->_M_next;
	}
	if (__list._M_impl._M_head._M_next)
	{
		__node->_M_next = __list._M_impl._M_head._M_next;
		__list._M_impl._M_head._M_next = 0;
	}
}

template <typename _Tp, typename _Alloc>
template <typename _Comp>
void
forward_list<_Tp, _Alloc>::sort(_Comp __comp)
{
	_Node *__list = static_cast<_Node *>(this->_M_impl._M_head._M_next);
	if (!__list)
		return;

	unsigned long __insize = 1;

	while (1)
	{
		_Node *__p = __list;
		__list = 0;
		_Node *__tail = 0;
		unsigned long __nmerges = 0;

		while (__p)
		{
			++__nmerges;
			_Node *__q = __p;
			unsigned long __psize = 0;
			for (unsigned long __i = 0; __i < __insize; ++__i)
			{
				++__psize;
				__q = static_cast<_Node *>(__q->_M_next);
				if (!__q)
					break;
			}

			unsigned long __qsize = __insize;

			while (__psize > 0 || (__qsize > 0 && __q))
			{
				_Node *__e;
				if (__psize == 0)
				{
					__e = __q;
					__q = static_cast<_Node *>(__q->_M_next);
					--__qsize;
				}
				else if (__qsize == 0 || !__q)
				{
					__e = __p;
					__p = static_cast<_Node *>(__p->_M_next);
					--__psize;
				}
				else if (__comp(*__p->_M_valptr(), *__q->_M_valptr()))
				{
					__e = __p;
					__p = static_cast<_Node *>(__p->_M_next);
					--__psize;
				}
				else
				{
					__e = __q;
					__q = static_cast<_Node *>(__q->_M_next);
					--__qsize;
				}

				if (__tail)
					__tail->_M_next = __e;
				else
					__list = __e;
				__tail = __e;
			}

			__p = __q;
		}
		__tail->_M_next = 0;

		if (__nmerges <= 1)
		{
			this->_M_impl._M_head._M_next = __list;
			return;
		}

		__insize *= 2;
	}
}

template <typename _Tp, typename _Alloc>
bool
operator==(const forward_list<_Tp, _Alloc> &__lx,
		   const forward_list<_Tp, _Alloc> &__ly)
{
	typename forward_list<_Tp, _Alloc>::const_iterator __ix = __lx.cbegin();
	typename forward_list<_Tp, _Alloc>::const_iterator __iy = __ly.cbegin();
	while (__ix != __lx.cend() && __iy != __ly.cend())
	{
		if (*__ix != *__iy)
			return false;
		++__ix;
		++__iy;
	}
	if (__ix == __lx.cend() && __iy == __ly.cend())
		return true;
	else
		return false;
}

template <typename _Tp, typename _Alloc>
inline bool
operator<(const forward_list<_Tp, _Alloc> &__lx,
		  const forward_list<_Tp, _Alloc> &__ly)
{
	return cxx14::lexicographical_compare(__lx.cbegin(), __lx.cend(),
										  __ly.cbegin(), __ly.cend());
}

template <typename _Tp, typename _Alloc>
inline bool
operator!=(const forward_list<_Tp, _Alloc> &__lx,
		   const forward_list<_Tp, _Alloc> &__ly)
{
	return !(__lx == __ly);
}

template <typename _Tp, typename _Alloc>
inline bool
operator>(const forward_list<_Tp, _Alloc> &__lx,
		  const forward_list<_Tp, _Alloc> &__ly)
{
	return (__ly < __lx);
}

template <typename _Tp, typename _Alloc>
inline bool
operator>=(const forward_list<_Tp, _Alloc> &__lx,
		   const forward_list<_Tp, _Alloc> &__ly)
{
	return !(__lx < __ly);
}

template <typename _Tp, typename _Alloc>
inline bool
operator<=(const forward_list<_Tp, _Alloc> &__lx,
		   const forward_list<_Tp, _Alloc> &__ly)
{
	return !(__ly < __lx);
}

template <typename _Tp, typename _Alloc>
inline void
swap(forward_list<_Tp, _Alloc> &__lx,
	 forward_list<_Tp, _Alloc> &__ly)
{
	__lx.swap(__ly);
}

} // namespace cxx14

#endif // _CXX14_CONTAINER_FORWARD_LIST_HPP
