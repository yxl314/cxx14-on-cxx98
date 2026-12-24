// Map implementation -*- C++ -*-

// 版权与许可 —— 本文件改造自 GCC 6.4 libstdc++ <对应 GCC 6.4 libstdc++ 头>（third_party 只读参考），
// 属 GNU ISO C++ Library 的衍生作品，版权与许可随原文件：
//
// Copyright (C) 2001-2016 Free Software Foundation, Inc.
//
// This file is part of the GNU ISO C++ Library.  This library is free
// software; you can redistribute it and/or modify it under the terms of the
// GNU General Public License as published by the Free Software Foundation;
// either version 3, or (at your option) any later version.
//
// This library is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU General Public License for more details.
//
// Under Section 7 of GPL version 3, you are granted additional permissions
// described in the GCC Runtime Library Exception, version 3.1, as published
// by the Free Software Foundation.
//
// You should have received a copy of the GNU General Public License and
// a copy of the GCC Runtime Library Exception along with this program;
// see the files COPYING3 and COPYING.RUNTIME respectively.  If not, see
// <http://www.gnu.org/licenses/>.
//
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
//

/** @file bits/stl_map.h
 *  This is an internal header file, included by other library headers.
 *  Do not attempt to use it directly. @headername{map}
 */

// cxx14/container/map.hpp —— std::map 的 C++98 改造版（GCC 6.4 源码拷贝改造）
//
// 来源：GCC 6.4 libstdc++ `bits/stl_map.h`（1371 行）；底层复用
// `detail/container/tree.hpp`（`_Rb_tree` / `_Select1st`），支撑层复用
// detail/container/*。保留 GCC 的类名、成员名 `_M_t`、公开接口顺序与文档注释结构。
//
// C++11/14/17 设施处理：右值引用（map&&、value_type&&）→ cxx14::tag<T> 载体 +
// cxx14::move（tag 移动构造/赋值 O(1) 接管树，源容器变为空；比较器/分配器状态随树
// swap 一起转移）；变参模板 emplace/emplace_hint → 0~8 元定长重载，转发给 `_Rb_tree`
// 的 `_M_emplace_unique` / `_M_emplace_hint_unique`（tree 内部先构造
// `pair<const Key,T>` 再插入）；constexpr/noexcept/=delete/using 别名/auto/decltype →
// 按 C++98 改写；initializer_list、C++17 insert_or_assign/try_emplace/take/merge/
// node handle、C++20 contains/erase_if 不实现（见 docs/cxx14差分-02-STL.md）；
// C++14 透明查找（is_transparent）已实现：比较器带嵌套 `is_transparent` typedef 时，
// find/count/lower_bound/upper_bound/equal_range 的成员模板经 SFINAE 启用（C++98 用
// sizeof 探针 + enable_if 等价实现），底层走 detail/container/tree.hpp 的 _M_*_tr
// 助手。
//
// 公开接口保持 C++14 map 面：构造族、赋值、get_allocator、at/operator[]、
// begin..crend、empty/size/max_size、clear/insert/emplace/emplace_hint/erase/
// swap、count/find/equal_range/lower_bound/upper_bound、key_comp/value_comp、
// 六个比较运算符（非成员）。
//
// 本文件属于容器模块内部细头：只允许通过 <cxx14/container/container.hpp>
// 或伞头 <cxx14/cxx14.hpp> 使用。
#ifndef CXX14_CONTAINER_MAP_HPP
#define CXX14_CONTAINER_MAP_HPP 1


#include <cxx14/detail/platform/compiler/noexcept_spec.hpp>

#include <cstddef>
#include <stdexcept>

#include <cxx14/detail/container/throw_helpers.hpp>
#include <cxx14/type_traits/type_traits.hpp>
#include <cxx14/move/move.hpp>
#include <cxx14/variadic/variadic.hpp>

#include <cxx14/detail/container/allocator.hpp>
#include <cxx14/detail/container/memory.hpp>
#include <cxx14/detail/container/iterator.hpp>
#include <cxx14/detail/container/algorithm.hpp>
#include <cxx14/detail/container/pair.hpp>
#include <cxx14/detail/container/functional.hpp>
#include <cxx14/detail/container/hashtable_policy.hpp>
#include <cxx14/detail/container/tree.hpp>

namespace cxx14
{

// GCC 源在 std 命名空间内直接使用 size_t/ptrdiff_t。
using ::std::size_t;
using ::std::ptrdiff_t;

/**
 *  @brief A standard container made up of (key,value) pairs, which can be
 *  retrieved based on a key, in logarithmic time.
 *
 *  @ingroup associative_containers
 *
 *  @tparam _Key  Type of key objects.
 *  @tparam _Tp  Type of mapped objects.
 *  @tparam _Compare  Comparison function object type, defaults to less<_Key>.
 *  @tparam _Alloc  Allocator type, defaults to
 *                  allocator<pair<const _Key, _Tp> >.
 *
 *  Meets the requirements of a container, a reversible container, and an
 *  associative container (using unique keys).  For a map<Key,T> the key_type
 *  is Key, the mapped_type is T, and the value_type is pair<const Key,T>.
 *
 *  Maps support bidirectional iterators.
 *
 *  The private tree data is declared exactly the same way for map and
 *  multimap; the distinction is made entirely in how the tree functions are
 *  called (*_unique versus *_equal, same as the standard).
 */
template<typename _Key, typename _Tp,
	 typename _Compare = cxx14::less<_Key>,
	 typename _Alloc = detail::container::allocator<pair<const _Key, _Tp> > >
  class map
  {
  public:
    typedef _Key                                          key_type;
    typedef _Tp                                           mapped_type;
    typedef pair<const _Key, _Tp>                         value_type;
    typedef _Compare                                      key_compare;
    typedef _Alloc                                        allocator_type;

  public:
    class value_compare
    {
      friend class map<_Key, _Tp, _Compare, _Alloc>;
    protected:
      _Compare comp;

      value_compare(_Compare __c)
      : comp(__c) { }

