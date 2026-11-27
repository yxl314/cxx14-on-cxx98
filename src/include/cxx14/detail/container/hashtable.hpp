#ifndef _CXX14_DETAIL_CONTAINER_HASHTABLE_HPP
#define _CXX14_DETAIL_CONTAINER_HASHTABLE_HPP 1

// ===========================================================================
// cxx14/detail/container/hashtable.hpp —— 哈希表底层（unordered_* 前置）
//
// 来源：GCC 6.4 libstdc++ bits/hashtable.h（third_party 只读参考）。
// GCC 6.4 该文件只有 C++11/14 实现（无 C++98 分支）。本文件按 C++14 分支
// **逐段对照改造**：保留 `_Hashtable` / `_Hash_node` / `_Prime_rehash_policy` /
// `_Hashtable_traits` / `_Node_iterator` / `_Local_iterator` 等类名、成员名、
// 注释与 bucket/全局链控制流；C++11 设施按本库等价能力替换：
//   - 右值引用/完美转发 → 拷贝语义 + `cxx14::tag<T>`/`cxx14::rvalue<T>` 入口；
//   - 变参 emplace(_Args&&...) → 0~8 元定长重载（variadic::construct）；
//   - `constexpr/noexcept/using 别名/auto/decltype/=default/=delete` → C++98；
//   - `allocator_traits` → 支撑层 `allocator_traits`；`std::` 基础设施 →
//     `cxx14` 支撑层或头内等价物；
//   - C++17 node handle/merge/take/insert_return_type、C++20 contains 不实现。
//
// 关键 GCC 语义：`_M_buckets[b]` 不是 bucket 首节点，而是**该 bucket 首节点
// 的前驱节点**（可能是 `&_M_before_begin`）；`_M_insert_bucket_begin` /
// `_M_remove_bucket_begin` / `_M_get_previous_node` / `_M_erase(bucket,prev,n)`
// 与 GCC 6.4 C++14 分支逐行对应，保证 erase 后 bucket 头/相邻 bucket 前驱正确
// 更新（task-30 bug1 回归点）。
// ===========================================================================

#include <cstddef>
#include <new>

#include <cxx14/type_traits/type_traits.hpp>
#include <cxx14/variadic/variadic.hpp>
#include <cxx14/detail/container/allocator.hpp>
#include <cxx14/detail/container/memory.hpp>
#include <cxx14/detail/container/iterator.hpp>
#include <cxx14/detail/container/pair.hpp>
#include <cxx14/detail/container/functional.hpp>
#include <cxx14/detail/container/functional_hash.hpp>
#include <cxx14/detail/container/hashtable_policy.hpp>

namespace cxx14
{
namespace detail
{
namespace container
{

// ---------------------------------------------------------------------------
// 局部迭代器：GCC 6.4 C++14 的 _Local_iterator_base 用 bucket_count（奇偶位）
// 编码停止条件；本库 C++98 简化为「cur + stop 哨兵」，语义等价（operator++
// 到哨兵即 end）。GCC: _Local_iterator/_Local_const_iterator。
// ---------------------------------------------------------------------------
template <typename _Value, bool __constant, bool __cache>
struct _Local_iterator : public _Node_iterator_base<_Value, __cache>
{
  private:
	typedef _Node_iterator_base<_Value, __cache> __base_type;

  public:
	typedef _Value value_type;
	typedef ptrdiff_t difference_type;
	typedef forward_iterator_tag iterator_category;
	typedef typename cxx14::conditional<__constant, const _Value *,
									   _Value *>::type pointer;
	typedef typename cxx14::conditional<__constant, const _Value &,
									   _Value &>::type reference;
	typedef _Local_iterator<_Value, __constant, __cache> _Self;

	_Hash_node_base *_M_stop;

	_Local_iterator() throw() : __base_type(0), _M_stop(0) {}
	_Local_iterator(typename __base_type::__node_type *__p,
					_Hash_node_base *__stop)
		: __base_type(__p), _M_stop(__stop)
	{
	}

	reference
	operator*() const throw()
	{
		return this->_M_cur->_M_v();
	}

	pointer
	operator->() const throw()
	{
		return this->_M_cur->_M_valptr();
	}

	_Self &
	operator++() throw()
	{
		this->_M_cur = this->_M_cur->_M_next();
		if (static_cast<_Hash_node_base *>(this->_M_cur) == _M_stop)
			this->_M_cur = 0;
		return *this;
	}

