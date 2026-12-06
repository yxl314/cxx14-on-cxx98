#ifndef _CXX14_DETAIL_CONTAINER_TREE_HPP
#define _CXX14_DETAIL_CONTAINER_TREE_HPP 1

//
// 版权与许可 —— 本文件改造自 GCC 6.4 libstdc++ <bits/stl_tree.h>（third_party 只读参考），
// 属 GNU ISO C++ Library 的衍生作品，版权与许可随原文件：
//
// // Copyright (C) 2001-2016 Free Software Foundation, Inc.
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
// cxx14/detail/container/tree.hpp —— 红黑树底层（关联容器前置）
//
// 来源：GCC 6.4 libstdc++ bits/stl_tree.h（third_party 只读参考）。
// **口径：按 __cplusplus == 201402L 求值每个 #if/#elif，落地 C++14 编译器
// 实际选中的分支**（C++11 主分支 / C++14 子分支保留，C++98-only 回退与
// C++17+ 跳过），再用本库 cxx14 设施落地为纯 C++98：
//   - namespace std → cxx14::detail::container；保留 _Rb_tree/_Rb_tree_node/
//     _Rb_tree_node_base/_Rb_tree_impl/_Rb_tree_iterator 等类名、成员名、
//     注释与算法（insert_and_rebalance / rebalance_for_erase 原文照搬）。
//   - C++11 分支的 variadic `_M_construct_node/_M_create_node` → 0~8 元定长
//     重载：节点内就地构造 value_type（emplace 不再构造临时对象再拷贝）。
//   - C++11 分支的右值引用/完美转发/移动语义 → cxx14::tag<T> 载体：
//       * `_Rb_tree(_Rb_tree&&)` 等 → `_Rb_tree(const cxx14::tag<_Rb_tree>&)`
//         （O(1) 接管节点，源树置空；分配器扩展移动构造按分配器相等性分派）；
//       * `_Arg&&` 插入入口 → `const value_type&` 入口（等价：本库公共容器层
//         的 tag 元素插入落地为拷贝，见 map/set 头说明）。
//   - C++11 分支 erase(iterator)/erase(range) 返回 iterator（DR 130）；
//   - C++11 分支的 allocator 传播（std::__alloc_on_copy/move、propagate_on_
//     container_*）在本库 allocator_traits 的 C++98 简化契约（固定不传播）
//     下是死代码，按等价省略；
//   - constexpr/noexcept/using 别名/=delete/nullptr → C++98 化（throw()；
//     =delete → private 声明不定义；nullptr → 0）；
//   - C++14 子分支的透明查找（_M_find_tr/_M_lower_bound_tr/_M_upper_bound_tr/
//     _M_equal_range_tr/_M_count_tr + __assoc_has_is_transparent）已按 GCC 6.4
//     C++14 分支移植：C++98 用 sizeof 探针替代 __void_t；公共 map/set 的
//     透明重载用 __assoc_is_transparent + enable_if 收窄（B 类边界）；
//   - C++17 node handle/take/merge 与 C++20 接口不实现。
//
// 逐条分支矩阵（33 处 __cplusplus 的求值/处置/落地行号）：
//   docs/cxx14差分-02-STL.md
// ===========================================================================

#include <cstddef>
#include <new>

#include <cxx14/detail/platform/compiler/compiler.hpp>
#include <cxx14/type_traits/type_traits.hpp>
#include <cxx14/variadic/variadic.hpp>
#include <cxx14/detail/container/allocator.hpp>
#include <cxx14/detail/container/memory.hpp>
#include <cxx14/detail/container/algorithm.hpp>
#include <cxx14/detail/container/iterator.hpp>
#include <cxx14/detail/container/pair.hpp>
#include <cxx14/detail/container/functional.hpp>

#include <cxx14/move/move.hpp>

// ---------------------------------------------------------------------------
// C++98 定长变参模拟（GCC 6.4 原文 variadic 模板/_Args&&... 的落地）
//   CXX14_TREE_NODE_CTOR_n : _M_construct_node/_M_create_node 的 n 元重载
//   CXX14_TREE_EMPLACE_n   : _M_emplace_{unique,equal,hint_unique,hint_equal}
// 仅本头使用，文件末尾 #undef；不跨头，不污染下游 TU。
// ---------------------------------------------------------------------------
#define CXX14_TREE_NODE_CTOR_0()                                               \
	void                                                                          \
	_M_construct_node(_Link_type __node)                                          \
	{                                                                             \
	  try                                                                         \
	    { _Alloc_traits::construct(_M_get_Node_allocator(),                       \
				       __node->_M_valptr()); }                                             \
	  catch(...)                                                                  \
	    {                                                                         \
	      _M_put_node(__node);                                                    \
	      throw;                                                                  \
	    }                                                                         \
	}                                                                             \
	_Link_type                                                                    \
	_M_create_node()                                                              \
	{                                                                             \
	  _Link_type __tmp = _M_get_node();                                           \
	  _M_construct_node(__tmp);                                                   \
	  return __tmp;                                                               \
	}
#define CXX14_TREE_NODE_CTOR_1(_A1)                                            \
	template<typename _A1>                                                        \
	void                                                                          \
	_M_construct_node(_Link_type __node, const _A1& __a1)                         \
	{                                                                             \
	  try                                                                         \
	    {                                                                         \
	      _Alloc_traits::construct(_M_get_Node_allocator(),                       \
				       __node->_M_valptr(), __a1);                                         \
	    }                                                                         \
	  catch(...)                                                                  \
	    {                                                                         \
	      _M_put_node(__node);                                                    \
	      throw;                                                                  \
	    }                                                                         \
	}                                                                             \
	template<typename _A1>                                                        \
	_Link_type                                                                    \
	_M_create_node(const _A1& __a1)                                               \
	{                                                                             \
	  _Link_type __tmp = _M_get_node();                                           \
	  _M_construct_node(__tmp, __a1);                                             \
	  return __tmp;                                                               \
	}
#define CXX14_TREE_NODE_CTOR_2(_A1, _A2)                                       \
	template<typename _A1, typename _A2>                                          \
	void                                                                          \
	_M_construct_node(_Link_type __node, const _A1& __a1, const _A2& __a2)        \
	{                                                                             \
	  try                                                                         \
	    {                                                                         \
	      _Alloc_traits::construct(_M_get_Node_allocator(),                       \
				       __node->_M_valptr(), __a1, __a2);                                   \
	    }                                                                         \
	  catch(...)                                                                  \
	    {                                                                         \
	      _M_put_node(__node);                                                    \
	      throw;                                                                  \
	    }                                                                         \
	}                                                                             \
	template<typename _A1, typename _A2>                                          \
	_Link_type                                                                    \
	_M_create_node(const _A1& __a1, const _A2& __a2)                              \
	{                                                                             \
	  _Link_type __tmp = _M_get_node();                                           \
	  _M_construct_node(__tmp, __a1, __a2);                                       \
	  return __tmp;                                                               \
	}
#define CXX14_TREE_NODE_CTOR_3(_A1, _A2, _A3)                                  \
	template<typename _A1, typename _A2, typename _A3>                            \
	void                                                                          \
	_M_construct_node(_Link_type __node, const _A1& __a1, const _A2& __a2, const _A3& __a3) \
	{                                                                             \
	  try                                                                         \
	    {                                                                         \
	      _Alloc_traits::construct(_M_get_Node_allocator(),                       \
				       __node->_M_valptr(), __a1, __a2, __a3);                             \
	    }                                                                         \
	  catch(...)                                                                  \
	    {                                                                         \
	      _M_put_node(__node);                                                    \
	      throw;                                                                  \
	    }                                                                         \
	}                                                                             \
	template<typename _A1, typename _A2, typename _A3>                            \
	_Link_type                                                                    \
	_M_create_node(const _A1& __a1, const _A2& __a2, const _A3& __a3)             \
	{                                                                             \
	  _Link_type __tmp = _M_get_node();                                           \
	  _M_construct_node(__tmp, __a1, __a2, __a3);                                 \
	  return __tmp;                                                               \
	}
#define CXX14_TREE_NODE_CTOR_4(_A1, _A2, _A3, _A4)                             \
	template<typename _A1, typename _A2, typename _A3, typename _A4>              \
	void                                                                          \
	_M_construct_node(_Link_type __node, const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4) \
	{                                                                             \
	  try                                                                         \
	    {                                                                         \
	      _Alloc_traits::construct(_M_get_Node_allocator(),                       \
				       __node->_M_valptr(), __a1, __a2, __a3, __a4);                       \
	    }                                                                         \
	  catch(...)                                                                  \
	    {                                                                         \
	      _M_put_node(__node);                                                    \
	      throw;                                                                  \
	    }                                                                         \
	}                                                                             \
	template<typename _A1, typename _A2, typename _A3, typename _A4>              \
	_Link_type                                                                    \
	_M_create_node(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4) \
	{                                                                             \
	  _Link_type __tmp = _M_get_node();                                           \
	  _M_construct_node(__tmp, __a1, __a2, __a3, __a4);                           \
	  return __tmp;                                                               \
	}
#define CXX14_TREE_NODE_CTOR_5(_A1, _A2, _A3, _A4, _A5)                        \
	template<typename _A1, typename _A2, typename _A3, typename _A4, typename _A5> \
	void                                                                          \
	_M_construct_node(_Link_type __node, const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5) \
	{                                                                             \
	  try                                                                         \
	    {                                                                         \
	      _Alloc_traits::construct(_M_get_Node_allocator(),                       \
				       __node->_M_valptr(), __a1, __a2, __a3, __a4, __a5);                 \
	    }                                                                         \
	  catch(...)                                                                  \
	    {                                                                         \
	      _M_put_node(__node);                                                    \
	      throw;                                                                  \
	    }                                                                         \
	}                                                                             \
	template<typename _A1, typename _A2, typename _A3, typename _A4, typename _A5> \
	_Link_type                                                                    \
	_M_create_node(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5) \
	{                                                                             \
	  _Link_type __tmp = _M_get_node();                                           \
	  _M_construct_node(__tmp, __a1, __a2, __a3, __a4, __a5);                     \
	  return __tmp;                                                               \
	}
#define CXX14_TREE_NODE_CTOR_6(_A1, _A2, _A3, _A4, _A5, _A6)                   \
	template<typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6> \
	void                                                                          \
	_M_construct_node(_Link_type __node, const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6) \
	{                                                                             \
	  try                                                                         \
	    {                                                                         \
	      _Alloc_traits::construct(_M_get_Node_allocator(),                       \
				       __node->_M_valptr(), __a1, __a2, __a3, __a4, __a5, __a6);           \
	    }                                                                         \
	  catch(...)                                                                  \
	    {                                                                         \
	      _M_put_node(__node);                                                    \
	      throw;                                                                  \
	    }                                                                         \
	}                                                                             \
	template<typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6> \
	_Link_type                                                                    \
	_M_create_node(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6) \
	{                                                                             \
	  _Link_type __tmp = _M_get_node();                                           \
	  _M_construct_node(__tmp, __a1, __a2, __a3, __a4, __a5, __a6);               \
	  return __tmp;                                                               \
	}
#define CXX14_TREE_NODE_CTOR_7(_A1, _A2, _A3, _A4, _A5, _A6, _A7)              \
	template<typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7> \
	void                                                                          \
	_M_construct_node(_Link_type __node, const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6, const _A7& __a7) \
	{                                                                             \
	  try                                                                         \
	    {                                                                         \
	      _Alloc_traits::construct(_M_get_Node_allocator(),                       \
				       __node->_M_valptr(), __a1, __a2, __a3, __a4, __a5, __a6, __a7);     \
	    }                                                                         \
	  catch(...)                                                                  \
	    {                                                                         \
	      _M_put_node(__node);                                                    \
	      throw;                                                                  \
	    }                                                                         \
	}                                                                             \
	template<typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7> \
	_Link_type                                                                    \
	_M_create_node(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6, const _A7& __a7) \
	{                                                                             \
	  _Link_type __tmp = _M_get_node();                                           \
	  _M_construct_node(__tmp, __a1, __a2, __a3, __a4, __a5, __a6, __a7);         \
	  return __tmp;                                                               \
	}
#define CXX14_TREE_NODE_CTOR_8(_A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8)         \
	template<typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8> \
	void                                                                          \
	_M_construct_node(_Link_type __node, const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6, const _A7& __a7, const _A8& __a8) \
	{                                                                             \
	  try                                                                         \
	    {                                                                         \
	      _Alloc_traits::construct(_M_get_Node_allocator(),                       \
				       __node->_M_valptr(), __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8); \
	    }                                                                         \
	  catch(...)                                                                  \
	    {                                                                         \
	      _M_put_node(__node);                                                    \
	      throw;                                                                  \
	    }                                                                         \
	}                                                                             \
	template<typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8> \
	_Link_type                                                                    \
	_M_create_node(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6, const _A7& __a7, const _A8& __a8) \
	{                                                                             \
	  _Link_type __tmp = _M_get_node();                                           \
	  _M_construct_node(__tmp, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8);   \
	  return __tmp;                                                               \
	}
#define CXX14_TREE_EMPLACE_0()                                                 \
	pair<iterator, bool>                                                          \
	_M_emplace_unique()                                                           \
	{ return _M_emplace_unique_node(_M_create_node()); }                          \
	iterator                                                                      \
	_M_emplace_equal()                                                            \
	{ return _M_emplace_equal_node(_M_create_node()); }                           \
	iterator                                                                      \
	_M_emplace_hint_unique(const_iterator __pos)                                  \
	{ return _M_emplace_hint_unique_node(__pos, _M_create_node()); }              \
	iterator                                                                      \
	_M_emplace_hint_equal(const_iterator __pos)                                   \
	{ return _M_emplace_hint_equal_node(__pos, _M_create_node()); }
#define CXX14_TREE_EMPLACE_1(_A1)                                              \
	template<typename _A1>                                                        \
	pair<iterator, bool>                                                          \
	_M_emplace_unique(const _A1& __a1)                                            \
	{ return _M_emplace_unique_node(_M_create_node(__a1)); }                      \
	template<typename _A1>                                                        \
	iterator                                                                      \
	_M_emplace_equal(const _A1& __a1)                                             \
	{ return _M_emplace_equal_node(_M_create_node(__a1)); }                       \
	template<typename _A1>                                                        \
	iterator                                                                      \
	_M_emplace_hint_unique(const_iterator __pos, const _A1& __a1)                 \
	{ return _M_emplace_hint_unique_node(__pos, _M_create_node(__a1)); }          \
	template<typename _A1>                                                        \
	iterator                                                                      \
	_M_emplace_hint_equal(const_iterator __pos, const _A1& __a1)                  \
	{ return _M_emplace_hint_equal_node(__pos, _M_create_node(__a1)); }