    public:
      // 1.1.10 P0：C++14 [map.overview] 的 value_compare 说明与 GCC 6.4
      // bits/stl_map.h:114-127（经 binary_function 基类）提供三个参数/结果别名；
      // 本库按 C++14 公开面直接给出 typedef，不引入 binary_function 基类。
      typedef value_type first_argument_type;
      typedef value_type second_argument_type;
      typedef bool result_type;

      bool operator()(const value_type& __x, const value_type& __y) const
      { return comp(__x.first, __y.first); }
    };

  private:
    /// This turns a red-black tree into a [multi]map.
    typedef typename detail::container::__alloc_rebind<_Alloc,
						       value_type>::type
      _Pair_alloc_type;

    typedef detail::container::_Rb_tree<key_type, value_type,
					detail::container::_Select1st<value_type>,
					key_compare, _Pair_alloc_type> _Rep_type;

    /// The actual tree structure.
    _Rep_type _M_t;

    typedef detail::container::__alloc_traits<_Pair_alloc_type> _Alloc_traits;

  public:
    // many of these are overridden later, but we keep GCC's typedef order
    typedef typename _Alloc_traits::pointer            pointer;
    typedef typename _Alloc_traits::const_pointer      const_pointer;
    typedef value_type& reference;
    typedef const value_type& const_reference;
    typedef typename _Rep_type::iterator               iterator;
    typedef typename _Rep_type::const_iterator         const_iterator;
    typedef typename _Rep_type::size_type              size_type;
    typedef typename _Rep_type::difference_type        difference_type;
    typedef typename _Rep_type::reverse_iterator       reverse_iterator;
    typedef typename _Rep_type::const_reverse_iterator const_reverse_iterator;

    // [23.3.1.1] construct/copy/destroy
    // (get_allocator() is also listed in this section)

    /**
     *  @brief  Default constructor creates no elements.
     */
    map()
    : _M_t() { }

    /**
     *  @brief  Creates a %map with no elements.
     *  @param  __comp  A comparison object.
     *  @param  __a  An allocator object.
     */
    explicit
    map(const _Compare& __comp,
	const allocator_type& __a = allocator_type())
    : _M_t(__comp, _Pair_alloc_type(__a)) { }

    /// Allocator-extended default constructor（C++14 `map(const allocator_type&)`）。
    explicit
    map(const allocator_type& __a)
    : _M_t(_Pair_alloc_type(__a)) { }

    /**
     *  @brief  %Map copy constructor.
     *  @param  __x  A %map of identical element and allocator types.
     */
    map(const map& __x)
    : _M_t(__x._M_t) { }

    /**
     *  @brief C++14 map(map&&) 的 C++98 载体形态。
     *
     *  O(1) 接管源树；allocator 按 C++14 [container.requirements] 由源
     *  **移动构造**（有状态分配器必须传播）。
     *  实现委托 _Rb_tree 的 tag 移动构造（移动 key_comp + Node_allocator）。
     */
    map(const cxx14::tag<map>& __x)
    : _M_t(cxx14::move(__x.get()._M_t)) { }

    /**
     *  @brief Allocator-extended copy constructor（C++14
     *  `map(const map&, const Allocator&)`）。
     *
     *  用传入的 `__a` 逐元素复制到新节点（O(n)），比较器从源复制；
     *  `get_allocator() == __a`。C++14 [map.cons] 要求。
     */
    map(const map& __x, const allocator_type& __a)
    : _M_t(__x.key_comp(), _Pair_alloc_type(__a))
    { _M_t._M_insert_unique(__x.begin(), __x.end()); }

    /**
     *  @brief C++14 `map(map&&, const Allocator&)` 的 C++98 载体形态。
     *
     *  allocator 相等 → O(1) 接管源红黑树（源变空）；不等 → 用传入的
     *  `__a` 逐元素复制重建节点后清空源——源节点由源 allocator 释放，
     *  禁止跨 allocator deallocate 的 UB。判据=运行期 allocator 相等性
     *  （非 is_always_equal 近似）。
     */
    map(const cxx14::tag<map>& __x, const allocator_type& __a)
    : _M_t(__x.get().key_comp(), _Pair_alloc_type(__a))
    {
      if (allocator_type(__x.get()._M_t.get_allocator()) == __a)
	_M_t.swap(__x.get()._M_t);
      else
	{
	  _M_t._M_insert_unique(__x.get().begin(), __x.get().end());
	  __x.get().clear();
	}
    }

    /**
     *  @brief C++14 [map.cons] 分配器扩展范围构造：用 __a 分配节点，
     *  比较器取默认值。
     */
    template<typename _InputIterator>
      map(_InputIterator __first, _InputIterator __last,
	  const allocator_type& __a)
      : _M_t(_Compare(), _Pair_alloc_type(__a))
      { _M_t._M_insert_unique(__first, __last); }

    /**
     *  @brief  Builds a %map from a range.
     *  @param  __first  An input iterator.
     *  @param  __last  An input iterator.
     *
     *  Create a %map consisting of copies of the elements from
     *  [__first,__last).  This is linear in N if the range is
     *  already sorted, and NlogN otherwise (where N is
     *  distance(__first,__last)).
     */
    template<typename _InputIterator>
      map(_InputIterator __first, _InputIterator __last)
      : _M_t()
      { _M_t._M_insert_unique(__first, __last); }

    /**
     *  @brief  Builds a %map from a range.
     *  @param  __first  An input iterator.
     *  @param  __last  An input iterator.
     *  @param  __comp  A comparison functor.
     *  @param  __a  An allocator object.
     */
    template<typename _InputIterator>
      map(_InputIterator __first, _InputIterator __last,
	  const _Compare& __comp,
	  const allocator_type& __a = allocator_type())
      : _M_t(__comp, _Pair_alloc_type(__a))
      { _M_t._M_insert_unique(__first, __last); }

    /**
     *  @brief  %Map assignment operator.
     *  @param  __x  A %map of identical element and allocator types.
     *
     *  All the elements of @a __x are copied, but unlike the copy
     *  constructor, the allocator object is not copied.
     */
    map&
    operator=(const map& __x)
    {
      _M_t = __x._M_t;
      return *this;
    }

