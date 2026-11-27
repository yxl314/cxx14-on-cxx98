#ifndef _CXX14_DETAIL_CONTAINER_HASHTABLE_POLICY_HPP
#define _CXX14_DETAIL_CONTAINER_HASHTABLE_POLICY_HPP 1

// ===========================================================================
// cxx14/detail/container/hashtable_policy.hpp —— 哈希表策略层
//
// 来源：GCC 6.4 libstdc++ bits/hashtable_policy.h（third_party 只读参考）。
// 逐段改造，保留 GCC 类名/成员名/算法：
//   _Hashtable_traits / _Hash_node_base / _Hash_node_value_base / _Hash_node /
//   _Node_iterator_base / _Node_iterator / _Node_const_iterator /
//   _Prime_rehash_policy / _Hash_code_base。
// C++98 化：
//   - constexpr/noexcept/using 别名 → enum / throw() / typedef；
//   - 布尔 traits 由 __bool_constant 改为 enum；
//   - 右值引用/完美转发不在此层（节点构造在 hashtable.hpp 用 0~8 元重载）。
// C++17 node handle、C++20 contains 等接口不实现。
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

namespace cxx14
{
namespace detail
{
namespace container
{

using std::size_t;
using std::ptrdiff_t;

// GCC 6.4 C++14 里 std::swap；C++98 头内等价实现（避免引入 <algorithm> 的
// std::swap 二义性，也避免依赖 std 实现细节）。
template <typename _Tp>
inline void
_Hashtable_swap(_Tp &__a, _Tp &__b)
{
	_Tp __tmp = __a;
	__a = __b;
	__b = __tmp;
}

// ---------------------------------------------------------------------------
// _Hashtable_traits（GCC: bool_constant 三元组；C++98 用 enum）
// ---------------------------------------------------------------------------
template <bool _Cache_hash_code, bool _Constant_iterators, bool _Unique_keys>
struct _Hashtable_traits
{
	enum
	{
		__cache_hash_code = _Cache_hash_code,
		__constant_iterators = _Constant_iterators,
		__unique_keys = _Unique_keys
	};
};

// ---------------------------------------------------------------------------
// 节点（GCC: _Hash_node_base / _Hash_node_value_base / _Hash_node）
// ---------------------------------------------------------------------------
struct _Hash_node_base
{
	_Hash_node_base *_M_nxt;

	_Hash_node_base() throw() : _M_nxt(0) {}
	explicit _Hash_node_base(_Hash_node_base *__next) throw() : _M_nxt(__next) {}
};

template <typename _Value>
struct _Hash_node_value_base : _Hash_node_base
{
	typedef _Value value_type;

	// C++98：直接内嵌 value（不做 aligned_buffer），节点由原始内存 placement new，
	// value 用 allocator_traits::construct 原地构造/显式析构，对齐随 _Value 自动满足。
	_Value _M_value_field;

	_Value *
	_M_valptr() throw() { return &_M_value_field; }

	const _Value *
	_M_valptr() const throw() { return &_M_value_field; }

	_Value &
	_M_v() throw() { return _M_value_field; }

	const _Value &
	_M_v() const throw() { return _M_value_field; }
};

template <typename _Value, bool _Cache_hash_code>
struct _Hash_node;

template <typename _Value>
struct _Hash_node<_Value, true> : _Hash_node_value_base<_Value>
{
	size_t _M_hash_code;

	_Hash_node *
	_M_next() const throw()
	{
		return static_cast<_Hash_node *>(this->_M_nxt);
	}
};

template <typename _Value>
struct _Hash_node<_Value, false> : _Hash_node_value_base<_Value>
{
	_Hash_node *
	_M_next() const throw()
	{
		return static_cast<_Hash_node *>(this->_M_nxt);
	}
};

// ---------------------------------------------------------------------------
// 迭代器基类 / 节点迭代器（GCC: _Node_iterator_base/_Node_iterator/
// _Node_const_iterator；正向迭代器，bucket 内 local 迭代器见 hashtable.hpp）
// ---------------------------------------------------------------------------
template <typename _Value, bool _Cache_hash_code>
struct _Node_iterator_base
{
	typedef _Hash_node<_Value, _Cache_hash_code> __node_type;

	__node_type *_M_cur;

	explicit _Node_iterator_base(__node_type *__p) throw() : _M_cur(__p) {}

