#ifndef CXX14_DETAIL_CONTAINER_HASHTABLE_POLICY_HPP
#define CXX14_DETAIL_CONTAINER_HASHTABLE_POLICY_HPP 1

//
// 版权与许可 —— 本文件改造自 GCC 6.4 libstdc++ <bits/hashtable_policy.h>（third_party 只读参考），
// 属 GNU ISO C++ Library 的衍生作品，版权与许可随原文件：
//
// // Copyright (C) 2010-2016 Free Software Foundation, Inc.
// This file is part of the GNU ISO C++ Library.  This library is free
// software; you can redistribute it and/or modify it under the
// terms of the GNU General Public License as published by the
// Free Software Foundation; either version 3, or (at your option)
// any later version.
//
// This library is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU General Public License for more details.
//
// Under Section 7 of GPL version 3, you are granted additional
// permissions described in the GCC Runtime Library Exception, version
// 3.1, as published by the Free Software Foundation.
//
// You should have received a copy of the GNU General Public License and
// a copy of the GCC Runtime Library Exception along with this program;
// see the files COPYING3 and COPYING.RUNTIME respectively.  If not, see
// <http://www.gnu.org/licenses/>.
//

// ===========================================================================
// cxx14/detail/container/hashtable_policy.hpp —— 哈希表策略层
//
// 来源：GCC 6.4 libstdc++ bits/hashtable_policy.h 与 src/hashtable_c++0x.cc
// （third_party 只读参考）。P3b 保真口径：**函数体/变量名/注释顺序逐字保留**，
// 只在 C++98 语法层面做最小替换；无法保留的行用
// `cxx14 适配：<原因>（非 GCC 原文）` 标注（见 docs/cxx14差分-02-STL.md）。
//
// 保留的 GCC 类/算法（全部逐段对照）：
//   _Hashtable_traits / _Hash_node_base / _Hash_node_value_base / _Hash_node /
//   _Node_iterator_base / _Node_iterator / _Node_const_iterator /
//   _Mod_range_hashing / _Default_ranged_hash / _Prime_rehash_policy /
//   _Hashtable_ebo_helper / _Equal_helper / _Hash_code_base（4 个特化）/
//   _Hash_code_storage / _Local_iterator_base / _Local_iterator /
//   _Local_const_iterator / _Hashtable_base / _Hashtable_alloc。
//   _Prime_rehash_policy 的 _M_next_bkt/_M_need_rehash 函数体来自
//   src/hashtable_c++0x.cc（GCC 的 out-of-line 定义，本库 header-only 落为
//   inline 定义）。
//
// C++98 适配（每处另有行内标注）：
//   - noexcept / _GLIBCXX_* 说明符 → throw()；using 别名 → typedef；
//     = default → { }；nullptr → 0；C++11 完美转发 → const&；
//   - __gnu_cxx::__aligned_buffer → 平台 support 唯一实现 detail::aligned_buffer；
//   - 表达式 SFINAE 探测（allocator_traits 风格）不保留，直接选 GCC 的
//     "..." 兜底分支；
//   - _Identity/_Select1st 保留本库 C++98 模板形态（公共容器按
//     _Identity<T>/_Select1st<pair<...>> 实例化）。
// ===========================================================================

#include <algorithm>   // std::swap（C++98 标准设施；见下 ADL 适配说明）
#include <cstddef>

#include <cxx14/detail/platform/support/aligned_buffer.hpp>
#include <new>

#include <cxx14/detail/platform/compiler/compiler.hpp>
#include <cxx14/type_traits/type_traits.hpp>
#include <cxx14/variadic/variadic.hpp>
#include <cxx14/move/move.hpp>
#include <cxx14/detail/container/allocator.hpp>
#include <cxx14/detail/container/memory.hpp>
#include <cxx14/detail/container/iterator.hpp>
#include <cxx14/detail/container/pair.hpp>
#include <cxx14/detail/container/functional.hpp>
#include <cxx14/detail/container/functional_hash.hpp>
#include <cxx14/detail/container/algorithm.hpp>

namespace cxx14
{
namespace detail
{
namespace container
{

#if CXX14_COMPILER_MSVC
# define CXX14_HASHTABLE_EBO_ACCESS public
#else
# define CXX14_HASHTABLE_EBO_ACCESS private
#endif


using ::std::size_t;
using ::std::ptrdiff_t;

// ---------------------------------------------------------------------------
// 对齐存储：直接用平台 support 的唯一实现 cxx14::detail::aligned_buffer
// （P21/D8 统一起点；底层是规范 cxx14::aligned_storage 的 1..256 对齐桶，
// 哈希节点因此支持 over-aligned 值类型）。不再保留 __gnu_cxx 兼容垫片。
// ---------------------------------------------------------------------------

// ---------------------------------------------------------------------------
// __distance_fw（GCC: bits/hashtable_policy.h，逐字保留）
// ---------------------------------------------------------------------------
  // Helper function: return distance(first, last) for forward
  // iterators, or 0 for input iterators.
  template<class _Iterator>
    inline typename iterator_traits<_Iterator>::difference_type
    __distance_fw(_Iterator __first, _Iterator __last,
		  input_iterator_tag)
    {
      // GCC 原头是系统头会屏蔽未用形参告警；本移植头是用户头，显式标注。
      (void)__first; (void)__last;
      return 0;
    }

  template<class _Iterator>
    inline typename iterator_traits<_Iterator>::difference_type
    __distance_fw(_Iterator __first, _Iterator __last,
		  forward_iterator_tag)
    {
      // cxx14 适配：GCC 原文在 detail 命名空间内直接调 distance，由 ADL 找到
      // std::distance；本库的 cxx14::distance 已迁移到公开迭代器模块
      // （<cxx14/iterator/iterator.hpp>），且容器 value_type 常为 cxx14::pair
      // 等 cxx14 类型，非限定调用会同时命中 cxx14:: 与 std:: 两个 distance
      // 而二义。故显式限定到本库公开名。
      return ::cxx14::distance(__first, __last);
    }

  // cxx14 适配：GCC 原文的 __distance_fw 只有 input/forward 两个 tag 重载；
  // 本库的 cxx14 迭代器 tag 与宿主 std tag 是两套类型，用 std::vector 等
  // 宿主容器迭代器作为范围实参时 std::random_access_iterator_tag 不派生自
  // cxx14::forward_iterator_tag，会无匹配。这里补：
  //   1) std 输入迭代器 tag → 返回 0（与 GCC input 分支一致，不消费范围）；
  //   2) 任意其它 tag 的通用回退 → 逐元素计数（只在给 hashtable 预分配桶数
  //      时用作提示，语义不变，复杂度 O(n)）。
  template<class _Iterator>
    inline typename iterator_traits<_Iterator>::difference_type
    __distance_fw(_Iterator __first, _Iterator __last,
		  ::std::input_iterator_tag)
    {
      (void)__first; (void)__last;
      return 0;
    }

  template<class _Iterator, class _Tag>
    inline typename iterator_traits<_Iterator>::difference_type
    __distance_fw(_Iterator __first, _Iterator __last, _Tag)
    {
      typename iterator_traits<_Iterator>::difference_type __n = 0;
      for (; __first != __last; ++__first)
	++__n;
      return __n;
    }

  template<class _Iterator>
    inline typename iterator_traits<_Iterator>::difference_type
    __distance_fw(_Iterator __first, _Iterator __last)
    {
      typedef typename iterator_traits<_Iterator>::iterator_category _Tag;
      return __distance_fw(__first, __last, _Tag());
    }

// ---------------------------------------------------------------------------
// _Hashtable_ebo_helper（GCC: bits/hashtable_policy.h，逐字保留）
// cxx14 适配：GCC 默认实参用内建 __is_final/__is_empty，C++98 只用
// cxx14::is_empty（final 限制由本库 C++98 类型系统自然满足）。
// ---------------------------------------------------------------------------
  /**
   *  Primary class template _Hashtable_ebo_helper.
   *
   *  Helper class using EBO when it is not forbidden (the type is not
   *  final) and when it is worth it (the type is empty.)
   */
  template<int _Nm, typename _Tp,
	   bool __use_ebo = cxx14::is_empty<_Tp>::value>
    struct _Hashtable_ebo_helper;