    /**
     *  @brief C++14 operator=(map&&) 的 C++98 载体形态。
     *
     *  委托 _Rb_tree::operator=(tag) 的 POCMA 分派：
     *  - propagate_on_container_move_assignment=true 或 allocator 相等 → O(1) 接管；
     *  - false 且不相等 → 用**目标 allocator** 重建节点后释放源节点
     *    （源节点由源 allocator 释放，有状态分配器不串用）。
     *  自 tag 赋值按 C++14 未指定行为，本库落为安全 no-op。
     */
    map&
    operator=(const cxx14::tag<map>& __x)
    {
      if (&__x.get() != this)
	_M_t = cxx14::move(__x.get()._M_t);
      return *this;
    }

    // C++98 不能给函数模板写默认模板实参：initializer_list 构造/赋值不实现。
    // C++17 get_allocator 无变化。

    /// Get a copy of the memory allocation object.
    allocator_type
    get_allocator() const CXX14_DETAIL_NOEXCEPT
    { return allocator_type(_M_t.get_allocator()); }

    // iterators

    /**
     *  Returns a read/write iterator that points to the first pair in the
     *  %map.  Iteration is done in ascending order according to the keys.
     */
    iterator
    begin() CXX14_DETAIL_NOEXCEPT
    { return _M_t.begin(); }

    /**
     *  Returns a read/write iterator that points one past the last
     *  pair in the %map.  Iteration is done in ascending order
     *  according to the keys.
     */
    iterator
    end() CXX14_DETAIL_NOEXCEPT
    { return _M_t.end(); }

    /**
     *  Returns a read/write reverse iterator that points to the last
     *  pair in the %map.  Iteration is done in descending order
     *  according to the keys.
     */
    reverse_iterator
    rbegin() CXX14_DETAIL_NOEXCEPT
    { return _M_t.rbegin(); }

    /**
     *  Returns a read/write reverse iterator that points to the last
     *  pair in the %map.  Iteration is done in descending order
     *  according to the keys.
     */
    reverse_iterator
    rend() CXX14_DETAIL_NOEXCEPT
    { return _M_t.rend(); }

    /// Returns a read-only (constant) iterator that points to the first pair
    /// in the %map.  Iteration is done in ascending order according to the
    /// keys.
    const_iterator
    begin() const CXX14_DETAIL_NOEXCEPT
    { return _M_t.begin(); }

    /// Returns a read-only (constant) iterator that points one past the last
    /// pair in the %map.  Iteration is done in ascending order according to
    /// the keys.
    const_iterator
    end() const CXX14_DETAIL_NOEXCEPT
    { return _M_t.end(); }

    /// Returns a read-only (constant) reverse iterator that points to the
    /// last pair in the %map.  Iteration is done in descending order
    /// according to the keys.
    const_reverse_iterator
    rbegin() const CXX14_DETAIL_NOEXCEPT
    { return _M_t.rbegin(); }

    /// Returns a read-only (constant) reverse iterator that points to the
    /// last pair in the %map.  Iteration is done in descending order
    /// according to the keys.
    const_reverse_iterator
    rend() const CXX14_DETAIL_NOEXCEPT
    { return _M_t.rend(); }

    // C++14 cbegin/cend/crbegin/crend（C++98 改造：对应 const 重载）。
    const_iterator
    cbegin() const CXX14_DETAIL_NOEXCEPT
    { return _M_t.begin(); }

    const_iterator
    cend() const CXX14_DETAIL_NOEXCEPT
    { return _M_t.end(); }

    const_reverse_iterator
    crbegin() const CXX14_DETAIL_NOEXCEPT
    { return _M_t.rbegin(); }

    const_reverse_iterator
    crend() const CXX14_DETAIL_NOEXCEPT
    { return _M_t.rend(); }

    // capacity

    /// Returns true if the %map is empty.  (Thus begin() would equal end().)
    bool
    empty() const CXX14_DETAIL_NOEXCEPT
    { return _M_t.empty(); }

    /// Returns the size of the %map.
    size_type
    size() const CXX14_DETAIL_NOEXCEPT
    { return _M_t.size(); }

    /// Returns the maximum size of the %map.
    size_type
    max_size() const CXX14_DETAIL_NOEXCEPT
    { return _M_t.max_size(); }

    // [23.3.1.2] element access

    /**
     *  @brief  Subscript ( @c [] ) access to %map data.
     *  @param  __k  The key for which data should be retrieved.
     *  @return  A reference to the data of the (key,data) %pair.
     *
     *  Allows for easy lookup with the subscript ( @c [] )
     *  operator.  Returns data associated with the key specified in
     *  subscript.  If the key does not exist, a pair with that key
     *  is created using default values, which is then returned.
     *
     *  Lookup requires logarithmic time.
     */
    mapped_type&
    operator[](const key_type& __k)
    {
      iterator __i = lower_bound(__k);
      // __i->first is greater than or equivalent to __k.
      if (__i == end() || key_comp()(__k, (*__i).first))
	__i = _M_default_emplace(__k,
	    cxx14::integral_constant<bool,
	      cxx14::move_detail::has_tag_ctor<mapped_type>::value != 0>());
      return (*__i).second;
    }

  private:
    // operator[] 的“缺省 mapped 值”插入（R3 修复）：
    // GCC 6.4 的 operator[] 写 `insert(__i, value_type(__k, mapped_type()))`，
    // 在 C++14 里 value_type 的移动/转发构造可用；C++98 的 pair 只有
    // (const&, const&) 拷贝构造与 tag 载体构造，对 move-only 的 mapped_type
    // （如 unique_ptr）会硬错。这里 mapped_type 有 tag 移动入口时先默认构造
    // 局部对象、再按 tag 在树节点内就地搬移构造，元素自身 0 次拷贝；否则
    // 退回拷贝形态（mapped_type 须可拷贝，与 C++98 语义一致）。
    iterator
    _M_default_emplace(const key_type& __k, cxx14::true_type)
    {
      mapped_type __v;
      return _M_t._M_emplace_unique(__k, cxx14::move(__v)).first;
    }

    iterator
    _M_default_emplace(const key_type& __k, cxx14::false_type)
    { return _M_t._M_insert_unique(value_type(__k, mapped_type())).first; }

