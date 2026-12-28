// 版权与许可 —— 本文件改造自 GCC 6.4 libstdc++ <bits/stl_tree.h>（third_party 只读参考），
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

#ifndef CXX14_DETAIL_CONTAINER_TREE_HPP
#define CXX14_DETAIL_CONTAINER_TREE_HPP 1


#include <cxx14/detail/platform/compiler/noexcept_spec.hpp>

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
	_M_construct_node(_Link_type __node, _A1& __a1)                         \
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
	_M_create_node(_A1& __a1)                                               \
	{                                                                             \
	  _Link_type __tmp = _M_get_node();                                           \
	  _M_construct_node(__tmp, __a1);                                             \
	  return __tmp;                                                               \
	}
#define CXX14_TREE_NODE_CTOR_2(_A1, _A2)                                       \
	template<typename _A1, typename _A2>                                          \
	void                                                                          \
	_M_construct_node(_Link_type __node, _A1& __a1, _A2& __a2)        \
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
	_M_create_node(_A1& __a1, _A2& __a2)                              \
	{                                                                             \
	  _Link_type __tmp = _M_get_node();                                           \
	  _M_construct_node(__tmp, __a1, __a2);                                       \
	  return __tmp;                                                               \
	}
#define CXX14_TREE_NODE_CTOR_3(_A1, _A2, _A3)                                  \
	template<typename _A1, typename _A2, typename _A3>                            \
	void                                                                          \
	_M_construct_node(_Link_type __node, _A1& __a1, _A2& __a2, _A3& __a3) \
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
	_M_create_node(_A1& __a1, _A2& __a2, _A3& __a3)             \
	{                                                                             \
	  _Link_type __tmp = _M_get_node();                                           \
	  _M_construct_node(__tmp, __a1, __a2, __a3);                                 \
	  return __tmp;                                                               \
	}
#define CXX14_TREE_NODE_CTOR_4(_A1, _A2, _A3, _A4)                             \
	template<typename _A1, typename _A2, typename _A3, typename _A4>              \
	void                                                                          \
	_M_construct_node(_Link_type __node, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4) \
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
	_M_create_node(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4) \
	{                                                                             \
	  _Link_type __tmp = _M_get_node();                                           \
	  _M_construct_node(__tmp, __a1, __a2, __a3, __a4);                           \
	  return __tmp;                                                               \
	}
#define CXX14_TREE_NODE_CTOR_5(_A1, _A2, _A3, _A4, _A5)                        \
	template<typename _A1, typename _A2, typename _A3, typename _A4, typename _A5> \
	void                                                                          \
	_M_construct_node(_Link_type __node, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5) \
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
	_M_create_node(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5) \
	{                                                                             \
	  _Link_type __tmp = _M_get_node();                                           \
	  _M_construct_node(__tmp, __a1, __a2, __a3, __a4, __a5);                     \
	  return __tmp;                                                               \
	}
#define CXX14_TREE_NODE_CTOR_6(_A1, _A2, _A3, _A4, _A5, _A6)                   \
	template<typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6> \
	void                                                                          \
	_M_construct_node(_Link_type __node, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6) \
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
	_M_create_node(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6) \
	{                                                                             \
	  _Link_type __tmp = _M_get_node();                                           \
	  _M_construct_node(__tmp, __a1, __a2, __a3, __a4, __a5, __a6);               \
	  return __tmp;                                                               \
	}
#define CXX14_TREE_NODE_CTOR_7(_A1, _A2, _A3, _A4, _A5, _A6, _A7)              \
	template<typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7> \
	void                                                                          \
	_M_construct_node(_Link_type __node, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7) \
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
	_M_create_node(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7) \
	{                                                                             \
	  _Link_type __tmp = _M_get_node();                                           \
	  _M_construct_node(__tmp, __a1, __a2, __a3, __a4, __a5, __a6, __a7);         \
	  return __tmp;                                                               \
	}
#define CXX14_TREE_NODE_CTOR_8(_A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8)         \
	template<typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8> \
	void                                                                          \
	_M_construct_node(_Link_type __node, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7, _A8& __a8) \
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
	_M_create_node(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7, _A8& __a8) \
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
#define CXX14_TREE_EMPLACE_1(_CV, _A1)                                              \
	template<typename _A1>                                                        \
	pair<iterator, bool>                                                          \
	_M_emplace_unique(_CV _A1& __a1)                                            \
	{ return _M_emplace_unique_node(_M_create_node(__a1)); }                      \
	template<typename _A1>                                                        \
	iterator                                                                      \
	_M_emplace_equal(_CV _A1& __a1)                                             \
	{ return _M_emplace_equal_node(_M_create_node(__a1)); }                       \
	template<typename _A1>                                                        \
	iterator                                                                      \
	_M_emplace_hint_unique(const_iterator __pos, _CV _A1& __a1)                 \
	{ return _M_emplace_hint_unique_node(__pos, _M_create_node(__a1)); }          \
	template<typename _A1>                                                        \
	iterator                                                                      \
	_M_emplace_hint_equal(const_iterator __pos, _CV _A1& __a1)                  \
	{ return _M_emplace_hint_equal_node(__pos, _M_create_node(__a1)); }