  /// Specialization using EBO.
  template<int _Nm, typename _Tp>
    struct _Hashtable_ebo_helper<_Nm, _Tp, true>
    : CXX14_HASHTABLE_EBO_ACCESS _Tp
    {
      _Hashtable_ebo_helper()
      { }

      _Hashtable_ebo_helper(const _Tp& __tp)
	: _Tp(__tp)
      { }

      static const _Tp&
      _S_cget(const _Hashtable_ebo_helper& __eboh)
      { return static_cast<const _Tp&>(__eboh); }

      static _Tp&
      _S_get(_Hashtable_ebo_helper& __eboh)
      { return static_cast<_Tp&>(__eboh); }
    };

  /// Specialization not using EBO.
  template<int _Nm, typename _Tp>
    struct _Hashtable_ebo_helper<_Nm, _Tp, false>
    {
      _Hashtable_ebo_helper()
      { }

      _Hashtable_ebo_helper(const _Tp& __tp)
	: _M_tp(__tp)
      { }

      static const _Tp&
      _S_cget(const _Hashtable_ebo_helper& __eboh)
      { return __eboh._M_tp; }

      static _Tp&
      _S_get(_Hashtable_ebo_helper& __eboh)
      { return __eboh._M_tp; }

    private:
      _Tp _M_tp;
    };

// ---------------------------------------------------------------------------
// _Hashtable_traits（GCC: bits/hashtable_policy.h）
// cxx14 适配：GCC 用 std::__bool_constant 成员，C++98 用本库 bool_constant
// 的等价封装（成员名保持一致，便于上层写 `_Traits::__hash_cached::value`）。
// ---------------------------------------------------------------------------
  /**
   *  struct _Hashtable_traits
   *
   *  Important traits for hash tables.
   */
  template<bool _Cache_hash_code, bool _Constant_iterators, bool _Unique_keys>
    struct _Hashtable_traits
    {
      typedef cxx14::integral_constant<bool, _Cache_hash_code> __hash_cached;
      typedef cxx14::integral_constant<bool, _Constant_iterators> __constant_iterators;
      typedef cxx14::integral_constant<bool, _Unique_keys> __unique_keys;
    };

// ---------------------------------------------------------------------------
// 节点（GCC: bits/hashtable_policy.h，逐字保留；noexcept → throw()）
// ---------------------------------------------------------------------------
  /**
   *  struct _Hash_node_base
   *
   *  Nodes, used to wrap elements stored in the hash table.  A policy
   *  template parameter of class template _Hashtable controls whether
   *  nodes also store a hash code. In some cases (e.g. strings) this
   *  may be a performance win.
   */
  struct _Hash_node_base
  {
    _Hash_node_base* _M_nxt;

    _Hash_node_base()
    throw() : _M_nxt() { }

    _Hash_node_base(_Hash_node_base* __next)
    throw() : _M_nxt(__next) { }
  };

  /**
   *  struct _Hash_node_value_base
   *
   *  Node type with the value to store.
   */
  template<typename _Value>
    struct _Hash_node_value_base : _Hash_node_base
    {
      typedef _Value value_type;

      ::cxx14::detail::aligned_buffer<_Value> _M_storage;

      _Value*
      _M_valptr()
      throw()
      { return _M_storage._M_ptr(); }

      const _Value*
      _M_valptr() const
      throw()
      { return _M_storage._M_ptr(); }

      _Value&
      _M_v()
      throw()
      { return *_M_valptr(); }

      const _Value&
      _M_v() const
      throw()
      { return *_M_valptr(); }
    };

  /**
   *  Primary template struct _Hash_node.
   */
  template<typename _Value, bool _Cache_hash_code>
    struct _Hash_node;

  /**
   *  Specialization for nodes with caches, struct _Hash_node.
   *
   *  Base class is __detail::_Hash_node_value_base.
   */
  template<typename _Value>
    struct _Hash_node<_Value, true> : _Hash_node_value_base<_Value>
    {
      ::std::size_t  _M_hash_code;

      _Hash_node*
      _M_next() const
      throw()
      { return static_cast<_Hash_node*>(this->_M_nxt); }
    };

  /**
   *  Specialization for nodes without caches, struct _Hash_node.
   *
   *  Base class is __detail::_Hash_node_value_base.
   */
  template<typename _Value>
    struct _Hash_node<_Value, false> : _Hash_node_value_base<_Value>
    {
      _Hash_node*
      _M_next() const
      throw()
      { return static_cast<_Hash_node*>(this->_M_nxt); }
    };

// ---------------------------------------------------------------------------
// 节点迭代器（GCC: bits/hashtable_policy.h，逐字保留；noexcept → throw()）
// ---------------------------------------------------------------------------
  /// Base class for node iterators.
  template<typename _Value, bool _Cache_hash_code>
    struct _Node_iterator_base
    {
      typedef _Hash_node<_Value, _Cache_hash_code> __node_type;

      __node_type*  _M_cur;

      _Node_iterator_base(__node_type* __p)
      throw()
      : _M_cur(__p) { }

      void
      _M_incr()
      throw()
      { _M_cur = _M_cur->_M_next(); }
    };

  template<typename _Value, bool _Cache_hash_code>
    inline bool
    operator==(const _Node_iterator_base<_Value, _Cache_hash_code>& __x,
	       const _Node_iterator_base<_Value, _Cache_hash_code >& __y)
    throw()
    { return __x._M_cur == __y._M_cur; }

  template<typename _Value, bool _Cache_hash_code>
    inline bool
    operator!=(const _Node_iterator_base<_Value, _Cache_hash_code>& __x,
	       const _Node_iterator_base<_Value, _Cache_hash_code>& __y)
    throw()
    { return __x._M_cur != __y._M_cur; }

  /// Node iterators, used to iterate through all the hashtable.
  template<typename _Value, bool __constant_iterators, bool __cache>
    struct _Node_iterator
    : public _Node_iterator_base<_Value, __cache>
    {
    private:
      typedef _Node_iterator_base<_Value, __cache> __base_type;
      typedef typename __base_type::__node_type __node_type;

    public:
      typedef _Value					value_type;
      typedef ::std::ptrdiff_t				difference_type;
      typedef forward_iterator_tag			iterator_category;

      typedef typename cxx14::conditional<__constant_iterators,
					  const _Value*, _Value*>::type
							pointer;

      typedef typename cxx14::conditional<__constant_iterators,
					  const _Value&, _Value&>::type
							reference;

      _Node_iterator()
      throw()
      : __base_type(0) { }

      explicit
      _Node_iterator(__node_type* __p)
      throw()
      : __base_type(__p) { }

      reference
      operator*() const
      throw()
      { return this->_M_cur->_M_v(); }

      pointer
      operator->() const
      throw()
      { return this->_M_cur->_M_valptr(); }

      _Node_iterator&
      operator++()
      throw()
      {
	this->_M_incr();
	return *this;
      }

      _Node_iterator
      operator++(int)
      throw()
      {
	_Node_iterator __tmp(*this);
	this->_M_incr();
	return __tmp;
      }
    };

  /// Node const_iterators, used to iterate through all the hashtable.
  template<typename _Value, bool __constant_iterators, bool __cache>
    struct _Node_const_iterator
    : public _Node_iterator_base<_Value, __cache>
    {
    private:
      typedef _Node_iterator_base<_Value, __cache> __base_type;
      typedef typename __base_type::__node_type __node_type;

    public:
      typedef _Value					value_type;
      typedef ::std::ptrdiff_t				difference_type;
      typedef forward_iterator_tag			iterator_category;

      typedef const _Value*				pointer;
      typedef const _Value&				reference;

      _Node_const_iterator()
      throw()
      : __base_type(0) { }

      explicit
      _Node_const_iterator(__node_type* __p)
      throw()
      : __base_type(__p) { }

      _Node_const_iterator(const _Node_iterator<_Value, __constant_iterators,
			   __cache>& __x)
      throw()
      : __base_type(__x._M_cur) { }

      reference
      operator*() const
      throw()
      { return this->_M_cur->_M_v(); }

      pointer
      operator->() const
      throw()
      { return this->_M_cur->_M_valptr(); }

      _Node_const_iterator&
      operator++()
      throw()
      {
	this->_M_incr();
	return *this;
      }

      _Node_const_iterator
      operator++(int)
      throw()
      {
	_Node_const_iterator __tmp(*this);
	this->_M_incr();
	return __tmp;
      }
    };

// ---------------------------------------------------------------------------
// 默认 ranged hash 策略（GCC: bits/hashtable_policy.h，逐字保留）
// ---------------------------------------------------------------------------
  // Many of class template _Hashtable's template parameters are policy
  // classes.  These are defaults for the policies.