    // operator[] 的“缺省 mapped 值”插入（键已按 tag 就地搬移形态）：
    // 键走 tag、mapped_type 有 tag 入口时两者都就地搬移；mapped_type 无 tag
    // 入口时按拷贝缺省值（键仍搬移）。
    iterator
    _M_subscript_tag_value(const cxx14::tag<key_type>& __k, cxx14::true_type)
    {
      mapped_type __v;
      return _M_t._M_emplace_unique(__k, cxx14::move(__v)).first;
    }

    iterator
    _M_subscript_tag_value(const cxx14::tag<key_type>& __k, cxx14::false_type)
    { return _M_t._M_emplace_unique(__k, mapped_type()).first; }

    // operator[](tag<key_type>) 的两条形态：键类型有 tag 就地移动入口时按 tag
    // 构造（move-only 键可用）；否则退回拷贝（见 operator[] 注释）。
    mapped_type&
    _M_subscript_tag(const cxx14::tag<key_type>& __k, cxx14::true_type)
    {
      iterator __i = lower_bound(__k.get());
      if (__i == end() || key_comp()(__k.get(), (*__i).first))
	__i = _M_subscript_tag_value(__k,
	    cxx14::integral_constant<bool,
	      cxx14::move_detail::has_tag_ctor<mapped_type>::value != 0>());
      return (*__i).second;
    }

    mapped_type&
    _M_subscript_tag(const cxx14::tag<key_type>& __k, cxx14::false_type)
    { return (*this)[__k.get()]; }

  public:
    /** C++14 operator[](key_type&&) 的 C++98 载体形态。
        先查重、未命中再按 tag 就地构造插入（不拷贝 key，语义与 std 的
        try_emplace 一致：键已存在时不消耗实参）。
        key_type 无 tag 移动入口（如 int 等平凡类型）时退回拷贝形态：此时
        “移动”本就是拷贝，tag 载体只是显式左值化。 */
    mapped_type&
    operator[](const cxx14::tag<key_type>& __k)
    {
      // 用 pair 层的 tag 构造判定：无 __is_constructible 内建的
      // 老编译器（GCC 4.4–5.4 / 老 Clang）上 is_constructible 的跨类型源
      // 近似会把 explicit tag 构造判假 → 这里会退回“拷贝 key”形态，
      // move-only 键硬错。pair::detail::__pair_tag_constructible 按直接
      // 初始化语义判定（与 pair 的 tag 转发构造同一判据）。
      return _M_subscript_tag(
	  __k, cxx14::integral_constant<
		   bool,
		   cxx14::detail::__pair_tag_constructible<const key_type,
							   key_type>::value>());
    }

    /**
     *  @brief  Access to %map data.
     *  @param  __k  The key for which data should be retrieved.
     *  @return  A reference to the data whose key is equivalent to @a __k, if
     *           such a data is present in the %map.
     *  @throw  std::out_of_range  If no such data is present.
     */
    mapped_type&
    at(const key_type& __k)
    {
      iterator __i = lower_bound(__k);
      if (__i == end() || key_comp()(__k, (*__i).first))
	::cxx14::detail::container::__throw_out_of_range("map::at");
      return (*__i).second;
    }

    const mapped_type&
    at(const key_type& __k) const
    {
      const_iterator __i = lower_bound(__k);
      if (__i == end() || key_comp()(__k, (*__i).first))
	::cxx14::detail::container::__throw_out_of_range("map::at");
      return (*__i).second;
    }

    // modifiers

    /**
     *  @brief Attempts to insert a std::pair into the %map.
     *  @param __x Pair to be inserted (see std::make_pair for easy creation
     *	     of pairs).
     *  @return A pair, of which the first element is an iterator that points
     *          to the possibly inserted pair, and the second is a bool that
     *          is true if the pair was actually inserted.
     *
     *  Insertion requires logarithmic time.
     */
    pair<iterator, bool>
    insert(const value_type& __x)
    { return _M_t._M_insert_unique(__x); }

    /** C++14 insert(value_type&&) 的 C++98 载体形态。 */
    pair<iterator, bool>
    insert(const cxx14::tag<value_type>& __x)
    { return _M_t._M_insert_unique(__x.get()); }

    /** C++98 互操作构造入口：C++98 的 std::make_pair
        返回 std::pair（与 cxx14::pair 是不同类型），`m.insert(std::make_pair(
        cxx14::move(k), v))` 是 C++14 惯用法；两元素转发到 emplace 节点内就地
        构造，move-only 键经 tag 载体（std::pair<tag<K>, V>）可用。
        注：C++14 的 insert(value_type&&) 在 C++98 无法用左/右值区分，
        move-only 键的 value_type 临时量仍请用 tag 载体接口。 */
    template<typename _U1, typename _U2>
      pair<iterator, bool>
      insert(const ::std::pair<_U1, _U2>& __x)
      { return emplace(__x.first, __x.second); }

    /** C++98 互操作构造入口（R3）：cxx14::make_pair 返回 cxx14::pair（与
        std::pair 不同型），元素可为 tag 载体（cxx14::move 的结果）。两元素
        转发到 emplace 在树节点内就地构造 value_type；**不得**经 pair 的
        转换构造——move-only 的 mapped value 会在转换构造的 SFINAE 探测里
        硬错。C++14 的 insert(value_type&&) 在 C++98 无法区分左/右值，本模板
        即其“转发形态”等价入口。 */
    template<typename _U1, typename _U2>
      pair<iterator, bool>
      insert(const cxx14::pair<_U1, _U2>& __x)
      { return emplace(__x.first, __x.second); }

    /**
     *  @brief Attempts to insert a std::pair into the %map.
     *  @param  __position  An iterator that serves as a hint as to where the
     *                    pair should be inserted.
     *  @param  __x  Pair to be inserted (see std::make_pair for easy creation
     *               of pairs).
     *  @return An iterator that points to the element with key of
     *           @a __x (may or may not be the %pair passed in).
     *
     *  Insertion requires logarithmic time (if the hint is not taken).
     */
    iterator
    insert(iterator __position, const value_type& __x)
    { return _M_t._M_insert_unique_(__position, __x); }

    iterator
    insert(const_iterator __position, const value_type& __x)
    { return _M_t._M_insert_unique_(__position, __x); }