#define CXX14_TREE_EMPLACE_2(_A1, _A2)                                         \
	template<typename _A1, typename _A2>                                          \
	pair<iterator, bool>                                                          \
	_M_emplace_unique(const _A1& __a1, const _A2& __a2)                           \
	{ return _M_emplace_unique_node(_M_create_node(__a1, __a2)); }                \
	template<typename _A1, typename _A2>                                          \
	iterator                                                                      \
	_M_emplace_equal(const _A1& __a1, const _A2& __a2)                            \
	{ return _M_emplace_equal_node(_M_create_node(__a1, __a2)); }                 \
	template<typename _A1, typename _A2>                                          \
	iterator                                                                      \
	_M_emplace_hint_unique(const_iterator __pos, const _A1& __a1, const _A2& __a2) \
	{ return _M_emplace_hint_unique_node(__pos, _M_create_node(__a1, __a2)); }    \
	template<typename _A1, typename _A2>                                          \
	iterator                                                                      \
	_M_emplace_hint_equal(const_iterator __pos, const _A1& __a1, const _A2& __a2) \
	{ return _M_emplace_hint_equal_node(__pos, _M_create_node(__a1, __a2)); }
#define CXX14_TREE_EMPLACE_3(_A1, _A2, _A3)                                    \
	template<typename _A1, typename _A2, typename _A3>                            \
	pair<iterator, bool>                                                          \
	_M_emplace_unique(const _A1& __a1, const _A2& __a2, const _A3& __a3)          \
	{ return _M_emplace_unique_node(_M_create_node(__a1, __a2, __a3)); }          \
	template<typename _A1, typename _A2, typename _A3>                            \
	iterator                                                                      \
	_M_emplace_equal(const _A1& __a1, const _A2& __a2, const _A3& __a3)           \
	{ return _M_emplace_equal_node(_M_create_node(__a1, __a2, __a3)); }           \
	template<typename _A1, typename _A2, typename _A3>                            \
	iterator                                                                      \
	_M_emplace_hint_unique(const_iterator __pos, const _A1& __a1, const _A2& __a2, const _A3& __a3) \
	{ return _M_emplace_hint_unique_node(__pos, _M_create_node(__a1, __a2, __a3)); } \
	template<typename _A1, typename _A2, typename _A3>                            \
	iterator                                                                      \
	_M_emplace_hint_equal(const_iterator __pos, const _A1& __a1, const _A2& __a2, const _A3& __a3) \
	{ return _M_emplace_hint_equal_node(__pos, _M_create_node(__a1, __a2, __a3)); }
#define CXX14_TREE_EMPLACE_4(_A1, _A2, _A3, _A4)                               \
	template<typename _A1, typename _A2, typename _A3, typename _A4>              \
	pair<iterator, bool>                                                          \
	_M_emplace_unique(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4) \
	{ return _M_emplace_unique_node(_M_create_node(__a1, __a2, __a3, __a4)); }    \
	template<typename _A1, typename _A2, typename _A3, typename _A4>              \
	iterator                                                                      \
	_M_emplace_equal(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4) \
	{ return _M_emplace_equal_node(_M_create_node(__a1, __a2, __a3, __a4)); }     \
	template<typename _A1, typename _A2, typename _A3, typename _A4>              \
	iterator                                                                      \
	_M_emplace_hint_unique(const_iterator __pos, const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4) \
	{ return _M_emplace_hint_unique_node(__pos, _M_create_node(__a1, __a2, __a3, __a4)); } \
	template<typename _A1, typename _A2, typename _A3, typename _A4>              \
	iterator                                                                      \
	_M_emplace_hint_equal(const_iterator __pos, const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4) \
	{ return _M_emplace_hint_equal_node(__pos, _M_create_node(__a1, __a2, __a3, __a4)); }
#define CXX14_TREE_EMPLACE_5(_A1, _A2, _A3, _A4, _A5)                          \
	template<typename _A1, typename _A2, typename _A3, typename _A4, typename _A5> \
	pair<iterator, bool>                                                          \
	_M_emplace_unique(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5) \
	{ return _M_emplace_unique_node(_M_create_node(__a1, __a2, __a3, __a4, __a5)); } \
	template<typename _A1, typename _A2, typename _A3, typename _A4, typename _A5> \
	iterator                                                                      \
	_M_emplace_equal(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5) \
	{ return _M_emplace_equal_node(_M_create_node(__a1, __a2, __a3, __a4, __a5)); } \
	template<typename _A1, typename _A2, typename _A3, typename _A4, typename _A5> \
	iterator                                                                      \
	_M_emplace_hint_unique(const_iterator __pos, const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5) \
	{ return _M_emplace_hint_unique_node(__pos, _M_create_node(__a1, __a2, __a3, __a4, __a5)); } \
	template<typename _A1, typename _A2, typename _A3, typename _A4, typename _A5> \
	iterator                                                                      \
	_M_emplace_hint_equal(const_iterator __pos, const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5) \
	{ return _M_emplace_hint_equal_node(__pos, _M_create_node(__a1, __a2, __a3, __a4, __a5)); }
#define CXX14_TREE_EMPLACE_6(_A1, _A2, _A3, _A4, _A5, _A6)                     \
	template<typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6> \
	pair<iterator, bool>                                                          \
	_M_emplace_unique(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6) \
	{ return _M_emplace_unique_node(_M_create_node(__a1, __a2, __a3, __a4, __a5, __a6)); } \
	template<typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6> \
	iterator                                                                      \
	_M_emplace_equal(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6) \
	{ return _M_emplace_equal_node(_M_create_node(__a1, __a2, __a3, __a4, __a5, __a6)); } \
	template<typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6> \
	iterator                                                                      \
	_M_emplace_hint_unique(const_iterator __pos, const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6) \
	{ return _M_emplace_hint_unique_node(__pos, _M_create_node(__a1, __a2, __a3, __a4, __a5, __a6)); } \
	template<typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6> \
	iterator                                                                      \
	_M_emplace_hint_equal(const_iterator __pos, const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6) \
	{ return _M_emplace_hint_equal_node(__pos, _M_create_node(__a1, __a2, __a3, __a4, __a5, __a6)); }
#define CXX14_TREE_EMPLACE_7(_A1, _A2, _A3, _A4, _A5, _A6, _A7)                \
	template<typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7> \
	pair<iterator, bool>                                                          \
	_M_emplace_unique(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6, const _A7& __a7) \
	{ return _M_emplace_unique_node(_M_create_node(__a1, __a2, __a3, __a4, __a5, __a6, __a7)); } \
	template<typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7> \
	iterator                                                                      \
	_M_emplace_equal(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6, const _A7& __a7) \
	{ return _M_emplace_equal_node(_M_create_node(__a1, __a2, __a3, __a4, __a5, __a6, __a7)); } \
	template<typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7> \
	iterator                                                                      \
	_M_emplace_hint_unique(const_iterator __pos, const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6, const _A7& __a7) \
	{ return _M_emplace_hint_unique_node(__pos, _M_create_node(__a1, __a2, __a3, __a4, __a5, __a6, __a7)); } \
	template<typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7> \
	iterator                                                                      \
	_M_emplace_hint_equal(const_iterator __pos, const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6, const _A7& __a7) \
	{ return _M_emplace_hint_equal_node(__pos, _M_create_node(__a1, __a2, __a3, __a4, __a5, __a6, __a7)); }
#define CXX14_TREE_EMPLACE_8(_A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8)           \
	template<typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8> \
	pair<iterator, bool>                                                          \
	_M_emplace_unique(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6, const _A7& __a7, const _A8& __a8) \
	{ return _M_emplace_unique_node(_M_create_node(__a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8)); } \
	template<typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8> \
	iterator                                                                      \
	_M_emplace_equal(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6, const _A7& __a7, const _A8& __a8) \
	{ return _M_emplace_equal_node(_M_create_node(__a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8)); } \
	template<typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8> \
	iterator                                                                      \
	_M_emplace_hint_unique(const_iterator __pos, const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6, const _A7& __a7, const _A8& __a8) \
	{ return _M_emplace_hint_unique_node(__pos, _M_create_node(__a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8)); } \
	template<typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8> \
	iterator                                                                      \
	_M_emplace_hint_equal(const_iterator __pos, const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6, const _A7& __a7, const _A8& __a8) \
	{ return _M_emplace_hint_equal_node(__pos, _M_create_node(__a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8)); }


namespace cxx14
{
namespace detail
{
namespace container
{

using ::std::size_t;
using ::std::ptrdiff_t;

// C++98 本地交换（只用于指针/计数/比较器，避免引入 <algorithm> 的 std::swap）。
template <typename _Tp>
inline void
_Rb_tree_swap(_Tp& __a, _Tp& __b)
{
	_Tp __tmp = __a;
	__a = __b;
	__b = __tmp;
}

  enum _Rb_tree_color { _S_red = false, _S_black = true };

  struct _Rb_tree_node_base
  {
    typedef _Rb_tree_node_base* _Base_ptr;
    typedef const _Rb_tree_node_base* _Const_Base_ptr;

    _Rb_tree_color	_M_color;
    _Base_ptr		_M_parent;
    _Base_ptr		_M_left;
    _Base_ptr		_M_right;

    static _Base_ptr
    _S_minimum(_Base_ptr __x) throw()
    {
      while (__x->_M_left != 0) __x = __x->_M_left;
      return __x;
    }

    static _Const_Base_ptr
    _S_minimum(_Const_Base_ptr __x) throw()
    {
      while (__x->_M_left != 0) __x = __x->_M_left;
      return __x;
    }

    static _Base_ptr
    _S_maximum(_Base_ptr __x) throw()
    {
      while (__x->_M_right != 0) __x = __x->_M_right;
      return __x;
    }

    static _Const_Base_ptr
    _S_maximum(_Const_Base_ptr __x) throw()
    {
      while (__x->_M_right != 0) __x = __x->_M_right;
      return __x;
    }
  };

  template<typename _Val>
    struct _Rb_tree_node : public _Rb_tree_node_base
    {
      typedef _Rb_tree_node<_Val>* _Link_type;

	// C++14 分支此处是 `__gnu_cxx::__aligned_membuf<_Val> _M_storage;`（值
	// 存储不参与节点整体构造，允许节点先分配、值再就地构造）。C++98 无
	// aligned_storage/alignof，落地为直接内嵌 _Val 成员：节点内存由分配器
	// 原始内存获得，值字段用 placement new 就地构造，对齐由成员类型自身
	// 保证；节点整体从不构造/析构（见 _M_construct_node/_M_destroy_node），
	// 可观察行为与 aligned_membuf 等价。矩阵条目 #3 记录该等价论证。
      _Val _M_value_field;

      _Val*
      _M_valptr()
      { return cxx14::addressof(_M_value_field); }

      const _Val*
      _M_valptr() const
      { return cxx14::addressof(_M_value_field); }
    } CXX14_ATTRIBUTE_MAY_ALIAS;

   _Rb_tree_node_base*
  _Rb_tree_increment(_Rb_tree_node_base* __x) throw ();

   const _Rb_tree_node_base*
  _Rb_tree_increment(const _Rb_tree_node_base* __x) throw ();

   _Rb_tree_node_base*
  _Rb_tree_decrement(_Rb_tree_node_base* __x) throw ();

   const _Rb_tree_node_base*
  _Rb_tree_decrement(const _Rb_tree_node_base* __x) throw ();




// ---------------------------------------------------------------------------
// 节点遍历 / 旋转 / 插入再平衡 / 删除再平衡 / black_count
//
// GCC 6.4 把这些定义放在 src/c++98/tree.cc（编译进 libstdc++）；本库不提供
// 库外 .cc，故在头内实现；算法与 GCC 6.4 tree.cc 原文一致（含 header 节点
// 的 root/leftmost/rightmost 维护）。
// ---------------------------------------------------------------------------
  static inline _Rb_tree_node_base*
  local_Rb_tree_increment(_Rb_tree_node_base* __x) throw ()
  {
    if (__x->_M_right != 0)
      {
        __x = __x->_M_right;
        while (__x->_M_left != 0)
          __x = __x->_M_left;
      }
    else
      {
        _Rb_tree_node_base* __y = __x->_M_parent;
        while (__x == __y->_M_right)
          {
            __x = __y;
            __y = __y->_M_parent;
          }
        if (__x->_M_right != __y)
          __x = __y;
      }
    return __x;
  }

  inline _Rb_tree_node_base*
  _Rb_tree_increment(_Rb_tree_node_base* __x) throw ()
  {
    return local_Rb_tree_increment(__x);
  }

  inline const _Rb_tree_node_base*
  _Rb_tree_increment(const _Rb_tree_node_base* __x) throw ()
  {
    return local_Rb_tree_increment(const_cast<_Rb_tree_node_base*>(__x));
  }

  static inline _Rb_tree_node_base*
  local_Rb_tree_decrement(_Rb_tree_node_base* __x) throw ()
  {
    if (__x->_M_color == _S_red
        && __x->_M_parent->_M_parent == __x)
      __x = __x->_M_right;
    else if (__x->_M_left != 0)
      {
        _Rb_tree_node_base* __y = __x->_M_left;
        while (__y->_M_right != 0)
          __y = __y->_M_right;
        __x = __y;
      }
    else
      {
        _Rb_tree_node_base* __y = __x->_M_parent;
        while (__x == __y->_M_left)
          {
            __x = __y;
            __y = __y->_M_parent;
          }
        __x = __y;
      }
    return __x;
  }

  inline _Rb_tree_node_base*
  _Rb_tree_decrement(_Rb_tree_node_base* __x) throw ()
  {
    return local_Rb_tree_decrement(__x);
  }

  inline const _Rb_tree_node_base*
  _Rb_tree_decrement(const _Rb_tree_node_base* __x) throw ()
  {
    return local_Rb_tree_decrement(const_cast<_Rb_tree_node_base*>(__x));
  }