	void
	_M_incr() throw()
	{
		_M_cur = _M_cur->_M_next();
	}
};

template <typename _Value, bool _Cache_hash_code>
inline bool
operator==(const _Node_iterator_base<_Value, _Cache_hash_code> &__x,
		   const _Node_iterator_base<_Value, _Cache_hash_code> &__y) throw()
{
	return __x._M_cur == __y._M_cur;
}

template <typename _Value, bool _Cache_hash_code>
inline bool
operator!=(const _Node_iterator_base<_Value, _Cache_hash_code> &__x,
		   const _Node_iterator_base<_Value, _Cache_hash_code> &__y) throw()
{
	return __x._M_cur != __y._M_cur;
}

template <typename _Value, bool __constant_iterators, bool __cache>
struct _Node_iterator : public _Node_iterator_base<_Value, __cache>
{
  private:
	typedef _Node_iterator_base<_Value, __cache> __base_type;

  public:
	typedef _Value value_type;
	typedef ptrdiff_t difference_type;
	typedef forward_iterator_tag iterator_category;
	typedef typename cxx14::conditional<__constant_iterators, const _Value *,
									   _Value *>::type pointer;
	typedef typename cxx14::conditional<__constant_iterators, const _Value &,
									   _Value &>::type reference;
	typedef _Node_iterator<_Value, __constant_iterators, __cache> _Self;

	_Node_iterator() throw() : __base_type(0) {}

	explicit _Node_iterator(typename __base_type::__node_type *__p) throw()
		: __base_type(__p)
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
		this->_M_incr();
		return *this;
	}

	_Self
	operator++(int) throw()
	{
		_Self __tmp(*this);
		this->_M_incr();
		return __tmp;
	}
};

template <typename _Value, bool __constant_iterators, bool __cache>
struct _Node_const_iterator : public _Node_iterator_base<_Value, __cache>
{
  private:
	typedef _Node_iterator_base<_Value, __cache> __base_type;

  public:
	typedef _Value value_type;
	typedef ptrdiff_t difference_type;
	typedef forward_iterator_tag iterator_category;
	typedef const _Value *pointer;
	typedef const _Value &reference;
	typedef _Node_const_iterator<_Value, __constant_iterators, __cache> _Self;

	_Node_const_iterator() throw() : __base_type(0) {}

	explicit _Node_const_iterator(typename __base_type::__node_type *__p) throw()
		: __base_type(__p)
	{
	}

	// GCC 6.4 C++14 分支的 const 形参接口：const find/equal_range 直接传
	// const __node_type*；内部只读，因此 const_cast 存储（不写节点）。
	explicit _Node_const_iterator(const typename __base_type::__node_type *__p) throw()
		: __base_type(const_cast<typename __base_type::__node_type *>(__p))
	{
	}

	_Node_const_iterator(
		const _Node_iterator<_Value, __constant_iterators, __cache> &__x) throw()
		: __base_type(__x._M_cur)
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
		this->_M_incr();
		return *this;
	}

	_Self
	operator++(int) throw()
	{
		_Self __tmp(*this);
		this->_M_incr();
		return __tmp;
	}
};

// ---------------------------------------------------------------------------
// _Prime_rehash_policy（GCC 6.4 bits/hashtable_policy.h + shared/hashtable-aux.cc）
//
// 素数表与 _M_next_bkt/_M_need_rehash 算法照搬；C++98 不能 constexpr，用
// const 数组 + enum 大小。
// ---------------------------------------------------------------------------
class _Prime_rehash_policy
{
  public:
	_Prime_rehash_policy(float __z = 1.0) throw()
		: _M_max_load_factor(__z), _M_next_resize(0)
	{
	}

	float
	max_load_factor() const throw()
	{
		return _M_max_load_factor;
	}