#define CXX14_TREE_EMPLACE_2(_CV, _A1, _A2)                                         \
	template<typename _A1, typename _A2>                                          \
	pair<iterator, bool>                                                          \
	_M_emplace_unique(_CV _A1& __a1, _CV _A2& __a2)                           \
	{ return _M_emplace_unique_node(_M_create_node(__a1, __a2)); }                \
	template<typename _A1, typename _A2>                                          \
	iterator                                                                      \
	_M_emplace_equal(_CV _A1& __a1, _CV _A2& __a2)                            \
	{ return _M_emplace_equal_node(_M_create_node(__a1, __a2)); }                 \
	template<typename _A1, typename _A2>                                          \
	iterator                                                                      \
	_M_emplace_hint_unique(const_iterator __pos, _CV _A1& __a1, _CV _A2& __a2) \
	{ return _M_emplace_hint_unique_node(__pos, _M_create_node(__a1, __a2)); }    \
	template<typename _A1, typename _A2>                                          \
	iterator                                                                      \
	_M_emplace_hint_equal(const_iterator __pos, _CV _A1& __a1, _CV _A2& __a2) \
	{ return _M_emplace_hint_equal_node(__pos, _M_create_node(__a1, __a2)); }
#define CXX14_TREE_EMPLACE_3(_CV, _A1, _A2, _A3)                                    \
	template<typename _A1, typename _A2, typename _A3>                            \
	pair<iterator, bool>                                                          \
	_M_emplace_unique(_CV _A1& __a1, _CV _A2& __a2, _CV _A3& __a3)          \
	{ return _M_emplace_unique_node(_M_create_node(__a1, __a2, __a3)); }          \
	template<typename _A1, typename _A2, typename _A3>                            \
	iterator                                                                      \
	_M_emplace_equal(_CV _A1& __a1, _CV _A2& __a2, _CV _A3& __a3)           \
	{ return _M_emplace_equal_node(_M_create_node(__a1, __a2, __a3)); }           \
	template<typename _A1, typename _A2, typename _A3>                            \
	iterator                                                                      \
	_M_emplace_hint_unique(const_iterator __pos, _CV _A1& __a1, _CV _A2& __a2, _CV _A3& __a3) \
	{ return _M_emplace_hint_unique_node(__pos, _M_create_node(__a1, __a2, __a3)); } \
	template<typename _A1, typename _A2, typename _A3>                            \
	iterator                                                                      \
	_M_emplace_hint_equal(const_iterator __pos, _CV _A1& __a1, _CV _A2& __a2, _CV _A3& __a3) \
	{ return _M_emplace_hint_equal_node(__pos, _M_create_node(__a1, __a2, __a3)); }
#define CXX14_TREE_EMPLACE_4(_CV, _A1, _A2, _A3, _A4)                               \
	template<typename _A1, typename _A2, typename _A3, typename _A4>              \
	pair<iterator, bool>                                                          \
	_M_emplace_unique(_CV _A1& __a1, _CV _A2& __a2, _CV _A3& __a3, _CV _A4& __a4) \
	{ return _M_emplace_unique_node(_M_create_node(__a1, __a2, __a3, __a4)); }    \
	template<typename _A1, typename _A2, typename _A3, typename _A4>              \
	iterator                                                                      \
	_M_emplace_equal(_CV _A1& __a1, _CV _A2& __a2, _CV _A3& __a3, _CV _A4& __a4) \
	{ return _M_emplace_equal_node(_M_create_node(__a1, __a2, __a3, __a4)); }     \
	template<typename _A1, typename _A2, typename _A3, typename _A4>              \
	iterator                                                                      \
	_M_emplace_hint_unique(const_iterator __pos, _CV _A1& __a1, _CV _A2& __a2, _CV _A3& __a3, _CV _A4& __a4) \
	{ return _M_emplace_hint_unique_node(__pos, _M_create_node(__a1, __a2, __a3, __a4)); } \
	template<typename _A1, typename _A2, typename _A3, typename _A4>              \
	iterator                                                                      \
	_M_emplace_hint_equal(const_iterator __pos, _CV _A1& __a1, _CV _A2& __a2, _CV _A3& __a3, _CV _A4& __a4) \
	{ return _M_emplace_hint_equal_node(__pos, _M_create_node(__a1, __a2, __a3, __a4)); }