    /** C++14 insert(const_iterator, value_type&&) 的 C++98 载体形态。 */
    iterator
    insert(const_iterator __position, const cxx14::tag<value_type>& __x)
    { return _M_t._M_insert_unique_(__position, __x.get()); }

    /**
     *  @brief Template function that attempts to insert a range of elements.
     *  @param  __first  Iterator pointing to the start of the range to be
     *                   inserted.
     *  @param  __last  Iterator pointing to the end of the range.
     *
     *  Complexity similar to that of the range constructor.
     */
    template<typename _InputIterator>
      void
      insert(_InputIterator __first, _InputIterator __last)
      { _M_t._M_insert_unique(__first, __last); }

    // C++17 insert_or_assign/try_emplace 不实现（依赖 node handle 语义）。

    /**
     *  @brief Attempts to build and insert a std::pair into the %map.
     *
     *  @param __args  Arguments used to generate a new pair instance.
     *  @return A pair, of which the first element is an iterator that points
     *          to the possibly inserted pair, and the second is a bool that
     *          is true if the pair was actually inserted.
     *
     *  This function attempts to build and insert a (key,value) %pair into
     *  the %map.  A %map relies on unique keys and thus a %pair is only
     *  inserted if its first element (the key) is not already present in the
     *  %map.
     *
     *  Insertion requires logarithmic time.
     */
    pair<iterator, bool>
    emplace()
    { return _M_t._M_emplace_unique(); }

    template<typename _A1>
      pair<iterator, bool>
      emplace(const _A1& __a1)
      { return _M_t._M_emplace_unique(__a1); }

    template<typename _A1, typename _A2>
      pair<iterator, bool>
      emplace(const _A1& __a1, const _A2& __a2)
      { return _M_t._M_emplace_unique(__a1, __a2); }

    template<typename _A1, typename _A2, typename _A3>
      pair<iterator, bool>
      emplace(const _A1& __a1, const _A2& __a2, const _A3& __a3)
      {
	// pair<const Key,T> 不支持 3 元以上直接构造：首参为 key，其余构造
	// mapped_type，再按 C++98 值语义插入（与 GCC piecewise emplace 可观察
	// 结果一致；移动构造缺失导致的额外拷贝见对齐文档）。
	value_type __v(__a1, mapped_type(__a2, __a3));
	return _M_t._M_insert_unique(__v);
      }

    template<typename _A1, typename _A2, typename _A3, typename _A4>
      pair<iterator, bool>
      emplace(const _A1& __a1, const _A2& __a2, const _A3& __a3,
	      const _A4& __a4)
      {
	value_type __v(__a1, mapped_type(__a2, __a3, __a4));
	return _M_t._M_insert_unique(__v);
      }

    template<typename _A1, typename _A2, typename _A3, typename _A4,
	     typename _A5>
      pair<iterator, bool>
      emplace(const _A1& __a1, const _A2& __a2, const _A3& __a3,
	      const _A4& __a4, const _A5& __a5)
      {
	value_type __v(__a1, mapped_type(__a2, __a3, __a4, __a5));
	return _M_t._M_insert_unique(__v);
      }

    template<typename _A1, typename _A2, typename _A3, typename _A4,
	     typename _A5, typename _A6>
      pair<iterator, bool>
      emplace(const _A1& __a1, const _A2& __a2, const _A3& __a3,
	      const _A4& __a4, const _A5& __a5, const _A6& __a6)
      {
	value_type __v(__a1, mapped_type(__a2, __a3, __a4, __a5, __a6));
	return _M_t._M_insert_unique(__v);
      }

    template<typename _A1, typename _A2, typename _A3, typename _A4,
	     typename _A5, typename _A6, typename _A7>
      pair<iterator, bool>
      emplace(const _A1& __a1, const _A2& __a2, const _A3& __a3,
	      const _A4& __a4, const _A5& __a5, const _A6& __a6,
	      const _A7& __a7)
      {
	value_type __v(__a1,
		       mapped_type(__a2, __a3, __a4, __a5, __a6, __a7));
	return _M_t._M_insert_unique(__v);
      }

    template<typename _A1, typename _A2, typename _A3, typename _A4,
	     typename _A5, typename _A6, typename _A7, typename _A8>
      pair<iterator, bool>
      emplace(const _A1& __a1, const _A2& __a2, const _A3& __a3,
	      const _A4& __a4, const _A5& __a5, const _A6& __a6,
	      const _A7& __a7, const _A8& __a8)
      {
	value_type __v(
	  __a1, mapped_type(__a2, __a3, __a4, __a5, __a6, __a7, __a8));
	return _M_t._M_insert_unique(__v);
      }

    /**
     *  @brief Attempts to build and insert a std::pair into the %map.
     *  @param  __position  An iterator that serves as a hint as to where the
     *                    pair should be inserted.
     *  @param __args  Arguments used to generate a new pair instance.
     *  @return An iterator that points to the element with key of the
     *          pair built from @a __args (may or may not be that pair).
     */
    iterator
    emplace_hint(const_iterator __position)
    { return _M_t._M_emplace_hint_unique(__position); }

    template<typename _A1>
      iterator
      emplace_hint(const_iterator __position, const _A1& __a1)
      { return _M_t._M_emplace_hint_unique(__position, __a1); }

    template<typename _A1, typename _A2>
      iterator
      emplace_hint(const_iterator __position, const _A1& __a1,
		   const _A2& __a2)
      { return _M_t._M_emplace_hint_unique(__position, __a1, __a2); }

    template<typename _A1, typename _A2, typename _A3>
      iterator
      emplace_hint(const_iterator __position, const _A1& __a1, const _A2& __a2, const _A3& __a3)
      {
	value_type __v(__a1, mapped_type(__a2, __a3));
	return _M_t._M_insert_unique_(__position, __v);
      }

    template<typename _A1, typename _A2, typename _A3, typename _A4>
      iterator
      emplace_hint(const_iterator __position, const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4)
      {
	value_type __v(__a1, mapped_type(__a2, __a3, __a4));
	return _M_t._M_insert_unique_(__position, __v);
      }