	// Return a prime no smaller than n（GCC 6.4 hashtable_c++0x.cc 原文算法）。
	size_t
	_M_next_bkt(size_t __n) const
	{
		static const unsigned char __fast_bkt[13]
			= {2, 2, 3, 5, 5, 7, 7, 11, 11, 11, 11, 13, 13};
		static const unsigned long __prime_list[] = {
			2ul, 3ul, 5ul, 7ul, 11ul, 13ul, 17ul, 19ul, 23ul, 29ul, 31ul,
			37ul, 41ul, 43ul, 47ul, 53ul, 59ul, 61ul, 67ul, 71ul, 73ul, 79ul,
			83ul, 89ul, 97ul, 103ul, 109ul, 113ul, 127ul, 137ul, 139ul, 149ul,
			157ul, 167ul, 179ul, 193ul, 199ul, 211ul, 227ul, 241ul, 257ul,
			277ul, 293ul, 313ul, 337ul, 359ul, 383ul, 409ul, 439ul, 467ul,
			503ul, 541ul, 577ul, 619ul, 661ul, 709ul, 761ul, 823ul, 887ul,
			953ul, 1031ul, 1109ul, 1193ul, 1289ul, 1381ul, 1493ul, 1613ul,
			1741ul, 1879ul, 2029ul, 2179ul, 2357ul, 2549ul, 2753ul, 2971ul,
			3209ul, 3469ul, 3739ul, 4027ul, 4349ul, 4703ul, 5087ul, 5503ul,
			5953ul, 6427ul, 6949ul, 7517ul, 8123ul, 8783ul, 9497ul, 10273ul,
			11113ul, 12011ul, 12983ul, 14033ul, 15173ul, 16411ul, 17749ul,
			19183ul, 20753ul, 22447ul, 24281ul, 26267ul, 28411ul, 30727ul,
			33223ul, 35933ul, 38873ul, 42043ul, 45481ul, 49201ul, 53201ul,
			57557ul, 62233ul, 67307ul, 72817ul, 78779ul, 85229ul, 92203ul,
			99733ul, 107897ul, 116731ul, 126271ul, 136607ul, 147793ul,
			159871ul, 172933ul, 187091ul, 202409ul, 218971ul, 236897ul,
			256279ul, 277261ul, 299951ul, 324503ul, 351061ul, 379787ul,
			410857ul, 444487ul, 480881ul, 520241ul, 562841ul, 608903ul,
			658753ul, 712697ul, 771049ul, 834181ul, 902483ul, 976369ul,
			1056323ul, 1142821ul, 1236397ul, 1337629ul, 1447153ul, 1565659ul,
			1693859ul, 1832561ul, 1982627ul, 2144977ul, 2320627ul, 2510653ul,
			2716249ul, 2938679ul, 3179303ul, 3439651ul, 3721303ul, 4026031ul,
			4355707ul, 4712381ul, 5098259ul, 5515729ul, 5967347ul, 6456007ul,
			6984629ul, 7556579ul, 8175383ul, 8844859ul, 9569143ul, 10352717ul,
			11200489ul, 12117689ul, 13109983ul, 14183539ul, 15345007ul,
			16601593ul, 17961079ul, 19431899ul, 21023161ul, 22744717ul,
			24607243ul, 26622317ul, 28802401ul, 31160981ul, 33712729ul,
			36473443ul, 39460231ul, 42691603ul, 46187573ul, 49969847ul,
			54061849ul, 58488943ul, 63278561ul, 68460391ul, 74066549ul,
			80131819ul, 86693767ul, 93793069ul, 101473717ul, 109783337ul,
			118773397ul, 128499677ul, 139022417ul, 150406843ul, 162723577ul,
			176048909ul, 190465427ul, 206062531ul, 222936881ul, 241193053ul,
			260944219ul, 282312799ul, 305431229ul, 330442829ul, 357502601ul,
			386778277ul, 418451333ul, 452718089ul, 489790921ul, 529899637ul,
			573292817ul, 620239453ul, 671030513ul, 725980837ul, 785430967ul,
			849749479ul, 919334987ul, 994618837ul, 1076067617ul, 1164186217ul,
			1259520799ul, 1362662261ul, 1474249943ul, 1594975441ul, 1725587117ul,
			1866894511ul, 2019773507ul, 2185171673ul, 2364114217ul, 2557710269ul,
			2767159799ul, 2993761039ul, 3238918481ul, 3504151727ul, 3791104843ul,
			4101556399ul, 4294967291ul,
			4294967291ul
		};
		if (__n <= 12)
		{
			_M_next_resize = _M_ceil((long double)__fast_bkt[__n]
									 * (long double)_M_max_load_factor);
			return __fast_bkt[__n];
		}
		const size_t __n_primes = sizeof(__prime_list) / sizeof(unsigned long) - 1;
		const unsigned long *__last_prime = __prime_list + __n_primes - 1;
		const unsigned long *__lo = __prime_list + 6;
		const unsigned long *__hi = __last_prime;
		while (__lo < __hi)
		{
			const unsigned long *__mid = __lo + (__hi - __lo) / 2;
			if (*__mid < __n + 1)
				__lo = __mid + 1;
			else
				__hi = __mid;
		}
		if (__lo == __last_prime)
			_M_next_resize = size_t(-1);
		else
			_M_next_resize = _M_ceil((long double)(*__lo)
									 * (long double)_M_max_load_factor);
		return *__lo;
	}

	size_t
	_M_bkt_for_elements(size_t __n) const
	{
		return _M_ceil((long double)__n / (long double)_M_max_load_factor);
	}

	typedef size_t _State;

	_State
	_M_state() const throw()
	{
		return _M_next_resize;
	}

	void
	_M_reset() const throw()
	{
		_M_next_resize = 0;
	}

	void
	_M_reset(_State __state) const throw()
	{
		_M_next_resize = __state;
	}