  static inline void
  local_Rb_tree_rotate_left(_Rb_tree_node_base* const __x,
		             _Rb_tree_node_base*& __root)
  {
    _Rb_tree_node_base* const __y = __x->_M_right;

    __x->_M_right = __y->_M_left;
    if (__y->_M_left !=0)
      __y->_M_left->_M_parent = __x;
    __y->_M_parent = __x->_M_parent;

    if (__x == __root)
      __root = __y;
    else if (__x == __x->_M_parent->_M_left)
      __x->_M_parent->_M_left = __y;
    else
      __x->_M_parent->_M_right = __y;
    __y->_M_left = __x;
    __x->_M_parent = __y;
  }

  /* Static keyword was missing on _Rb_tree_rotate_left.
     Export the symbol for backward compatibility until
     next ABI change.  */
  inline void
  _Rb_tree_rotate_left(_Rb_tree_node_base* const __x,
		       _Rb_tree_node_base*& __root)
  {
    local_Rb_tree_rotate_left (__x, __root);
  }

  static inline void
  local_Rb_tree_rotate_right(_Rb_tree_node_base* const __x,
			     _Rb_tree_node_base*& __root)
  {
    _Rb_tree_node_base* const __y = __x->_M_left;

    __x->_M_left = __y->_M_right;
    if (__y->_M_right != 0)
      __y->_M_right->_M_parent = __x;
    __y->_M_parent = __x->_M_parent;

    if (__x == __root)
      __root = __y;
    else if (__x == __x->_M_parent->_M_right)
      __x->_M_parent->_M_right = __y;
    else
      __x->_M_parent->_M_left = __y;
    __y->_M_right = __x;
    __x->_M_parent = __y;
  }

  /* Static keyword was missing on _Rb_tree_rotate_right
     Export the symbol for backward compatibility until
     next ABI change.  */
  inline void
  _Rb_tree_rotate_right(_Rb_tree_node_base* const __x,
			_Rb_tree_node_base*& __root)
  {
    local_Rb_tree_rotate_right (__x, __root);
  }

  inline void
  _Rb_tree_insert_and_rebalance(const bool          __insert_left,
                                _Rb_tree_node_base* __x,
                                _Rb_tree_node_base* __p,
                                _Rb_tree_node_base& __header) throw ()
  {
    _Rb_tree_node_base *& __root = __header._M_parent;

    // Initialize fields in new node to insert.
    __x->_M_parent = __p;
    __x->_M_left = 0;
    __x->_M_right = 0;
    __x->_M_color = _S_red;

    // Insert.
    // Make new node child of parent and maintain root, leftmost and
    // rightmost nodes.
    // N.B. First node is always inserted left.
    if (__insert_left)
      {
        __p->_M_left = __x; // also makes leftmost = __x when __p == &__header

        if (__p == &__header)
        {
            __header._M_parent = __x;
            __header._M_right = __x;
        }
        else if (__p == __header._M_left)
          __header._M_left = __x; // maintain leftmost pointing to min node
      }
    else
      {
        __p->_M_right = __x;

        if (__p == __header._M_right)
          __header._M_right = __x; // maintain rightmost pointing to max node
      }
    // Rebalance.
    while (__x != __root
	   && __x->_M_parent->_M_color == _S_red)
      {
	_Rb_tree_node_base* const __xpp = __x->_M_parent->_M_parent;

	if (__x->_M_parent == __xpp->_M_left)
	  {
	    _Rb_tree_node_base* const __y = __xpp->_M_right;
	    if (__y && __y->_M_color == _S_red)
	      {
		__x->_M_parent->_M_color = _S_black;
		__y->_M_color = _S_black;
		__xpp->_M_color = _S_red;
		__x = __xpp;
	      }
	    else
	      {
		if (__x == __x->_M_parent->_M_right)
		  {
		    __x = __x->_M_parent;
		    local_Rb_tree_rotate_left(__x, __root);
		  }
		__x->_M_parent->_M_color = _S_black;
		__xpp->_M_color = _S_red;
		local_Rb_tree_rotate_right(__xpp, __root);
	      }
	  }
	else
	  {
	    _Rb_tree_node_base* const __y = __xpp->_M_left;
	    if (__y && __y->_M_color == _S_red)
	      {
		__x->_M_parent->_M_color = _S_black;
		__y->_M_color = _S_black;
		__xpp->_M_color = _S_red;
		__x = __xpp;
	      }
	    else
	      {
		if (__x == __x->_M_parent->_M_left)
		  {
		    __x = __x->_M_parent;
		    local_Rb_tree_rotate_right(__x, __root);
		  }
		__x->_M_parent->_M_color = _S_black;
		__xpp->_M_color = _S_red;
		local_Rb_tree_rotate_left(__xpp, __root);
	      }
	  }
      }
    __root->_M_color = _S_black;
  }

  inline _Rb_tree_node_base*
  _Rb_tree_rebalance_for_erase(_Rb_tree_node_base* const __z,
			       _Rb_tree_node_base& __header) throw ()
  {
    _Rb_tree_node_base *& __root = __header._M_parent;
    _Rb_tree_node_base *& __leftmost = __header._M_left;
    _Rb_tree_node_base *& __rightmost = __header._M_right;
    _Rb_tree_node_base* __y = __z;
    _Rb_tree_node_base* __x = 0;
    _Rb_tree_node_base* __x_parent = 0;

    if (__y->_M_left == 0)     // __z has at most one non-null child. y == z.
      __x = __y->_M_right;     // __x might be null.
    else
      if (__y->_M_right == 0)  // __z has exactly one non-null child. y == z.
	__x = __y->_M_left;    // __x is not null.
      else
	{
	  // __z has two non-null children.  Set __y to
	  __y = __y->_M_right;   //   __z's successor.  __x might be null.
	  while (__y->_M_left != 0)
	    __y = __y->_M_left;
	  __x = __y->_M_right;
	}
    if (__y != __z)
      {
	// relink y in place of z.  y is z's successor
	__z->_M_left->_M_parent = __y;
	__y->_M_left = __z->_M_left;
	if (__y != __z->_M_right)
	  {
	    __x_parent = __y->_M_parent;
	    if (__x) __x->_M_parent = __y->_M_parent;
	    __y->_M_parent->_M_left = __x;   // __y must be a child of _M_left
	    __y->_M_right = __z->_M_right;
	    __z->_M_right->_M_parent = __y;
	  }
	else
	  __x_parent = __y;
	if (__root == __z)
	  __root = __y;
	else if (__z->_M_parent->_M_left == __z)
	  __z->_M_parent->_M_left = __y;
	else
	  __z->_M_parent->_M_right = __y;
	__y->_M_parent = __z->_M_parent;
	_Rb_tree_swap(__y->_M_color, __z->_M_color);
	__y = __z;
	// __y now points to node to be actually deleted
      }
    else
      {                        // __y == __z
	__x_parent = __y->_M_parent;
	if (__x)
	  __x->_M_parent = __y->_M_parent;
	if (__root == __z)
	  __root = __x;
	else
	  if (__z->_M_parent->_M_left == __z)
	    __z->_M_parent->_M_left = __x;
	  else
	    __z->_M_parent->_M_right = __x;
	if (__leftmost == __z)
	  {
	    if (__z->_M_right == 0)        // __z->_M_left must be null also
	      __leftmost = __z->_M_parent;
	    // makes __leftmost == _M_header if __z == __root
	    else
	      __leftmost = _Rb_tree_node_base::_S_minimum(__x);
	  }
	if (__rightmost == __z)
	  {
	    if (__z->_M_left == 0)         // __z->_M_right must be null also
	      __rightmost = __z->_M_parent;
	    // makes __rightmost == _M_header if __z == __root
	    else                      // __x == __z->_M_left
	      __rightmost = _Rb_tree_node_base::_S_maximum(__x);
	  }
      }
    if (__y->_M_color != _S_red)
      {
	while (__x != __root && (__x == 0 || __x->_M_color == _S_black))
	  if (__x == __x_parent->_M_left)
	    {
	      _Rb_tree_node_base* __w = __x_parent->_M_right;
	      if (__w->_M_color == _S_red)
		{
		  __w->_M_color = _S_black;
		  __x_parent->_M_color = _S_red;
		  local_Rb_tree_rotate_left(__x_parent, __root);
		  __w = __x_parent->_M_right;
		}
	      if ((__w->_M_left == 0 ||
		   __w->_M_left->_M_color == _S_black) &&
		  (__w->_M_right == 0 ||
		   __w->_M_right->_M_color == _S_black))
		{
		  __w->_M_color = _S_red;
		  __x = __x_parent;
		  __x_parent = __x_parent->_M_parent;
		}
	      else
		{
		  if (__w->_M_right == 0
		      || __w->_M_right->_M_color == _S_black)
		    {
		      __w->_M_left->_M_color = _S_black;
		      __w->_M_color = _S_red;
		      local_Rb_tree_rotate_right(__w, __root);
		      __w = __x_parent->_M_right;
		    }
		  __w->_M_color = __x_parent->_M_color;
		  __x_parent->_M_color = _S_black;
		  if (__w->_M_right)
		    __w->_M_right->_M_color = _S_black;
		  local_Rb_tree_rotate_left(__x_parent, __root);
		  break;
		}
	    }
	  else
	    {
	      // same as above, with _M_right <-> _M_left.
	      _Rb_tree_node_base* __w = __x_parent->_M_left;
	      if (__w->_M_color == _S_red)
		{
		  __w->_M_color = _S_black;
		  __x_parent->_M_color = _S_red;
		  local_Rb_tree_rotate_right(__x_parent, __root);
		  __w = __x_parent->_M_left;
		}
	      if ((__w->_M_right == 0 ||
		   __w->_M_right->_M_color == _S_black) &&
		  (__w->_M_left == 0 ||
		   __w->_M_left->_M_color == _S_black))
		{
		  __w->_M_color = _S_red;
		  __x = __x_parent;
		  __x_parent = __x_parent->_M_parent;
		}
	      else
		{
		  if (__w->_M_left == 0 || __w->_M_left->_M_color == _S_black)
		    {
		      __w->_M_right->_M_color = _S_black;
		      __w->_M_color = _S_red;
		      local_Rb_tree_rotate_left(__w, __root);
		      __w = __x_parent->_M_left;
		    }
		  __w->_M_color = __x_parent->_M_color;
		  __x_parent->_M_color = _S_black;
		  if (__w->_M_left)
		    __w->_M_left->_M_color = _S_black;
		  local_Rb_tree_rotate_right(__x_parent, __root);
		  break;
		}
	    }
	if (__x) __x->_M_color = _S_black;
      }
    return __y;
  }

  inline unsigned int
  _Rb_tree_black_count(const _Rb_tree_node_base* __node,
                       const _Rb_tree_node_base* __root) throw ()
  {
    if (__node == 0)
      return 0;
    unsigned int __sum = 0;
    do
      {
	if (__node->_M_color == _S_black)
	  ++__sum;
	if (__node == __root)
	  break;
	__node = __node->_M_parent;
      }
    while (1);
    return __sum;
  }

  template<typename _Tp>
    struct _Rb_tree_iterator
    {
      typedef _Tp  value_type;
      typedef _Tp& reference;
      typedef _Tp* pointer;

      typedef bidirectional_iterator_tag iterator_category;
      typedef ptrdiff_t                  difference_type;

      typedef _Rb_tree_iterator<_Tp>        _Self;
      typedef _Rb_tree_node_base::_Base_ptr _Base_ptr;
      typedef _Rb_tree_node<_Tp>*           _Link_type;

      _Rb_tree_iterator() throw()
      : _M_node() { }

      explicit
      _Rb_tree_iterator(_Base_ptr __x) throw()
      : _M_node(__x) { }

      reference
      operator*() const throw()
      { return *static_cast<_Link_type>(_M_node)->_M_valptr(); }

      pointer
      operator->() const throw()
      { return static_cast<_Link_type> (_M_node)->_M_valptr(); }

      _Self&
      operator++() throw()
      {
	_M_node = _Rb_tree_increment(_M_node);
	return *this;
      }

      _Self
      operator++(int) throw()
      {
	_Self __tmp = *this;
	_M_node = _Rb_tree_increment(_M_node);
	return __tmp;
      }

      _Self&
      operator--() throw()
      {
	_M_node = _Rb_tree_decrement(_M_node);
	return *this;
      }

      _Self
      operator--(int) throw()
      {
	_Self __tmp = *this;
	_M_node = _Rb_tree_decrement(_M_node);
	return __tmp;
      }

      bool
      operator==(const _Self& __x) const throw()
      { return _M_node == __x._M_node; }

      bool
      operator!=(const _Self& __x) const throw()
      { return _M_node != __x._M_node; }

      _Base_ptr _M_node;
  };

  template<typename _Tp>
    struct _Rb_tree_const_iterator
    {
      typedef _Tp        value_type;
      typedef const _Tp& reference;
      typedef const _Tp* pointer;

      typedef _Rb_tree_iterator<_Tp> iterator;

      typedef bidirectional_iterator_tag iterator_category;
      typedef ptrdiff_t                  difference_type;

      typedef _Rb_tree_const_iterator<_Tp>        _Self;
      typedef _Rb_tree_node_base::_Const_Base_ptr _Base_ptr;
      typedef const _Rb_tree_node<_Tp>*           _Link_type;

      _Rb_tree_const_iterator() throw()
      : _M_node() { }

      explicit
      _Rb_tree_const_iterator(_Base_ptr __x) throw()
      : _M_node(__x) { }

      _Rb_tree_const_iterator(const iterator& __it) throw()
      : _M_node(__it._M_node) { }

      iterator
      _M_const_cast() const throw()
      { return iterator(const_cast<typename iterator::_Base_ptr>(_M_node)); }

      reference
      operator*() const throw()
      { return *static_cast<_Link_type>(_M_node)->_M_valptr(); }

      pointer
      operator->() const throw()
      { return static_cast<_Link_type>(_M_node)->_M_valptr(); }

      _Self&
      operator++() throw()
      {
	_M_node = _Rb_tree_increment(_M_node);
	return *this;
      }

      _Self
      operator++(int) throw()
      {
	_Self __tmp = *this;
	_M_node = _Rb_tree_increment(_M_node);
	return __tmp;
      }

      _Self&
      operator--() throw()
      {
	_M_node = _Rb_tree_decrement(_M_node);
	return *this;
      }

      _Self
      operator--(int) throw()
      {
	_Self __tmp = *this;
	_M_node = _Rb_tree_decrement(_M_node);
	return __tmp;
      }