    template<typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
      iterator
      emplace_hint(const_iterator __position, const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5)
      {
	value_type __v(__a1, mapped_type(__a2, __a3, __a4, __a5));
	return _M_t._M_insert_unique_(__position, __v);
      }

    template<typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
      iterator
      emplace_hint(const_iterator __position, const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6)
      {
	value_type __v(__a1, mapped_type(__a2, __a3, __a4, __a5, __a6));
	return _M_t._M_insert_unique_(__position, __v);
      }

    template<typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
      iterator
      emplace_hint(const_iterator __position, const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6, const _A7& __a7)
      {
	value_type __v(__a1, mapped_type(__a2, __a3, __a4, __a5, __a6, __a7));
	return _M_t._M_insert_unique_(__position, __v);
      }

    template<typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
      iterator
      emplace_hint(const_iterator __position, const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6, const _A7& __a7, const _A8& __a8)
      {
	value_type __v(__a1, mapped_type(__a2, __a3, __a4, __a5, __a6, __a7, __a8));
	return _M_t._M_insert_unique_(__position, __v);
      }

    // ===== C++98 扩展（B8）：emplace 非 const 左值引用档 =====
    // 与既有 const& 档并存：非常量左值优先绑定本组重载，实参按非 const
    // 左值引用原样转发；1~2 元在树节点内就地构造 pair，3~8 元按
    // pair<const Key, T> 的 C++98 构造边界走“先构造 value_type 再插入”。
    // const 左值/临时量仍走 const& 档。
    template<typename _A1>
      pair<iterator, bool>
      emplace(_A1& __a1)
	{ return _M_t._M_emplace_unique(__a1); }

    template<typename _A1, typename _A2>
      pair<iterator, bool>
      emplace(_A1& __a1, _A2& __a2)
	{ return _M_t._M_emplace_unique(__a1, __a2); }

    template<typename _A1, typename _A2, typename _A3>
      pair<iterator, bool>
      emplace(_A1& __a1, _A2& __a2, _A3& __a3)
      {
	value_type __v(__a1, mapped_type(__a2, __a3));
	return _M_t._M_insert_unique(__v);
      }

    template<typename _A1, typename _A2, typename _A3, typename _A4>
      pair<iterator, bool>
      emplace(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4)
      {
	value_type __v(__a1, mapped_type(__a2, __a3, __a4));
	return _M_t._M_insert_unique(__v);
      }

    template<typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
      pair<iterator, bool>
      emplace(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5)
      {
	value_type __v(__a1,
		       mapped_type(__a2, __a3, __a4, __a5));
	return _M_t._M_insert_unique(__v);
      }

    template<typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
      pair<iterator, bool>
      emplace(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5,
              _A6& __a6)
      {
	value_type __v(__a1,
		       mapped_type(__a2, __a3, __a4, __a5, __a6));
	return _M_t._M_insert_unique(__v);
      }

    template<typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
      pair<iterator, bool>
      emplace(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5,
              _A6& __a6, _A7& __a7)
      {
	value_type __v(__a1,
		       mapped_type(__a2, __a3, __a4, __a5, __a6, __a7));
	return _M_t._M_insert_unique(__v);
      }

    template<typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
      pair<iterator, bool>
      emplace(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5,
              _A6& __a6, _A7& __a7, _A8& __a8)
      {
	value_type __v(__a1,
		       mapped_type(__a2, __a3, __a4, __a5, __a6, __a7, __a8));
	return _M_t._M_insert_unique(__v);
      }

    template<typename _A1>
      iterator
      emplace_hint(const_iterator __position, _A1& __a1)
	{ return _M_t._M_emplace_hint_unique(__position, __a1); }

    template<typename _A1, typename _A2>
      iterator
      emplace_hint(const_iterator __position, _A1& __a1,
		   _A2& __a2)
	{ return _M_t._M_emplace_hint_unique(__position, __a1, __a2); }

    template<typename _A1, typename _A2, typename _A3>
      iterator
      emplace_hint(const_iterator __position, _A1& __a1, _A2& __a2, _A3& __a3)
      {
	value_type __v(__a1, mapped_type(__a2, __a3));
	return _M_t._M_insert_unique_(__position, __v);
      }

    template<typename _A1, typename _A2, typename _A3, typename _A4>
      iterator
      emplace_hint(const_iterator __position, _A1& __a1, _A2& __a2,
                                              _A3& __a3, _A4& __a4)
      {
	value_type __v(__a1, mapped_type(__a2, __a3, __a4));
	return _M_t._M_insert_unique_(__position, __v);
      }

    template<typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
      iterator
      emplace_hint(const_iterator __position, _A1& __a1, _A2& __a2,
                                              _A3& __a3, _A4& __a4, _A5& __a5)
      {
	value_type __v(__a1, mapped_type(__a2, __a3, __a4, __a5));
	return _M_t._M_insert_unique_(__position, __v);
      }

    template<typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
      iterator
      emplace_hint(const_iterator __position, _A1& __a1, _A2& __a2,
                                              _A3& __a3, _A4& __a4,
                                              _A5& __a5, _A6& __a6)
      {
	value_type __v(__a1, mapped_type(__a2, __a3, __a4, __a5, __a6));
	return _M_t._M_insert_unique_(__position, __v);
      }

    template<typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
      iterator
      emplace_hint(const_iterator __position, _A1& __a1, _A2& __a2,
                                              _A3& __a3, _A4& __a4,
                                              _A5& __a5, _A6& __a6, _A7& __a7)
      {
	value_type __v(__a1, mapped_type(__a2, __a3, __a4, __a5, __a6, __a7));
	return _M_t._M_insert_unique_(__position, __v);
      }

    template<typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
      iterator
      emplace_hint(const_iterator __position, _A1& __a1, _A2& __a2,
                                              _A3& __a3, _A4& __a4,
                                              _A5& __a5, _A6& __a6,
                                              _A7& __a7, _A8& __a8)
      {
	value_type __v(__a1, mapped_type(__a2, __a3, __a4, __a5, __a6, __a7, __a8));
	return _M_t._M_insert_unique_(__position, __v);
      }