	// GCC 6.4 C++14 hashtable_c++0x.cc:_M_need_rehash 原文算法。
	pair<bool, size_t>
	_M_need_rehash(size_t __n_bkt, size_t __n_elt, size_t __n_ins) const
	{
		if (__n_elt + __n_ins >= _M_next_resize)
		{
			long double __min_bkts = (long double)(__n_elt + __n_ins)
									 / (long double)_M_max_load_factor;
			if (__min_bkts >= __n_bkt)
			{
				size_t __floor = (size_t)__min_bkts;
				if ((long double)__floor > __min_bkts)
					--__floor;
				const size_t __nxt = (__floor + 1 > __n_bkt * _S_growth_factor)
										 ? __floor + 1
										 : __n_bkt * _S_growth_factor;
				return pair<bool, size_t>(true, _M_next_bkt(__nxt));
			}
			_M_next_resize = (size_t)(__n_bkt * (long double)_M_max_load_factor);
			return pair<bool, size_t>(false, 0);
		}
		return pair<bool, size_t>(false, 0);
	}

  private:
	static size_t
	_M_ceil(long double __x)
	{
		size_t __v = (size_t)__x;
		return ((long double)__v < __x) ? __v + 1 : __v;
	}

  public:
	enum
	{
		_S_growth_factor = 2
	};

  private:
	float _M_max_load_factor;
	mutable size_t _M_next_resize;
};

// ---------------------------------------------------------------------------
// _Hash_code_base（GCC 6.4 bits/hashtable_policy.h；C++98 简化）
//   - 一个哈希函子（_H1），bucket index = hash % bucket_count；
//   - 不保留 GCC 的 H2/range-hash 分支（本库 unordered 容器只用整数取模）。
// ---------------------------------------------------------------------------
template <typename _Key, typename _Value, typename _ExtractKey,
		  typename _H1, typename _Equal, typename _Hash,
		  typename _Traits>
struct _Hash_code_base
{
	typedef _H1 hasher;
	typedef size_t __hash_code;

	hasher
	hash_function() const
	{
		return _M_hash;
	}

  protected:
	_Hash_code_base() : _M_extract_fn(), _M_hash(), _M_eq_fn() {}

	_Hash_code_base(const _H1 &__h1, const _Equal &__eq, const _Hash &)
		: _M_extract_fn(), _M_hash(__h1), _M_eq_fn(__eq)
	{
	}

	__hash_code
	_M_hash_code(const _Key &__k) const
	{
		return _M_hash(__k);
	}

	size_t
	_M_bucket_index(const _Key &__k, size_t __n) const
	{
		return _M_hash_code(__k) % __n;
	}

	size_t
	_M_bucket_index(const _Hash_node<_Value, _Traits::__cache_hash_code> *__n,
					size_t __bkt) const
	{
		return _M_hash_code(_ExtractKey()(__n->_M_v())) % __bkt;
	}

	const _ExtractKey &
	_M_extract() const
	{
		return _M_extract_fn;
	}

	const _H1 &
	_M_hash1() const
	{
		return _M_hash;
	}

	bool
	_M_equal(const _Key &__a, const _Key &__b) const
	{
		return _M_eq_fn(__a, __b);
	}

	const _Equal &
	_M_eq() const
	{
		return _M_eq_fn;
	}

	// GCC 6.4 C++14 _Hash_code_base 的 _M_swap 等价：hash/equal/extract 状态
	// 必须随容器内容一起交换（bug4：旧版 swap 遗漏 hasher/key_equal）。
	void
	_M_swap(_Hash_code_base &__x)
	{
		_Hashtable_swap(_M_extract_fn, __x._M_extract_fn);
		_Hashtable_swap(_M_hash, __x._M_hash);
		_Hashtable_swap(_M_eq_fn, __x._M_eq_fn);
	}

  private:
	_ExtractKey _M_extract_fn;
	_H1 _M_hash;
	_Equal _M_eq_fn;
};


// ---------------------------------------------------------------------------
// 常用 key 提取器（GCC: bits/stl_function.h 的 _Identity/_Select1st）
//   unordered_set/multiset 用 _Identity，unordered_map/multimap 用 _Select1st。
// ---------------------------------------------------------------------------
template <typename _Tp>
struct _Identity
{
	const _Tp &
	operator()(const _Tp &__x) const
	{
		return __x;
	}
};

template <typename _Pair>
struct _Select1st
{
	const typename _Pair::first_type &
	operator()(const _Pair &__x) const
	{
		return __x.first;
	}
};

} // namespace container
} // namespace detail
} // namespace cxx14

#endif // _CXX14_DETAIL_CONTAINER_HASHTABLE_POLICY_HPP