#define CXX14_TREE_EMPLACE_5(_CV, _A1, _A2, _A3, _A4, _A5)                          \
	template<typename _A1, typename _A2, typename _A3, typename _A4, typename _A5> \
	pair<iterator, bool>                                                          \
	_M_emplace_unique(_CV _A1& __a1, _CV _A2& __a2, _CV _A3& __a3, _CV _A4& __a4, _CV _A5& __a5) \
	{ return _M_emplace_unique_node(_M_create_node(__a1, __a2, __a3, __a4, __a5)); } \
	template<typename _A1, typename _A2, typename _A3, typename _A4, typename _A5> \
	iterator                                                                      \
	_M_emplace_equal(_CV _A1& __a1, _CV _A2& __a2, _CV _A3& __a3, _CV _A4& __a4, _CV _A5& __a5) \
	{ return _M_emplace_equal_node(_M_create_node(__a1, __a2, __a3, __a4, __a5)); } \
	template<typename _A1, typename _A2, typename _A3, typename _A4, typename _A5> \
	iterator                                                                      \
	_M_emplace_hint_unique(const_iterator __pos, _CV _A1& __a1, _CV _A2& __a2, _CV _A3& __a3, _CV _A4& __a4, _CV _A5& __a5) \
	{ return _M_emplace_hint_unique_node(__pos, _M_create_node(__a1, __a2, __a3, __a4, __a5)); } \
	template<typename _A1, typename _A2, typename _A3, typename _A4, typename _A5> \
	iterator                                                                      \
	_M_emplace_hint_equal(const_iterator __pos, _CV _A1& __a1, _CV _A2& __a2, _CV _A3& __a3, _CV _A4& __a4, _CV _A5& __a5) \
	{ return _M_emplace_hint_equal_node(__pos, _M_create_node(__a1, __a2, __a3, __a4, __a5)); }
#define CXX14_TREE_EMPLACE_6(_CV, _A1, _A2, _A3, _A4, _A5, _A6)                     \
	template<typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6> \
	pair<iterator, bool>                                                          \
	_M_emplace_unique(_CV _A1& __a1, _CV _A2& __a2, _CV _A3& __a3, _CV _A4& __a4, _CV _A5& __a5, _CV _A6& __a6) \
	{ return _M_emplace_unique_node(_M_create_node(__a1, __a2, __a3, __a4, __a5, __a6)); } \
	template<typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6> \
	iterator                                                                      \
	_M_emplace_equal(_CV _A1& __a1, _CV _A2& __a2, _CV _A3& __a3, _CV _A4& __a4, _CV _A5& __a5, _CV _A6& __a6) \
	{ return _M_emplace_equal_node(_M_create_node(__a1, __a2, __a3, __a4, __a5, __a6)); } \
	template<typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6> \
	iterator                                                                      \
	_M_emplace_hint_unique(const_iterator __pos, _CV _A1& __a1, _CV _A2& __a2, _CV _A3& __a3, _CV _A4& __a4, _CV _A5& __a5, _CV _A6& __a6) \
	{ return _M_emplace_hint_unique_node(__pos, _M_create_node(__a1, __a2, __a3, __a4, __a5, __a6)); } \
	template<typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6> \
	iterator                                                                      \
	_M_emplace_hint_equal(const_iterator __pos, _CV _A1& __a1, _CV _A2& __a2, _CV _A3& __a3, _CV _A4& __a4, _CV _A5& __a5, _CV _A6& __a6) \
	{ return _M_emplace_hint_equal_node(__pos, _M_create_node(__a1, __a2, __a3, __a4, __a5, __a6)); }
#define CXX14_TREE_EMPLACE_7(_CV, _A1, _A2, _A3, _A4, _A5, _A6, _A7)                \
	template<typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7> \
	pair<iterator, bool>                                                          \
	_M_emplace_unique(_CV _A1& __a1, _CV _A2& __a2, _CV _A3& __a3, _CV _A4& __a4, _CV _A5& __a5, _CV _A6& __a6, _CV _A7& __a7) \
	{ return _M_emplace_unique_node(_M_create_node(__a1, __a2, __a3, __a4, __a5, __a6, __a7)); } \
	template<typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7> \
	iterator                                                                      \
	_M_emplace_equal(_CV _A1& __a1, _CV _A2& __a2, _CV _A3& __a3, _CV _A4& __a4, _CV _A5& __a5, _CV _A6& __a6, _CV _A7& __a7) \
	{ return _M_emplace_equal_node(_M_create_node(__a1, __a2, __a3, __a4, __a5, __a6, __a7)); } \
	template<typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7> \
	iterator                                                                      \
	_M_emplace_hint_unique(const_iterator __pos, _CV _A1& __a1, _CV _A2& __a2, _CV _A3& __a3, _CV _A4& __a4, _CV _A5& __a5, _CV _A6& __a6, _CV _A7& __a7) \
	{ return _M_emplace_hint_unique_node(__pos, _M_create_node(__a1, __a2, __a3, __a4, __a5, __a6, __a7)); } \
	template<typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7> \
	iterator                                                                      \
	_M_emplace_hint_equal(const_iterator __pos, _CV _A1& __a1, _CV _A2& __a2, _CV _A3& __a3, _CV _A4& __a4, _CV _A5& __a5, _CV _A6& __a6, _CV _A7& __a7) \
	{ return _M_emplace_hint_equal_node(__pos, _M_create_node(__a1, __a2, __a3, __a4, __a5, __a6, __a7)); }