      bool
      operator==(const _Self& __x) const throw()
      { return _M_node == __x._M_node; }

      bool
      operator!=(const _Self& __x) const throw()
      { return _M_node != __x._M_node; }

      _Base_ptr _M_node;
    };

  template<typename _Val>
    inline bool
    operator==(const _Rb_tree_iterator<_Val>& __x,
               const _Rb_tree_const_iterator<_Val>& __y) throw()
    { return __x._M_node == __y._M_node; }

  template<typename _Val>
    inline bool
    operator!=(const _Rb_tree_iterator<_Val>& __x,
               const _Rb_tree_const_iterator<_Val>& __y) throw()
    { return __x._M_node != __y._M_node; }

  void
  _Rb_tree_insert_and_rebalance(const bool __insert_left,
                                _Rb_tree_node_base* __x,
                                _Rb_tree_node_base* __p,
                                _Rb_tree_node_base& __header) throw ();

  _Rb_tree_node_base*
  _Rb_tree_rebalance_for_erase(_Rb_tree_node_base* const __z,
			       _Rb_tree_node_base& __header) throw ();


  // ---------------------------------------------------------------------------
  // C++14 透明查找（is_transparent）探测（GCC 6.4 bits/stl_tree.h L344-357 改造）
  //
  // GCC 用 `__void_t<typename _Cmp::is_transparent>` 做 SFINAE；C++98 没有
  // void_t，用 sizeof 探针等价实现：比较器带嵌套 typedef `is_transparent`
  // 即为透明比较器（C++14 标准契约，如 std::less<void>）。
  //
  // B 类边界：C++14 的透明查找要求比较器自带 is_transparent，且其
  // operator() 能同时接受 key_type 与查找实参类型；本库只在编译期做
  // 「是否有 is_transparent」的 SFINAE 收窄，operator() 的转换能力由
  // 比较器自身决定（与 C++14 标准一致）。不满足时该重载从候选集移除。
  // ---------------------------------------------------------------------------
  template<typename _Cmp>
    struct __assoc_has_is_transparent
    {
    private:
      template<typename _Up>
	static char _S_test(typename _Up::is_transparent*);
      template<typename _Up>
	static int _S_test(...);
    public:
      enum { value = (sizeof(_S_test<_Cmp>(0)) == sizeof(char)) };
    };

  // 两参数版：value 依赖 _Kt，保证 enable_if 收窄发生在成员模板的
  // 推导阶段（C++98 的 SFINAE 只在「立即上下文」生效，不能让不依赖 _Kt
  // 的 enable_if<false> 在类实例化时硬报错）。
  template<typename _Cmp, typename _Kt>
    struct __assoc_is_transparent
    { enum { value = __assoc_has_is_transparent<_Cmp>::value }; };

  template<typename _Key, typename _Val, typename _KeyOfValue,
           typename _Compare, typename _Alloc = allocator<_Val> >
    class _Rb_tree
    {
      typedef typename __alloc_rebind<_Alloc,
				      _Rb_tree_node<_Val> >::type _Node_allocator;

      typedef __alloc_traits<_Node_allocator> _Alloc_traits;

      // C++14 `constexpr bool __move_storage = _S_propagate_on_move_assign()
      //   || _S_always_equal();` 的 C++98 等价：编译期布尔常量，用于选择
      // 移动赋值策略（只实例化被选中的一支，与 C++14 分支实例化面一致）。
      typedef cxx14::integral_constant<bool, 
	_Alloc_traits::propagate_on_container_move_assignment::value
	|| _Alloc_traits::is_always_equal::value> _Move_storage;

    protected:
      typedef _Rb_tree_node_base* 		_Base_ptr;
      typedef const _Rb_tree_node_base* 	_Const_Base_ptr;
      typedef _Rb_tree_node<_Val>* 		_Link_type;
      typedef const _Rb_tree_node<_Val>*	_Const_Link_type;

    private:
      // Functor recycling a pool of nodes and using allocation once the pool
      // is empty.
      struct _Reuse_or_alloc_node
      {
      private:
	// C++14 分支：`_Reuse_or_alloc_node(const _Reuse_or_alloc_node&) = delete;`
	// C++98 落地：private 声明、不定义（复制即链接错误，语义等价）。
	_Reuse_or_alloc_node(const _Reuse_or_alloc_node&);
	_Reuse_or_alloc_node& operator=(const _Reuse_or_alloc_node&);

      public:
	_Reuse_or_alloc_node(_Rb_tree& __t)
	  : _M_root(__t._M_root()), _M_nodes(__t._M_rightmost()), _M_t(__t)
	{
	  if (_M_root)
	    {
	      _M_root->_M_parent = 0;

	      if (_M_nodes->_M_left)
		_M_nodes = _M_nodes->_M_left;
	    }
	  else
	    _M_nodes = 0;
	}


	~_Reuse_or_alloc_node()
	{ _M_t._M_erase(static_cast<_Link_type>(_M_root)); }

	// C++14 分支此处理为 `_Arg&& _arg` + std::forward（右值转发）；本库只在
	// 复制/插入路径以左值调用该 functor，`const _Arg&` 是其等价落地
	// （tag/rvalue 语义由公共容器层的 tag 入口承担，见矩阵条目 #6）。
	template<typename _Arg>
	  _Link_type
	  operator()(const _Arg& __arg)
	  {
	    _Link_type __node = static_cast<_Link_type>(_M_extract());
	    if (__node)
	      {
		_M_t._M_destroy_node(__node);
		_M_t._M_construct_node(__node, __arg);
		return __node;
	      }

	    return _M_t._M_create_node(__arg);
	  }

      private:
	_Base_ptr
	_M_extract()
	{
	  if (!_M_nodes)
	    return _M_nodes;

	  _Base_ptr __node = _M_nodes;
	  _M_nodes = _M_nodes->_M_parent;
	  if (_M_nodes)
	    {
	      if (_M_nodes->_M_right == __node)
		{
		  _M_nodes->_M_right = 0;

		  if (_M_nodes->_M_left)
		    {
		      _M_nodes = _M_nodes->_M_left;

		      while (_M_nodes->_M_right)
			_M_nodes = _M_nodes->_M_right;

		      if (_M_nodes->_M_left)
			_M_nodes = _M_nodes->_M_left;
		    }
		}
	      else // __node is on the left.
		_M_nodes->_M_left = 0;
	    }
	  else
	    _M_root = 0;

	  return __node;
	}

	_Base_ptr _M_root;
	_Base_ptr _M_nodes;
	_Rb_tree& _M_t;
      };

      // Functor similar to the previous one but without any pool of nodes to
      // recycle.
      struct _Alloc_node
      {
	_Alloc_node(_Rb_tree& __t)
	  : _M_t(__t) { }

	// 同 _Reuse_or_alloc_node：C++14 分支 `_Arg&&` + std::forward 的 C++98 等价
	// 落地（矩阵条目 #7）。
	template<typename _Arg>
	  _Link_type
	  operator()(const _Arg& __arg) const
	  { return _M_t._M_create_node(__arg); }

      private:
	_Rb_tree& _M_t;
      };

    public:
      typedef _Key 				key_type;
      typedef _Val 				value_type;
      typedef value_type* 			pointer;
      typedef const value_type* 		const_pointer;
      typedef value_type& 			reference;
      typedef const value_type& 		const_reference;
      typedef size_t 				size_type;
      typedef ptrdiff_t 			difference_type;
      typedef _Alloc 				allocator_type;

      _Node_allocator&
      _M_get_Node_allocator() throw()
      { return *static_cast<_Node_allocator*>(&this->_M_impl); }
      
      const _Node_allocator&
      _M_get_Node_allocator() const throw()
      { return *static_cast<const _Node_allocator*>(&this->_M_impl); }

      allocator_type
      get_allocator() const throw()
      { return allocator_type(_M_get_Node_allocator()); }

    protected:
      _Link_type
      _M_get_node()
      { return _Alloc_traits::allocate(_M_get_Node_allocator(), 1); }

      void
      _M_put_node(_Link_type __p) throw()
      { _Alloc_traits::deallocate(_M_get_Node_allocator(), __p, 1); }

      // C++14 分支（源 L511-570 的 #else 支）：variadic `_M_construct_node`/
      // `_M_create_node`（节点内就地构造 value_type）+ 显式节点析构。C++98
      // 落地为 0~8 元定长重载（宏 CXX14_TREE_NODE_CTOR_n），两处等价差异：
      //   * C++14 的 `::new(__node) _Rb_tree_node<_Val>;`（构造节点壳，让
      //     aligned_membuf 生命周期开始）省去：本库节点布局下 value 是普通
      //     成员，节点与值都只在分配器原始内存上就地构造；
      //   * `_M_destroy_node` 不调用节点析构（否则会二次析构 value 成员），
      //     只销毁 value；C++14 里节点析构对 aligned_membuf 是平凡空操作。
      CXX14_TREE_NODE_CTOR_0()
      CXX14_TREE_NODE_CTOR_1(_A1)
      CXX14_TREE_NODE_CTOR_2(_A1, _A2)
      CXX14_TREE_NODE_CTOR_3(_A1, _A2, _A3)
      CXX14_TREE_NODE_CTOR_4(_A1, _A2, _A3, _A4)
      CXX14_TREE_NODE_CTOR_5(_A1, _A2, _A3, _A4, _A5)
      CXX14_TREE_NODE_CTOR_6(_A1, _A2, _A3, _A4, _A5, _A6)
      CXX14_TREE_NODE_CTOR_7(_A1, _A2, _A3, _A4, _A5, _A6, _A7)
      CXX14_TREE_NODE_CTOR_8(_A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8)

      // C++14 分支 `_M_destroy_node` 里的节点析构见上；这里只销毁 value。
      void
      _M_destroy_node(_Link_type __p)
      { _Alloc_traits::destroy(_M_get_Node_allocator(), __p->_M_valptr()); }

      void
      _M_drop_node(_Link_type __p) throw()
      {
	_M_destroy_node(__p);
	_M_put_node(__p);
      }

      template<typename _NodeGen>
	_Link_type
	_M_clone_node(_Const_Link_type __x, _NodeGen& __node_gen)
	{
	  _Link_type __tmp = __node_gen(*__x->_M_valptr());
	  __tmp->_M_color = __x->_M_color;
	  __tmp->_M_left = 0;
	  __tmp->_M_right = 0;
	  return __tmp;
	}

    protected:
      // Unused _Is_pod_comparator is kept as it is part of mangled name.
      template<typename _Key_compare,
	       bool /* _Is_pod_comparator */ = false>
        struct _Rb_tree_impl : public _Node_allocator
        {
	  _Key_compare		_M_key_compare;
	  _Rb_tree_node_base 	_M_header;
	  size_type 		_M_node_count; // Keeps track of size of tree.

	  _Rb_tree_impl()
	  : _Node_allocator(), _M_key_compare(), _M_header(),
	    _M_node_count(0)
	  { _M_initialize(); }

	  _Rb_tree_impl(const _Key_compare& __comp, const _Node_allocator& __a)
	  : _Node_allocator(__a), _M_key_compare(__comp), _M_header(),
	    _M_node_count(0)
	  { _M_initialize(); }

	  // C++11 分支：`_Rb_tree_impl(const _Key_compare&, _Node_allocator&&)`
	  // （源 L610-615）。C++98 落地为 cxx14::tag<_Node_allocator> 入口；本库
	  // 分配器是 C++98 简化契约的无状态五件套，“移动分配器”等价为拷贝构造。
	  _Rb_tree_impl(const _Key_compare& __comp,
			const cxx14::tag<_Node_allocator>& __a)
	  : _Node_allocator(__a.get()), _M_key_compare(__comp), _M_header(),
	    _M_node_count(0)
	  { _M_initialize(); }


	  void
	  _M_reset()
	  {
	    this->_M_header._M_parent = 0;
	    this->_M_header._M_left = &this->_M_header;
	    this->_M_header._M_right = &this->_M_header;
	    this->_M_node_count = 0;
	  }

	private:
	  void
	  _M_initialize()
	  {
	    this->_M_header._M_color = _S_red;
	    this->_M_header._M_parent = 0;
	    this->_M_header._M_left = &this->_M_header;
	    this->_M_header._M_right = &this->_M_header;
	  }	    
	};

      _Rb_tree_impl<_Compare> _M_impl;

    protected:
      _Base_ptr&
      _M_root() throw()
      { return this->_M_impl._M_header._M_parent; }

      _Const_Base_ptr
      _M_root() const throw()
      { return this->_M_impl._M_header._M_parent; }

      _Base_ptr&
      _M_leftmost() throw()
      { return this->_M_impl._M_header._M_left; }

      _Const_Base_ptr
      _M_leftmost() const throw()
      { return this->_M_impl._M_header._M_left; }

      _Base_ptr&
      _M_rightmost() throw()
      { return this->_M_impl._M_header._M_right; }

      _Const_Base_ptr
      _M_rightmost() const throw()
      { return this->_M_impl._M_header._M_right; }

      _Link_type
      _M_begin() throw()
      { return static_cast<_Link_type>(this->_M_impl._M_header._M_parent); }

      _Const_Link_type
      _M_begin() const throw()
      {
	return static_cast<_Const_Link_type>
	  (this->_M_impl._M_header._M_parent);
      }

      _Base_ptr
      _M_end() throw()
      { return &this->_M_impl._M_header; }

      _Const_Base_ptr
      _M_end() const throw()
      { return &this->_M_impl._M_header; }

      static const_reference
      _S_value(_Const_Link_type __x)
      { return *__x->_M_valptr(); }

      static const _Key&
      _S_key(_Const_Link_type __x)
      { return _KeyOfValue()(_S_value(__x)); }

      static _Link_type
      _S_left(_Base_ptr __x) throw()
      { return static_cast<_Link_type>(__x->_M_left); }

      static _Const_Link_type
      _S_left(_Const_Base_ptr __x) throw()
      { return static_cast<_Const_Link_type>(__x->_M_left); }

      static _Link_type
      _S_right(_Base_ptr __x) throw()
      { return static_cast<_Link_type>(__x->_M_right); }

      static _Const_Link_type
      _S_right(_Const_Base_ptr __x) throw()
      { return static_cast<_Const_Link_type>(__x->_M_right); }

      static const_reference
      _S_value(_Const_Base_ptr __x)
      { return *static_cast<_Const_Link_type>(__x)->_M_valptr(); }