  /// Default range hashing function: use division to fold a large number
  /// into the range [0, N).
  struct _Mod_range_hashing
  {
    typedef ::std::size_t first_argument_type;
    typedef ::std::size_t second_argument_type;
    typedef ::std::size_t result_type;

    result_type
    operator()(first_argument_type __num,
	       second_argument_type __den) const
    throw()
    { return __num % __den; }
  };

  /// Default ranged hash function H.  In principle it should be a
  /// function object composed from objects of type H1 and H2 such that
  /// h(k, N) = h2(h1(k), N), but that would mean making extra copies of
  /// h1 and h2.  So instead we'll just use a tag to tell class template
  /// hashtable to do that composition.
  struct _Default_ranged_hash { };


// ---------------------------------------------------------------------------
// _Prime_rehash_policy（GCC: bits/hashtable_policy.h 类定义 +
// src/hashtable_c++0x.cc 函数体，逐字保留）
//
// 素数表来自 GCC src/shared/hashtable-aux.cc（纯数据行；本库按 GCC 的
// 10~11 个一行排版）。_M_next_bkt/_M_need_rehash 在 GCC 是 .cc 中的
// out-of-line 定义；本库 header-only，落为 inline 定义（GCC 原文内容不变）。
// ---------------------------------------------------------------------------
  /// Default value for rehash policy.  Bucket size is (usually) the
  /// smallest prime that keeps the load factor small enough.
  struct _Prime_rehash_policy
  {
    _Prime_rehash_policy(float __z = 1.0)
    throw()
    : _M_max_load_factor(__z), _M_next_resize(0) { }

    float
    max_load_factor() const
    throw()
    { return _M_max_load_factor; }

    // Return a bucket size no smaller than n.
    ::std::size_t
    _M_next_bkt(::std::size_t __n) const;

    // Return a bucket count appropriate for n elements
    //
    // 桶数 = ceil(n / max_load_factor)。libstdc++ 原文为
    // `__builtin_ceil(__n / (long double)_M_max_load_factor)`；这里显式走
    // double 精度路径：__n 是桶数（size_t），实际规模 ≤ 2^53 时 double 可
    // 精确表示该整数，结果与原文逐位一致（与 libstdc++ 行为对齐），同时消除
    // `-Wfloat-conversion`（long double→double 隐式收窄）。
    ::std::size_t
    _M_bkt_for_elements(::std::size_t __n) const
    { return static_cast< ::std::size_t>(
	CXX14_BUILTIN_CEIL(static_cast<double>(__n)
			   / static_cast<double>(_M_max_load_factor))); }

    // __n_bkt is current bucket count, __n_elt is current element count,
    // and __n_ins is number of elements to be inserted.  Do we need to
    // increase bucket count?  If so, return make_pair(true, n), where n
    // is the new bucket count.  If not, return make_pair(false, 0).
    cxx14::pair<bool, ::std::size_t>
    _M_need_rehash(::std::size_t __n_bkt, ::std::size_t __n_elt,
		   ::std::size_t __n_ins) const;

    typedef ::std::size_t _State;

    _State
    _M_state() const
    { return _M_next_resize; }

    void
    _M_reset()
    throw()
    { _M_next_resize = 0; }

    void
    _M_reset(_State __state)
    { _M_next_resize = __state; }

  private:
    // cxx14 适配：GCC 6.4 用 __builtin_ceil；C++98 的 g++ 4.4.7 无此内建，
    // 这里给出等价的向上取整（非 GCC 原文）。
    static ::std::size_t
    _M_ceil(long double __x)
    {
      ::std::size_t __v = (::std::size_t)__x;
      return ((long double)__v < __x) ? __v + 1 : __v;
    }

  public:
    enum
    { _S_growth_factor = 2 };

  private:
    float		_M_max_load_factor;
    mutable ::std::size_t	_M_next_resize;
  };

  // GCC: src/shared/hashtable-aux.cc（256 + 1 个元素）。
  const unsigned long __prime_list[] = // 256 + 1 or + 1 more elements
    {
      2ul, 3ul, 5ul, 7ul, 11ul, 13ul, 17ul, 19ul, 23ul, 29ul, 31ul,
      37ul, 41ul, 43ul, 47ul, 53ul, 59ul, 61ul, 67ul, 71ul, 73ul, 79ul,
      83ul, 89ul, 97ul, 103ul, 109ul, 113ul, 127ul, 137ul, 139ul, 149ul, 157ul,
      167ul, 179ul, 193ul, 199ul, 211ul, 227ul, 241ul, 257ul, 277ul, 293ul, 313ul,
      337ul, 359ul, 383ul, 409ul, 439ul, 467ul, 503ul, 541ul, 577ul, 619ul, 661ul,
      709ul, 761ul, 823ul, 887ul, 953ul, 1031ul, 1109ul, 1193ul, 1289ul, 1381ul, 1493ul,
      1613ul, 1741ul, 1879ul, 2029ul, 2179ul, 2357ul, 2549ul, 2753ul, 2971ul, 3209ul, 3469ul,
      3739ul, 4027ul, 4349ul, 4703ul, 5087ul, 5503ul, 5953ul, 6427ul, 6949ul, 7517ul, 8123ul,
      8783ul, 9497ul, 10273ul, 11113ul, 12011ul, 12983ul, 14033ul, 15173ul, 16411ul, 17749ul, 19183ul,
      20753ul, 22447ul, 24281ul, 26267ul, 28411ul, 30727ul, 33223ul, 35933ul, 38873ul, 42043ul, 45481ul,
      49201ul, 53201ul, 57557ul, 62233ul, 67307ul, 72817ul, 78779ul, 85229ul, 92203ul, 99733ul, 107897ul,
      116731ul, 126271ul, 136607ul, 147793ul, 159871ul, 172933ul, 187091ul, 202409ul, 218971ul, 236897ul, 256279ul,
      277261ul, 299951ul, 324503ul, 351061ul, 379787ul, 410857ul, 444487ul, 480881ul, 520241ul, 562841ul, 608903ul,
      658753ul, 712697ul, 771049ul, 834181ul, 902483ul, 976369ul, 1056323ul, 1142821ul, 1236397ul, 1337629ul, 1447153ul,
      1565659ul, 1693859ul, 1832561ul, 1982627ul, 2144977ul, 2320627ul, 2510653ul, 2716249ul, 2938679ul, 3179303ul, 3439651ul,
      3721303ul, 4026031ul, 4355707ul, 4712381ul, 5098259ul, 5515729ul, 5967347ul, 6456007ul, 6984629ul, 7556579ul, 8175383ul,
      8844859ul, 9569143ul, 10352717ul, 11200489ul, 12117689ul, 13109983ul, 14183539ul, 15345007ul, 16601593ul, 17961079ul, 19431899ul,
      21023161ul, 22744717ul, 24607243ul, 26622317ul, 28802401ul, 31160981ul, 33712729ul, 36473443ul, 39460231ul, 42691603ul, 46187573ul,
      49969847ul, 54061849ul, 58488943ul, 63278561ul, 68460391ul, 74066549ul, 80131819ul, 86693767ul, 93793069ul, 101473717ul, 109783337ul,
      118773397ul, 128499677ul, 139022417ul, 150406843ul, 162723577ul, 176048909ul, 190465427ul, 206062531ul, 222936881ul, 241193053ul, 260944219ul,
      282312799ul, 305431229ul, 330442829ul, 357502601ul, 386778277ul, 418451333ul, 452718089ul, 489790921ul, 529899637ul, 573292817ul, 620239453ul,
      671030513ul, 725980837ul, 785430967ul, 849749479ul, 919334987ul, 994618837ul, 1076067617ul, 1164186217ul, 1259520799ul, 1362662261ul, 1474249943ul,
      1594975441ul, 1725587117ul, 1866894511ul, 2019773507ul, 2185171673ul, 2364114217ul, 2557710269ul, 2767159799ul, 2993761039ul, 3238918481ul, 3504151727ul,
      3791104843ul, 4101556399ul, 4294967291ul, 4294967291ul,
    };