#define CXX14_TREE_EMPLACE_8(_CV, _A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8)           \
	template<typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8> \
	pair<iterator, bool>                                                          \
	_M_emplace_unique(_CV _A1& __a1, _CV _A2& __a2, _CV _A3& __a3, _CV _A4& __a4, _CV _A5& __a5, _CV _A6& __a6, _CV _A7& __a7, _CV _A8& __a8) \
	{ return _M_emplace_unique_node(_M_create_node(__a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8)); } \
	template<typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8> \
	iterator                                                                      \
	_M_emplace_equal(_CV _A1& __a1, _CV _A2& __a2, _CV _A3& __a3, _CV _A4& __a4, _CV _A5& __a5, _CV _A6& __a6, _CV _A7& __a7, _CV _A8& __a8) \
	{ return _M_emplace_equal_node(_M_create_node(__a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8)); } \
	template<typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8> \
	iterator                                                                      \
	_M_emplace_hint_unique(const_iterator __pos, _CV _A1& __a1, _CV _A2& __a2, _CV _A3& __a3, _CV _A4& __a4, _CV _A5& __a5, _CV _A6& __a6, _CV _A7& __a7, _CV _A8& __a8) \
	{ return _M_emplace_hint_unique_node(__pos, _M_create_node(__a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8)); } \
	template<typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8> \
	iterator                                                                      \
	_M_emplace_hint_equal(const_iterator __pos, _CV _A1& __a1, _CV _A2& __a2, _CV _A3& __a3, _CV _A4& __a4, _CV _A5& __a5, _CV _A6& __a6, _CV _A7& __a7, _CV _A8& __a8) \
	{ return _M_emplace_hint_equal_node(__pos, _M_create_node(__a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8)); }

namespace cxx14
{
namespace detail
{
namespace container
{

using ::std::size_t;
using ::std::ptrdiff_t;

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
    _S_minimum(_Base_ptr __x) CXX14_DETAIL_NOEXCEPT
    {
      while (__x->_M_left != 0) __x = __x->_M_left;
      return __x;
    }

    static _Const_Base_ptr
    _S_minimum(_Const_Base_ptr __x) CXX14_DETAIL_NOEXCEPT
    {
      while (__x->_M_left != 0) __x = __x->_M_left;
      return __x;
    }

    static _Base_ptr
    _S_maximum(_Base_ptr __x) CXX14_DETAIL_NOEXCEPT
    {
      while (__x->_M_right != 0) __x = __x->_M_right;
      return __x;
    }

    static _Const_Base_ptr
    _S_maximum(_Const_Base_ptr __x) CXX14_DETAIL_NOEXCEPT
    {
      while (__x->_M_right != 0) __x = __x->_M_right;
      return __x;
    }
  };

  template<typename _Val>
    struct _Rb_tree_node : public _Rb_tree_node_base
    {
      typedef _Rb_tree_node<_Val>* _Link_type;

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

    __x->_M_parent = __p;
    __x->_M_left = 0;
    __x->_M_right = 0;
    __x->_M_color = _S_red;

    if (__insert_left)
      {
        __p->_M_left = __x;

        if (__p == &__header)
        {
            __header._M_parent = __x;
            __header._M_right = __x;
        }
        else if (__p == __header._M_left)
          __header._M_left = __x;
      }
    else
      {
        __p->_M_right = __x;

        if (__p == __header._M_right)
          __header._M_right = __x;
      }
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