      static const _Key&
      _S_key(_Const_Base_ptr __x)
      { return _KeyOfValue()(_S_value(__x)); }

      static _Base_ptr
      _S_minimum(_Base_ptr __x) throw()
      { return _Rb_tree_node_base::_S_minimum(__x); }

      static _Const_Base_ptr
      _S_minimum(_Const_Base_ptr __x) throw()
      { return _Rb_tree_node_base::_S_minimum(__x); }

      static _Base_ptr
      _S_maximum(_Base_ptr __x) throw()
      { return _Rb_tree_node_base::_S_maximum(__x); }

      static _Const_Base_ptr
      _S_maximum(_Const_Base_ptr __x) throw()
      { return _Rb_tree_node_base::_S_maximum(__x); }

    public:
      typedef _Rb_tree_iterator<value_type>       iterator;
      typedef _Rb_tree_const_iterator<value_type> const_iterator;

      typedef cxx14::reverse_iterator<iterator>       reverse_iterator;
      typedef cxx14::reverse_iterator<const_iterator> const_reverse_iterator;

      pair<_Base_ptr, _Base_ptr>
      _M_get_insert_unique_pos(const key_type& __k);

      pair<_Base_ptr, _Base_ptr>
      _M_get_insert_equal_pos(const key_type& __k);

      pair<_Base_ptr, _Base_ptr>
      _M_get_insert_hint_unique_pos(const_iterator __pos,
				    const key_type& __k);

      pair<_Base_ptr, _Base_ptr>
      _M_get_insert_hint_equal_pos(const_iterator __pos,
				   const key_type& __k);

    private:
      template<typename _NodeGen>
	iterator
	_M_insert_(_Base_ptr __x, _Base_ptr __y,
		   const value_type& __v, _NodeGen&);

      // ===== C++11 主分支新增：node 直插三助手（emplace 路径，源 L2091-2139）
      iterator
      _M_insert_node(_Base_ptr __x, _Base_ptr __y, _Link_type __z)
      {
	bool __insert_left = (__x != 0 || __y == _M_end()
			      || _M_impl._M_key_compare(_S_key(__z),
						_S_key(__y)));

	_Rb_tree_insert_and_rebalance(__insert_left, __z, __y,
				      this->_M_impl._M_header);
	++_M_impl._M_node_count;
	return iterator(__z);
      }

      // _GLIBCXX_RESOLVE_LIB_DEFECTS
      // 233. Insertion hints in associative containers.
      iterator
      _M_insert_lower(_Base_ptr __y, const value_type& __v);

      iterator
      _M_insert_equal_lower(const value_type& __x);

      iterator
      _M_insert_lower_node(_Base_ptr __p, _Link_type __z)
      {
	bool __insert_left = (__p == _M_end()
			      || !_M_impl._M_key_compare(_S_key(__p),
						 _S_key(__z)));

	_Rb_tree_insert_and_rebalance(__insert_left, __z, __p,
				      this->_M_impl._M_header);
	++_M_impl._M_node_count;
	return iterator(__z);
      }

      iterator
      _M_insert_equal_lower_node(_Link_type __z)
      {
	_Link_type __x = _M_begin();
	_Base_ptr __y = _M_end();
	while (__x != 0)
	  {
	    __y = __x;
	    __x = !_M_impl._M_key_compare(_S_key(__x), _S_key(__z)) ?
	          _S_left(__x) : _S_right(__x);
	  }
	return _M_insert_lower_node(__y, __z);
      }

      // ===== C++11 主分支 emplace 的共用插入逻辑（源 L2141-2239 四条路径）
      // 节点已就地构造好（见 _M_create_node），此处只做定位/插入；定位抛异常
      // 或唯一键判重命中时回收节点，分支结构与 C++14 分支逐行一致。
      pair<iterator, bool>
      _M_emplace_unique_node(_Link_type __z)
      {
	try
	  {
	    typedef pair<iterator, bool> _Res;
	    pair<_Base_ptr, _Base_ptr> __res
	      = _M_get_insert_unique_pos(_S_key(__z));
	    if (__res.second)
	      return _Res(_M_insert_node(__res.first, __res.second, __z), true);
	    _M_drop_node(__z);
	    return _Res(iterator(__res.first), false);
	  }
	catch(...)
	  {
	    _M_drop_node(__z);
	    throw;
	  }
      }

      iterator
      _M_emplace_equal_node(_Link_type __z)
      {
	try
	  {
	    pair<_Base_ptr, _Base_ptr> __res
	      = _M_get_insert_equal_pos(_S_key(__z));
	    return _M_insert_node(__res.first, __res.second, __z);
	  }
	catch(...)
	  {
	    _M_drop_node(__z);
	    throw;
	  }
      }

      iterator
      _M_emplace_hint_unique_node(const_iterator __pos, _Link_type __z)
      {
	try
	  {
	    pair<_Base_ptr, _Base_ptr> __res
	      = _M_get_insert_hint_unique_pos(__pos, _S_key(__z));
	    if (__res.second)
	      return _M_insert_node(__res.first, __res.second, __z);
	    _M_drop_node(__z);
	    return iterator(__res.first);
	  }
	catch(...)
	  {
	    _M_drop_node(__z);
	    throw;
	  }
      }

      iterator
      _M_emplace_hint_equal_node(const_iterator __pos, _Link_type __z)
      {
	try
	  {
	    pair<_Base_ptr, _Base_ptr> __res
	      = _M_get_insert_hint_equal_pos(__pos, _S_key(__z));
	    if (__res.second)
	      return _M_insert_node(__res.first, __res.second, __z);
	    return _M_insert_equal_lower_node(__z);
	  }
	catch(...)
	  {
	    _M_drop_node(__z);
	    throw;
	  }
      }

      template<typename _NodeGen>
	_Link_type
	_M_copy(_Const_Link_type __x, _Base_ptr __p, _NodeGen&);

      _Link_type
      _M_copy(_Const_Link_type __x, _Base_ptr __p)
      {
	_Alloc_node __an(*this);
	return _M_copy(__x, __p, __an);
      }

      void
      _M_erase(_Link_type __x);

      iterator
      _M_lower_bound(_Link_type __x, _Base_ptr __y,
		     const _Key& __k);

      const_iterator
      _M_lower_bound(_Const_Link_type __x, _Const_Base_ptr __y,
		     const _Key& __k) const;

      iterator
      _M_upper_bound(_Link_type __x, _Base_ptr __y,
		     const _Key& __k);

      const_iterator
      _M_upper_bound(_Const_Link_type __x, _Const_Base_ptr __y,
		     const _Key& __k) const;

    public:
      // allocation/deallocation
      _Rb_tree() { }

      _Rb_tree(const _Compare& __comp,
	       const allocator_type& __a = allocator_type())
      : _M_impl(__comp, _Node_allocator(__a)) { }

      _Rb_tree(const _Rb_tree& __x)
      : _M_impl(__x._M_impl._M_key_compare,
	        _Alloc_traits::select_on_container_copy_construction(__x._M_get_Node_allocator()))
      {
	if (__x._M_root() != 0)
	  {
	    _M_root() = _M_copy(__x._M_begin(), _M_end());
	    _M_leftmost() = _S_minimum(_M_root());
	    _M_rightmost() = _S_maximum(_M_root());
	    _M_impl._M_node_count = __x._M_impl._M_node_count;
	  }
      }


      // ===== C++11 主分支（源 L840-870）：分配器扩展构造与 tag 移动构造 =====
      // C++14 分支在 __cplusplus >= 201103L 时提供下列构造；C++98 落地：
      //   - “移动分配器” `_Node_allocator&&` → `cxx14::tag<_Node_allocator>`
      //     （无状态分配器契约下移动即拷贝）；
      //   - “移动树” `_Rb_tree&&` → `const cxx14::tag<_Rb_tree>&`：O(1) 接管
      //     节点，源树置空；分配器不相等时按 _M_move_data(false_type) 复制。

      /// Allocator-extended default constructor.
      _Rb_tree(const allocator_type& __a)
      : _M_impl(_Compare(), _Node_allocator(__a))
      { }

      /// Allocator-extended copy constructor.
      _Rb_tree(const _Rb_tree& __x, const allocator_type& __a)
      : _M_impl(__x._M_impl._M_key_compare, _Node_allocator(__a))
      {
	if (__x._M_root() != 0)
	  {
	    _M_root() = _M_copy(__x._M_begin(), _M_end());
	    _M_leftmost() = _S_minimum(_M_root());
	    _M_rightmost() = _S_maximum(_M_root());
	    _M_impl._M_node_count = __x._M_impl._M_node_count;
	  }
      }

      /// C++14 `_Rb_tree(_Rb_tree&&)` 的 C++98 载体形态。
      _Rb_tree(const cxx14::tag<_Rb_tree>& __x)
      : _M_impl(__x.get()._M_impl._M_key_compare,
		cxx14::move(__x.get()._M_get_Node_allocator()))
      {
	if (__x.get()._M_root() != 0)
	  _M_move_data(__x.get(), cxx14::true_type());
      }

      /// C++14 `_Rb_tree(_Rb_tree&&, const allocator_type&)` 的 C++98 载体形态。
      _Rb_tree(const cxx14::tag<_Rb_tree>& __x, const allocator_type& __a)
      : _M_impl(__x.get()._M_impl._M_key_compare, _Node_allocator(__a))
      {
	typedef cxx14::integral_constant<bool, _Alloc_traits::is_always_equal::value> __eq;
	if (__x.get()._M_root() != 0)
	  _M_move_data(__x.get(), __eq());
      }

      /// C++14 `_Rb_tree(_Rb_tree&&, _Node_allocator&&)` 的 C++98 载体形态。
      _Rb_tree(const cxx14::tag<_Rb_tree>& __x,
	       const cxx14::tag<_Node_allocator>& __a)
      : _M_impl(__x.get()._M_impl._M_key_compare, __a)
      {
	typedef cxx14::integral_constant<bool, _Alloc_traits::is_always_equal::value> __eq;
	if (__x.get()._M_root() != 0)
	  _M_move_data(__x.get(), __eq());
      }

      ~_Rb_tree() throw()
      { _M_erase(_M_begin()); }

      _Rb_tree&
      operator=(const _Rb_tree& __x);

      // Accessors.
      _Compare
      key_comp() const
      { return _M_impl._M_key_compare; }

      iterator
      begin() throw()
      { return iterator(this->_M_impl._M_header._M_left); }

      const_iterator
      begin() const throw()
      { return const_iterator(this->_M_impl._M_header._M_left); }

      iterator
      end() throw()
      { return iterator(&this->_M_impl._M_header); }

      const_iterator
      end() const throw()
      { return const_iterator(&this->_M_impl._M_header); }

      reverse_iterator
      rbegin() throw()
      { return reverse_iterator(end()); }

      const_reverse_iterator
      rbegin() const throw()
      { return const_reverse_iterator(end()); }

      reverse_iterator
      rend() throw()
      { return reverse_iterator(begin()); }

      const_reverse_iterator
      rend() const throw()
      { return const_reverse_iterator(begin()); }

      bool
      empty() const throw()
      { return _M_impl._M_node_count == 0; }

      size_type
      size() const throw() 
      { return _M_impl._M_node_count; }

      size_type
      max_size() const throw()
      { return _Alloc_traits::max_size(_M_get_Node_allocator()); }

      void
      swap(_Rb_tree& __t)
      ;

      // Insert/erase.
      pair<iterator, bool>
      _M_insert_unique(const value_type& __x);

      iterator
      _M_insert_equal(const value_type& __x);

      template<typename _NodeGen>
	iterator
	_M_insert_unique_(const_iterator __pos, const value_type& __x,
			  _NodeGen&);

      iterator
      _M_insert_unique_(const_iterator __pos, const value_type& __x)
      {
	_Alloc_node __an(*this);
	return _M_insert_unique_(__pos, __x, __an);
      }

      template<typename _NodeGen>
	iterator
	_M_insert_equal_(const_iterator __pos, const value_type& __x,
			 _NodeGen&);
      iterator
      _M_insert_equal_(const_iterator __pos, const value_type& __x)
      {
	_Alloc_node __an(*this);
	return _M_insert_equal_(__pos, __x, __an);
      }

      template<typename _InputIterator>
        void
        _M_insert_unique(_InputIterator __first, _InputIterator __last);

      template<typename _InputIterator>
        void
        _M_insert_equal(_InputIterator __first, _InputIterator __last);

      // ===== C++11/14 分支 emplace：variadic → 0~8 元定长重载 =====
      // 与 C++14 分支语义一致：先在节点内就地构造 value_type（无临时对象、
      // 无额外拷贝），再走唯一/重复 × 普通/hint 四条插入路径（共用逻辑见
      // 私有 *_node 助手）。C++14 分支在类外定义（源 L2091-2239），C++98
      // 落地为类内 inline，减少定长重载的定义样板。
      CXX14_TREE_EMPLACE_0()
      CXX14_TREE_EMPLACE_1(_A1)
      CXX14_TREE_EMPLACE_2(_A1, _A2)
      CXX14_TREE_EMPLACE_3(_A1, _A2, _A3)
      CXX14_TREE_EMPLACE_4(_A1, _A2, _A3, _A4)
      CXX14_TREE_EMPLACE_5(_A1, _A2, _A3, _A4, _A5)
      CXX14_TREE_EMPLACE_6(_A1, _A2, _A3, _A4, _A5, _A6)
      CXX14_TREE_EMPLACE_7(_A1, _A2, _A3, _A4, _A5, _A6, _A7)
      CXX14_TREE_EMPLACE_8(_A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8)

    private:
      void
      _M_erase_aux(const_iterator __position);

      void
      _M_erase_aux(const_iterator __first, const_iterator __last);

    public:
      // ===== C++11 主分支（源 L1027-1080，DR 130）：erase 返回 iterator ======
      // `_GLIBCXX_ABI_TAG_CXX11` 在 C++98 口径下无意义，去掉。
      iterator
      erase(iterator __position)
      {
	iterator __result = __position;
	++__result;
	_M_erase_aux(__position);
	return __result;
      }

      iterator
      erase(const_iterator __position)
      {
	const_iterator __result = __position;
	++__result;
	_M_erase_aux(__position);
	return __result._M_const_cast();
      }

      size_type
      erase(const key_type& __x);