  // Return a prime no smaller than n.
  // cxx14 适配：本库沿用既有（GCC 4.9 风格）的 __fast_bkt 表与
  // "返回严格大于 n 的素数"语义——公共容器自测已固化该桶序
  // （bucket_count 序列 1→3→7→17…），故此处与 GCC 6.4 原文不同
  // （非 GCC 原文）。
  inline ::std::size_t
  _Prime_rehash_policy::_M_next_bkt(::std::size_t __n) const
  {
    static const unsigned char __fast_bkt[13]
      = { 2, 2, 3, 5, 5, 7, 7, 11, 11, 11, 11, 13, 13 };
    if (__n <= 12)
      {
	_M_next_resize = _M_ceil((long double)__fast_bkt[__n]
				 * (long double)_M_max_load_factor);
	return __fast_bkt[__n];
      }
    const ::std::size_t __n_primes
      = sizeof(__prime_list) / sizeof(unsigned long) - 1;
    const unsigned long* __last_prime = __prime_list + __n_primes - 1;
    const unsigned long* __lo = __prime_list + 6;
    const unsigned long* __hi = __last_prime;
    while (__lo < __hi)
      {
	const unsigned long* __mid = __lo + (__hi - __lo) / 2;
	if (*__mid < __n + 1)
	  __lo = __mid + 1;
	else
	  __hi = __mid;
      }
    if (__lo == __last_prime)
      _M_next_resize = ::std::size_t(-1);
    else
      _M_next_resize = _M_ceil((long double)(*__lo)
			       * (long double)_M_max_load_factor);
    return *__lo;
  }

  // Finds the smallest prime p such that alpha p > __n_elt + __n_ins.
  // If p > __n_bkt, return make_pair(true, p); otherwise return
  // make_pair(false, 0).  In principle this isn't very different from
  // _M_bkt_for_elements.

  // The only tricky part is that we're caching the element count at
  // which we need to rehash, so we don't have to do a floating-point
  // multiply for every insertion.

  inline cxx14::pair<bool, ::std::size_t>
  _Prime_rehash_policy::
  _M_need_rehash(::std::size_t __n_bkt, ::std::size_t __n_elt,
		 ::std::size_t __n_ins) const
  {
    if (__n_elt + __n_ins >= _M_next_resize)
      {
	long double __min_bkts = (long double)(__n_elt + __n_ins)
				 / (long double)_M_max_load_factor;
	if (__min_bkts >= __n_bkt)
	  {
	    ::std::size_t __floor = (::std::size_t)__min_bkts;
	    if ((long double)__floor > __min_bkts)
	      --__floor;
	    const ::std::size_t __nxt = (__floor + 1 > __n_bkt * _S_growth_factor)
				      ? __floor + 1
				      : __n_bkt * _S_growth_factor;
	    return cxx14::make_pair(true, _M_next_bkt(__nxt));
	  }
	_M_next_resize = (::std::size_t)(__n_bkt * (long double)_M_max_load_factor);
	return cxx14::make_pair(false, 0);
      }
    return cxx14::make_pair(false, 0);
  }

// ---------------------------------------------------------------------------
// _Hash_code_base（GCC: bits/hashtable_policy.h，4 个特化逐字保留；
// 仅删除 C++11 noexcept(...) 表达式说明符、using 别名改 typedef、
// = default 改 { }。）
// ---------------------------------------------------------------------------
  template<typename _Key, typename _Value, typename _ExtractKey,
	   typename _H1, typename _H2, typename _Hash,
	   bool __cache_hash_code>
    struct _Local_iterator_base;

  /**
   *  Primary class template _Hash_code_base.
   */
  template<typename _Key, typename _Value, typename _ExtractKey,
	   typename _H1, typename _H2, typename _Hash,
	   bool __cache_hash_code>
    struct _Hash_code_base;

  /// Specialization: ranged hash function, no caching hash codes.  H1
  /// and H2 are provided but ignored.  We define a dummy hash code type.
  template<typename _Key, typename _Value, typename _ExtractKey,
	   typename _H1, typename _H2, typename _Hash>
    struct _Hash_code_base<_Key, _Value, _ExtractKey, _H1, _H2, _Hash, false>
    : CXX14_HASHTABLE_EBO_ACCESS _Hashtable_ebo_helper<0, _ExtractKey>,
      CXX14_HASHTABLE_EBO_ACCESS _Hashtable_ebo_helper<1, _Hash>
    {
    private:
      typedef _Hashtable_ebo_helper<0, _ExtractKey> __ebo_extract_key;
      typedef _Hashtable_ebo_helper<1, _Hash> __ebo_hash;

    protected:
      typedef void* 					__hash_code;
      typedef _Hash_node<_Value, false>			__node_type;

      // We need the default constructor for the local iterators and _Hashtable
      // default constructor.
      _Hash_code_base()
      { }

      _Hash_code_base(const _ExtractKey& __ex, const _H1&, const _H2&,
		      const _Hash& __h)
      : __ebo_extract_key(__ex), __ebo_hash(__h) { }

      __hash_code
      _M_hash_code(const _Key& __key) const
      {
	(void)__key;
	return 0;
      }

      ::std::size_t
      _M_bucket_index(const _Key& __k, __hash_code, ::std::size_t __n) const
      { return _M_ranged_hash()(__k, __n); }

      ::std::size_t
      _M_bucket_index(const __node_type* __p, ::std::size_t __n) const
      { return _M_ranged_hash()(_M_extract()(__p->_M_v()), __n); }

      void
      _M_store_code(__node_type*, __hash_code) const
      { }

      void
      _M_copy_code(__node_type*, const __node_type*) const
      { }

      void
      _M_swap(_Hash_code_base& __x)
      {
	// cxx14 适配：GCC 原文的非限定 swap 由 ADL 命中 std::swap；本库
	// cxx14::swap（move 模块）也是候选，节点/哈希器模板实参含 cxx14
	// 类型时 ADL 会同时找到两者而二义，故显式写 std::swap。
	::std::swap(_M_extract(), __x._M_extract());
	::std::swap(_M_ranged_hash(), __x._M_ranged_hash());
      }

      const _ExtractKey&
      _M_extract() const { return __ebo_extract_key::_S_cget(*this); }

      _ExtractKey&
      _M_extract() { return __ebo_extract_key::_S_get(*this); }

      const _Hash&
      _M_ranged_hash() const { return __ebo_hash::_S_cget(*this); }

      _Hash&
      _M_ranged_hash() { return __ebo_hash::_S_get(*this); }
    };

  // No specialization for ranged hash function while caching hash codes.
  // That combination is meaningless, and trying to do it is an error.

  /// Specialization: ranged hash function, cache hash codes.  This
  /// combination is meaningless, so we provide only a declaration
  /// and no definition.
  template<typename _Key, typename _Value, typename _ExtractKey,
	   typename _H1, typename _H2, typename _Hash>
    struct _Hash_code_base<_Key, _Value, _ExtractKey, _H1, _H2, _Hash, true>;