	_Self
	operator++(int) throw()
	{
		_Self __tmp(*this);
		++(*this);
		return __tmp;
	}
};

template <typename _Value, bool __constant, bool __cache>
inline bool
operator==(const _Local_iterator<_Value, __constant, __cache> &__x,
		   const _Local_iterator<_Value, __constant, __cache> &__y) throw()
{
	return __x._M_cur == __y._M_cur;
}

template <typename _Value, bool __constant, bool __cache>
inline bool
operator!=(const _Local_iterator<_Value, __constant, __cache> &__x,
		   const _Local_iterator<_Value, __constant, __cache> &__y) throw()
{
	return __x._M_cur != __y._M_cur;
}

// ---------------------------------------------------------------------------
// _Hashtable（GCC 6.4 C++14 bits/hashtable.h 的 C++98 等价改造）
// ---------------------------------------------------------------------------
template <typename _Key, typename _Value, typename _Alloc,
		  typename _ExtractKey, typename _Equal, typename _Hash,
		  typename _RehashPolicy, typename _Traits>
class _Hashtable
	: private _Hash_code_base<_Key, _Value, _ExtractKey, _Hash, _Equal,
							  _Hash, _Traits>
{
  private:
	typedef _Hash_code_base<_Key, _Value, _ExtractKey, _Hash, _Equal, _Hash,
							_Traits>
		_Hash_code_base_type;
	typedef _Hash_node<_Value, _Traits::__cache_hash_code> _Node;
	typedef _Hash_node_base _Node_base;
	typedef typename __alloc_rebind<_Alloc, _Node>::type _Node_allocator;
	typedef __alloc_traits<_Node_allocator> _Alloc_traits;
	typedef typename __alloc_rebind<_Alloc, _Node_base *>::type
		_Bucket_allocator;
	typedef __alloc_traits<_Bucket_allocator> _Bucket_traits;

  public:
	typedef _Key key_type;
	typedef _Value value_type;
	typedef _Alloc allocator_type;
	typedef _ExtractKey key_extract;
	typedef _Equal key_equal;
	typedef _Hash hasher;
	typedef _RehashPolicy rehash_policy_type;
	typedef _Traits traits_type;
	typedef value_type *pointer;
	typedef const value_type *const_pointer;
	typedef value_type &reference;
	typedef const value_type &const_reference;
	typedef std::size_t size_type;
	typedef std::ptrdiff_t difference_type;
	typedef _Node_iterator<value_type, _Traits::__constant_iterators,
						   _Traits::__cache_hash_code>
		iterator;
	typedef _Node_const_iterator<value_type, _Traits::__constant_iterators,
								 _Traits::__cache_hash_code>
		const_iterator;
	typedef _Local_iterator<value_type, _Traits::__constant_iterators,
							_Traits::__cache_hash_code>
		local_iterator;
	typedef _Local_iterator<value_type, true, _Traits::__cache_hash_code>
		const_local_iterator;

  private:
	struct _Cache_tag
	{
	};
	struct _No_cache_tag
	{
	};
	typedef typename cxx14::conditional<_Traits::__cache_hash_code, _Cache_tag,
									   _No_cache_tag>::type _Bucket_tag;

	// 数据成员顺序与 GCC 6.4 C++14 一致（_M_rehash_policy 在 _M_bucket_count
	// 之前，避免构造函数用未初始化 policy 计算桶数——task-30 bug5 回归点）。
	_Node_allocator _M_node_allocator;
	_Node_base **_M_buckets;
	_Node_base _M_before_begin;
	_RehashPolicy _M_rehash_policy;
	size_type _M_bucket_count;
	size_type _M_element_count;

	// ---- bucket index（GCC: _Hash_code_base::_M_bucket_index） ------------
	size_type
	_M_bucket_index_impl(_Cache_tag, const _Node *__n, size_type __bkt) const
	{
		return __n->_M_hash_code % __bkt;
	}

	size_type
	_M_bucket_index_impl(_No_cache_tag, const _Node *__n, size_type __bkt) const
	{
		return this->_M_hash_code(_ExtractKey()(__n->_M_v())) % __bkt;
	}

	size_type
	_M_bucket_index(const _Node *__n, size_type __bkt) const
	{
		return _M_bucket_index_impl(_Bucket_tag(), __n, __bkt);
	}

	size_type
	_M_bucket_index(const key_type &__k, size_type __bkt) const
	{
		return this->_M_hash_code(__k) % __bkt;
	}

	bool
	_M_hash_matches_impl(_Cache_tag, const _Node *__n, size_type __code) const
	{
		return __n->_M_hash_code == __code;
	}

	bool
	_M_hash_matches_impl(_No_cache_tag, const _Node *, size_type) const
	{
		return true;
	}

	bool
	_M_hash_matches(const _Node *__n, size_type __code) const
	{
		return _M_hash_matches_impl(_Bucket_tag(), __n, __code);
	}

	void
	_M_set_hash_impl(_Cache_tag, _Node *__n, size_type __code) throw()
	{
		__n->_M_hash_code = __code;
	}

	void
	_M_set_hash_impl(_No_cache_tag, _Node *, size_type) throw()
	{
	}

	void
	_M_set_hash(_Node *__n, size_type __code) throw()
	{
		_M_set_hash_impl(_Bucket_tag(), __n, __code);
	}

	// ---- bucket 数组 / 节点分配（GCC 6.4 hashtable.h 同名函数） -----------
	_Node_base **
	_M_allocate_buckets(size_type __n)
	{
		_Bucket_allocator __a(_M_node_allocator);
		_Node_base **__p = _Bucket_traits::allocate(__a, __n);
		for (size_type __i = 0; __i < __n; ++__i)
			__p[__i] = 0;
		return __p;
	}

	void
	_M_deallocate_buckets(_Node_base **__p, size_type __n) throw()
	{
		_Bucket_allocator __a(_M_node_allocator);
		_Bucket_traits::deallocate(__a, __p, __n);
	}

	_Node *
	_M_allocate_node()
	{
		return _Alloc_traits::allocate(_M_node_allocator, 1);
	}

	void
	_M_deallocate_node(_Node *__n) throw()
	{
		_Alloc_traits::deallocate(_M_node_allocator, __n, 1);
	}

	void
	_M_construct_node(_Node *__n, const value_type &__v)
	{
		try
		{
			_Alloc_traits::construct(_M_node_allocator, __n->_M_valptr(), __v);
		}
		catch (...)
		{
			_M_deallocate_node(__n);
			throw;
		}
	}

	_Node *
	_M_create_node(const value_type &__v, size_type __code)
	{
		_Node *__n = _M_allocate_node();
		_M_construct_node(__n, __v);
		_M_set_hash(__n, __code);
		return __n;
	}

	void
	_M_destroy_node(_Node *__n) throw()
	{
		_Alloc_traits::destroy(_M_node_allocator, __n->_M_valptr());
	}

	void
	_M_drop_node(_Node *__n) throw()
	{
		_M_destroy_node(__n);
		_M_deallocate_node(__n);
	}

	_Node *
	_M_begin() const throw()
	{
		return static_cast<_Node *>(_M_before_begin._M_nxt);
	}

	// GCC 6.4 C++14 _M_bucket_begin：bucket 表项是「首节点前驱」。
	_Node *
	_M_bucket_begin(size_type __bkt) const
	{
		_Node_base *__n = _M_buckets[__bkt];
		return __n ? static_cast<_Node *>(__n->_M_nxt) : 0;
	}

	// GCC 6.4 C++14 _M_find_before_node：返回首个等值节点的前驱。
	_Node_base *
	_M_find_before_node(size_type __bkt, const key_type &__k,
						size_type __code) const
	{
		_Node_base *__prev_p = _M_buckets[__bkt];
		if (!__prev_p)
			return 0;
		while (__prev_p->_M_nxt)
		{
			_Node *__n = static_cast<_Node *>(__prev_p->_M_nxt);
			if (_M_bucket_index(__n, _M_bucket_count) != __bkt)
				break;
			if (_M_hash_matches(__n, __code)
				&& this->_M_equal(_ExtractKey()(__n->_M_v()), __k))
				return __prev_p;
			__prev_p = __prev_p->_M_nxt;
		}
		return 0;
	}

	_Node *
	_M_find_node(size_type __bkt, const key_type &__k, size_type __code) const
	{
		_Node_base *__before_n = _M_find_before_node(__bkt, __k, __code);
		return __before_n ? static_cast<_Node *>(__before_n->_M_nxt) : 0;
	}

	// GCC 6.4 C++14 _M_get_previous_node。
	_Node_base *
	_M_get_previous_node(size_type __bkt, _Node_base *__n) const
	{
		_Node_base *__prev_n = _M_buckets[__bkt];
		while (__prev_n->_M_nxt != __n)
			__prev_n = __prev_n->_M_nxt;
		return __prev_n;
	}

	// GCC 6.4 C++14 _M_insert_bucket_begin（逐行对应）。
	void
	_M_insert_bucket_begin(size_type __bkt, _Node *__node)
	{
		if (_M_buckets[__bkt])
		{
			// Bucket is not empty, insert after the bucket before begin.
			__node->_M_nxt = _M_buckets[__bkt]->_M_nxt;
			_M_buckets[__bkt]->_M_nxt = __node;
		}
		else
		{
			// Bucket is empty: insert at beginning of global list; bucket
			// entry points to _M_before_begin.
			__node->_M_nxt = _M_before_begin._M_nxt;
			_M_before_begin._M_nxt = __node;
			if (__node->_M_nxt)
				_M_buckets[_M_bucket_index(__node->_M_next(),
										   _M_bucket_count)] = __node;
			_M_buckets[__bkt] = &_M_before_begin;
		}
	}

	// GCC 6.4 C++14 _M_remove_bucket_begin。
	void
	_M_remove_bucket_begin(size_type __bkt, _Node *__next,
						   size_type __next_bkt)
	{
		if (!__next || __next_bkt != __bkt)
		{
			if (__next)
				_M_buckets[__next_bkt] = _M_buckets[__bkt];
			if (&_M_before_begin == _M_buckets[__bkt])
				_M_before_begin._M_nxt = __next;
			_M_buckets[__bkt] = 0;
		}
	}

	iterator
	_M_erase(size_type __bkt, _Node_base *__prev_n, _Node *__n)
	{
		if (__prev_n == _M_buckets[__bkt])
			_M_remove_bucket_begin(__bkt, __n->_M_next(),
								   __n->_M_nxt
									   ? _M_bucket_index(__n->_M_next(),
														 _M_bucket_count)
									   : 0);
		else if (__n->_M_nxt)
		{
			size_type __next_bkt = _M_bucket_index(__n->_M_next(),
												   _M_bucket_count);
			if (__next_bkt != __bkt)
				_M_buckets[__next_bkt] = __prev_n;
		}
		__prev_n->_M_nxt = __n->_M_nxt;
		iterator __result(__n->_M_next());
		_M_drop_node(__n);
		--_M_element_count;
		return __result;
	}

	// GCC 6.4 C++14 _M_rehash_aux(true_type)：唯一键。
	void
	_M_rehash_aux(size_type __n, cxx14::true_type)
	{
		_Node_base **__new_buckets = _M_allocate_buckets(__n);
		_Node *__p = _M_begin();
		_M_before_begin._M_nxt = 0;
		size_type __bbegin_bkt = 0;
		while (__p)
		{
			_Node *__next = __p->_M_next();
			size_type __bkt = _M_bucket_index(__p, __n);
			if (!__new_buckets[__bkt])
			{
				__p->_M_nxt = _M_before_begin._M_nxt;
				_M_before_begin._M_nxt = __p;
				__new_buckets[__bkt] = &_M_before_begin;
				if (__p->_M_nxt)
					__new_buckets[__bbegin_bkt] = __p;
				__bbegin_bkt = __bkt;
			}
			else
			{
				__p->_M_nxt = __new_buckets[__bkt]->_M_nxt;
				__new_buckets[__bkt]->_M_nxt = __p;
			}
			__p = __next;
		}
		_M_deallocate_buckets(_M_buckets, _M_bucket_count);
		_M_bucket_count = __n;
		_M_buckets = __new_buckets;
	}

	// GCC 6.4 C++14 _M_rehash_aux(false_type)：重复键，保持等值元素相对顺序。
	void
	_M_rehash_aux(size_type __n, cxx14::false_type)
	{
		_Node_base **__new_buckets = _M_allocate_buckets(__n);
		_Node *__p = _M_begin();
		_M_before_begin._M_nxt = 0;
		size_type __bbegin_bkt = 0;
		size_type __prev_bkt = 0;
		_Node *__prev_p = 0;
		bool __check_bucket = false;
		while (__p)
		{
			_Node *__next = __p->_M_next();
			size_type __bkt = _M_bucket_index(__p, __n);
			if (__prev_p && __prev_bkt == __bkt)
			{
				__p->_M_nxt = __prev_p->_M_nxt;
				__prev_p->_M_nxt = __p;
				__check_bucket = true;
			}
			else
			{
				if (__check_bucket)
				{
					if (__prev_p->_M_nxt)
					{
						size_type __next_bkt
							= _M_bucket_index(__prev_p->_M_next(), __n);
						if (__next_bkt != __prev_bkt)
							__new_buckets[__next_bkt] = __prev_p;
					}
					__check_bucket = false;
				}
				if (!__new_buckets[__bkt])
				{
					__p->_M_nxt = _M_before_begin._M_nxt;
					_M_before_begin._M_nxt = __p;
					__new_buckets[__bkt] = &_M_before_begin;
					if (__p->_M_nxt)
						__new_buckets[__bbegin_bkt] = __p;
					__bbegin_bkt = __bkt;
				}
				else
				{
					__p->_M_nxt = __new_buckets[__bkt]->_M_nxt;
					__new_buckets[__bkt]->_M_nxt = __p;
				}
			}
			__prev_p = __p;
			__prev_bkt = __bkt;
			__p = __next;
		}
		if (__check_bucket && __prev_p->_M_nxt)
		{
			size_type __next_bkt = _M_bucket_index(__prev_p->_M_next(), __n);
			if (__next_bkt != __prev_bkt)
				__new_buckets[__next_bkt] = __prev_p;
		}
		_M_deallocate_buckets(_M_buckets, _M_bucket_count);
		_M_bucket_count = __n;
		_M_buckets = __new_buckets;
	}

	void
	_M_rehash(size_type __n, const size_type &__state)
	{
		try
		{
			typedef typename cxx14::conditional<_Traits::__unique_keys,
											   cxx14::true_type,
											   cxx14::false_type>::type _UK;
			_M_rehash_aux(__n, _UK());
		}
		catch (...)
		{
			_M_rehash_policy._M_reset(__state);
			throw;
		}
	}

	_Node *
	_M_find_before_insert(const key_type &__k, size_type __code)
	{
		size_type __bkt = _M_bucket_index(__k, _M_bucket_count);
		(void)__bkt;
		return _M_find_node(__bkt, __k, __code);
	}

	void
	_M_clear() throw()
	{
		_Node *__p = _M_begin();
		_M_before_begin._M_nxt = 0;
		while (__p)
		{
			_Node *__next = __p->_M_next();
			_M_drop_node(__p);
			__p = __next;
		}
		for (size_type __i = 0; __i < _M_bucket_count; ++__i)
			_M_buckets[__i] = 0;
		_M_element_count = 0;
		_M_rehash_policy._M_reset();
	}

	pair<iterator, bool>
	_M_insert_unique(const value_type &__v)
	{
		const key_type &__k = _ExtractKey()(__v);
		size_type __code = this->_M_hash_code(__k);
		pair<bool, size_type> __do_rehash
			= _M_rehash_policy._M_need_rehash(_M_bucket_count, _M_element_count, 1);
		if (__do_rehash.first)
			_M_rehash(__do_rehash.second, _M_rehash_policy._M_state());
		size_type __bkt = __code % _M_bucket_count;
		if (_Node *__n = _M_find_node(__bkt, __k, __code))
			return pair<iterator, bool>(iterator(__n), false);
		_Node *__node = _M_create_node(__v, __code);
		_M_insert_bucket_begin(__bkt, __node);
		++_M_element_count;
		return pair<iterator, bool>(iterator(__node), true);
	}

	iterator
	_M_insert_multi(const value_type &__v, const _Node *__hint)
	{
		const key_type &__k = _ExtractKey()(__v);
		size_type __code = this->_M_hash_code(__k);
		pair<bool, size_type> __do_rehash
			= _M_rehash_policy._M_need_rehash(_M_bucket_count, _M_element_count, 1);
		if (__do_rehash.first)
			_M_rehash(__do_rehash.second, _M_rehash_policy._M_state());
		size_type __bkt = __code % _M_bucket_count;
		_Node *__node = _M_create_node(__v, __code);
		_Node_base *__prev;
		if (__hint && this->_M_equal(_ExtractKey()(__hint->_M_v()), __k))
			__prev = const_cast<_Node_base *>(static_cast<const _Node_base *>(__hint));
		else
			__prev = _M_find_before_node(__bkt, __k, __code);
		if (__prev)
		{
			__node->_M_nxt = __prev->_M_nxt;
			__prev->_M_nxt = __node;
			if (__node->_M_nxt)
			{
				_Node *__next = static_cast<_Node *>(__node->_M_nxt);
				if (!this->_M_equal(_ExtractKey()(__next->_M_v()), __k))
				{
					size_type __next_bkt = _M_bucket_index(__next, _M_bucket_count);
					if (__next_bkt != __bkt)
						_M_buckets[__next_bkt] = __node;
				}
			}
		}
		else
			_M_insert_bucket_begin(__bkt, __node);
		++_M_element_count;
		return iterator(__node);
	}

	void
	_M_initialize_buckets(size_type __n)
	{
		_M_bucket_count = __n < 1 ? 1 : __n;
		_M_buckets = _M_allocate_buckets(_M_bucket_count);
	}

	void
	_M_reset()
	{
		_M_bucket_count = 1;
		_M_element_count = 0;
		_M_rehash_policy._M_reset();
		_M_before_begin._M_nxt = 0;
		_M_buckets = 0;
	}

  public:
	// ---- 构造/析构/赋值（GCC 6.4 C++14 同名） ---------------------------
	_Hashtable()
		: _Hash_code_base_type(), _M_node_allocator(), _M_buckets(0),
		  _M_before_begin(), _M_rehash_policy(), _M_bucket_count(1),
		  _M_element_count(0)
	{
		_M_initialize_buckets(1);
	}

	explicit _Hashtable(size_type __n, const _Hash &__hf = _Hash(),
						const _Equal &__eq = _Equal(),
						const allocator_type &__a = allocator_type())
		: _Hash_code_base_type(__hf, __eq, __hf), _M_node_allocator(__a),
		  _M_buckets(0), _M_before_begin(), _M_rehash_policy(),
		  _M_bucket_count(1), _M_element_count(0)
	{
		// bug5：先构造 _M_rehash_policy，再在函数体里计算桶数（不在初始化
		// 列表读取未初始化 policy）。
		size_type __bkt = (__n < 1) ? 1 : _M_rehash_policy._M_next_bkt(__n);
		_M_initialize_buckets(__bkt);
	}

	template <typename _InputIterator>
	_Hashtable(_InputIterator __first, _InputIterator __last, size_type __n,
			   const _Hash &__hf = _Hash(), const _Equal &__eq = _Equal(),
			   const allocator_type &__a = allocator_type())
		: _Hash_code_base_type(__hf, __eq, __hf), _M_node_allocator(__a),
		  _M_buckets(0), _M_before_begin(), _M_rehash_policy(),
		  _M_bucket_count(1), _M_element_count(0)
	{
		size_type __bkt = (__n < 1) ? 1 : _M_rehash_policy._M_next_bkt(__n);
		_M_initialize_buckets(__bkt);
		insert(__first, __last);
	}

	_Hashtable(const _Hashtable &__x)
		: _Hash_code_base_type(__x.hash_function(), __x.key_eq(),
							   __x.hash_function()),
		  _M_node_allocator(__x._M_node_allocator), _M_buckets(0),
		  _M_before_begin(), _M_rehash_policy(__x._M_rehash_policy),
		  _M_bucket_count(1), _M_element_count(0)
	{
		_M_initialize_buckets(__x._M_bucket_count);
		_M_bucket_count = __x._M_bucket_count;
		_M_rehash_policy = __x._M_rehash_policy;
		try
		{
			for (const_iterator __i = __x.begin(); __i != __x.end(); ++__i)
				_M_insert_unique(*__i);
		}
		catch (...)
		{
			_M_clear();
			_M_deallocate_buckets(_M_buckets, _M_bucket_count);
			throw;
		}
	}

	~_Hashtable()
	{
		_M_clear();
		_M_deallocate_buckets(_M_buckets, _M_bucket_count);
	}

	_Hashtable &
	operator=(const _Hashtable &__x)
	{
		if (this != &__x)
		{
			_Hashtable __tmp(__x);
			swap(__tmp);
		}
		return *this;
	}

	allocator_type
	get_allocator() const
	{
		return allocator_type(_M_node_allocator);
	}

	// ---- 迭代器 ----------------------------------------------------------
	iterator
	begin() throw()
	{
		return iterator(_M_begin());
	}

	const_iterator
	begin() const throw()
	{
		return const_iterator(static_cast<const _Node *>(_M_begin()));
	}

	iterator
	end() throw()
	{
		return iterator(0);
	}

	const_iterator
	end() const throw()
	{
		return const_iterator(static_cast<const _Node *>(0));
	}

	const_iterator
	cbegin() const throw()
	{
		return begin();
	}

	const_iterator
	cend() const throw()
	{
		return end();
	}

	// ---- 容量/桶 ---------------------------------------------------------
	size_type
	size() const throw()
	{
		return _M_element_count;
	}

	bool
	empty() const throw()
	{
		return _M_element_count == 0;
	}

	size_type
	bucket_count() const throw()
	{
		return _M_bucket_count;
	}

	size_type
	max_bucket_count() const throw()
	{
		return size_type(-1) / sizeof(_Node_base *);
	}

	size_type
	bucket_size(size_type __bkt) const
	{
		size_type __n = 0;
		_Node *__p = _M_bucket_begin(__bkt);
		while (__p && _M_bucket_index(__p, _M_bucket_count) == __bkt)
		{
			++__n;
			__p = __p->_M_next();
		}
		return __n;
	}

	size_type
	bucket(const key_type &__k) const
	{
		return _M_bucket_index(__k, _M_bucket_count);
	}

	float
	load_factor() const
	{
		return (float)_M_element_count / (float)_M_bucket_count;
	}

	float
	max_load_factor() const
	{
		return _M_rehash_policy.max_load_factor();
	}

	void
	max_load_factor(float __z)
	{
		_M_rehash_policy = _RehashPolicy(__z);
		// 任意 max_load_factor 下保持标准不变量 load_factor <= max_load_factor
		// （task-30 bug3 回归点）。
		if (load_factor() > __z)
			rehash((size_type)((long double)_M_element_count / (long double)__z) + 1);
	}

	void
	rehash(size_type __n)
	{
		size_type __bkt = _M_rehash_policy._M_next_bkt(__n);
		if (__bkt != _M_bucket_count)
			_M_rehash(__bkt, _M_rehash_policy._M_state());
	}

	void
	reserve(size_type __n)
	{
		rehash((size_type)((long double)__n
						   / (long double)max_load_factor()) + 1);
	}

	// ---- 查找（含 const —— task-30 bug2 回归点） -------------------------
	iterator
	find(const key_type &__k)
	{
		size_type __code = this->_M_hash_code(__k);
		return iterator(_M_find_node(__code % _M_bucket_count, __k, __code));
	}

	const_iterator
	find(const key_type &__k) const
	{
		size_type __code = this->_M_hash_code(__k);
		const _Node *__n = _M_find_node(__code % _M_bucket_count, __k, __code);
		return __n ? const_iterator(__n) : cend();
	}

	size_type
	count(const key_type &__k) const
	{
		size_type __code = this->_M_hash_code(__k);
		size_type __bkt = __code % _M_bucket_count;
		size_type __n = 0;
		_Node_base *__prev = _M_buckets[__bkt];
		if (!__prev)
			return 0;
		while (__prev->_M_nxt)
		{
			_Node *__node = static_cast<_Node *>(__prev->_M_nxt);
			if (_M_bucket_index(__node, _M_bucket_count) != __bkt)
				break;
			if (_M_hash_matches(__node, __code)
				&& this->_M_equal(_ExtractKey()(__node->_M_v()), __k))
				++__n;
			__prev = __prev->_M_nxt;
		}
		return __n;
	}

	pair<iterator, iterator>
	equal_range(const key_type &__k)
	{
		size_type __code = this->_M_hash_code(__k);
		size_type __bkt = __code % _M_bucket_count;
		_Node *__p = _M_find_node(__bkt, __k, __code);
		if (!__p)
			return pair<iterator, iterator>(end(), end());
		_Node *__p1 = __p->_M_next();
		while (__p1 && _M_bucket_index(__p1, _M_bucket_count) == __bkt
			   && this->_M_equal(_ExtractKey()(__p1->_M_v()), __k))
			__p1 = __p1->_M_next();
		return pair<iterator, iterator>(iterator(__p), iterator(__p1));
	}

	pair<const_iterator, const_iterator>
	equal_range(const key_type &__k) const
	{
		size_type __code = this->_M_hash_code(__k);
		size_type __bkt = __code % _M_bucket_count;
		const _Node *__p = _M_find_node(__bkt, __k, __code);
		if (!__p)
			return pair<const_iterator, const_iterator>(cend(), cend());
		const _Node *__p1 = __p->_M_next();
		while (__p1 && _M_bucket_index(__p1, _M_bucket_count) == __bkt
			   && this->_M_equal(_ExtractKey()(__p1->_M_v()), __k))
			__p1 = __p1->_M_next();
		return pair<const_iterator, const_iterator>(const_iterator(__p),
													const_iterator(__p1));
	}

	// ---- 插入 ------------------------------------------------------------
	pair<iterator, bool>
	insert(const value_type &__v)
	{
		return _M_insert_unique(__v);
	}

	iterator
	insert(const_iterator, const value_type &__v)
	{
		return _M_insert_unique(__v).first;
	}

	template <typename _InputIterator>
	void
	insert(_InputIterator __first, _InputIterator __last)
	{
		for (; __first != __last; ++__first)
			insert(*__first);
	}

	iterator
	insert_equal(const value_type &__v)
	{
		return _M_insert_multi(__v, 0);
	}

	iterator
	insert_equal(const_iterator __hint, const value_type &__v)
	{
		return _M_insert_multi(__v, __hint._M_cur);
	}

	template <typename _InputIterator>
	void
	insert_equal(_InputIterator __first, _InputIterator __last)
	{
		for (; __first != __last; ++__first)
			insert_equal(*__first);
	}

	// emplace 0~8 元（GCC C++14 variadic emplace 的 C++98 等价）：
	// 先用 variadic::construct 构造 value_type，再走插入路径。
	pair<iterator, bool>
	emplace()
	{
		value_type __v;
		return _M_insert_unique(__v);
	}

	pair<iterator, bool>
	emplace_hint(const_iterator)
	{
		value_type __v;
		return _M_insert_unique(__v);
	}

	template <typename _A1>
	pair<iterator, bool>
	emplace(const _A1 &__a1)
	{
		value_type __v(__a1);
		return _M_insert_unique(__v);
	}

	template <typename _A1>
	pair<iterator, bool>
	emplace_hint(const_iterator, const _A1 &__a1)
	{
		value_type __v(__a1);
		return _M_insert_unique(__v);
	}

	template <typename _A1, typename _A2>
	pair<iterator, bool>
	emplace(const _A1 &__a1, const _A2 &__a2)
	{
		value_type __v(__a1, __a2);
		return _M_insert_unique(__v);
	}

	template <typename _A1, typename _A2>
	pair<iterator, bool>
	emplace_hint(const_iterator, const _A1 &__a1, const _A2 &__a2)
	{
		value_type __v(__a1, __a2);
		return _M_insert_unique(__v);
	}

	template <typename _A1, typename _A2, typename _A3>
	pair<iterator, bool>
	emplace(const _A1 &__a1, const _A2 &__a2, const _A3 &__a3)
	{
		value_type __v(__a1, __a2, __a3);
		return _M_insert_unique(__v);
	}

	template <typename _A1, typename _A2, typename _A3>
	pair<iterator, bool>
	emplace_hint(const_iterator, const _A1 &__a1, const _A2 &__a2,
				 const _A3 &__a3)
	{
		value_type __v(__a1, __a2, __a3);
		return _M_insert_unique(__v);
	}

	template <typename _A1, typename _A2, typename _A3, typename _A4>
	pair<iterator, bool>
	emplace(const _A1 &__a1, const _A2 &__a2, const _A3 &__a3,
			const _A4 &__a4)
	{
		value_type __v(__a1, __a2, __a3, __a4);
		return _M_insert_unique(__v);
	}

	template <typename _A1, typename _A2, typename _A3, typename _A4>
	pair<iterator, bool>
	emplace_hint(const_iterator, const _A1 &__a1, const _A2 &__a2,
				 const _A3 &__a3, const _A4 &__a4)
	{
		value_type __v(__a1, __a2, __a3, __a4);
		return _M_insert_unique(__v);
	}

	template <typename _A1, typename _A2, typename _A3, typename _A4,
			  typename _A5>
	pair<iterator, bool>
	emplace(const _A1 &__a1, const _A2 &__a2, const _A3 &__a3,
			const _A4 &__a4, const _A5 &__a5)
	{
		value_type __v(__a1, __a2, __a3, __a4, __a5);
		return _M_insert_unique(__v);
	}

	template <typename _A1, typename _A2, typename _A3, typename _A4,
			  typename _A5>
	pair<iterator, bool>
	emplace_hint(const_iterator, const _A1 &__a1, const _A2 &__a2,
				 const _A3 &__a3, const _A4 &__a4, const _A5 &__a5)
	{
		value_type __v(__a1, __a2, __a3, __a4, __a5);
		return _M_insert_unique(__v);
	}

	template <typename _A1, typename _A2, typename _A3, typename _A4,
			  typename _A5, typename _A6>
	pair<iterator, bool>
	emplace(const _A1 &__a1, const _A2 &__a2, const _A3 &__a3,
			const _A4 &__a4, const _A5 &__a5, const _A6 &__a6)
	{
		value_type __v(__a1, __a2, __a3, __a4, __a5, __a6);
		return _M_insert_unique(__v);
	}

	template <typename _A1, typename _A2, typename _A3, typename _A4,
			  typename _A5, typename _A6>
	pair<iterator, bool>
	emplace_hint(const_iterator, const _A1 &__a1, const _A2 &__a2,
				 const _A3 &__a3, const _A4 &__a4, const _A5 &__a5,
				 const _A6 &__a6)
	{
		value_type __v(__a1, __a2, __a3, __a4, __a5, __a6);
		return _M_insert_unique(__v);
	}

	template <typename _A1, typename _A2, typename _A3, typename _A4,
			  typename _A5, typename _A6, typename _A7>
	pair<iterator, bool>
	emplace(const _A1 &__a1, const _A2 &__a2, const _A3 &__a3,
			const _A4 &__a4, const _A5 &__a5, const _A6 &__a6,
			const _A7 &__a7)
	{
		value_type __v(__a1, __a2, __a3, __a4, __a5, __a6, __a7);
		return _M_insert_unique(__v);
	}

	template <typename _A1, typename _A2, typename _A3, typename _A4,
			  typename _A5, typename _A6, typename _A7>
	pair<iterator, bool>
	emplace_hint(const_iterator, const _A1 &__a1, const _A2 &__a2,
				 const _A3 &__a3, const _A4 &__a4, const _A5 &__a5,
				 const _A6 &__a6, const _A7 &__a7)
	{
		value_type __v(__a1, __a2, __a3, __a4, __a5, __a6, __a7);
		return _M_insert_unique(__v);
	}

	template <typename _A1, typename _A2, typename _A3, typename _A4,
			  typename _A5, typename _A6, typename _A7, typename _A8>
	pair<iterator, bool>
	emplace(const _A1 &__a1, const _A2 &__a2, const _A3 &__a3,
			const _A4 &__a4, const _A5 &__a5, const _A6 &__a6,
			const _A7 &__a7, const _A8 &__a8)
	{
		value_type __v(__a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8);
		return _M_insert_unique(__v);
	}

	template <typename _A1, typename _A2, typename _A3, typename _A4,
			  typename _A5, typename _A6, typename _A7, typename _A8>
	pair<iterator, bool>
	emplace_hint(const_iterator, const _A1 &__a1, const _A2 &__a2,
				 const _A3 &__a3, const _A4 &__a4, const _A5 &__a5,
				 const _A6 &__a6, const _A7 &__a7, const _A8 &__a8)
	{
		value_type __v(__a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8);
		return _M_insert_unique(__v);
	}

	// ---- 删除（GCC 6.4 C++14 erase(iterator)/erase(key)/erase(range)） ---
	iterator
	erase(const_iterator __it)
	{
		if (__it == cend())
			return end();
		_Node *__n = const_cast<_Node *>(static_cast<const _Node *>(
			__it._M_cur));
		size_type __bkt = _M_bucket_index(__n, _M_bucket_count);
		_Node_base *__prev_n = _M_get_previous_node(__bkt, __n);
		return _M_erase(__bkt, __prev_n, __n);
	}

	iterator
	erase(iterator __it)
	{
		return erase(const_iterator(__it));
	}

	size_type
	erase(const key_type &__k)
	{
		size_type __code = this->_M_hash_code(__k);
		size_type __bkt = __code % _M_bucket_count;
		_Node *__n = _M_find_node(__bkt, __k, __code);
		size_type __n_erased = 0;
		while (__n)
		{
			_Node_base *__prev_n = _M_get_previous_node(__bkt, __n);
			_Node *__next = __n->_M_next();
			_M_erase(__bkt, __prev_n, __n);
			++__n_erased;
			if (__next
				&& _M_bucket_index(__next, _M_bucket_count) == __bkt
				&& _M_hash_matches(__next, __code)
				&& this->_M_equal(_ExtractKey()(__next->_M_v()), __k))
				__n = __next;
			else
				__n = 0;
		}
		return __n_erased;
	}

	iterator
	erase(const_iterator __first, const_iterator __last)
	{
		iterator __i(const_cast<_Node *>(static_cast<const _Node *>(
			__first._M_cur)));
		iterator __l(const_cast<_Node *>(static_cast<const _Node *>(
			__last._M_cur)));
		while (__i != __l)
			__i = erase(const_iterator(__i));
		return __l;
	}

	void
	clear() throw()
	{
		_M_clear();
	}

	void
	swap(_Hashtable &__x)
	{
		// GCC 6.4 C++14：内容 + hasher/equal + rehash policy + 分配器一起交换
		// （task-30 bug4 回归点）。
		_Hash_code_base_type::_M_swap(__x);
		_Node_allocator __a = _M_node_allocator;
		_M_node_allocator = __x._M_node_allocator;
		__x._M_node_allocator = __a;
		_Node_base **__b = _M_buckets;
		_M_buckets = __x._M_buckets;
		__x._M_buckets = __b;
		_Node_base __before = _M_before_begin;
		_M_before_begin = __x._M_before_begin;
		__x._M_before_begin = __before;
		_RehashPolicy __p = _M_rehash_policy;
		_M_rehash_policy = __x._M_rehash_policy;
		__x._M_rehash_policy = __p;
		size_type __n = _M_bucket_count;
		_M_bucket_count = __x._M_bucket_count;
		__x._M_bucket_count = __n;
		size_type __c = _M_element_count;
		_M_element_count = __x._M_element_count;
		__x._M_element_count = __c;
		// Fix buckets containing _M_before_begin pointer (GCC 6.4 C++14
		// swap 尾部逻辑：前驱桶表项不能跨对象交换)。
		if (_M_begin())
			_M_buckets[_M_bucket_index(_M_begin(), _M_bucket_count)]
				= &_M_before_begin;
		if (__x._M_begin())
			__x._M_buckets[__x._M_bucket_index(__x._M_begin(),
											   __x._M_bucket_count)]
				= &__x._M_before_begin;
	}

	const hasher &
	hash_function() const
	{
		return this->_M_hash1();
	}

	const key_equal &
	key_eq() const
	{
		return this->_M_eq();
	}

	// ---- 局部迭代器/bucket API ------------------------------------------
	local_iterator
	local_begin(size_type __bkt)
	{
		_Node *__p = _M_bucket_begin(__bkt);
		_Node_base *__stop = 0;
		_Node *__q = __p;
		while (__q && _M_bucket_index(__q, _M_bucket_count) == __bkt)
		{
			__stop = __q;
			__q = __q->_M_next();
		}
		if (__stop)
			__stop = __stop->_M_nxt;
		return local_iterator(__p, __stop);
	}

	local_iterator
	local_end(size_type)
	{
		return local_iterator();
	}

	const_local_iterator
	local_begin(size_type __bkt) const
	{
		const _Node *__p = _M_bucket_begin(__bkt);
		_Node_base *__stop = 0;
		const _Node *__q = __p;
		while (__q && _M_bucket_index(__q, _M_bucket_count) == __bkt)
		{
			__stop = const_cast<_Node_base *>(static_cast<const _Node_base *>(__q));
			__q = __q->_M_next();
		}
		if (__stop)
			__stop = __stop->_M_nxt;
		return const_local_iterator(const_cast<_Node *>(__p), __stop);
	}

	const_local_iterator
	local_end(size_type) const
	{
		return const_local_iterator();
	}

	// 供公共容器读取 key / 首节点的内部访问器。
	const key_type &
	_M_key(const value_type &__v) const
	{
		return _ExtractKey()(__v);
	}

	_Node_base *
	_M_begin_node() throw()
	{
		return _M_before_begin._M_nxt;
	}

	const _Node_base *
	_M_begin_node() const throw()
	{
		return _M_before_begin._M_nxt;
	}
};

} // namespace container
} // namespace detail
} // namespace cxx14

#endif // _CXX14_DETAIL_CONTAINER_HASHTABLE_HPP