    /**
     *  @brief Erases an element from a %map.
     *  @param  __position  An iterator pointing to the element to be erased.
     *  @return An iterator pointing to the element immediately following
     *          @a position prior to the element being erased.
     */
    iterator
    erase(iterator __position)
    {
      iterator __next = __position;
      ++__next;
      _M_t.erase(__position);
      return __next;
    }

    iterator
    erase(const_iterator __position)
    {
      // 直接委托 _Rb_tree::erase(const_iterator)（GCC 6.4 stl_map.h 原文），
      // 返回被删元素后继的 iterator。
      return _M_t.erase(__position);
    }

    /**
     *  @brief Erases elements according to the provided key.
     *  @param  __x  Key of element to be erased.
     *  @return  The number of elements erased.
     *
     *  This function erases all the elements located by the given key from
     *  a %map.  Note that this function only erases the element, and that if
     *  the element is itself a pointer, the pointed-to memory is not touched
     *  in any way.  Managing the pointer is the user's responsibility.
     */
    size_type
    erase(const key_type& __x)
    { return _M_t.erase(__x); }

    /**
     *  @brief Erases a [first,last) range of elements from a %map.
     *  @param  __first  Iterator pointing to the start of the range to be
     *                   erased.
     *  @param  __last  Iterator pointing to the end of the range to be erased.
     *  @return The iterator @a __last.
     */
    iterator
    erase(iterator __first, iterator __last)
    {
      iterator __next = __last;
      _M_t.erase(__first, __last);
      return __next;
    }

    iterator
    erase(const_iterator __first, const_iterator __last)
    {
      // 直接委托 _Rb_tree::erase(const_iterator, const_iterator)
      // （GCC 6.4 stl_map.h 原文）。
      return _M_t.erase(__first, __last);
    }

    /**
     *  @brief Erases all elements in a %map.  Note that this function only
     *  erases the elements, and that if the elements themselves are pointers,
     *  the pointed-to memory is not touched in any way.  Managing the pointer
     *  is the user's responsibility.
     */
    void
    clear() CXX14_DETAIL_NOEXCEPT
    { _M_t.clear(); }

    // observers

    /**
     *  Returns the key comparison object out of which the %map was
     *  constructed.
     */
    key_compare
    key_comp() const
    { return _M_t.key_comp(); }

    /**
     *  Returns a value comparison object, built from the key comparison
     *  object out of which the %map was constructed.
     */
    value_compare
    value_comp() const
    { return value_compare(_M_t.key_comp()); }

    // [23.3.1.3] map operations

    /**
     *  @brief Tries to locate an element in a %map.
     *  @param  __x  Key of (key, value) pair to be located.
     *  @return  Iterator pointing to sought-after element, or end() if not
     *           found.
     *
     *  This function takes a key and tries to locate the element with which
     *  the key matches.  If successful the function returns an iterator
     *  pointing to the sought after pair.  If unsuccessful it returns the
     *  past-the-end ( @c end() ) iterator.
     */
    iterator
    find(const key_type& __x)
    { return _M_t.find(__x); }

    /**
     *  @brief Tries to locate an element in a %map.
     *  @param  __x  Key of (key, value) pair to be located.
     *  @return  Read-only (constant) iterator pointing to sought-after
     *           element, or end() if not found.
     */
    const_iterator
    find(const key_type& __x) const
    { return _M_t.find(__x); }

    /**
     *  @brief  Finds the number of elements with given key.
     *  @param  __x  Key of (key, value) pairs to be located.
     *  @return  Number of elements with specified key.
     *
     *  This function only makes sense for multimaps; for map the result will
     *  either be 0 (not present) or 1 (present).
     */
    size_type
    count(const key_type& __x) const
    { return _M_t.count(__x); }

    /**
     *  @brief Finds the beginning of a subsequence matching given key.
     *  @param  __x  Key of (key, value) pair to be located.
     *  @return  Iterator pointing to first element equal to or greater
     *           than key, or end().
     */
    iterator
    lower_bound(const key_type& __x)
    { return _M_t.lower_bound(__x); }

    const_iterator
    lower_bound(const key_type& __x) const
    { return _M_t.lower_bound(__x); }

    /**
     *  @brief Finds the end of a subsequence matching given key.
     *  @param  __x  Key of (key, value) pair to be located.
     *  @return Iterator pointing to the first element greater than key,
     *          or end().
     */
    iterator
    upper_bound(const key_type& __x)
    { return _M_t.upper_bound(__x); }

    const_iterator
    upper_bound(const key_type& __x) const
    { return _M_t.upper_bound(__x); }

    /**
     *  @brief Finds a subsequence matching given key.
     *  @param  __x  Key of (key, value) pairs to be located.
     *  @return  Pair of iterators that possibly points to the subsequence
     *           matching given key.
     */
    pair<iterator, iterator>
    equal_range(const key_type& __x)
    { return _M_t.equal_range(__x); }

    pair<const_iterator, const_iterator>
    equal_range(const key_type& __x) const
    { return _M_t.equal_range(__x); }

    // ===== C++14 透明查找重载（GCC 6.4 bits/stl_map.h L936-980 上的 C++14 分支 改造）=====
    // B 类边界（is_transparent，C++14 标准要求）：
    //   1) 仅当比较器带嵌套 typedef `is_transparent` 时这些模板参与重载
    //      （C++98 用 sizeof 探针 + enable_if 实现 SFINAE；比较器不透明时
    //      重载从候选集移除，非 key_type 实参须先转换，与 C++14 行为一致）；
    //   2) 比较器 operator() 必须能同时接受 key_type 与查找实参的异构类型
    //      （如自定义 transparent less；标准不提供 std::less<void> 的 C++98
    //      等价物，使用者自行提供）；
    //   3) 查找实参以 `const _Kt&` 传入（C++98 无完美转发，异构实参可能
    //      多一次拷贝，语义一致）。
    template<typename _Kt>
      typename ::cxx14::enable_if<
	::cxx14::detail::container::__assoc_is_transparent<_Compare, _Kt>::value,
	iterator>::type
      find(const _Kt& __x)
      { return _M_t._M_find_tr(__x); }