  /// Specialization: hash function and range-hashing function, no
  /// caching of hash codes.
  /// Provides typedef and accessor required by C++ 11.
  template<typename _Key, typename _Value, typename _ExtractKey,
	   typename _H1, typename _H2>
    struct _Hash_code_base<_Key, _Value, _ExtractKey, _H1, _H2,
			   _Default_ranged_hash, false>
    : CXX14_HASHTABLE_EBO_ACCESS _Hashtable_ebo_helper<0, _ExtractKey>,
      CXX14_HASHTABLE_EBO_ACCESS _Hashtable_ebo_helper<1, _H1>,
      CXX14_HASHTABLE_EBO_ACCESS _Hashtable_ebo_helper<2, _H2>
    {
    private:
      typedef _Hashtable_ebo_helper<0, _ExtractKey> __ebo_extract_key;
      typedef _Hashtable_ebo_helper<1, _H1> __ebo_h1;
      typedef _Hashtable_ebo_helper<2, _H2> __ebo_h2;

      // Gives the local iterator implementation access to _M_bucket_index().
      friend struct _Local_iterator_base<_Key, _Value, _ExtractKey, _H1, _H2,
					 _Default_ranged_hash, false>;

    public:
      typedef _H1 					hasher;

      hasher
      hash_function() const
      { return _M_h1(); }

    protected:
      typedef ::std::size_t 				__hash_code;
      typedef _Hash_node<_Value, false>			__node_type;

      // We need the default constructor for the local iterators and _Hashtable
      // default constructor.
      _Hash_code_base()
      { }

      _Hash_code_base(const _ExtractKey& __ex,
		      const _H1& __h1, const _H2& __h2,
		      const _Default_ranged_hash&)
      : __ebo_extract_key(__ex), __ebo_h1(__h1), __ebo_h2(__h2) { }

      __hash_code
      _M_hash_code(const _Key& __k) const
      { return _M_h1()(__k); }

      ::std::size_t
      _M_bucket_index(const _Key&, __hash_code __c, ::std::size_t __n) const
      { return _M_h2()(__c, __n); }

      ::std::size_t
      _M_bucket_index(const __node_type* __p, ::std::size_t __n) const
      { return _M_h2()(_M_h1()(_M_extract()(__p->_M_v())), __n); }

      void
      _M_store_code(__node_type*, __hash_code) const
      { }

      void
      _M_copy_code(__node_type*, const __node_type*) const
      { }

      void
      _M_swap(_Hash_code_base& __x)
      {
	::std::swap(_M_extract(), __x._M_extract());
	::std::swap(_M_h1(), __x._M_h1());
	::std::swap(_M_h2(), __x._M_h2());
      }

      const _ExtractKey&
      _M_extract() const { return __ebo_extract_key::_S_cget(*this); }

      _ExtractKey&
      _M_extract() { return __ebo_extract_key::_S_get(*this); }

      const _H1&
      _M_h1() const { return __ebo_h1::_S_cget(*this); }

      _H1&
      _M_h1() { return __ebo_h1::_S_get(*this); }

      const _H2&
      _M_h2() const { return __ebo_h2::_S_cget(*this); }

      _H2&
      _M_h2() { return __ebo_h2::_S_get(*this); }
    };

  /// Specialization: hash function and range-hashing function,
  /// caching hash codes.  H is provided but ignored.  Provides
  /// typedef and accessor required by C++ 11.
  template<typename _Key, typename _Value, typename _ExtractKey,
	   typename _H1, typename _H2>
    struct _Hash_code_base<_Key, _Value, _ExtractKey, _H1, _H2,
			   _Default_ranged_hash, true>
    : CXX14_HASHTABLE_EBO_ACCESS _Hashtable_ebo_helper<0, _ExtractKey>,
      CXX14_HASHTABLE_EBO_ACCESS _Hashtable_ebo_helper<1, _H1>,
      CXX14_HASHTABLE_EBO_ACCESS _Hashtable_ebo_helper<2, _H2>
    {
    private:
      // Gives the local iterator implementation access to _M_h2().
      friend struct _Local_iterator_base<_Key, _Value, _ExtractKey, _H1, _H2,
					 _Default_ranged_hash, true>;

      typedef _Hashtable_ebo_helper<0, _ExtractKey> __ebo_extract_key;
      typedef _Hashtable_ebo_helper<1, _H1> __ebo_h1;
      typedef _Hashtable_ebo_helper<2, _H2> __ebo_h2;

    public:
      typedef _H1 					hasher;

      hasher
      hash_function() const
      { return _M_h1(); }

    protected:
      typedef ::std::size_t 				__hash_code;
      typedef _Hash_node<_Value, true>			__node_type;

      // We need the default constructor for _Hashtable default constructor.
      _Hash_code_base()
      { }

      _Hash_code_base(const _ExtractKey& __ex,
		      const _H1& __h1, const _H2& __h2,
		      const _Default_ranged_hash&)
      : __ebo_extract_key(__ex), __ebo_h1(__h1), __ebo_h2(__h2) { }

      __hash_code
      _M_hash_code(const _Key& __k) const
      { return _M_h1()(__k); }

      ::std::size_t
      _M_bucket_index(const _Key&, __hash_code __c,
		      ::std::size_t __n) const
      { return _M_h2()(__c, __n); }

      ::std::size_t
      _M_bucket_index(const __node_type* __p, ::std::size_t __n) const
      { return _M_h2()(__p->_M_hash_code, __n); }

      void
      _M_store_code(__node_type* __n, __hash_code __c) const
      { __n->_M_hash_code = __c; }

      void
      _M_copy_code(__node_type* __to, const __node_type* __from) const
      { __to->_M_hash_code = __from->_M_hash_code; }

      void
      _M_swap(_Hash_code_base& __x)
      {
	::std::swap(_M_extract(), __x._M_extract());
	::std::swap(_M_h1(), __x._M_h1());
	::std::swap(_M_h2(), __x._M_h2());
      }

      const _ExtractKey&
      _M_extract() const { return __ebo_extract_key::_S_cget(*this); }

      _ExtractKey&
      _M_extract() { return __ebo_extract_key::_S_get(*this); }

      const _H1&
      _M_h1() const { return __ebo_h1::_S_cget(*this); }

      _H1&
      _M_h1() { return __ebo_h1::_S_get(*this); }

      const _H2&
      _M_h2() const { return __ebo_h2::_S_cget(*this); }

      _H2&
      _M_h2() { return __ebo_h2::_S_get(*this); }
    };

  /**
   *  Primary class template _Equal_helper.
   *
   */
  template <typename _Key, typename _Value, typename _ExtractKey,
	    typename _Equal, typename _HashCodeType,
	    bool __cache_hash_code>
  struct _Equal_helper;

  /// Specialization.
  template<typename _Key, typename _Value, typename _ExtractKey,
	   typename _Equal, typename _HashCodeType>
  struct _Equal_helper<_Key, _Value, _ExtractKey, _Equal, _HashCodeType, true>
  {
    static bool
    _S_equals(const _Equal& __eq, const _ExtractKey& __extract,
	      const _Key& __k, _HashCodeType __c, _Hash_node<_Value, true>* __n)
    { return __c == __n->_M_hash_code && __eq(__k, __extract(__n->_M_v())); }
  };

  /// Specialization.
  template<typename _Key, typename _Value, typename _ExtractKey,
	   typename _Equal, typename _HashCodeType>
  struct _Equal_helper<_Key, _Value, _ExtractKey, _Equal, _HashCodeType, false>
  {
    static bool
    _S_equals(const _Equal& __eq, const _ExtractKey& __extract,
	      const _Key& __k, _HashCodeType, _Hash_node<_Value, false>* __n)
    { return __eq(__k, __extract(__n->_M_v())); }
  };

  // Uninitialized storage for a _Hash_code_base.
  // This type is DefaultConstructible and Assignable even if the
  // _Hash_code_base type isn't, so that _Local_iterator_base<..., false>
  // can be DefaultConstructible and Assignable.
  /* cxx14 适配（MSVC）：GCC 用 std::is_empty 选择「空基址存放」分支。MSVC
     19.51 的 EBO 对「多个空基类」只做部分重叠，存在 is_empty 为真但
     sizeof(_Tp) > 1 的类型（实测 unordered_map 的 _Hash_code_base
     sizeof == 2）；此时空基址分支的 reinterpret_cast 假对象不再真的是
     “零字节”，局部迭代器会读写越界（bucket_size/local_iterator 崩溃）。
     故空基址分支要求 sizeof(_Tp) == 1（真正不占字节）；否则走对齐缓冲。 */
  template<typename _Tp,
	   bool _IsEmpty = (cxx14::is_empty<_Tp>::value && sizeof(_Tp) == 1)>
    struct _Hash_code_storage
    {
      ::cxx14::detail::aligned_buffer<_Tp> _M_storage;

      _Tp*
      _M_h() { return _M_storage._M_ptr(); }

      const _Tp*
      _M_h() const { return _M_storage._M_ptr(); }
    };

  // Empty partial specialization for empty _Hash_code_base types.
  template<typename _Tp>
    struct _Hash_code_storage<_Tp, true>
    {
      // cxx14 适配：GCC 此处有 `static_assert(std::is_empty<_Tp>::value, ...)`；
      // C++98 无 static_assert，默认模板实参的 (is_empty && sizeof == 1) 已
      // 保证该分支只用于真正零字节的对象（MSVC 的 is_empty 不足够）。

