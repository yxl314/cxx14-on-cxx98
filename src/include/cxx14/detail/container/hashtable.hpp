#ifndef _CXX14_DETAIL_CONTAINER_HASHTABLE_HPP
#define _CXX14_DETAIL_CONTAINER_HASHTABLE_HPP 1

// ===========================================================================
// cxx14/detail/container/hashtable.hpp —— 哈希表底层（unordered_* 前置）
//
// 来源：GCC 6.4 libstdc++ bits/hashtable.h（third_party 只读参考），逐段改造，
// 保留 GCC 类名/成员名/算法：
//   _Hashtable / _Hash_node / _Node_iterator / _Local_iterator /
//   _Prime_rehash_policy / _Hashtable_traits / _Hash_code_base。
// C++98 化：
//   - 右值引用/完美转发/constexpr/noexcept/using 别名去掉（见 policy 头）；
//   - emplace(_Args&&...) → 0~8 元固定重载（variadic::construct 先构造 value_type）；
//   - node handle/merge/take/insert_return_type（C++17）与 contains（C++20）不实现；
//   - 局部迭代器改为「bucket + stop 哨兵」形式（GCC 用 _M_bucket_count 技巧）；
//     rehash 采用 GCC 的 bucket 链重排算法，全局迭代链与 bucket 链共享 _M_nxt。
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
// 局部迭代器（GCC: _Local_iterator/_Local_const_iterator 的 C++98 简化：
// 额外保存 bucket 终止哨兵，operator++ 到哨兵即变 end）。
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
	_Local_iterator(typename __base_type::__node_type *__p, _Hash_node_base *__stop)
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
// _Hashtable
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
	_Node_allocator _M_node_allocator;
	_Node_base **_M_buckets;
	size_type _M_bucket_count;
	_Node_base _M_before_begin;
	size_type _M_element_count;
	_RehashPolicy _M_rehash_policy;

	// 取节点 bucket index 的两种分支（cache 时用节点缓存，否则重算）。
	struct _Cache_tag
	{
	};
	struct _No_cache_tag
	{
	};
	typedef typename cxx14::conditional<_Traits::__cache_hash_code, _Cache_tag,
									   _No_cache_tag>::type _Bucket_tag;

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
	_M_bucket_index_node(const _Node *__n, size_type __bkt) const
	{
		return _M_bucket_index_impl(_Bucket_tag(), __n, __bkt);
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

	void
	_M_destroy_node(_Node *__n) throw()
	{
		_Alloc_traits::destroy(_M_node_allocator, __n->_M_valptr());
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

	_Node *
	_M_create_node(const value_type &__v, size_type __code)
	{
		_Node *__n = _M_allocate_node();
		_M_construct_node(__n, __v);
		_M_set_hash(__n, __code);
		return __n;
	}

	void
	_M_drop_node(_Node *__n) throw()
	{
		_M_destroy_node(__n);
		_M_deallocate_node(__n);
	}

	// 在 bucket 头插入（维护全局迭代链；空 bucket 插到全局链头，同 GCC）。
	void
	_M_insert_bucket_begin(size_type __bkt, _Node *__n) throw()
	{
		_Node_base *__old_head = _M_buckets[__bkt];
		if (__old_head)
		{
			_Node_base *__p = &_M_before_begin;
			while (__p->_M_nxt != __old_head)
				__p = __p->_M_nxt;
			__n->_M_nxt = __old_head;
			__p->_M_nxt = __n;
			_M_buckets[__bkt] = __n;
		}
		else
		{
			__n->_M_nxt = _M_before_begin._M_nxt;
			_M_before_begin._M_nxt = __n;
			_M_buckets[__bkt] = __n;
		}
	}

	// 从 bucket/全局链摘除一个节点（调用方保证存在）。
	void
	_M_remove_bucket_node(_Node *__n) throw()
	{
		size_type __bkt = _M_bucket_index_node(__n, _M_bucket_count);
		_Node_base *__p = &_M_before_begin;
		while (__p->_M_nxt != __n)
			__p = __p->_M_nxt;
		__p->_M_nxt = __n->_M_nxt;
		if (static_cast<_Node_base *>(_M_buckets[__bkt]) == __n)
			_M_buckets[__bkt] = __n->_M_nxt;
	}

	// bucket 链终止哨兵（局部迭代/统计用）：从 bucket 头沿全局链找第一个
	// 不属于该 bucket 的节点。
	_Node_base *
	_M_bucket_stop(size_type __bkt) const
	{
		_Node_base *__p = _M_buckets[__bkt];
		while (__p)
		{
			_Node *__n = static_cast<_Node *>(__p);
			if (_M_bucket_index_node(__n, _M_bucket_count) != __bkt)
				break;
			__p = __p->_M_nxt;
		}
		return __p;
	}

	_Node *
	_M_find_node(size_type __bkt, const key_type &__k, size_type __code) const
	{
		_Node_base *__p = _M_buckets[__bkt];
		while (__p)
		{
			_Node *__n = static_cast<_Node *>(__p);
			if (_M_bucket_index_node(__n, _M_bucket_count) != __bkt)
				break;
			if (_M_hash_matches(__n, __code)
				&& this->_M_equal(_ExtractKey()(__n->_M_v()), __k))
				return __n;
			__p = __p->_M_nxt;
		}
		return 0;
	}

	// 重新挂接 bucket 数（GCC _M_rehash_aux 的 C++98 版）。
	void
	_M_rehash_aux(size_type __n)
	{
		_Node_base **__new_buckets = _M_allocate_buckets(__n);
		_Node_base *__cur = _M_before_begin._M_nxt;
		_M_before_begin._M_nxt = 0;
		while (__cur)
		{
			_Node_base *__next = __cur->_M_nxt;
			size_type __bkt = _M_bucket_index_node(static_cast<_Node *>(__cur), __n);
			__cur->_M_nxt = __new_buckets[__bkt];
			__new_buckets[__bkt] = __cur;
			__cur = __next;
		}
		_M_deallocate_buckets(_M_buckets, _M_bucket_count);
		_M_buckets = __new_buckets;
		_M_bucket_count = __n;
		// 重建全局链：按 bucket 顺序串接
		_Node_base *__prev = &_M_before_begin;
		for (size_type __i = 0; __i < __n; ++__i)
		{
			if (! _M_buckets[__i])
				continue;
			_Node_base *__first = _M_buckets[__i];
			_Node_base *__last = __first;
			while (__last->_M_nxt)
				__last = __last->_M_nxt;
			__prev->_M_nxt = __first;
			__prev = __last;
		}
		__prev->_M_nxt = 0;
		_M_rehash_policy._M_reset();
	}

	void
	_M_rehash(size_type __n)
	{
		_M_rehash_aux(__n);
	}

	void
	_M_clear() throw()
	{
		_Node_base *__cur = _M_before_begin._M_nxt;
		while (__cur)
		{
			_Node_base *__next = __cur->_M_nxt;
			_M_drop_node(static_cast<_Node *>(__cur));
			__cur = __next;
		}
		_M_before_begin._M_nxt = 0;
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
		pair<bool, size_type> __need
			= _M_rehash_policy._M_need_rehash(_M_bucket_count, _M_element_count, 1);
		if (__need.first)
			_M_rehash(__need.second);
		size_type __bkt = __code % _M_bucket_count;
		if (_Node *__n = _M_find_node(__bkt, __k, __code))
			return pair<iterator, bool>(iterator(__n), false);
		_Node *__n = _M_create_node(__v, __code);
		_M_insert_bucket_begin(__bkt, __n);
		++_M_element_count;
		return pair<iterator, bool>(iterator(__n), true);
	}

	iterator
	_M_insert_multi(const value_type &__v)
	{
		const key_type &__k = _ExtractKey()(__v);
		size_type __code = this->_M_hash_code(__k);
		pair<bool, size_type> __need
			= _M_rehash_policy._M_need_rehash(_M_bucket_count, _M_element_count, 1);
		if (__need.first)
			_M_rehash(__need.second);
		size_type __bkt = __code % _M_bucket_count;
		// 找到 bucket 链中最后一个等值节点，插到它后面，保持等值节点连续。
		_Node_base *__p = _M_buckets[__bkt];
		_Node *__last_eq = 0;
		while (__p)
		{
			_Node *__cur = static_cast<_Node *>(__p);
			if (_M_bucket_index_node(__cur, _M_bucket_count) != __bkt)
				break;
			if (_M_hash_matches(__cur, __code)
				&& this->_M_equal(_ExtractKey()(__cur->_M_v()), __k))
				__last_eq = __cur;
			__p = __p->_M_nxt;
		}
		_Node *__n = _M_create_node(__v, __code);
		if (__last_eq)
		{
			__n->_M_nxt = __last_eq->_M_nxt;
			__last_eq->_M_nxt = __n;
		}
		else
			_M_insert_bucket_begin(__bkt, __n);
		++_M_element_count;
		return iterator(__n);
	}

  public:
	_Hashtable()
		: _Hash_code_base_type(), _M_node_allocator(),
		  _M_buckets(0), _M_bucket_count(1), _M_before_begin(),
		  _M_element_count(0), _M_rehash_policy()
	{
		_M_buckets = _M_allocate_buckets(1);
	}

	explicit _Hashtable(size_type __n,
						const _Hash &__hf = _Hash(),
						const _Equal &__eq = _Equal(),
						const allocator_type &__a = allocator_type())
		: _Hash_code_base_type(__hf, __eq, __hf), _M_node_allocator(__a),
		  _M_buckets(0),
		  _M_bucket_count(__n < 1 ? 1 : _M_rehash_policy._M_next_bkt(__n)),
		  _M_before_begin(), _M_element_count(0),
		  _M_rehash_policy(_RehashPolicy())
	{
		_M_buckets = _M_allocate_buckets(_M_bucket_count);
	}

	_Hashtable(const _Hashtable &__x)
		: _Hash_code_base_type(__x.hash_function(), __x.key_eq(), __x.hash_function()),
		  _M_node_allocator(__x._M_node_allocator),
		  _M_buckets(0), _M_bucket_count(__x._M_bucket_count),
		  _M_before_begin(), _M_element_count(0),
		  _M_rehash_policy(__x._M_rehash_policy)
	{
		_M_buckets = _M_allocate_buckets(_M_bucket_count);
		try
		{
			for (const_iterator __i = __x.begin(); __i != __x.end(); ++__i)
				_M_insert_unique(*__i);
		}
		catch (...)
		{
			// C++98：构造函数体抛异常不会调用析构函数，手动回收。
			_M_clear();
			_M_deallocate_buckets(_M_buckets, _M_bucket_count);
			throw;
		}
	}

	template <typename _InputIterator>
	_Hashtable(_InputIterator __first, _InputIterator __last, size_type __n,
			   const _Hash &__hf = _Hash(), const _Equal &__eq = _Equal(),
			   const allocator_type &__a = allocator_type())
		: _Hash_code_base_type(__hf, __eq, __hf), _M_node_allocator(__a),
		  _M_buckets(0),
		  _M_bucket_count(__n < 1 ? 1 : _M_rehash_policy._M_next_bkt(__n)),
		  _M_before_begin(), _M_element_count(0),
		  _M_rehash_policy(_RehashPolicy())
	{
		_M_buckets = _M_allocate_buckets(_M_bucket_count);
		insert(__first, __last);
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

	iterator
	begin() throw()
	{
		return iterator(static_cast<_Node *>(_M_before_begin._M_nxt));
	}

	const_iterator
	begin() const throw()
	{
		return const_iterator(const_cast<_Node *>(
			static_cast<const _Node *>(_M_before_begin._M_nxt)));
	}

	iterator
	end() throw()
	{
		return iterator(0);
	}

	const_iterator
	end() const throw()
	{
		return const_iterator(0);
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
		_Node_base *__p = _M_buckets[__bkt];
		_Node_base *__stop = _M_bucket_stop(__bkt);
		while (__p && __p != __stop)
		{
			++__n;
			__p = __p->_M_nxt;
		}
		return __n;
	}

	size_type
	bucket(const key_type &__k) const
	{
		return this->_M_hash_code(__k) % _M_bucket_count;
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
		if (load_factor() > __z)
		{
			size_type __n = (size_type)(_M_element_count / __z) + 1;
			_M_rehash(_M_rehash_policy._M_next_bkt(__n));
		}
	}

	void
	rehash(size_type __n)
	{
		size_type __b = _M_rehash_policy._M_next_bkt(__n);
		if (__b != _M_bucket_count)
			_M_rehash(__b);
	}

	void
	reserve(size_type __n)
	{
		rehash((size_type)(__n / max_load_factor()) + 1);
	}

	iterator
	find(const key_type &__k)
	{
		size_type __code = this->_M_hash_code(__k);
		size_type __bkt = __code % _M_bucket_count;
		_Node *__n = _M_find_node(__bkt, __k, __code);
		return __n ? iterator(__n) : end();
	}

	const_iterator
	find(const key_type &__k) const
	{
		size_type __code = this->_M_hash_code(__k);
		size_type __bkt = __code % _M_bucket_count;
		const _Node *__n = _M_find_node(__bkt, __k, __code);
		return __n ? const_iterator(__n) : cend();
	}

	size_type
	count(const key_type &__k) const
	{
		size_type __code = this->_M_hash_code(__k);
		size_type __bkt = __code % _M_bucket_count;
		_Node_base *__p = _M_buckets[__bkt];
		_Node_base *__stop = _M_bucket_stop(__bkt);
		size_type __n = 0;
		while (__p && __p != __stop)
		{
			_Node *__node = static_cast<_Node *>(__p);
			if (_M_hash_matches(__node, __code)
				&& this->_M_equal(_ExtractKey()(__node->_M_v()), __k))
				++__n;
			__p = __p->_M_nxt;
		}
		return __n;
	}

	pair<iterator, iterator>
	equal_range(const key_type &__k)
	{
		size_type __code = this->_M_hash_code(__k);
		size_type __bkt = __code % _M_bucket_count;
		_Node *__first = _M_find_node(__bkt, __k, __code);
		if (!__first)
			return pair<iterator, iterator>(end(), end());
		_Node_base *__p = __first->_M_nxt;
		while (__p)
		{
			_Node *__n = static_cast<_Node *>(__p);
			if (_M_bucket_index_node(__n, _M_bucket_count) != __bkt
				|| ! this->_M_equal(_ExtractKey()(__n->_M_v()), __k))
				break;
			__p = __p->_M_nxt;
		}
		return pair<iterator, iterator>(iterator(__first),
										iterator(static_cast<_Node *>(__p)));
	}

	pair<const_iterator, const_iterator>
	equal_range(const key_type &__k) const
	{
		size_type __code = this->_M_hash_code(__k);
		size_type __bkt = __code % _M_bucket_count;
		const _Node *__first = _M_find_node(__bkt, __k, __code);
		if (!__first)
			return pair<const_iterator, const_iterator>(cend(), cend());
		const _Node_base *__p = __first->_M_nxt;
		while (__p)
		{
			const _Node *__n = static_cast<const _Node *>(__p);
			if (_M_bucket_index_node(__n, _M_bucket_count) != __bkt
				|| ! this->_M_equal(_ExtractKey()(__n->_M_v()), __k))
				break;
			__p = __p->_M_nxt;
		}
		return pair<const_iterator, const_iterator>(
			const_iterator(__first),
			const_iterator(static_cast<const _Node *>(__p)));
	}

	pair<iterator, bool>
	insert(const value_type &__v)
	{
		return _M_insert_unique(__v);
	}

	template <typename _InputIterator>
	void
	insert(_InputIterator __first, _InputIterator __last)
	{
		for (; __first != __last; ++__first)
			insert(*__first);
	}

	iterator
	insert(const_iterator, const value_type &__v)
	{
		return _M_insert_unique(__v).first;
	}

	iterator
	insert_equal(const value_type &__v)
	{
		return _M_insert_multi(__v);
	}

	iterator
	insert_equal(const_iterator, const value_type &__v)
	{
		return _M_insert_multi(__v);
	}

	template <typename _InputIterator>
	void
	insert_equal(_InputIterator __first, _InputIterator __last)
	{
		for (; __first != __last; ++__first)
			insert_equal(*__first);
	}

	// emplace 0~8 元：先用 variadic::construct 构造 value_type，再走插入路径。
	pair<iterator, bool>
	emplace()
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

	template <typename _A1, typename _A2>
	pair<iterator, bool>
	emplace(const _A1 &__a1, const _A2 &__a2)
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

	template <typename _A1, typename _A2, typename _A3, typename _A4>
	pair<iterator, bool>
	emplace(const _A1 &__a1, const _A2 &__a2, const _A3 &__a3,
			const _A4 &__a4)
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
			  typename _A5, typename _A6>
	pair<iterator, bool>
	emplace(const _A1 &__a1, const _A2 &__a2, const _A3 &__a3,
			const _A4 &__a4, const _A5 &__a5, const _A6 &__a6)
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
			  typename _A5, typename _A6, typename _A7, typename _A8>
	pair<iterator, bool>
	emplace(const _A1 &__a1, const _A2 &__a2, const _A3 &__a3,
			const _A4 &__a4, const _A5 &__a5, const _A6 &__a6,
			const _A7 &__a7, const _A8 &__a8)
	{
		value_type __v(__a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8);
		return _M_insert_unique(__v);
	}

	iterator
	erase(const_iterator __pos)
	{
		if (__pos == cend())
			return end();
		_Node *__n = const_cast<_Node *>(__pos._M_cur);
		iterator __next(__n->_M_next());
		_M_remove_bucket_node(__n);
		_M_drop_node(__n);
		--_M_element_count;
		return __next;
	}

	size_type
	erase(const key_type &__k)
	{
		pair<iterator, iterator> __r = equal_range(__k);
		size_type __n = 0;
		iterator __i = __r.first;
		while (__i != __r.second)
		{
			++__n;
			__i = erase(const_iterator(__i));
		}
		return __n;
	}

	iterator
	erase(const_iterator __first, const_iterator __last)
	{
		iterator __i = iterator(const_cast<_Node *>(__first._M_cur));
		iterator __l = iterator(const_cast<_Node *>(__last._M_cur));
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
		_Node_base **__b = _M_buckets;
		_M_buckets = __x._M_buckets;
		__x._M_buckets = __b;
		size_type __n = _M_bucket_count;
		_M_bucket_count = __x._M_bucket_count;
		__x._M_bucket_count = __n;
		_Node_base __before = _M_before_begin;
		_M_before_begin = __x._M_before_begin;
		__x._M_before_begin = __before;
		size_type __c = _M_element_count;
		_M_element_count = __x._M_element_count;
		__x._M_element_count = __c;
		_RehashPolicy __p = _M_rehash_policy;
		_M_rehash_policy = __x._M_rehash_policy;
		__x._M_rehash_policy = __p;
		_Node_allocator __a = _M_node_allocator;
		_M_node_allocator = __x._M_node_allocator;
		__x._M_node_allocator = __a;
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

	hasher
	_M_hash_fn() const
	{
		return this->_M_hash1();
	}

	key_equal
	_M_equal_fn() const
	{
		return _Equal();
	}

	local_iterator
	local_begin(size_type __bkt)
	{
		_Node_base *__stop = _M_bucket_stop(__bkt);
		return local_iterator(static_cast<_Node *>(_M_buckets[__bkt]),
							  __stop);
	}

	local_iterator
	local_end(size_type)
	{
		return local_iterator();
	}

	const_local_iterator
	local_begin(size_type __bkt) const
	{
		const _Node_base *__stop = _M_bucket_stop(__bkt);
		return const_local_iterator(
			const_cast<_Node *>(static_cast<const _Node *>(_M_buckets[__bkt])),
			const_cast<_Node_base *>(__stop));
	}

	const_local_iterator
	local_end(size_type) const
	{
		return const_local_iterator();
	}

	// 供 set/map 公共容器使用的 key 提取与 hash/equal 访问。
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