      // C++14 分支的区间 erase 只有 const_iterator 形参（iterator 经
      // _Rb_tree_const_iterator 的隐式转换进入），返回末位置后的迭代器。
      iterator
      erase(const_iterator __first, const_iterator __last)
      {
	_M_erase_aux(__first, __last);
	return __last._M_const_cast();
      }

      void
      erase(const key_type* __first, const key_type* __last);

      void
      clear() throw()
      {
        _M_erase(_M_begin());
	_M_impl._M_reset();
      }

      // Set operations.
      iterator
      find(const key_type& __k);

      const_iterator
      find(const key_type& __k) const;

      size_type
      count(const key_type& __k) const;

      iterator
      lower_bound(const key_type& __k)
      { return _M_lower_bound(_M_begin(), _M_end(), __k); }

      const_iterator
      lower_bound(const key_type& __k) const
      { return _M_lower_bound(_M_begin(), _M_end(), __k); }

      iterator
      upper_bound(const key_type& __k)
      { return _M_upper_bound(_M_begin(), _M_end(), __k); }

      const_iterator
      upper_bound(const key_type& __k) const
      { return _M_upper_bound(_M_begin(), _M_end(), __k); }

      pair<iterator, iterator>
      equal_range(const key_type& __k);

      pair<const_iterator, const_iterator>
      equal_range(const key_type& __k) const;

      // ===== C++14 透明查找底层助手（GCC 6.4 bits/stl_tree.h L1120-1236 改造）=====
      // 调用方（map/multimap/set/multiset 的 C++14 透明 overload）用
      // __assoc_is_transparent 收窄，仅当比较器带 is_transparent 时才可达；
      // 实现逐行对照 GCC C++14 分支。
      template<typename _Kt>
	iterator
	_M_find_tr(const _Kt& __k)
	{
	  const _Rb_tree* __const_this = this;
	  return __const_this->_M_find_tr(__k)._M_const_cast();
	}

      template<typename _Kt>
	const_iterator
	_M_find_tr(const _Kt& __k) const
	{
	  const_iterator __j = _M_lower_bound_tr(__k);
	  if (__j != end()
	      && _M_impl._M_key_compare(__k, _S_key(__j._M_node)))
	    __j = end();
	  return __j;
	}

      template<typename _Kt>
	size_type
	_M_count_tr(const _Kt& __k) const
	{
	  const_iterator __p = _M_lower_bound_tr(__k);
	  const_iterator __q = _M_upper_bound_tr(__k);
	  return static_cast<size_type>(::cxx14::distance(__p, __q));
	}

      template<typename _Kt>
	iterator
	_M_lower_bound_tr(const _Kt& __k)
	{
	  const _Rb_tree* __const_this = this;
	  return __const_this->_M_lower_bound_tr(__k)._M_const_cast();
	}

      template<typename _Kt>
	const_iterator
	_M_lower_bound_tr(const _Kt& __k) const
	{
	  _Const_Link_type __x = _M_begin();
	  _Const_Base_ptr __y = _M_end();
	  while (__x != 0)
	    if (!_M_impl._M_key_compare(_S_key(__x), __k))
	      {
		__y = __x;
		__x = _S_left(__x);
	      }
	    else
	      __x = _S_right(__x);
	  return const_iterator(__y);
	}

      template<typename _Kt>
	iterator
	_M_upper_bound_tr(const _Kt& __k)
	{
	  const _Rb_tree* __const_this = this;
	  return __const_this->_M_upper_bound_tr(__k)._M_const_cast();
	}

      template<typename _Kt>
	const_iterator
      _M_upper_bound_tr(const _Kt& __k) const
	{
	  _Const_Link_type __x = _M_begin();
	  _Const_Base_ptr __y = _M_end();
	  while (__x != 0)
	    if (_M_impl._M_key_compare(__k, _S_key(__x)))
	      {
		__y = __x;
		__x = _S_left(__x);
	      }
	    else
	      __x = _S_right(__x);
	  return const_iterator(__y);
	}

      template<typename _Kt>
	pair<iterator, iterator>
	_M_equal_range_tr(const _Kt& __k)
	{
	  const _Rb_tree* __const_this = this;
	  pair<const_iterator, const_iterator> __ret
	    = __const_this->_M_equal_range_tr(__k);
	  return pair<iterator, iterator>(__ret.first._M_const_cast(),
					  __ret.second._M_const_cast());
	}

      template<typename _Kt>
	pair<const_iterator, const_iterator>
	_M_equal_range_tr(const _Kt& __k) const
	{
	  const_iterator __low = _M_lower_bound_tr(__k);
	  const_iterator __high = __low;
	  const _Compare& __cmp = _M_impl._M_key_compare;
	  while (__high != end() && !__cmp(__k, _S_key(__high._M_node)))
	    ++__high;
	  return pair<const_iterator, const_iterator>(__low, __high);
	}


      // ===== C++11 主分支（源 L1244-1276）：移动赋值与元素级重建助手 =====
      /// C++14 `operator=(_Rb_tree&&)` 的 C++98 载体形态（定义见类外）。
      _Rb_tree&
      operator=(const cxx14::tag<_Rb_tree>&);

      template<typename _Iterator>
	void
	_M_assign_unique(_Iterator, _Iterator);

      template<typename _Iterator>
	void
	_M_assign_equal(_Iterator, _Iterator);

    private:
      // Move elements from container with equal allocator.
      void
      _M_move_data(_Rb_tree&, cxx14::true_type);

      // Move elements from container with possibly non-equal allocator,
      // which might result in a copy not a move.
      void
      _M_move_data(_Rb_tree&, cxx14::false_type);

      // Move assignment from container with equal allocator.
      void
      _M_move_assign(_Rb_tree&, cxx14::true_type);

      // Move assignment from container with possibly non-equal allocator,
      // which might result in a copy not a move.
      void
      _M_move_assign(_Rb_tree&, cxx14::false_type);

    public:

      // Debugging.
      bool
      __rb_verify() const;

    };

  template<typename _Key, typename _Val, typename _KeyOfValue,
           typename _Compare, typename _Alloc>
    inline bool
    operator==(const _Rb_tree<_Key, _Val, _KeyOfValue, _Compare, _Alloc>& __x,
	       const _Rb_tree<_Key, _Val, _KeyOfValue, _Compare, _Alloc>& __y)
    {
      return __x.size() == __y.size()
	     && ::cxx14::equal(__x.begin(), __x.end(), __y.begin());
    }

  template<typename _Key, typename _Val, typename _KeyOfValue,
           typename _Compare, typename _Alloc>
    inline bool
    operator<(const _Rb_tree<_Key, _Val, _KeyOfValue, _Compare, _Alloc>& __x,
	      const _Rb_tree<_Key, _Val, _KeyOfValue, _Compare, _Alloc>& __y)
    {
      return ::cxx14::lexicographical_compare(__x.begin(), __x.end(), 
					  __y.begin(), __y.end());
    }

  template<typename _Key, typename _Val, typename _KeyOfValue,
           typename _Compare, typename _Alloc>
    inline bool
    operator!=(const _Rb_tree<_Key, _Val, _KeyOfValue, _Compare, _Alloc>& __x,
	       const _Rb_tree<_Key, _Val, _KeyOfValue, _Compare, _Alloc>& __y)
    { return !(__x == __y); }

  template<typename _Key, typename _Val, typename _KeyOfValue,
           typename _Compare, typename _Alloc>
    inline bool
    operator>(const _Rb_tree<_Key, _Val, _KeyOfValue, _Compare, _Alloc>& __x,
	      const _Rb_tree<_Key, _Val, _KeyOfValue, _Compare, _Alloc>& __y)
    { return __y < __x; }

  template<typename _Key, typename _Val, typename _KeyOfValue,
           typename _Compare, typename _Alloc>
    inline bool
    operator<=(const _Rb_tree<_Key, _Val, _KeyOfValue, _Compare, _Alloc>& __x,
	       const _Rb_tree<_Key, _Val, _KeyOfValue, _Compare, _Alloc>& __y)
    { return !(__y < __x); }

  template<typename _Key, typename _Val, typename _KeyOfValue,
           typename _Compare, typename _Alloc>
    inline bool
    operator>=(const _Rb_tree<_Key, _Val, _KeyOfValue, _Compare, _Alloc>& __x,
	       const _Rb_tree<_Key, _Val, _KeyOfValue, _Compare, _Alloc>& __y)
    { return !(__x < __y); }

  template<typename _Key, typename _Val, typename _KeyOfValue,
           typename _Compare, typename _Alloc>
    inline void
    swap(_Rb_tree<_Key, _Val, _KeyOfValue, _Compare, _Alloc>& __x,
	 _Rb_tree<_Key, _Val, _KeyOfValue, _Compare, _Alloc>& __y)
    { __x.swap(__y); }


  template<typename _Key, typename _Val, typename _KeyOfValue,
           typename _Compare, typename _Alloc>
    _Rb_tree<_Key, _Val, _KeyOfValue, _Compare, _Alloc>&
    _Rb_tree<_Key, _Val, _KeyOfValue, _Compare, _Alloc>::
    operator=(const _Rb_tree& __x)
    {
      if (this != &__x)
	{
	  // Note that _Key may be a constant type.

	  // C++11 分支此处按 allocator_traits::propagate_on_container_copy_
	  // assignment 决定是否 __alloc_on_copy；本库 allocator_traits 采用
	  // C++98 简化契约（propagate_on_container_copy_assignment 恒
	  // false_type、无 __alloc_on_copy），该分支恒不执行，等价省略。
	  _Reuse_or_alloc_node __roan(*this);
	  _M_impl._M_reset();
	  _M_impl._M_key_compare = __x._M_impl._M_key_compare;
	  if (__x._M_root() != 0)
	    {
	      _M_root() = _M_copy(__x._M_begin(), _M_end(), __roan);
	      _M_leftmost() = _S_minimum(_M_root());
	      _M_rightmost() = _S_maximum(_M_root());
	      _M_impl._M_node_count = __x._M_impl._M_node_count;
	    }
	}

      return *this;
    }

  // ===========================================================================
  // C++11 主分支（源 L1334-1472）：移动构造 / 移动赋值实现。
  // C++98 落地：lambda → _Alloc_node/_Reuse_or_alloc_node；std::move_if_noexcept
  // → 复制；std::true_type/false_type → cxx14::true_type/false_type；
  // std::__alloc_on_move → 本库分配器不传播，省略（等价死代码）。
  // ===========================================================================
  template<typename _Key, typename _Val, typename _KeyOfValue,
           typename _Compare, typename _Alloc>
    void
    _Rb_tree<_Key, _Val, _KeyOfValue, _Compare, _Alloc>::
    _M_move_data(_Rb_tree& __x, cxx14::true_type)
    {
      _M_root() = __x._M_root();
      _M_leftmost() = __x._M_leftmost();
      _M_rightmost() = __x._M_rightmost();
      _M_root()->_M_parent = _M_end();

      __x._M_root() = 0;
      __x._M_leftmost() = __x._M_end();
      __x._M_rightmost() = __x._M_end();

      this->_M_impl._M_node_count = __x._M_impl._M_node_count;
      __x._M_impl._M_node_count = 0;
    }

  template<typename _Key, typename _Val, typename _KeyOfValue,
           typename _Compare, typename _Alloc>
    void
    _Rb_tree<_Key, _Val, _KeyOfValue, _Compare, _Alloc>::
    _M_move_data(_Rb_tree& __x, cxx14::false_type)
    {
      if (_M_get_Node_allocator() == __x._M_get_Node_allocator())
	_M_move_data(__x, cxx14::true_type());
      else
	{
	  // C++14 分支用 lambda + std::move_if_noexcept 构造“可搬”的复制
	  // 节点；C++98 无移动，等价为逐节点复制（_Alloc_node）。
	  _Alloc_node __an(*this);
	  _M_root() = _M_copy(__x._M_begin(), _M_end(), __an);
	  _M_leftmost() = _S_minimum(_M_root());
	  _M_rightmost() = _S_maximum(_M_root());
	  _M_impl._M_node_count = __x._M_impl._M_node_count;
	}
    }

  template<typename _Key, typename _Val, typename _KeyOfValue,
           typename _Compare, typename _Alloc>
    inline void
    _Rb_tree<_Key, _Val, _KeyOfValue, _Compare, _Alloc>::
    _M_move_assign(_Rb_tree& __x, cxx14::true_type)
    {
      clear();
      if (__x._M_root() != 0)
	_M_move_data(__x, cxx14::true_type());
      // C++14 分支此处 std::__alloc_on_move；本库分配器不传播，省略。
    }

  template<typename _Key, typename _Val, typename _KeyOfValue,
           typename _Compare, typename _Alloc>
    void
    _Rb_tree<_Key, _Val, _KeyOfValue, _Compare, _Alloc>::
    _M_move_assign(_Rb_tree& __x, cxx14::false_type)
    {
      if (_M_get_Node_allocator() == __x._M_get_Node_allocator())
	return _M_move_assign(__x, cxx14::true_type());

      // Try to move each node reusing existing nodes and copying __x nodes
      // structure.
      _Reuse_or_alloc_node __roan(*this);
      _M_impl._M_reset();
      if (__x._M_root() != 0)
	{
	  _M_root() = _M_copy(__x._M_begin(), _M_end(), __roan);
	  _M_leftmost() = _S_minimum(_M_root());
	  _M_rightmost() = _S_maximum(_M_root());
	  _M_impl._M_node_count = __x._M_impl._M_node_count;
	  __x.clear();
	}
    }

  template<typename _Key, typename _Val, typename _KeyOfValue,
           typename _Compare, typename _Alloc>
    template<typename _Iterator>
      void
      _Rb_tree<_Key, _Val, _KeyOfValue, _Compare, _Alloc>::
      _M_assign_unique(_Iterator __first, _Iterator __last)
      {
	_Reuse_or_alloc_node __roan(*this);
	_M_impl._M_reset();
	for (; __first != __last; ++__first)
	  _M_insert_unique_(end(), *__first, __roan);
      }

  template<typename _Key, typename _Val, typename _KeyOfValue,
           typename _Compare, typename _Alloc>
    template<typename _Iterator>
      void
      _Rb_tree<_Key, _Val, _KeyOfValue, _Compare, _Alloc>::
      _M_assign_equal(_Iterator __first, _Iterator __last)
      {
	_Reuse_or_alloc_node __roan(*this);
	_M_impl._M_reset();
	for (; __first != __last; ++__first)
	  _M_insert_equal_(end(), *__first, __roan);
      }