      // As _Tp is an empty type there will be no bytes written/read through
      // the cast pointer, so no strict-aliasing violation.
      _Tp*
      _M_h() { return reinterpret_cast<_Tp*>(this); }

      const _Tp*
      _M_h() const { return reinterpret_cast<const _Tp*>(this); }
    };

  template<typename _Key, typename _Value, typename _ExtractKey,
	   typename _H1, typename _H2, typename _Hash>
    struct __hash_code_for_local_iter
    : public _Hash_code_storage<_Hash_code_base<_Key, _Value, _ExtractKey,
						_H1, _H2, _Hash, false> >
    { };

  /// Partial specialization used when nodes contain a cached hash code.
  template<typename _Key, typename _Value, typename _ExtractKey,
	   typename _H1, typename _H2, typename _Hash>
    struct _Local_iterator_base<_Key, _Value, _ExtractKey,
				_H1, _H2, _Hash, true>
    : CXX14_HASHTABLE_EBO_ACCESS _Hashtable_ebo_helper<0, _H2>
    {
    protected:
      typedef _Hashtable_ebo_helper<0, _H2> __base_type;
      typedef _Hash_code_base<_Key, _Value, _ExtractKey,
			      _H1, _H2, _Hash, true> __hash_code_base;

      _Local_iterator_base()
      : _M_cur(0), _M_bucket(0), _M_bucket_count(0) { }
      _Local_iterator_base(const __hash_code_base& __base,
			   _Hash_node<_Value, true>* __p,
			   ::std::size_t __bkt, ::std::size_t __bkt_count)
      : __base_type(__base._M_h2()),
	_M_cur(__p), _M_bucket(__bkt), _M_bucket_count(__bkt_count) { }

      void
      _M_incr()
      {
	_M_cur = _M_cur->_M_next();
	if (_M_cur)
	  {
	    ::std::size_t __bkt
	      = __base_type::_S_get(*this)(_M_cur->_M_hash_code,
					   _M_bucket_count);
	    if (__bkt != _M_bucket)
	      _M_cur = 0;
	  }
      }

      _Hash_node<_Value, true>*  _M_cur;
      ::std::size_t _M_bucket;
      ::std::size_t _M_bucket_count;

    public:
      const void*
      _M_curr() const { return _M_cur; }  // for equality ops

      ::std::size_t
      _M_get_bucket() const { return _M_bucket; }  // for debug mode
    };

  // Partial specialization used when hash codes are not cached
  template<typename _Key, typename _Value, typename _ExtractKey,
	   typename _H1, typename _H2, typename _Hash>
    struct _Local_iterator_base<_Key, _Value, _ExtractKey,
				_H1, _H2, _Hash, false>
    : __hash_code_for_local_iter<_Key, _Value, _ExtractKey, _H1, _H2, _Hash>
    {
    protected:
      typedef _Hash_code_base<_Key, _Value, _ExtractKey,
			      _H1, _H2, _Hash, false> __hash_code_base;

      _Local_iterator_base() : _M_bucket_count(-1) { }

      _Local_iterator_base(const __hash_code_base& __base,
			   _Hash_node<_Value, false>* __p,
			   ::std::size_t __bkt, ::std::size_t __bkt_count)
      : _M_cur(__p), _M_bucket(__bkt), _M_bucket_count(__bkt_count)
      { _M_init(__base); }

      ~_Local_iterator_base()
      {
	if (_M_bucket_count != size_t(-1))
	  _M_destroy();
      }

      _Local_iterator_base(const _Local_iterator_base& __iter)
      : _M_cur(__iter._M_cur), _M_bucket(__iter._M_bucket),
        _M_bucket_count(__iter._M_bucket_count)
      {
	if (_M_bucket_count != size_t(-1))
	  _M_init(*__iter._M_h());
      }

      _Local_iterator_base&
      operator=(const _Local_iterator_base& __iter)
      {
	if (_M_bucket_count != size_t(-1))
	  _M_destroy();
	_M_cur = __iter._M_cur;
	_M_bucket = __iter._M_bucket;
	_M_bucket_count = __iter._M_bucket_count;
	if (_M_bucket_count != size_t(-1))
	  _M_init(*__iter._M_h());
	return *this;
      }

      void
      _M_incr()
      {
	_M_cur = _M_cur->_M_next();
	if (_M_cur)
	  {
	    ::std::size_t __bkt = this->_M_h()->_M_bucket_index(_M_cur,
							      _M_bucket_count);
	    if (__bkt != _M_bucket)
	      _M_cur = 0;
	  }
      }

      _Hash_node<_Value, false>*  _M_cur;
      ::std::size_t _M_bucket;
      ::std::size_t _M_bucket_count;

      void
      _M_init(const __hash_code_base& __base)
      { ::new(this->_M_h()) __hash_code_base(__base); }

      void
      _M_destroy() { this->_M_h()->~__hash_code_base(); }

    public:
      const void*
      _M_curr() const { return _M_cur; }  // for equality ops and debug mode

      ::std::size_t
      _M_get_bucket() const { return _M_bucket; }  // for debug mode
    };

  template<typename _Key, typename _Value, typename _ExtractKey,
	   typename _H1, typename _H2, typename _Hash, bool __cache>
    inline bool
    operator==(const _Local_iterator_base<_Key, _Value, _ExtractKey,
					  _H1, _H2, _Hash, __cache>& __x,
	       const _Local_iterator_base<_Key, _Value, _ExtractKey,
					  _H1, _H2, _Hash, __cache>& __y)
    { return __x._M_curr() == __y._M_curr(); }

  template<typename _Key, typename _Value, typename _ExtractKey,
	   typename _H1, typename _H2, typename _Hash, bool __cache>
    inline bool
    operator!=(const _Local_iterator_base<_Key, _Value, _ExtractKey,
					  _H1, _H2, _Hash, __cache>& __x,
	       const _Local_iterator_base<_Key, _Value, _ExtractKey,
					  _H1, _H2, _Hash, __cache>& __y)
    { return __x._M_curr() != __y._M_curr(); }

  /// local iterators
  template<typename _Key, typename _Value, typename _ExtractKey,
	   typename _H1, typename _H2, typename _Hash,
	   bool __constant_iterators, bool __cache>
    struct _Local_iterator
    : public _Local_iterator_base<_Key, _Value, _ExtractKey,
				  _H1, _H2, _Hash, __cache>
    {
    private:
      typedef _Local_iterator_base<_Key, _Value, _ExtractKey,
				   _H1, _H2, _Hash, __cache> __base_type;
      typedef typename __base_type::__hash_code_base __hash_code_base;
    public:
      typedef _Value					value_type;
      typedef typename cxx14::conditional<__constant_iterators,
					  const _Value*, _Value*>::type
						       pointer;
      typedef typename cxx14::conditional<__constant_iterators,
					  const _Value&, _Value&>::type
						       reference;
      typedef ::std::ptrdiff_t				difference_type;
      typedef forward_iterator_tag			iterator_category;

      _Local_iterator()
      { }

      _Local_iterator(const __hash_code_base& __base,
		      _Hash_node<_Value, __cache>* __p,
		      ::std::size_t __bkt, ::std::size_t __bkt_count)
	: __base_type(__base, __p, __bkt, __bkt_count)
      { }

      reference
      operator*() const
      { return this->_M_cur->_M_v(); }

      pointer
      operator->() const
      { return this->_M_cur->_M_valptr(); }

      _Local_iterator&
      operator++()
      {
	this->_M_incr();
	return *this;
      }

      _Local_iterator
      operator++(int)
      {
	_Local_iterator __tmp(*this);
	this->_M_incr();
	return __tmp;
      }
    };