    template<typename _Kt>
      typename ::cxx14::enable_if<
	::cxx14::detail::container::__assoc_is_transparent<_Compare, _Kt>::value,
	const_iterator>::type
      find(const _Kt& __x) const
      { return _M_t._M_find_tr(__x); }

    template<typename _Kt>
      typename ::cxx14::enable_if<
	::cxx14::detail::container::__assoc_is_transparent<_Compare, _Kt>::value,
	size_type>::type
      count(const _Kt& __x) const
      { return _M_t._M_count_tr(__x); }

    template<typename _Kt>
      typename ::cxx14::enable_if<
	::cxx14::detail::container::__assoc_is_transparent<_Compare, _Kt>::value,
	iterator>::type
      lower_bound(const _Kt& __x)
      { return _M_t._M_lower_bound_tr(__x); }

    template<typename _Kt>
      typename ::cxx14::enable_if<
	::cxx14::detail::container::__assoc_is_transparent<_Compare, _Kt>::value,
	const_iterator>::type
      lower_bound(const _Kt& __x) const
      { return _M_t._M_lower_bound_tr(__x); }

    template<typename _Kt>
      typename ::cxx14::enable_if<
	::cxx14::detail::container::__assoc_is_transparent<_Compare, _Kt>::value,
	iterator>::type
      upper_bound(const _Kt& __x)
      { return _M_t._M_upper_bound_tr(__x); }

    template<typename _Kt>
      typename ::cxx14::enable_if<
	::cxx14::detail::container::__assoc_is_transparent<_Compare, _Kt>::value,
	const_iterator>::type
      upper_bound(const _Kt& __x) const
      { return _M_t._M_upper_bound_tr(__x); }

    template<typename _Kt>
      typename ::cxx14::enable_if<
	::cxx14::detail::container::__assoc_is_transparent<_Compare, _Kt>::value,
	pair<iterator, iterator> >::type
      equal_range(const _Kt& __x)
      { return _M_t._M_equal_range_tr(__x); }

    template<typename _Kt>
      typename ::cxx14::enable_if<
	::cxx14::detail::container::__assoc_is_transparent<_Compare, _Kt>::value,
	pair<const_iterator, const_iterator> >::type
      equal_range(const _Kt& __x) const
      { return _M_t._M_equal_range_tr(__x); }

    // [23.3.1.4] specialized algorithms

    /**
     *  @brief  Swaps data with another %map.
     *  @param  __x  A %map of the same element and allocator types.
     *
     *  This exchanges the elements between two maps in constant time.
     *  (Four pointers, so it should be quite fast.)
     *  Note that the global std::swap() function is specialized such that
     *  std::swap(m1,m2) will feed to this function.
     */
    void
    swap(map& __x)
    { _M_t.swap(__x._M_t); }

    template<typename _K1, typename _T1, typename _C1, typename _A1>
      friend bool
      operator==(const map<_K1, _T1, _C1, _A1>&,
		 const map<_K1, _T1, _C1, _A1>&);

    template<typename _K1, typename _T1, typename _C1, typename _A1>
      friend bool
      operator<(const map<_K1, _T1, _C1, _A1>&,
		const map<_K1, _T1, _C1, _A1>&);
  };

  /**
   *  @brief  Map equality comparison.
   *  @param  __x  A %map.
   *  @param  __y  A %map of the same type as @a __x.
   *  @return  True iff the size and elements of the maps are equal.
   *
   *  This is an equivalence relation.  It is linear in the size of the maps.
   *  Maps are considered equivalent if their sizes are equal, and if
   *  corresponding elements compare equal.
   */
  template<typename _Key, typename _Tp, typename _Compare, typename _Alloc>
    inline bool
    operator==(const map<_Key, _Tp, _Compare, _Alloc>& __x,
	       const map<_Key, _Tp, _Compare, _Alloc>& __y)
    { return __x.size() == __y.size()
	     && cxx14::equal(__x.begin(), __x.end(), __y.begin()); }

  /**
   *  @brief  Map ordering relation.
   *  @param  __x  A %map.
   *  @param  __y  A %map of the same type as @a __x.
   *  @return  True iff @a __x is lexicographically less than @a __y.
   *
   *  This is a total ordering relation.  It is linear in the size of the
   *  maps.  The elements must be comparable with @c <.
   */
  template<typename _Key, typename _Tp, typename _Compare, typename _Alloc>
    inline bool
    operator<(const map<_Key, _Tp, _Compare, _Alloc>& __x,
	      const map<_Key, _Tp, _Compare, _Alloc>& __y)
    { return cxx14::lexicographical_compare(__x.begin(), __x.end(),
					    __y.begin(), __y.end()); }

  /// Based on operator==
  template<typename _Key, typename _Tp, typename _Compare, typename _Alloc>
    inline bool
    operator!=(const map<_Key, _Tp, _Compare, _Alloc>& __x,
	       const map<_Key, _Tp, _Compare, _Alloc>& __y)
    { return !(__x == __y); }

  /// Based on operator<
  template<typename _Key, typename _Tp, typename _Compare, typename _Alloc>
    inline bool
    operator>(const map<_Key, _Tp, _Compare, _Alloc>& __x,
	      const map<_Key, _Tp, _Compare, _Alloc>& __y)
    { return __y < __x; }

  /// Based on operator<
  template<typename _Key, typename _Tp, typename _Compare, typename _Alloc>
    inline bool
    operator<=(const map<_Key, _Tp, _Compare, _Alloc>& __x,
	       const map<_Key, _Tp, _Compare, _Alloc>& __y)
    { return !(__y < __x); }

  /// Based on operator<
  template<typename _Key, typename _Tp, typename _Compare, typename _Alloc>
    inline bool
    operator>=(const map<_Key, _Tp, _Compare, _Alloc>& __x,
	       const map<_Key, _Tp, _Compare, _Alloc>& __y)
    { return !(__x < __y); }

  /// See std::map::swap().
  template<typename _Key, typename _Tp, typename _Compare, typename _Alloc>
    inline void
    swap(map<_Key, _Tp, _Compare, _Alloc>& __x,
	 map<_Key, _Tp, _Compare, _Alloc>& __y)
    { __x.swap(__y); }

} // namespace cxx14

#endif // CXX14_CONTAINER_MAP_HPP