  template<typename _Key, typename _Val, typename _KeyOfValue,
           typename _Compare, typename _Alloc>
    inline _Rb_tree<_Key, _Val, _KeyOfValue, _Compare, _Alloc>&
    _Rb_tree<_Key, _Val, _KeyOfValue, _Compare, _Alloc>::
    operator=(const cxx14::tag<_Rb_tree>& __x)
    {
      // C++14 分支的移动赋值不检查自赋值（自移动为未指定行为）；本库落地
      // 为幂等 no-op，避免自移动造成节点丢失（公共容器层的 tag 赋值已先
      // 自检，此处属防御性补强，不改变其它可观察语义）。
      if (this != &__x.get())
	{
	  _M_impl._M_key_compare = __x.get()._M_impl._M_key_compare;
	  _M_move_assign(__x.get(), _Move_storage());
	}
      return *this;
    }

  template<typename _Key, typename _Val, typename _KeyOfValue,
           typename _Compare, typename _Alloc>
    template<typename _NodeGen>
      typename _Rb_tree<_Key, _Val, _KeyOfValue, _Compare, _Alloc>::iterator
      _Rb_tree<_Key, _Val, _KeyOfValue, _Compare, _Alloc>::
      _M_insert_(_Base_ptr __x, _Base_ptr __p,
		 const _Val& __v,
		 _NodeGen& __node_gen)
      {
	bool __insert_left = (__x != 0 || __p == _M_end()
			      || _M_impl._M_key_compare(_KeyOfValue()(__v),
							_S_key(__p)));

	_Link_type __z = __node_gen(__v);

	_Rb_tree_insert_and_rebalance(__insert_left, __z, __p,
				      this->_M_impl._M_header);
	++_M_impl._M_node_count;
	return iterator(__z);
      }

  template<typename _Key, typename _Val, typename _KeyOfValue,
           typename _Compare, typename _Alloc>
    typename _Rb_tree<_Key, _Val, _KeyOfValue, _Compare, _Alloc>::iterator
    _Rb_tree<_Key, _Val, _KeyOfValue, _Compare, _Alloc>::
    _M_insert_lower(_Base_ptr __p, const _Val& __v)
    {
      bool __insert_left = (__p == _M_end()
			    || !_M_impl._M_key_compare(_S_key(__p),
						       _KeyOfValue()(__v)));

      _Link_type __z = _M_create_node(__v);

      _Rb_tree_insert_and_rebalance(__insert_left, __z, __p,
				    this->_M_impl._M_header);
      ++_M_impl._M_node_count;
      return iterator(__z);
    }

  template<typename _Key, typename _Val, typename _KeyOfValue,
           typename _Compare, typename _Alloc>
    typename _Rb_tree<_Key, _Val, _KeyOfValue, _Compare, _Alloc>::iterator
    _Rb_tree<_Key, _Val, _KeyOfValue, _Compare, _Alloc>::
    _M_insert_equal_lower(const _Val& __v)
    {
      _Link_type __x = _M_begin();
      _Base_ptr __y = _M_end();
      while (__x != 0)
	{
	  __y = __x;
	  __x = !_M_impl._M_key_compare(_S_key(__x), _KeyOfValue()(__v)) ?
	        _S_left(__x) : _S_right(__x);
	}
      return _M_insert_lower(__y, __v);
    }

  template<typename _Key, typename _Val, typename _KoV,
	   typename _Compare, typename _Alloc>
    template<typename _NodeGen>
      typename _Rb_tree<_Key, _Val, _KoV, _Compare, _Alloc>::_Link_type
      _Rb_tree<_Key, _Val, _KoV, _Compare, _Alloc>::
      _M_copy(_Const_Link_type __x, _Base_ptr __p, _NodeGen& __node_gen)
      {
	// Structural copy. __x and __p must be non-null.
	_Link_type __top = _M_clone_node(__x, __node_gen);
	__top->_M_parent = __p;

	try
	  {
	    if (__x->_M_right)
	      __top->_M_right = _M_copy(_S_right(__x), __top, __node_gen);
	    __p = __top;
	    __x = _S_left(__x);

	    while (__x != 0)
	      {
		_Link_type __y = _M_clone_node(__x, __node_gen);
		__p->_M_left = __y;
		__y->_M_parent = __p;
		if (__x->_M_right)
		  __y->_M_right = _M_copy(_S_right(__x), __y, __node_gen);
		__p = __y;
		__x = _S_left(__x);
	      }
	  }
	catch(...)
	  {
	    _M_erase(__top);
	    throw;
	  }
	return __top;
      }

  template<typename _Key, typename _Val, typename _KeyOfValue,
           typename _Compare, typename _Alloc>
    void
    _Rb_tree<_Key, _Val, _KeyOfValue, _Compare, _Alloc>::
    _M_erase(_Link_type __x)
    {
      // Erase without rebalancing.
      while (__x != 0)
	{
	  _M_erase(_S_right(__x));
	  _Link_type __y = _S_left(__x);
	  _M_drop_node(__x);
	  __x = __y;
	}
    }

  template<typename _Key, typename _Val, typename _KeyOfValue,
           typename _Compare, typename _Alloc>
    typename _Rb_tree<_Key, _Val, _KeyOfValue,
		      _Compare, _Alloc>::iterator
    _Rb_tree<_Key, _Val, _KeyOfValue, _Compare, _Alloc>::
    _M_lower_bound(_Link_type __x, _Base_ptr __y,
		   const _Key& __k)
    {
      while (__x != 0)
	if (!_M_impl._M_key_compare(_S_key(__x), __k))
	  __y = __x, __x = _S_left(__x);
	else
	  __x = _S_right(__x);
      return iterator(__y);
    }

  template<typename _Key, typename _Val, typename _KeyOfValue,
           typename _Compare, typename _Alloc>
    typename _Rb_tree<_Key, _Val, _KeyOfValue,
		      _Compare, _Alloc>::const_iterator
    _Rb_tree<_Key, _Val, _KeyOfValue, _Compare, _Alloc>::
    _M_lower_bound(_Const_Link_type __x, _Const_Base_ptr __y,
		   const _Key& __k) const
    {
      while (__x != 0)
	if (!_M_impl._M_key_compare(_S_key(__x), __k))
	  __y = __x, __x = _S_left(__x);
	else
	  __x = _S_right(__x);
      return const_iterator(__y);
    }

  template<typename _Key, typename _Val, typename _KeyOfValue,
           typename _Compare, typename _Alloc>
    typename _Rb_tree<_Key, _Val, _KeyOfValue,
		      _Compare, _Alloc>::iterator
    _Rb_tree<_Key, _Val, _KeyOfValue, _Compare, _Alloc>::
    _M_upper_bound(_Link_type __x, _Base_ptr __y,
		   const _Key& __k)
    {
      while (__x != 0)
	if (_M_impl._M_key_compare(__k, _S_key(__x)))
	  __y = __x, __x = _S_left(__x);
	else
	  __x = _S_right(__x);
      return iterator(__y);
    }

  template<typename _Key, typename _Val, typename _KeyOfValue,
           typename _Compare, typename _Alloc>
    typename _Rb_tree<_Key, _Val, _KeyOfValue,
		      _Compare, _Alloc>::const_iterator
    _Rb_tree<_Key, _Val, _KeyOfValue, _Compare, _Alloc>::
    _M_upper_bound(_Const_Link_type __x, _Const_Base_ptr __y,
		   const _Key& __k) const
    {
      while (__x != 0)
	if (_M_impl._M_key_compare(__k, _S_key(__x)))
	  __y = __x, __x = _S_left(__x);
	else
	  __x = _S_right(__x);
      return const_iterator(__y);
    }

  template<typename _Key, typename _Val, typename _KeyOfValue,
           typename _Compare, typename _Alloc>
    pair<typename _Rb_tree<_Key, _Val, _KeyOfValue,
			   _Compare, _Alloc>::iterator,
	 typename _Rb_tree<_Key, _Val, _KeyOfValue,
			   _Compare, _Alloc>::iterator>
    _Rb_tree<_Key, _Val, _KeyOfValue, _Compare, _Alloc>::
    equal_range(const _Key& __k)
    {
      _Link_type __x = _M_begin();
      _Base_ptr __y = _M_end();
      while (__x != 0)
	{
	  if (_M_impl._M_key_compare(_S_key(__x), __k))
	    __x = _S_right(__x);
	  else if (_M_impl._M_key_compare(__k, _S_key(__x)))
	    __y = __x, __x = _S_left(__x);
	  else
	    {
	      _Link_type __xu(__x);
	      _Base_ptr __yu(__y);
	      __y = __x, __x = _S_left(__x);
	      __xu = _S_right(__xu);
	      return pair<iterator,
		          iterator>(_M_lower_bound(__x, __y, __k),
				    _M_upper_bound(__xu, __yu, __k));
	    }
	}
      return pair<iterator, iterator>(iterator(__y),
				      iterator(__y));
    }

  template<typename _Key, typename _Val, typename _KeyOfValue,
           typename _Compare, typename _Alloc>
    pair<typename _Rb_tree<_Key, _Val, _KeyOfValue,
			   _Compare, _Alloc>::const_iterator,
	 typename _Rb_tree<_Key, _Val, _KeyOfValue,
			   _Compare, _Alloc>::const_iterator>
    _Rb_tree<_Key, _Val, _KeyOfValue, _Compare, _Alloc>::
    equal_range(const _Key& __k) const
    {
      _Const_Link_type __x = _M_begin();
      _Const_Base_ptr __y = _M_end();
      while (__x != 0)
	{
	  if (_M_impl._M_key_compare(_S_key(__x), __k))
	    __x = _S_right(__x);
	  else if (_M_impl._M_key_compare(__k, _S_key(__x)))
	    __y = __x, __x = _S_left(__x);
	  else
	    {
	      _Const_Link_type __xu(__x);
	      _Const_Base_ptr __yu(__y);
	      __y = __x, __x = _S_left(__x);
	      __xu = _S_right(__xu);
	      return pair<const_iterator,
		          const_iterator>(_M_lower_bound(__x, __y, __k),
					  _M_upper_bound(__xu, __yu, __k));
	    }
	}
      return pair<const_iterator, const_iterator>(const_iterator(__y),
						  const_iterator(__y));
    }

  template<typename _Key, typename _Val, typename _KeyOfValue,
           typename _Compare, typename _Alloc>
    void
    _Rb_tree<_Key, _Val, _KeyOfValue, _Compare, _Alloc>::
    swap(_Rb_tree& __t)
    
    {
      if (_M_root() == 0)
	{
	  if (__t._M_root() != 0)
	    {
	      _M_root() = __t._M_root();
	      _M_leftmost() = __t._M_leftmost();
	      _M_rightmost() = __t._M_rightmost();
	      _M_root()->_M_parent = _M_end();
	      _M_impl._M_node_count = __t._M_impl._M_node_count;
	      
	      __t._M_impl._M_reset();
	    }
	}
      else if (__t._M_root() == 0)
	{
	  __t._M_root() = _M_root();
	  __t._M_leftmost() = _M_leftmost();
	  __t._M_rightmost() = _M_rightmost();
	  __t._M_root()->_M_parent = __t._M_end();
	  __t._M_impl._M_node_count = _M_impl._M_node_count;
	  
	  _M_impl._M_reset();
	}
      else
	{
	  _Rb_tree_swap(_M_root(),__t._M_root());
	  _Rb_tree_swap(_M_leftmost(),__t._M_leftmost());
	  _Rb_tree_swap(_M_rightmost(),__t._M_rightmost());
	  
	  _M_root()->_M_parent = _M_end();
	  __t._M_root()->_M_parent = __t._M_end();
	  _Rb_tree_swap(this->_M_impl._M_node_count, __t._M_impl._M_node_count);
	}
      // No need to swap header's color as it does not change.
      _Rb_tree_swap(this->_M_impl._M_key_compare, __t._M_impl._M_key_compare);

      // C++14 _Alloc_traits::_S_on_swap：POC-SW=true 时交换分配器实例
      // （A-R5-ALLOC-002；GCC 6.4 stl_tree.h 原文同位置）。
      _Alloc_traits::_S_on_swap(_M_get_Node_allocator(),
				__t._M_get_Node_allocator());
    }

  template<typename _Key, typename _Val, typename _KeyOfValue,
           typename _Compare, typename _Alloc>
    pair<typename _Rb_tree<_Key, _Val, _KeyOfValue,
			   _Compare, _Alloc>::_Base_ptr,
	 typename _Rb_tree<_Key, _Val, _KeyOfValue,
			   _Compare, _Alloc>::_Base_ptr>
    _Rb_tree<_Key, _Val, _KeyOfValue, _Compare, _Alloc>::
    _M_get_insert_unique_pos(const key_type& __k)
    {
      typedef pair<_Base_ptr, _Base_ptr> _Res;
      _Link_type __x = _M_begin();
      _Base_ptr __y = _M_end();
      bool __comp = true;
      while (__x != 0)
	{
	  __y = __x;
	  __comp = _M_impl._M_key_compare(__k, _S_key(__x));
	  __x = __comp ? _S_left(__x) : _S_right(__x);
	}
      iterator __j = iterator(__y);
      if (__comp)
	{
	  if (__j == begin())
	    return _Res(__x, __y);
	  else
	    --__j;
	}
      if (_M_impl._M_key_compare(_S_key(__j._M_node), __k))
	return _Res(__x, __y);
      return _Res(__j._M_node, 0);
    }

  template<typename _Key, typename _Val, typename _KeyOfValue,
           typename _Compare, typename _Alloc>
    pair<typename _Rb_tree<_Key, _Val, _KeyOfValue,
			   _Compare, _Alloc>::_Base_ptr,
	 typename _Rb_tree<_Key, _Val, _KeyOfValue,
			   _Compare, _Alloc>::_Base_ptr>
    _Rb_tree<_Key, _Val, _KeyOfValue, _Compare, _Alloc>::
    _M_get_insert_equal_pos(const key_type& __k)
    {
      typedef pair<_Base_ptr, _Base_ptr> _Res;
      _Link_type __x = _M_begin();
      _Base_ptr __y = _M_end();
      while (__x != 0)
	{
	  __y = __x;
	  __x = _M_impl._M_key_compare(__k, _S_key(__x)) ?
	        _S_left(__x) : _S_right(__x);
	}
      return _Res(__x, __y);
    }