  /// local const_iterators
  template<typename _Key, typename _Value, typename _ExtractKey,
	   typename _H1, typename _H2, typename _Hash,
	   bool __constant_iterators, bool __cache>
    struct _Local_const_iterator
    : public _Local_iterator_base<_Key, _Value, _ExtractKey,
				  _H1, _H2, _Hash, __cache>
    {
    private:
      typedef _Local_iterator_base<_Key, _Value, _ExtractKey,
				   _H1, _H2, _Hash, __cache> __base_type;
      typedef typename __base_type::__hash_code_base __hash_code_base;

    public:
      typedef _Value					value_type;
      typedef const _Value*				pointer;
      typedef const _Value&				reference;
      typedef ::std::ptrdiff_t				difference_type;
      typedef forward_iterator_tag			iterator_category;

      _Local_const_iterator()
      { }

      _Local_const_iterator(const __hash_code_base& __base,
			    _Hash_node<_Value, __cache>* __p,
			    ::std::size_t __bkt, ::std::size_t __bkt_count)
	: __base_type(__base, __p, __bkt, __bkt_count)
      { }

      _Local_const_iterator(const _Local_iterator<_Key, _Value, _ExtractKey,
						  _H1, _H2, _Hash,
						  __constant_iterators,
						  __cache>& __x)
	: __base_type(__x)
      { }

      reference
      operator*() const
      { return this->_M_cur->_M_v(); }

      pointer
      operator->() const
      { return this->_M_cur->_M_valptr(); }

      _Local_const_iterator&
      operator++()
      {
	this->_M_incr();
	return *this;
      }

      _Local_const_iterator
      operator++(int)
      {
	_Local_const_iterator __tmp(*this);
	this->_M_incr();
	return __tmp;
      }
    };

// ---------------------------------------------------------------------------
// __detail 名字别名：让上层（hashtable.hpp）能像 GCC 原文那样写
// `__detail::_Hash_node` / `__detail::_Local_iterator` 等限定名。
// cxx14 适配：GCC 的类型本来就在 std::__detail 里；本库为对外兼容
// （detail::container::_Identity 等）把定义放在 detail::container，这里用
// using 声明补一层 __detail 限定名，token 与 GCC 原文一致。（非 GCC 原文）
// ---------------------------------------------------------------------------
namespace __detail
{
  using ::cxx14::detail::container::_Hash_node;
  using ::cxx14::detail::container::_Hash_node_base;
  using ::cxx14::detail::container::_Node_iterator;
  using ::cxx14::detail::container::_Node_const_iterator;
  using ::cxx14::detail::container::_Local_iterator;
  using ::cxx14::detail::container::_Local_const_iterator;
  using ::cxx14::detail::container::_Hash_code_base;
  using ::cxx14::detail::container::_Equal_helper;
  using ::cxx14::detail::container::_Prime_rehash_policy;
  using ::cxx14::detail::container::_Hashtable_traits;
} // namespace __detail

// ---------------------------------------------------------------------------
// _Hashtable_base（GCC: bits/hashtable_policy.h，逐字保留）
// cxx14 适配：GCC 的 _H2/_Hash 是本类模板参数；本库 _Hashtable 固定
// H2=_Mod_range_hashing、H=_Default_ranged_hash，这里用 typedef 提供同名
// 标识符，使类体内 GCC 原文行 token 不变；模板参数因此少两个。
// ---------------------------------------------------------------------------
  /**
   *  Primary class template _Hashtable_base.
   *
   *  Helper class adding management of _Equal functor to
   *  _Hash_code_base type.
   *
   *  Base class templates are:
   *    - __detail::_Hash_code_base
   *    - __detail::_Hashtable_ebo_helper
   */
  template<typename _Key, typename _Value,
	   typename _ExtractKey, typename _Equal,
	   typename _H1, typename _Traits>
  struct _Hashtable_base
  /* cxx14 适配（MSVC）：_Mod_range_hashing / _Default_ranged_hash 经
     _Hash_code_base -> _Hashtable_ebo_helper<2, _H2> 的**私有继承**成为本类的
     间接私有基类；MSVC 19.51 对类作用域里这两个名字的非限定查找按 C2247
     （不可访问的私有基类）拒绝，GCC/Clang 会回退到命名空间作用域。这里显式
     限定到命名空间，两族编译器语义相同。 */
  : public _Hash_code_base<_Key, _Value, _ExtractKey, _H1,
			   ::cxx14::detail::container::_Mod_range_hashing,
			   ::cxx14::detail::container::_Default_ranged_hash,
			   _Traits::__hash_cached::value>,
    CXX14_HASHTABLE_EBO_ACCESS _Hashtable_ebo_helper<0, _Equal>
  {
  public:
    typedef ::cxx14::detail::container::_Mod_range_hashing _H2;
    typedef ::cxx14::detail::container::_Default_ranged_hash _Hash;

    typedef _Key					key_type;
    typedef _Value					value_type;
    typedef _Equal					key_equal;
    typedef ::std::size_t					size_type;
    typedef ::std::ptrdiff_t				difference_type;

    typedef _Traits __traits_type;
    typedef typename __traits_type::__hash_cached __hash_cached;
    typedef typename __traits_type::__constant_iterators __constant_iterators;
    typedef typename __traits_type::__unique_keys __unique_keys;

    typedef _Hash_code_base<_Key, _Value, _ExtractKey,
			    _H1, _H2, _Hash,
			    __hash_cached::value> __hash_code_base;

    typedef typename __hash_code_base::__hash_code __hash_code;
    typedef typename __hash_code_base::__node_type __node_type;

    typedef __detail::_Node_iterator<value_type,
				      __constant_iterators::value,
				      __hash_cached::value> iterator;

    typedef __detail::_Node_const_iterator<value_type,
					   __constant_iterators::value,
					   __hash_cached::value> const_iterator;

    typedef __detail::_Local_iterator<key_type, value_type,
				      _ExtractKey, _H1, _H2, _Hash,
				      __constant_iterators::value,
				      __hash_cached::value> local_iterator;

    typedef __detail::_Local_const_iterator<key_type,
					    value_type,
					    _ExtractKey, _H1, _H2, _Hash,
					    __constant_iterators::value,
					    __hash_cached::value>
      const_local_iterator;

    typedef typename cxx14::conditional<__unique_keys::value,
					 cxx14::pair<iterator, bool>,
					 iterator>::type __ireturn_type;
  private:
    typedef _Hashtable_ebo_helper<0, _Equal> _EqualEBO;
    typedef _Equal_helper<_Key, _Value, _ExtractKey, _Equal,
			  __hash_code, __hash_cached::value> _EqualHelper;

  protected:
    _Hashtable_base()
    { }
    _Hashtable_base(const _ExtractKey& __ex, const _H1& __h1, const _H2& __h2,
		    const _Hash& __hash, const _Equal& __eq)
    : __hash_code_base(__ex, __h1, __h2, __hash), _EqualEBO(__eq)
    { }

    bool
    _M_equals(const _Key& __k, __hash_code __c, __node_type* __n) const
    {
      return _EqualHelper::_S_equals(_M_eq(), this->_M_extract(),
				     __k, __c, __n);
    }

    void
    _M_swap(_Hashtable_base& __x)
    {
      __hash_code_base::_M_swap(__x);
      /* cxx14 适配：改回 GCC 6.4 原文的限定调用 `std::swap`。早期为适配
         MSVC 的延迟名字查找，此处写作 `using ::std::swap; swap(...)` 的
         非限定调用（本意是“保留用户自定义 swap 的 ADL 候选”）；但非限定
         调用会把实参的 ADL 关联命名空间也拉进候选：当键类型本身位于
         cxx14 命名空间（如 cxx14::type_index、cxx14::bitset<N>）时，
         `equal_to<Key>` 的模板实参使 cxx14 成为关联命名空间，于是
         “using 引入的 std::swap” 与 “ADL 找到的 cxx14::swap（move 模块的
         泛型类类型重载）” 都是可行模板 ⇒ 调用二义，导致
         unordered_map/unordered_set<type_index, ...> 的 swap() 与
         operator=（经 swap 实现）硬编译失败（12 编译器/ABI 全复现）。
         改回限定 ::std::swap 与 GCC 原文一致，也与同文件 _Hash_code_base
         各 _M_swap 重载的写法一致；_Equal 为用户自定义比较器类型时按
         std::swap 规则交换（GCC 上游同样如此，不走用户 swap ADL）。 */
      ::std::swap(_M_eq(), __x._M_eq());
    }

    const _Equal&
    _M_eq() const { return _EqualEBO::_S_cget(*this); }

    _Equal&
    _M_eq() { return _EqualEBO::_S_get(*this); }
  };

// ---------------------------------------------------------------------------
// _Hashtable_alloc（GCC: bits/hashtable_policy.h，逐字保留；
// C++11 variadic/auto/pointer_traits 改 C++98 定长 + 原始指针）
// ---------------------------------------------------------------------------
  /**
   * This type deals with all allocation and keeps an allocator instance through
   * inheritance to benefit from EBO when possible.
   */
  template<typename _NodeAlloc>
    struct _Hashtable_alloc : CXX14_HASHTABLE_EBO_ACCESS _Hashtable_ebo_helper<0, _NodeAlloc>
    {
    private:
      typedef _Hashtable_ebo_helper<0, _NodeAlloc> __ebo_node_alloc;
    public:
      typedef typename _NodeAlloc::value_type __node_type;
      typedef _NodeAlloc __node_alloc_type;
      // Use __gnu_cxx to benefit from _S_always_equal and al.
      typedef __alloc_traits<__node_alloc_type> __node_alloc_traits;