    if (__y->_M_left == 0)
      __x = __y->_M_right;
    else
      if (__y->_M_right == 0)
	__x = __y->_M_left;
      else
	{
	  __y = __y->_M_right;
	  while (__y->_M_left != 0)
	    __y = __y->_M_left;
	  __x = __y->_M_right;
	}
    if (__y != __z)
      {
	__z->_M_left->_M_parent = __y;
	__y->_M_left = __z->_M_left;
	if (__y != __z->_M_right)
	  {
	    __x_parent = __y->_M_parent;
	    if (__x) __x->_M_parent = __y->_M_parent;
	    __y->_M_parent->_M_left = __x;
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
      }
    else
      {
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
	    if (__z->_M_right == 0)
	      __leftmost = __z->_M_parent;
	    else
	      __leftmost = _Rb_tree_node_base::_S_minimum(__x);
	  }
	if (__rightmost == __z)
	  {
	    if (__z->_M_left == 0)
	      __rightmost = __z->_M_parent;
	    else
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

      _Rb_tree_iterator() CXX14_DETAIL_NOEXCEPT
      : _M_node() { }

      explicit
      _Rb_tree_iterator(_Base_ptr __x) CXX14_DETAIL_NOEXCEPT
      : _M_node(__x) { }

      reference
      operator*() const CXX14_DETAIL_NOEXCEPT
      { return *static_cast<_Link_type>(_M_node)->_M_valptr(); }

      pointer
      operator->() const CXX14_DETAIL_NOEXCEPT
      { return static_cast<_Link_type> (_M_node)->_M_valptr(); }

      _Self&
      operator++() CXX14_DETAIL_NOEXCEPT
      {
	_M_node = _Rb_tree_increment(_M_node);
	return *this;
      }

      _Self
      operator++(int) CXX14_DETAIL_NOEXCEPT
      {
	_Self __tmp = *this;
	_M_node = _Rb_tree_increment(_M_node);
	return __tmp;
      }

      _Self&
      operator--() CXX14_DETAIL_NOEXCEPT
      {
	_M_node = _Rb_tree_decrement(_M_node);
	return *this;
      }

      _Self
      operator--(int) CXX14_DETAIL_NOEXCEPT
      {
	_Self __tmp = *this;
	_M_node = _Rb_tree_decrement(_M_node);
	return __tmp;
      }

      bool
      operator==(const _Self& __x) const CXX14_DETAIL_NOEXCEPT
      { return _M_node == __x._M_node; }

      bool
      operator!=(const _Self& __x) const CXX14_DETAIL_NOEXCEPT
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

      _Rb_tree_const_iterator() CXX14_DETAIL_NOEXCEPT
      : _M_node() { }

      explicit
      _Rb_tree_const_iterator(_Base_ptr __x) CXX14_DETAIL_NOEXCEPT
      : _M_node(__x) { }

      _Rb_tree_const_iterator(const iterator& __it) CXX14_DETAIL_NOEXCEPT
      : _M_node(__it._M_node) { }

      iterator
      _M_const_cast() const CXX14_DETAIL_NOEXCEPT
      { return iterator(const_cast<typename iterator::_Base_ptr>(_M_node)); }

      reference
      operator*() const CXX14_DETAIL_NOEXCEPT
      { return *static_cast<_Link_type>(_M_node)->_M_valptr(); }

      pointer
      operator->() const CXX14_DETAIL_NOEXCEPT
      { return static_cast<_Link_type>(_M_node)->_M_valptr(); }

      _Self&
      operator++() CXX14_DETAIL_NOEXCEPT
      {
	_M_node = _Rb_tree_increment(_M_node);
	return *this;
      }

      _Self
      operator++(int) CXX14_DETAIL_NOEXCEPT
      {
	_Self __tmp = *this;
	_M_node = _Rb_tree_increment(_M_node);
	return __tmp;
      }

      _Self&
      operator--() CXX14_DETAIL_NOEXCEPT
      {
	_M_node = _Rb_tree_decrement(_M_node);
	return *this;
      }

      _Self
      operator--(int) CXX14_DETAIL_NOEXCEPT
      {
	_Self __tmp = *this;
	_M_node = _Rb_tree_decrement(_M_node);
	return __tmp;
      }

      bool
      operator==(const _Self& __x) const CXX14_DETAIL_NOEXCEPT
      { return _M_node == __x._M_node; }

      bool
      operator!=(const _Self& __x) const CXX14_DETAIL_NOEXCEPT
      { return _M_node != __x._M_node; }

      _Base_ptr _M_node;
    };

  template<typename _Val>
    inline bool
    operator==(const _Rb_tree_iterator<_Val>& __x,
               const _Rb_tree_const_iterator<_Val>& __y) CXX14_DETAIL_NOEXCEPT
    { return __x._M_node == __y._M_node; }

  template<typename _Val>
    inline bool
    operator!=(const _Rb_tree_iterator<_Val>& __x,
               const _Rb_tree_const_iterator<_Val>& __y) CXX14_DETAIL_NOEXCEPT
    { return __x._M_node != __y._M_node; }

  void
  _Rb_tree_insert_and_rebalance(const bool __insert_left,
                                _Rb_tree_node_base* __x,
                                _Rb_tree_node_base* __p,
                                _Rb_tree_node_base& __header) throw ();

  _Rb_tree_node_base*
  _Rb_tree_rebalance_for_erase(_Rb_tree_node_base* const __z,
			       _Rb_tree_node_base& __header) throw ();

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

      typedef cxx14::integral_constant<bool, 
	_Alloc_traits::propagate_on_container_move_assignment::value
	|| _Alloc_traits::is_always_equal::value> _Move_storage;

    protected:
      typedef _Rb_tree_node_base* 		_Base_ptr;
      typedef const _Rb_tree_node_base* 	_Const_Base_ptr;
      typedef _Rb_tree_node<_Val>* 		_Link_type;
      typedef const _Rb_tree_node<_Val>*	_Const_Link_type;

    private:
      struct _Reuse_or_alloc_node
      {
      private:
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
	      else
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

      struct _Alloc_node
      {
	_Alloc_node(_Rb_tree& __t)
	  : _M_t(__t) { }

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
      _M_get_Node_allocator() CXX14_DETAIL_NOEXCEPT
      { return *static_cast<_Node_allocator*>(&this->_M_impl); }
      
      const _Node_allocator&
      _M_get_Node_allocator() const CXX14_DETAIL_NOEXCEPT
      { return *static_cast<const _Node_allocator*>(&this->_M_impl); }

      allocator_type
      get_allocator() const CXX14_DETAIL_NOEXCEPT
      { return allocator_type(_M_get_Node_allocator()); }

    protected:
      _Link_type
      _M_get_node()
      { return _Alloc_traits::allocate(_M_get_Node_allocator(), 1); }

      void
      _M_put_node(_Link_type __p) CXX14_DETAIL_NOEXCEPT
      { _Alloc_traits::deallocate(_M_get_Node_allocator(), __p, 1); }

      CXX14_TREE_NODE_CTOR_0()
      CXX14_TREE_NODE_CTOR_1(_A1)
      CXX14_TREE_NODE_CTOR_2(_A1, _A2)
      CXX14_TREE_NODE_CTOR_3(_A1, _A2, _A3)
      CXX14_TREE_NODE_CTOR_4(_A1, _A2, _A3, _A4)
      CXX14_TREE_NODE_CTOR_5(_A1, _A2, _A3, _A4, _A5)
      CXX14_TREE_NODE_CTOR_6(_A1, _A2, _A3, _A4, _A5, _A6)
      CXX14_TREE_NODE_CTOR_7(_A1, _A2, _A3, _A4, _A5, _A6, _A7)
      CXX14_TREE_NODE_CTOR_8(_A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8)

      void
      _M_destroy_node(_Link_type __p)
      { _Alloc_traits::destroy(_M_get_Node_allocator(), __p->_M_valptr()); }

      void
      _M_drop_node(_Link_type __p) CXX14_DETAIL_NOEXCEPT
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
      template<typename _Key_compare,
	       bool  = false>
        struct _Rb_tree_impl : public _Node_allocator
        {
	  _Key_compare		_M_key_compare;
	  _Rb_tree_node_base 	_M_header;
	  size_type 		_M_node_count;

	  _Rb_tree_impl()
	  : _Node_allocator(), _M_key_compare(), _M_header(),
	    _M_node_count(0)
	  { _M_initialize(); }

	  _Rb_tree_impl(const _Key_compare& __comp, const _Node_allocator& __a)
	  : _Node_allocator(__a), _M_key_compare(__comp), _M_header(),
	    _M_node_count(0)
	  { _M_initialize(); }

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
      _M_root() CXX14_DETAIL_NOEXCEPT
      { return this->_M_impl._M_header._M_parent; }

      _Const_Base_ptr
      _M_root() const CXX14_DETAIL_NOEXCEPT
      { return this->_M_impl._M_header._M_parent; }

      _Base_ptr&
      _M_leftmost() CXX14_DETAIL_NOEXCEPT
      { return this->_M_impl._M_header._M_left; }

      _Const_Base_ptr
      _M_leftmost() const CXX14_DETAIL_NOEXCEPT
      { return this->_M_impl._M_header._M_left; }

      _Base_ptr&
      _M_rightmost() CXX14_DETAIL_NOEXCEPT
      { return this->_M_impl._M_header._M_right; }

      _Const_Base_ptr
      _M_rightmost() const CXX14_DETAIL_NOEXCEPT
      { return this->_M_impl._M_header._M_right; }

      _Link_type
      _M_begin() CXX14_DETAIL_NOEXCEPT
      { return static_cast<_Link_type>(this->_M_impl._M_header._M_parent); }

      _Const_Link_type
      _M_begin() const CXX14_DETAIL_NOEXCEPT
      {
	return static_cast<_Const_Link_type>
	  (this->_M_impl._M_header._M_parent);
      }

      _Base_ptr
      _M_end() CXX14_DETAIL_NOEXCEPT
      { return &this->_M_impl._M_header; }

      _Const_Base_ptr
      _M_end() const CXX14_DETAIL_NOEXCEPT
      { return &this->_M_impl._M_header; }

      static const_reference
      _S_value(_Const_Link_type __x)
      { return *__x->_M_valptr(); }

      static const _Key&
      _S_key(_Const_Link_type __x)
      { return _KeyOfValue()(_S_value(__x)); }

      static _Link_type
      _S_left(_Base_ptr __x) CXX14_DETAIL_NOEXCEPT
      { return static_cast<_Link_type>(__x->_M_left); }

      static _Const_Link_type
      _S_left(_Const_Base_ptr __x) CXX14_DETAIL_NOEXCEPT
      { return static_cast<_Const_Link_type>(__x->_M_left); }

      static _Link_type
      _S_right(_Base_ptr __x) CXX14_DETAIL_NOEXCEPT
      { return static_cast<_Link_type>(__x->_M_right); }

      static _Const_Link_type
      _S_right(_Const_Base_ptr __x) CXX14_DETAIL_NOEXCEPT
      { return static_cast<_Const_Link_type>(__x->_M_right); }

      static const_reference
      _S_value(_Const_Base_ptr __x)
      { return *static_cast<_Const_Link_type>(__x)->_M_valptr(); }

      static const _Key&
      _S_key(_Const_Base_ptr __x)
      { return _KeyOfValue()(_S_value(__x)); }

      static _Base_ptr
      _S_minimum(_Base_ptr __x) CXX14_DETAIL_NOEXCEPT
      { return _Rb_tree_node_base::_S_minimum(__x); }

      static _Const_Base_ptr
      _S_minimum(_Const_Base_ptr __x) CXX14_DETAIL_NOEXCEPT
      { return _Rb_tree_node_base::_S_minimum(__x); }

      static _Base_ptr
      _S_maximum(_Base_ptr __x) CXX14_DETAIL_NOEXCEPT
      { return _Rb_tree_node_base::_S_maximum(__x); }

      static _Const_Base_ptr
      _S_maximum(_Const_Base_ptr __x) CXX14_DETAIL_NOEXCEPT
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

      _Rb_tree(const allocator_type& __a)
      : _M_impl(_Compare(), _Node_allocator(__a))
      { }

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

      _Rb_tree(const cxx14::tag<_Rb_tree>& __x)
      : _M_impl(__x.get()._M_impl._M_key_compare,
		cxx14::move(__x.get()._M_get_Node_allocator()))
      {
	if (__x.get()._M_root() != 0)
	  _M_move_data(__x.get(), cxx14::true_type());
      }

      _Rb_tree(const cxx14::tag<_Rb_tree>& __x, const allocator_type& __a)
      : _M_impl(__x.get()._M_impl._M_key_compare, _Node_allocator(__a))
      {
	typedef cxx14::integral_constant<bool, _Alloc_traits::is_always_equal::value> __eq;
	if (__x.get()._M_root() != 0)
	  _M_move_data(__x.get(), __eq());
      }

      _Rb_tree(const cxx14::tag<_Rb_tree>& __x,
	       const cxx14::tag<_Node_allocator>& __a)
      : _M_impl(__x.get()._M_impl._M_key_compare, __a)
      {
	typedef cxx14::integral_constant<bool, _Alloc_traits::is_always_equal::value> __eq;
	if (__x.get()._M_root() != 0)
	  _M_move_data(__x.get(), __eq());
      }

      ~_Rb_tree() CXX14_DETAIL_NOEXCEPT
      { _M_erase(_M_begin()); }

      _Rb_tree&
      operator=(const _Rb_tree& __x);

      _Compare
      key_comp() const
      { return _M_impl._M_key_compare; }

      iterator
      begin() CXX14_DETAIL_NOEXCEPT
      { return iterator(this->_M_impl._M_header._M_left); }

      const_iterator
      begin() const CXX14_DETAIL_NOEXCEPT
      { return const_iterator(this->_M_impl._M_header._M_left); }

      iterator
      end() CXX14_DETAIL_NOEXCEPT
      { return iterator(&this->_M_impl._M_header); }

      const_iterator
      end() const CXX14_DETAIL_NOEXCEPT
      { return const_iterator(&this->_M_impl._M_header); }

      reverse_iterator
      rbegin() CXX14_DETAIL_NOEXCEPT
      { return reverse_iterator(end()); }

      const_reverse_iterator
      rbegin() const CXX14_DETAIL_NOEXCEPT
      { return const_reverse_iterator(end()); }

      reverse_iterator
      rend() CXX14_DETAIL_NOEXCEPT
      { return reverse_iterator(begin()); }

      const_reverse_iterator
      rend() const CXX14_DETAIL_NOEXCEPT
      { return const_reverse_iterator(begin()); }

      bool
      empty() const CXX14_DETAIL_NOEXCEPT
      { return _M_impl._M_node_count == 0; }

      size_type
      size() const CXX14_DETAIL_NOEXCEPT 
      { return _M_impl._M_node_count; }

      size_type
      max_size() const CXX14_DETAIL_NOEXCEPT
      { return _Alloc_traits::max_size(_M_get_Node_allocator()); }

      void
      swap(_Rb_tree& __t)
      ;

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

      CXX14_TREE_EMPLACE_0()
      CXX14_TREE_EMPLACE_1(const, _A1)
      #define CXX14_EMPLACE_NC
      CXX14_TREE_EMPLACE_1(CXX14_EMPLACE_NC, _A1)
      CXX14_TREE_EMPLACE_2(const, _A1, _A2)
      CXX14_TREE_EMPLACE_2(CXX14_EMPLACE_NC, _A1, _A2)
      CXX14_TREE_EMPLACE_3(const, _A1, _A2, _A3)
      CXX14_TREE_EMPLACE_3(CXX14_EMPLACE_NC, _A1, _A2, _A3)
      CXX14_TREE_EMPLACE_4(const, _A1, _A2, _A3, _A4)
      CXX14_TREE_EMPLACE_4(CXX14_EMPLACE_NC, _A1, _A2, _A3, _A4)
      CXX14_TREE_EMPLACE_5(const, _A1, _A2, _A3, _A4, _A5)
      CXX14_TREE_EMPLACE_5(CXX14_EMPLACE_NC, _A1, _A2, _A3, _A4, _A5)
      CXX14_TREE_EMPLACE_6(const, _A1, _A2, _A3, _A4, _A5, _A6)
      CXX14_TREE_EMPLACE_6(CXX14_EMPLACE_NC, _A1, _A2, _A3, _A4, _A5, _A6)
      CXX14_TREE_EMPLACE_7(const, _A1, _A2, _A3, _A4, _A5, _A6, _A7)
      CXX14_TREE_EMPLACE_7(CXX14_EMPLACE_NC, _A1, _A2, _A3, _A4, _A5, _A6, _A7)
      CXX14_TREE_EMPLACE_8(const, _A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8)
      CXX14_TREE_EMPLACE_8(CXX14_EMPLACE_NC, _A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8)
      #undef CXX14_EMPLACE_NC

    private:
      void
      _M_erase_aux(const_iterator __position);

      void
      _M_erase_aux(const_iterator __first, const_iterator __last);

    public:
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

      iterator
      erase(const_iterator __first, const_iterator __last)
      {
	_M_erase_aux(__first, __last);
	return __last._M_const_cast();
      }

      void
      erase(const key_type* __first, const key_type* __last);

      void
      clear() CXX14_DETAIL_NOEXCEPT
      {
        _M_erase(_M_begin());
	_M_impl._M_reset();
      }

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

      _Rb_tree&
      operator=(const cxx14::tag<_Rb_tree>&);

      template<typename _Iterator>
	void
	_M_assign_unique(_Iterator, _Iterator);

      template<typename _Iterator>
	void
	_M_assign_equal(_Iterator, _Iterator);

    private:
      void
      _M_move_data(_Rb_tree&, cxx14::true_type);

      void
      _M_move_data(_Rb_tree&, cxx14::false_type);

      void
      _M_move_assign(_Rb_tree&, cxx14::true_type);

      void
      _M_move_assign(_Rb_tree&, cxx14::false_type);

    public:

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

	  if (_Alloc_traits::_S_propagate_on_copy_assign())
	    {
	      if (!_Alloc_traits::_S_always_equal()
		  && _M_get_Node_allocator() != __x._M_get_Node_allocator())
		{
		  clear();
		  _Alloc_traits::_S_on_copy(_M_get_Node_allocator(),
					     __x._M_get_Node_allocator());
		}
	    }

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
      _Alloc_traits::_S_on_move(_M_get_Node_allocator(),
				 __x._M_get_Node_allocator());
    }

  template<typename _Key, typename _Val, typename _KeyOfValue,
           typename _Compare, typename _Alloc>
    void
    _Rb_tree<_Key, _Val, _KeyOfValue, _Compare, _Alloc>::
    _M_move_assign(_Rb_tree& __x, cxx14::false_type)
    {
      if (_M_get_Node_allocator() == __x._M_get_Node_allocator())
	return _M_move_assign(__x, cxx14::true_type());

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
      _Rb_tree_swap(this->_M_impl._M_key_compare, __t._M_impl._M_key_compare);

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
	  iterator __before = __pos;
	  if (__pos._M_node == _M_leftmost())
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
	  iterator __before = __pos;
	  if (__pos._M_node == _M_leftmost())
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

}
}
}

#endif