  template<typename _Key, typename _Val, typename _KeyOfValue,
           typename _Compare, typename _Alloc>
    pair<typename _Rb_tree<_Key, _Val, _KeyOfValue,
			   _Compare, _Alloc>::iterator, bool>
    _Rb_tree<_Key, _Val, _KeyOfValue, _Compare, _Alloc>::
    _M_insert_unique(const _Val& __v)
    {
      typedef pair<iterator, bool> _Res;
      pair<_Base_ptr, _Base_ptr> __res
	= _M_get_insert_unique_pos(_KeyOfValue()(__v));

      if (__res.second)
	{
	  _Alloc_node __an(*this);
	  return _Res(_M_insert_(__res.first, __res.second,
				 __v, __an),
		      true);
	}

      return _Res(iterator(__res.first), false);
    }

  template<typename _Key, typename _Val, typename _KeyOfValue,
           typename _Compare, typename _Alloc>
    typename _Rb_tree<_Key, _Val, _KeyOfValue, _Compare, _Alloc>::iterator
    _Rb_tree<_Key, _Val, _KeyOfValue, _Compare, _Alloc>::
    _M_insert_equal(const _Val& __v)
    {
      pair<_Base_ptr, _Base_ptr> __res
	= _M_get_insert_equal_pos(_KeyOfValue()(__v));
      _Alloc_node __an(*this);
      return _M_insert_(__res.first, __res.second,
			__v, __an);
    }

  template<typename _Key, typename _Val, typename _KeyOfValue,
           typename _Compare, typename _Alloc>
    pair<typename _Rb_tree<_Key, _Val, _KeyOfValue,
			   _Compare, _Alloc>::_Base_ptr,
         typename _Rb_tree<_Key, _Val, _KeyOfValue,
			   _Compare, _Alloc>::_Base_ptr>
    _Rb_tree<_Key, _Val, _KeyOfValue, _Compare, _Alloc>::
    _M_get_insert_hint_unique_pos(const_iterator __position,
				  const key_type& __k)
    {
      iterator __pos = __position._M_const_cast();
      typedef pair<_Base_ptr, _Base_ptr> _Res;

      // end()
      if (__pos._M_node == _M_end())
	{
	  if (size() > 0
	      && _M_impl._M_key_compare(_S_key(_M_rightmost()), __k))
	    return _Res(0, _M_rightmost());
	  else
	    return _M_get_insert_unique_pos(__k);
	}
      else if (_M_impl._M_key_compare(__k, _S_key(__pos._M_node)))
	{
	  // First, try before...
	  iterator __before = __pos;
	  if (__pos._M_node == _M_leftmost()) // begin()
	    return _Res(_M_leftmost(), _M_leftmost());
	  else if (_M_impl._M_key_compare(_S_key((--__before)._M_node), __k))
	    {
	      if (_S_right(__before._M_node) == 0)
		return _Res(0, __before._M_node);
	      else
		return _Res(__pos._M_node, __pos._M_node);
	    }
	  else
	    return _M_get_insert_unique_pos(__k);
	}
      else if (_M_impl._M_key_compare(_S_key(__pos._M_node), __k))
	{
	  // ... then try after.
	  iterator __after = __pos;
	  if (__pos._M_node == _M_rightmost())
	    return _Res(0, _M_rightmost());
	  else if (_M_impl._M_key_compare(__k, _S_key((++__after)._M_node)))
	    {
	      if (_S_right(__pos._M_node) == 0)
		return _Res(0, __pos._M_node);
	      else
		return _Res(__after._M_node, __after._M_node);
	    }
	  else
	    return _M_get_insert_unique_pos(__k);
	}
      else
	// Equivalent keys.
	return _Res(__pos._M_node, 0);
    }

  template<typename _Key, typename _Val, typename _KeyOfValue,
           typename _Compare, typename _Alloc>
    template<typename _NodeGen>
      typename _Rb_tree<_Key, _Val, _KeyOfValue, _Compare, _Alloc>::iterator
      _Rb_tree<_Key, _Val, _KeyOfValue, _Compare, _Alloc>::
      _M_insert_unique_(const_iterator __position,
			const _Val& __v,
			_NodeGen& __node_gen)
    {
      pair<_Base_ptr, _Base_ptr> __res
	= _M_get_insert_hint_unique_pos(__position, _KeyOfValue()(__v));

      if (__res.second)
	return _M_insert_(__res.first, __res.second,
			  __v,
			  __node_gen);
      return iterator(__res.first);
    }

  template<typename _Key, typename _Val, typename _KeyOfValue,
           typename _Compare, typename _Alloc>
    pair<typename _Rb_tree<_Key, _Val, _KeyOfValue,
			   _Compare, _Alloc>::_Base_ptr,
         typename _Rb_tree<_Key, _Val, _KeyOfValue,
			   _Compare, _Alloc>::_Base_ptr>
    _Rb_tree<_Key, _Val, _KeyOfValue, _Compare, _Alloc>::
    _M_get_insert_hint_equal_pos(const_iterator __position, const key_type& __k)
    {
      iterator __pos = __position._M_const_cast();
      typedef pair<_Base_ptr, _Base_ptr> _Res;

      // end()
      if (__pos._M_node == _M_end())
	{
	  if (size() > 0
	      && !_M_impl._M_key_compare(__k, _S_key(_M_rightmost())))
	    return _Res(0, _M_rightmost());
	  else
	    return _M_get_insert_equal_pos(__k);
	}
      else if (!_M_impl._M_key_compare(_S_key(__pos._M_node), __k))
	{
	  // First, try before...
	  iterator __before = __pos;
	  if (__pos._M_node == _M_leftmost()) // begin()
	    return _Res(_M_leftmost(), _M_leftmost());
	  else if (!_M_impl._M_key_compare(__k, _S_key((--__before)._M_node)))
	    {
	      if (_S_right(__before._M_node) == 0)
		return _Res(0, __before._M_node);
	      else
		return _Res(__pos._M_node, __pos._M_node);
	    }
	  else
	    return _M_get_insert_equal_pos(__k);
	}
      else
	{
	  // ... then try after.  
	  iterator __after = __pos;
	  if (__pos._M_node == _M_rightmost())
	    return _Res(0, _M_rightmost());
	  else if (!_M_impl._M_key_compare(_S_key((++__after)._M_node), __k))
	    {
	      if (_S_right(__pos._M_node) == 0)
		return _Res(0, __pos._M_node);
	      else
		return _Res(__after._M_node, __after._M_node);
	    }
	  else
	    return _Res(0, 0);
	}
    }

  template<typename _Key, typename _Val, typename _KeyOfValue,
           typename _Compare, typename _Alloc>
    template<typename _NodeGen>
      typename _Rb_tree<_Key, _Val, _KeyOfValue, _Compare, _Alloc>::iterator
      _Rb_tree<_Key, _Val, _KeyOfValue, _Compare, _Alloc>::
      _M_insert_equal_(const_iterator __position,
		       const _Val& __v,
		       _NodeGen& __node_gen)
      {
	pair<_Base_ptr, _Base_ptr> __res
	  = _M_get_insert_hint_equal_pos(__position, _KeyOfValue()(__v));

	if (__res.second)
	  return _M_insert_(__res.first, __res.second,
			    __v,
			    __node_gen);

	return _M_insert_equal_lower(__v);
      }


  template<typename _Key, typename _Val, typename _KoV,
           typename _Cmp, typename _Alloc>
    template<class _II>
      void
      _Rb_tree<_Key, _Val, _KoV, _Cmp, _Alloc>::
      _M_insert_unique(_II __first, _II __last)
      {
	_Alloc_node __an(*this);
	for (; __first != __last; ++__first)
	  _M_insert_unique_(end(), *__first, __an);
      }

  template<typename _Key, typename _Val, typename _KoV,
           typename _Cmp, typename _Alloc>
    template<class _II>
      void
      _Rb_tree<_Key, _Val, _KoV, _Cmp, _Alloc>::
      _M_insert_equal(_II __first, _II __last)
      {
	_Alloc_node __an(*this);
	for (; __first != __last; ++__first)
	  _M_insert_equal_(end(), *__first, __an);
      }

  template<typename _Key, typename _Val, typename _KeyOfValue,
           typename _Compare, typename _Alloc>
    void
    _Rb_tree<_Key, _Val, _KeyOfValue, _Compare, _Alloc>::
    _M_erase_aux(const_iterator __position)
    {
      _Link_type __y =
	static_cast<_Link_type>(_Rb_tree_rebalance_for_erase
				(const_cast<_Base_ptr>(__position._M_node),
				 this->_M_impl._M_header));
      _M_drop_node(__y);
      --_M_impl._M_node_count;
    }

  template<typename _Key, typename _Val, typename _KeyOfValue,
           typename _Compare, typename _Alloc>
    void
    _Rb_tree<_Key, _Val, _KeyOfValue, _Compare, _Alloc>::
    _M_erase_aux(const_iterator __first, const_iterator __last)
    {
      if (__first == begin() && __last == end())
	clear();
      else
	while (__first != __last)
	  erase(__first++);
    }

  template<typename _Key, typename _Val, typename _KeyOfValue,
           typename _Compare, typename _Alloc>
    typename _Rb_tree<_Key, _Val, _KeyOfValue, _Compare, _Alloc>::size_type
    _Rb_tree<_Key, _Val, _KeyOfValue, _Compare, _Alloc>::
    erase(const _Key& __x)
    {
      pair<iterator, iterator> __p = equal_range(__x);
      const size_type __old_size = size();
      erase(__p.first, __p.second);
      return __old_size - size();
    }

  template<typename _Key, typename _Val, typename _KeyOfValue,
           typename _Compare, typename _Alloc>
    void
    _Rb_tree<_Key, _Val, _KeyOfValue, _Compare, _Alloc>::
    erase(const _Key* __first, const _Key* __last)
    {
      while (__first != __last)
	erase(*__first++);
    }

  template<typename _Key, typename _Val, typename _KeyOfValue,
           typename _Compare, typename _Alloc>
    typename _Rb_tree<_Key, _Val, _KeyOfValue,
		      _Compare, _Alloc>::iterator
    _Rb_tree<_Key, _Val, _KeyOfValue, _Compare, _Alloc>::
    find(const _Key& __k)
    {
      iterator __j = _M_lower_bound(_M_begin(), _M_end(), __k);
      return (__j == end()
	      || _M_impl._M_key_compare(__k,
					_S_key(__j._M_node))) ? end() : __j;
    }

  template<typename _Key, typename _Val, typename _KeyOfValue,
           typename _Compare, typename _Alloc>
    typename _Rb_tree<_Key, _Val, _KeyOfValue,
		      _Compare, _Alloc>::const_iterator
    _Rb_tree<_Key, _Val, _KeyOfValue, _Compare, _Alloc>::
    find(const _Key& __k) const
    {
      const_iterator __j = _M_lower_bound(_M_begin(), _M_end(), __k);
      return (__j == end()
	      || _M_impl._M_key_compare(__k, 
					_S_key(__j._M_node))) ? end() : __j;
    }

  template<typename _Key, typename _Val, typename _KeyOfValue,
           typename _Compare, typename _Alloc>
    typename _Rb_tree<_Key, _Val, _KeyOfValue, _Compare, _Alloc>::size_type
    _Rb_tree<_Key, _Val, _KeyOfValue, _Compare, _Alloc>::
    count(const _Key& __k) const
    {
      pair<const_iterator, const_iterator> __p = equal_range(__k);
      const size_type __n = ::cxx14::distance(__p.first, __p.second);
      return __n;
    }

  template<typename _Key, typename _Val, typename _KeyOfValue,
           typename _Compare, typename _Alloc>
    bool
    _Rb_tree<_Key,_Val,_KeyOfValue,_Compare,_Alloc>::__rb_verify() const
    {
      if (_M_impl._M_node_count == 0 || begin() == end())
	return _M_impl._M_node_count == 0 && begin() == end()
	       && this->_M_impl._M_header._M_left == _M_end()
	       && this->_M_impl._M_header._M_right == _M_end();

      unsigned int __len = _Rb_tree_black_count(_M_leftmost(), _M_root());
      for (const_iterator __it = begin(); __it != end(); ++__it)
	{
	  _Const_Link_type __x = static_cast<_Const_Link_type>(__it._M_node);
	  _Const_Link_type __L = _S_left(__x);
	  _Const_Link_type __R = _S_right(__x);

	  if (__x->_M_color == _S_red)
	    if ((__L && __L->_M_color == _S_red)
		|| (__R && __R->_M_color == _S_red))
	      return false;

	  if (__L && _M_impl._M_key_compare(_S_key(__x), _S_key(__L)))
	    return false;
	  if (__R && _M_impl._M_key_compare(_S_key(__R), _S_key(__x)))
	    return false;

	  if (!__L && !__R && _Rb_tree_black_count(__x, _M_root()) != __len)
	    return false;
	}

      if (_M_leftmost() != _Rb_tree_node_base::_S_minimum(_M_root()))
	return false;
      if (_M_rightmost() != _Rb_tree_node_base::_S_maximum(_M_root()))
	return false;
      return true;
    }

// C++98 定长变参宏族只在本头内展开，文件末尾回收（宏纪律）。
#undef CXX14_TREE_NODE_CTOR_0
#undef CXX14_TREE_NODE_CTOR_1
#undef CXX14_TREE_NODE_CTOR_2
#undef CXX14_TREE_NODE_CTOR_3
#undef CXX14_TREE_NODE_CTOR_4
#undef CXX14_TREE_NODE_CTOR_5
#undef CXX14_TREE_NODE_CTOR_6
#undef CXX14_TREE_NODE_CTOR_7
#undef CXX14_TREE_NODE_CTOR_8
#undef CXX14_TREE_EMPLACE_0
#undef CXX14_TREE_EMPLACE_1
#undef CXX14_TREE_EMPLACE_2
#undef CXX14_TREE_EMPLACE_3
#undef CXX14_TREE_EMPLACE_4
#undef CXX14_TREE_EMPLACE_5
#undef CXX14_TREE_EMPLACE_6
#undef CXX14_TREE_EMPLACE_7
#undef CXX14_TREE_EMPLACE_8

} // namespace container
} // namespace detail
} // namespace cxx14

#endif // _CXX14_DETAIL_CONTAINER_TREE_HPP