      typedef typename __node_type::value_type __value_type;
      typedef typename __alloc_rebind<__node_alloc_type, __value_type>::type
	__value_alloc_type;
      typedef allocator_traits<__value_alloc_type> __value_alloc_traits;

      typedef _Hash_node_base __node_base;
      typedef __node_base* __bucket_type;
      typedef typename __alloc_rebind<__node_alloc_type, __bucket_type>::type
	__bucket_alloc_type;
      typedef allocator_traits<__bucket_alloc_type> __bucket_alloc_traits;

      _Hashtable_alloc()
      { }
      _Hashtable_alloc(const _Hashtable_alloc& __a)
      : __ebo_node_alloc(__a._M_node_allocator()) { }

      _Hashtable_alloc(const _NodeAlloc& __a)
      : __ebo_node_alloc(__a)
      { }

      __node_alloc_type&
      _M_node_allocator()
      { return __ebo_node_alloc::_S_get(*this); }

      const __node_alloc_type&
      _M_node_allocator() const
      { return __ebo_node_alloc::_S_cget(*this); }

      // cxx14 适配：GCC 是 `template<typename... _Args> _M_allocate_node(...)`；
      // 本库 1 元路径先在栈上构造 value_type 再插入，节点分配只需拷贝构造
      // value（非 GCC 原文）。
      __node_type*
      _M_allocate_node(const __value_type& __v);

      // BUG-COMPOSITE-003 收尾：2 元就地构造路径（等价 GCC 变参形态）——
      // 直接用实参在节点内构造 value_type，无临时 value、无拷贝。tree 侧对应
      // _M_create_node(_Args&...)（已就地构造）；旧 hashtable 的 2 元 emplace
      // 先 value_type __v(a1,a2) 再 _M_allocate_node(__v) 拷贝，move-only 元素
      // （unordered_map 的 pair<const unique_ptr<...>, V> 键）因此不可用。
      // 失败（键已存在）由调用方销毁节点，std emplace 允许消耗实参。
      template<typename _A1, typename _A2>
	__node_type*
	_M_allocate_node(const _A1& __a1, const _A2& __a2);

      void
      _M_deallocate_node(__node_type* __n);

      // Deallocate the linked list of nodes pointed to by __n
      void
      _M_deallocate_nodes(__node_type* __n);

      __bucket_type*
      _M_allocate_buckets(::std::size_t __n);

      void
      _M_deallocate_buckets(__bucket_type*, ::std::size_t __n);
    };

  // Definitions of class template _Hashtable_alloc's out-of-line member
  // functions.
  template<typename _NodeAlloc>
    typename _Hashtable_alloc<_NodeAlloc>::__node_type*
    _Hashtable_alloc<_NodeAlloc>::_M_allocate_node(const __value_type& __v)
    {
      typename __node_alloc_traits::pointer __nptr
	= __node_alloc_traits::allocate(_M_node_allocator(), 1);
      // cxx14 适配：GCC 原文用 std::__addressof；本库同名函数在
      // cxx14::detail::container，必须限定调用——否则节点类型含 std 类型
      // （如 std::string）时 ADL 会同时找到 std::__addressof 而二义。
      __node_type* __n = ::cxx14::detail::container::__addressof(*__nptr);
      try
	{
	  __value_alloc_type __a(_M_node_allocator());
	  ::new ((void*)__n) __node_type;
	  __value_alloc_traits::construct(__a, __n->_M_valptr(), __v);
	  return __n;
	}
      catch(...)
	{
	  __node_alloc_traits::deallocate(_M_node_allocator(), __nptr, 1);
	  throw;
	}
    }

  template<typename _NodeAlloc>
    template<typename _A1, typename _A2>
    typename _Hashtable_alloc<_NodeAlloc>::__node_type*
    _Hashtable_alloc<_NodeAlloc>::_M_allocate_node(const _A1& __a1,
						   const _A2& __a2)
    {
      typename __node_alloc_traits::pointer __nptr
	= __node_alloc_traits::allocate(_M_node_allocator(), 1);
      __node_type* __n = ::cxx14::detail::container::__addressof(*__nptr);
      try
	{
	  __value_alloc_type __a(_M_node_allocator());
	  ::new ((void*)__n) __node_type;
	  __value_alloc_traits::construct(__a, __n->_M_valptr(), __a1, __a2);
	  return __n;
	}
      catch(...)
	{
	  __node_alloc_traits::deallocate(_M_node_allocator(), __nptr, 1);
	  throw;
	}
    }

  template<typename _NodeAlloc>
    void
    _Hashtable_alloc<_NodeAlloc>::_M_deallocate_node(__node_type* __n)
    {
      __value_alloc_type __a(_M_node_allocator());
      __value_alloc_traits::destroy(__a, __n->_M_valptr());
      __n->~__node_type();
      __node_alloc_traits::deallocate(_M_node_allocator(), __n, 1);
    }

  template<typename _NodeAlloc>
    void
    _Hashtable_alloc<_NodeAlloc>::_M_deallocate_nodes(__node_type* __n)
    {
      while (__n)
	{
	  __node_type* __tmp = __n;
	  __n = __n->_M_next();
	  _M_deallocate_node(__tmp);
	}
    }

  template<typename _NodeAlloc>
    typename _Hashtable_alloc<_NodeAlloc>::__bucket_type*
    _Hashtable_alloc<_NodeAlloc>::_M_allocate_buckets(::std::size_t __n)
    {
      __bucket_alloc_type __alloc(_M_node_allocator());

      typename __bucket_alloc_traits::pointer __ptr
	= __bucket_alloc_traits::allocate(__alloc, __n);
      __bucket_type* __p = ::cxx14::detail::container::__addressof(*__ptr);
      CXX14_BUILTIN_MEMSET(__p, 0, __n * sizeof(__bucket_type));
      return __p;
    }

  template<typename _NodeAlloc>
    void
    _Hashtable_alloc<_NodeAlloc>::_M_deallocate_buckets(__bucket_type* __bkts,
							::std::size_t __n)
    {
      __bucket_alloc_type __alloc(_M_node_allocator());
      __bucket_alloc_traits::deallocate(__alloc, __bkts, __n);
    }

  // -------------------------------------------------------------------------
  // 常用 key 提取器（GCC: bits/stl_function.h / bits/hashtable_policy.h）
  // cxx14 适配：GCC _Identity/_Select1st 是 C++11 完美转发函数对象；本库按
  // C++98 模板形态提供（公共容器以 _Identity<T>/_Select1st<pair<...>> 实例化，
  // 非 GCC 原文）。
  // -------------------------------------------------------------------------
  template <typename _Tp>
  struct _Identity
  {
    const _Tp&
    operator()(const _Tp& __x) const
    { return __x; }
  };

  template <typename _Pair>
  struct _Select1st
  {
    const typename _Pair::first_type&
    operator()(const _Pair& __x) const
    { return __x.first; }
  };

namespace __detail
{
  using ::cxx14::detail::container::_Hashtable_base;
  using ::cxx14::detail::container::_Hashtable_alloc;
} // namespace __detail

} // namespace container
} // namespace detail
} // namespace cxx14

#endif // CXX14_DETAIL_CONTAINER_HASHTABLE_POLICY_HPP
