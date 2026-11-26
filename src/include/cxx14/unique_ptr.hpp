// ===========================================================================
// cxx14/unique_ptr.hpp
//
// 本文件**改造自 GCC 6.4 libstdc++ 的 bits/unique_ptr.h**（C++14 源码，
// 805 行，仓库基线：src/include/cxx14/bits/unique_ptr.h），逐条把其中的
// C++11/14 设施替换为纯 C++98 等价物，使其只依赖本仓库的三个自研模块
// （type_traits / move / variadic）与 C++98 标准头即可编译。
//
// 原始版权与许可声明保留如下（GCC Runtime Library Exception 3.1 允许在
// 保留声明的前提下改造分发）：
//
// unique_ptr implementation -*- C++ -*-
//
// Copyright (C) 2008-2016 Free Software Foundation, Inc.
//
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
// ---------------------------------------------------------------------------
// C++14 -> C++98 改造对照表（逐条替换，结构/注释/文档注释尽量保持原样）
//
//   C++14 源码（GCC 6.4）                     C++98 改造
//   --------------------------------------    -------------------------------
//   #include <bits/c++config.h> 等内部头      -> 只 include C++98 标准头 +
//                                                <cxx14/type_traits.hpp>、
//                                                <cxx14/move.hpp>、
//                                                <cxx14/variadic.hpp>
//   std::tuple<pointer, deleter> _M_t          -> unique_ptr_detail::
//                                                _Unique_ptr_pair（两成员）
//   std::get<0>/std::get<1>(_M_t)              -> _M_t._M_ptr / _M_t._M_del
//   std::swap / using std::swap                -> unique_ptr_detail::_Swap
//   std::move / std::forward                   -> cxx14::move（tag<T> 标记）
//   unique_ptr(unique_ptr&&)                   -> unique_ptr(const cxx14::tag<
//                                                   unique_ptr>&)
//   operator=(unique_ptr&&)                    -> operator=(const cxx14::tag<
//                                                   unique_ptr>&)
//   unique_ptr(unique_ptr<_Up,_Ep>&&)          -> unique_ptr(const cxx14::tag<
//                                                   unique_ptr<_Up,_Ep> >&)
//   remove_reference<D>::type&& 删除器形参      -> const cxx14::tag<
//                                                   remove_reference<D>::type>&
//   std::enable_if / is_convertible / is_same  -> <cxx14/type_traits.hpp> 中
//     / is_array / is_reference / is_pointer     cxx14 命名空间的同名 trait
//     / remove_* / add_lvalue_reference
//   __and_ / __or_ / __not_（变参模板）        -> unique_ptr_detail 固定元数
//                                                  等价物（本文件最多 5 元）
//   _Require（C++11 别名模板）                 -> unique_ptr_detail::_Require
//                                                  + ::type（类模板形式）
//   函数模板默认模板实参 `typename = ...`      -> C++98 不支持，改用尾部哑元
//                                                 形参承载 SFINAE
//   decltype(__test<_Del>(0)) 指针探测          -> bool 探测 + _PointerOf 选型
//   constexpr / noexcept / = default           -> 去掉修饰；= default 写 {}
//   = delete（拷贝构造/赋值）                   -> 私有未定义声明
//   explicit operator bool                     -> 安全布尔惯用法（成员函数指针）
//   nullptr_t（构造、赋值、比较、reset）        -> 删除（C++98 无 nullptr_t）
//   std::hash<unique_ptr<...>> 特化             -> 删除（C++98 无 hash 设施）
//   __glibcxx_assert / _GLIBCXX_DEBUG_PEDASSERT -> assert
//   std::common_type + std::less 的 operator<   -> 统一转换到 const void* 后
//                                                  用内置 operator< 比较
//   变参 make_unique(_Args&&...)                -> 0~8 元固定重载 +
//                                                  cxx14::variadic::construct
//   make_unique 直接按值返回 unique_ptr         -> 返回 cxx14::rvalue<
//                                                  unique_ptr<...> > 载体
//                                                  （拷贝被禁用且 C++98 无移动
//                                                  构造，按值返回不可行）
//   已知长度数组 make_unique(...) = delete      -> 省略号重载 + 静态断言
//
// 已知降级/限制（详见各调用点注释与报告）：
//   1) unique_ptr 不可拷贝、不可按值从函数返回；工厂函数请返回
//      cxx14::rvalue<unique_ptr<...> >（见 make_unique 与 move.hpp）。
//      另外 C++98 的“拷贝初始化”即使发生拷贝省略也要求拷贝构造可访问，故
//      用 cxx14::rvalue 载体接收时**必须直接初始化或赋值**：
//          cxx14::unique_ptr<X> p(cxx14::make_unique<X>(...));   // 对
//          cxx14::unique_ptr<X> p = cxx14::make_unique<X>(...);  // 错（私有拷贝构造）
//          cxx14::unique_ptr<X> p; p = cxx14::make_unique<X>(...);// 对
//   2) 删除器在移动构造/赋值中按**拷贝**处理：C++98 没有删除器移动构造，
//      只可移动的删除器不支持。
//   3) 删除器赋值条件用 is_convertible<_Ep, deleter_type> 近似 GCC 的
//      is_assignable<deleter_type&, _Ep&&>；删除器可拷贝构造但不可拷贝赋值时
//      会在函数体内硬错误（而不是 SFINAE 掉）。
//   4) operator< 统一按 const void* 比较：对象指针全覆盖；函数指针与自定义
//      （fancy）指针类不支持。
//   5) 引用形删除器 unique_ptr<T, D&> 用 add_lvalue_reference 等辅助 trait
//      模拟 C++11 引用折叠（GCC 源码里 `deleter_type&` / `const D&` 直接依赖
//      折叠，C++98 写不出来）。
//   6) 安全布尔转换允许 `bool b = u;`（GCC 的 explicit operator bool 不允许），
//      但禁止隐式转成算术类型；if/!/&&/|| 用法不变。
//   7) 空删除器不再做 EBO：sizeof(unique_ptr<T>) = 2 个指针（GCC 的 tuple 会
//      把空删除器压掉）。这是存储布局差异，不影响语义。
// ===========================================================================

#ifndef _CXX14_UNIQUE_PTR_HPP
#define _CXX14_UNIQUE_PTR_HPP 1

#include <cstddef>
#include <cassert>

#include <cxx14/type_traits.hpp>
#include <cxx14/move.hpp>
#include <cxx14/variadic.hpp>

/* type_traits.hpp 提供的 CXX14_STATIC_ASSERT 在“依赖上下文”里缺 typename：
 * 本文件所有静态断言的 cond 都含模板参数（依赖表达式），故包一层 typename。
 * tag 会与 __LINE__ 拼接，保证同一作用域多次使用不重名。 */
#define CXX14_UNIQUE_PTR_STATIC_ASSERT(cond, tag)                            \
  typedef typename ::cxx14::detail::static_assertion<(bool)(cond)>::type      \
    CXX14_DETAIL_PP_CAT(tag, CXX14_DETAIL_PP_CAT(_, __LINE__))                \
    CXX14_DETAIL_UNUSED

namespace cxx14
{

namespace unique_ptr_detail
{

/* ─────────────────────── 布尔组合（C++98 固定元数版） ───────────────────
 * GCC 用变参模板 __and_ / __or_ / __not_ / _Require。本文件最多 5 元，
 * 这里给到 6 元；每个实参都是带 ::value 的 trait 类型。 */
template<typename _B1, typename _B2 = true_type, typename _B3 = true_type,
         typename _B4 = true_type, typename _B5 = true_type,
         typename _B6 = true_type>
  struct __and_
  : bool_constant<_B1::value && _B2::value && _B3::value && _B4::value
                  && _B5::value && _B6::value>
  { };

template<typename _B1, typename _B2 = false_type, typename _B3 = false_type,
         typename _B4 = false_type, typename _B5 = false_type,
         typename _B6 = false_type>
  struct __or_
  : bool_constant<_B1::value || _B2::value || _B3::value || _B4::value
                  || _B5::value || _B6::value>
  { };

template<typename _B>
  struct __not_ : bool_constant<!_B::value>
  { };

/* GCC 的 _Require 是 C++11 别名模板：
 *     template<typename... _Cond>
 *       using _Require = typename enable_if<__and_<_Cond...>::value>::type;
 * C++98 没有别名模板，用类模板 + ::type 复刻；条件为假时没有 ::type，
 * 调用点写成 `typename _Require<...>::type*` 时触发 SFINAE。 */
template<typename _B1, typename _B2 = true_type, typename _B3 = true_type,
         typename _B4 = true_type, typename _B5 = true_type>
  struct _Require
  {
    typedef typename enable_if<
      __and_<_B1, _B2, _B3, _B4, _B5>::value>::type type;
  };

/* 删除器形参类型。GCC：
 *     typename conditional<is_reference<deleter_type>::value,
 *                          deleter_type, const deleter_type&>::type
 * C++98 没有引用折叠：删除器为引用类型时 `const deleter_type&` 会形成
 * “引用的引用”（而且 clang 会就 const 加在引用上报 -Wignored-reference-
 * qualifiers），故用偏特化把两种情形分开算。 */
template<typename _Dp, bool = is_reference<_Dp>::value>
  struct _Deleter_param
  {
    typedef const _Dp& type;		// 非引用删除器：按 const D& 接收
  };

template<typename _Dp>
  struct _Deleter_param<_Dp, true>
  {
    typedef _Dp type;			// 引用删除器：按 D& 接收
  };

/* const 版 get_deleter 的返回类型。GCC 写 `const deleter_type&`：
 * 非引用删除器 -> const D&；引用删除器 -> 经引用折叠仍是 D&。 */
template<typename _Dp>
  struct _Const_deleter_ref
  {
    typedef const _Dp& type;
  };

template<typename _Dp>
  struct _Const_deleter_ref<_Dp&>
  {
    typedef _Dp& type;
  };

/* 指针类型选择。GCC 用重载集 + decltype：
 *     template<typename _Up>
 *       static typename _Up::pointer __test(typename _Up::pointer*);
 *     template<typename _Up>
 *       static _Tp* __test(...);
 *     typedef decltype(__test<_Del>(0)) type;
 * C++98 没有 decltype，拆成“是否存在嵌套 pointer 类型”的 bool 探测
 * （见 unique_ptr::_Pointer）加这里的类型选择；语义等价：删除器定义了
 * pointer 就用它，否则退回 _Tp*。 */
template<typename _Del, typename _Tp, bool _HasPointer>
  struct _PointerOf
  {
    typedef _Tp* type;
  };

template<typename _Del, typename _Tp>
  struct _PointerOf<_Del, _Tp, true>
  {
    typedef typename _Del::pointer type;
  };

/* C++98 版 std::swap（GCC 原文 `using std::swap; swap(a, b);`）。 */
template<typename _Tp>
  inline void
  _Swap(_Tp& __a, _Tp& __b)
  {
    _Tp __tmp = __a;
    __a = __b;
    __b = __tmp;
  }

/* std::tuple<pointer, deleter> 的两成员替代物。
 * 注意（与 GCC 的差异）：tuple 会对空删除器做 EBO；本实现不做，故空删除器
 * 时 sizeof(unique_ptr) 比 GCC 大一个删除器的大小。语义不受影响。 */
template<typename _Pointer, typename _Dp>
  struct _Unique_ptr_pair
  {
    _Pointer _M_ptr;
    _Dp      _M_del;

    /* 默认构造（GCC 是 `_M_t()`，即 tuple 的值初始化）。
       引用删除器时本构造不可实例化——与 GCC 的行为一致：tuple 的引用元素
       同样不可默认构造。 */
    _Unique_ptr_pair()
    : _M_ptr(), _M_del()
    { }

    /* 指针 + 删除器左值/const 左值（GCC 的 `_M_t(__p, __d)`）。 */
    _Unique_ptr_pair(const _Pointer& __p,
                     typename _Deleter_param<_Dp>::type __d)
    : _M_ptr(__p), _M_del(__d)
    { }

    /* 指针 + 被标记（可移动）的删除器：GCC 用 std::forward<deleter_type>，
       C++98 用 tag<D> 承载。删除器按拷贝构造（C++98 无删除器移动构造）。 */
    template<typename _Del>
      _Unique_ptr_pair(const _Pointer& __p, const cxx14::tag<_Del>& __d)
      : _M_ptr(__p), _M_del(__d.get())
      { }

    void
    _M_swap(_Unique_ptr_pair& __o)
    {
      _Swap(_M_ptr, __o._M_ptr);
      _Swap(_M_del, __o._M_del);
    }
  };

/* 比较辅助：GCC 用
       std::less<std::common_type<pointer, pointer>::type>
   C++98 没有 common_type，统一转换成 const void* 再比较。对对象指针语义
   等价（libstdc++ 的 std::less<T*> 也是内置 operator<）；函数指针与自定义
   指针类不支持。 */
inline bool
_Less_ptr(const void* __a, const void* __b)
{
  return __a < __b;
}

} // namespace unique_ptr_detail


  /**
   * @addtogroup pointer_abstractions
   * @{
   */

  /// default_delete 主模板：单对象删除器（对应 GCC 同名主模板）
  template<typename _Tp>
    struct default_delete
    {
      /// 默认构造（GCC: constexpr default_delete() noexcept = default）
      default_delete() { }

      /** @brief 转换构造。
       *
       * 仅在 @p _Up* 可隐式转换为 @p _Tp* 时，允许从另一类型的默认删除器
       * 构造。GCC 用函数模板的默认模板实参做 enable_if（C++11 特性）；
       * C++98 不支持函数模板默认模板实参，改用尾部带默认值的哑元形参
       * 承载 SFINAE（调用点形状不变）。
       */
      template<typename _Up>
	default_delete(const default_delete<_Up>&,
		       typename enable_if<
			 is_convertible<_Up*, _Tp*>::value>::type* = 0)
	{ }

      /// 调用 @c delete @p __ptr（GCC 的两条 static_assert 换成静态断言宏）
      void
      operator()(_Tp* __ptr) const
      {
	CXX14_UNIQUE_PTR_STATIC_ASSERT((!is_void<_Tp>::value),
			    can_not_delete_pointer_to_void);
	CXX14_UNIQUE_PTR_STATIC_ASSERT((sizeof(_Tp) > 0),
			    can_not_delete_pointer_to_incomplete_type);
	delete __ptr;
      }
    };

  // _GLIBCXX_RESOLVE_LIB_DEFECTS
  // DR 740 - omit specialization for array objects with a compile time length
  /// 数组删除器偏特化（对应 GCC 的 default_delete<_Tp[]>）
  template<typename _Tp>
    struct default_delete<_Tp[]>
    {
    public:
      /// 默认构造（GCC: constexpr default_delete() noexcept = default）
      default_delete() { }

      /** @brief 转换构造。
       *
       * 允许从另一类型数组删除器构造，例如从 @c default_delete<int[]>
       * 构造 @c default_delete<const int[]>；从派生类数组过来的转换被禁止
       * （用基类指针 delete[] 派生类数组不安全）。
       */
      template<typename _Up>
	default_delete(const default_delete<_Up[]>&,
		       typename enable_if<
			 is_convertible<_Up (*)[], _Tp (*)[]>::value>::type* = 0)
	{ }

      /// 调用 @c delete[] @p __ptr
      template<typename _Up>
	typename enable_if<
	  is_convertible<_Up (*)[], _Tp (*)[]>::value>::type
	operator()(_Up* __ptr) const
	{
	  CXX14_UNIQUE_PTR_STATIC_ASSERT((sizeof(_Tp) > 0),
			      can_not_delete_pointer_to_incomplete_type);
	  delete [] __ptr;
	}
    };

  /// 20.7.1.2 unique_ptr 单对象主模板（结构保持 GCC 的 _Pointer + _M_t）
  template<typename _Tp, typename _Dp = default_delete<_Tp> >
    class unique_ptr
    {
      /* 用 SFINAE 判断删除器是否定义了嵌套 pointer 类型。
	 GCC 原文：
	     class _Pointer {
	       template<typename _Up>
		 static typename _Up::pointer __test(typename _Up::pointer*);
	       template<typename _Up>
		 static _Tp* __test(...);
	       typedef typename remove_reference<_Dp>::type _Del;
	     public:
	       typedef decltype(__test<_Del>(0)) type;
	     };
	 C++98 没有 decltype：先探测“嵌套 pointer 是否存在”，再用
	 _PointerOf 选出类型。`__test<_Del>(0)` 里 0 可转换为任意指针类型，
	 所以只要 `_Del::pointer` 能成形（哪怕它是 fancy 指针类），第一个
	 重载就可行——与 GCC 的 decltype 探测结果一致。 */
      class _Pointer
      {
	template<typename _Up>
	  static char __test(typename _Up::pointer*);

	template<typename _Up>
	  static char (&__test(...))[2];

	typedef typename remove_reference<_Dp>::type _Del;

      public:
	typedef typename unique_ptr_detail::_PointerOf<
	  _Del, _Tp, (sizeof(__test<_Del>(0)) == 1)>::type type;
      };

      typedef unique_ptr_detail::_Unique_ptr_pair<typename _Pointer::type, _Dp>
								__tuple_type;
      __tuple_type						_M_t;

    public:
      typedef typename _Pointer::type	pointer;
      typedef _Tp			element_type;
      typedef _Dp			deleter_type;

      // 转换安全性检测。GCC 用 C++11 别名模板 __safe_conversion_up；
      // C++98 用类模板继承 __and_ 表达同一组条件。
      template<typename _Up, typename _Ep>
	struct __safe_conversion_up
	  : unique_ptr_detail::__and_<
		is_convertible<typename unique_ptr<_Up, _Ep>::pointer, pointer>,
		unique_ptr_detail::__not_<is_array<_Up> >,
		unique_ptr_detail::__or_<
		  unique_ptr_detail::__and_<is_reference<deleter_type>,
					    is_same<deleter_type, _Ep> >,
		  unique_ptr_detail::__and_<
		    unique_ptr_detail::__not_<is_reference<deleter_type> >,
		    is_convertible<_Ep, deleter_type> > > >
	{ };

      // 构造。

      /// 默认构造：不持有对象（GCC: constexpr unique_ptr() noexcept）
      unique_ptr()
      : _M_t()
      {
	CXX14_UNIQUE_PTR_STATIC_ASSERT((!is_pointer<deleter_type>::value),
			    constructed_with_null_function_pointer_deleter);
      }

      /** 接管一个指针。
       *
       * @param __p  指向 element_type 对象的指针
       *
       * 删除器将被值初始化。
       */
      explicit
      unique_ptr(pointer __p)
      : _M_t()
      {
	_M_t._M_ptr = __p;
	CXX14_UNIQUE_PTR_STATIC_ASSERT((!is_pointer<deleter_type>::value),
			    constructed_with_null_function_pointer_deleter);
      }

      /** 接管一个指针。
       *
       * @param __p  指向 element_type 对象的指针
       * @param __d  删除器的引用
       *
       * 删除器用 @p __d 初始化。
       */
      unique_ptr(pointer __p,
		 typename unique_ptr_detail::_Deleter_param<
		   deleter_type>::type __d)
      : _M_t(__p, __d) { }

      /** 接管一个指针。
       *
       * @param __p  指向 element_type 对象的指针
       * @param __d  被标记为可移动的删除器（GCC 的删除器右值引用形参）
       *
       * 删除器用 @p __d 初始化（C++98 按拷贝）。
       */
      unique_ptr(pointer __p,
		 const cxx14::tag<
		   typename remove_reference<deleter_type>::type>& __d)
      : _M_t(__p, __d)
      {
	CXX14_UNIQUE_PTR_STATIC_ASSERT((!is_reference<deleter_type>::value),
			    rvalue_deleter_bound_to_reference);
      }

      // 移动构造。

      /// 移动构造（GCC: unique_ptr(unique_ptr&&) noexcept）
      unique_ptr(const cxx14::tag<unique_ptr>& __u)
      : _M_t(__u.get().release(),
	     cxx14::move(__u.get().get_deleter()))
      { }

      /** @brief 从另一类型转换移动构造。
       *
       * 要求 @p __u 的指针可转换为本对象的 pointer 类型、@p __u 不持有数组，
       * 且删除器类型兼容。
       */
      template<typename _Up, typename _Ep>
	unique_ptr(const cxx14::tag<unique_ptr<_Up, _Ep> >& __u,
		   typename unique_ptr_detail::_Require<
		     __safe_conversion_up<_Up, _Ep>,
		     typename conditional<is_reference<_Dp>::value,
					  is_same<_Ep, _Dp>,
					  is_convertible<_Ep, _Dp> >::type
		   >::type* = 0)
	: _M_t(__u.get().release(),
	       cxx14::move(__u.get().get_deleter()))
	{ }

      /// 析构：存储指针非空时调用删除器（GCC: ~unique_ptr() noexcept）
      ~unique_ptr()
      {
	pointer& __ptr = _M_t._M_ptr;
	if (__ptr != pointer())
	  get_deleter()(__ptr);
	__ptr = pointer();
      }

      // 赋值。

      /** @brief 移动赋值。
       *
       * @param __u  被转移所有权的对象
       *
       * 若本对象已持有指针，先调用删除器。
       */
      unique_ptr&
      operator=(const cxx14::tag<unique_ptr>& __u)
      {
	reset(__u.get().release());
	// C++98 无删除器移动赋值：按拷贝赋值（见文件头降级说明 2）。
	get_deleter() = __u.get().get_deleter();
	return *this;
      }

      /** @brief 从另一类型赋值。
       *
       * @param __u  被转移所有权的对象；其持有指向非数组对象的可转换指针。
       *
       * 若本对象已持有指针，先调用删除器。
       */
      template<typename _Up, typename _Ep>
	typename enable_if<
	  unique_ptr_detail::__and_<
	    __safe_conversion_up<_Up, _Ep>,
	    is_convertible<_Ep, deleter_type> >::value,
	  unique_ptr&>::type
	operator=(const cxx14::tag<unique_ptr<_Up, _Ep> >& __u)
	{
	  reset(__u.get().release());
	  get_deleter() = __u.get().get_deleter();
	  return *this;
	}

      // 观察器。

      /// 解引用存储指针
      typename add_lvalue_reference<element_type>::type
      operator*() const
      {
	assert(get() != pointer());
	return *get();
      }

      /// 返回存储指针
      pointer
      operator->() const
      {
	assert(get() != pointer());
	return get();
      }

      /// 返回存储指针
      pointer
      get() const
      { return _M_t._M_ptr; }

      /// 返回删除器的引用
      typename add_lvalue_reference<deleter_type>::type
      get_deleter()
      { return _M_t._M_del; }

      /// 返回删除器的 const 引用（引用删除器时仍是 D&，与 C++11 折叠一致）
      typename unique_ptr_detail::_Const_deleter_ref<deleter_type>::type
      get_deleter() const
      { return _M_t._M_del; }

      // 修改器。

      /// 释放所有权（不调用删除器）
      pointer
      release()
      {
	pointer __p = get();
	_M_t._M_ptr = pointer();
	return __p;
      }

      /** @brief 替换存储指针。
       *
       * @param __p  要存储的新指针
       *
       * 若已持有指针则先调用删除器。
       */
      void
      reset(pointer __p = pointer())
      {
	unique_ptr_detail::_Swap(_M_t._M_ptr, __p);
	if (__p != pointer())
	  get_deleter()(__p);
      }

      /// 与另一对象交换指针与删除器
      void
      swap(unique_ptr& __u)
      {
	_M_t._M_swap(__u._M_t);
      }

    private:
      /* 安全布尔惯用法。GCC: explicit operator bool() const noexcept。
	 C++98 没有 explicit 转换函数，用“成员函数指针”型转换函数：上下文
	 需要 bool 时可用（if/!/&&/||），但不能隐式转成算术类型。 */
      typedef void (unique_ptr::*_UnspecifiedBoolType)() const;

      void
      _M_bool_dummy() const { }

    public:
      /// 若存储指针非空则返回真
      operator _UnspecifiedBoolType() const
      {
	if (get() == pointer())
	  return 0;
	return &unique_ptr::_M_bool_dummy;
      }

    private:
      // 禁止从左值拷贝（GCC: = delete；C++98 写私有未定义声明）。
      unique_ptr(const unique_ptr&);
      unique_ptr& operator=(const unique_ptr&);
    };

  /// 20.7.1.3 运行期长度数组的 unique_ptr 偏特化
  // [unique.ptr.runtime]
  // _GLIBCXX_RESOLVE_LIB_DEFECTS
  // DR 740 - omit specialization for array objects with a compile time length
  template<typename _Tp, typename _Dp>
    class unique_ptr<_Tp[], _Dp>
    {
      /* 指针探测：与主模板相同（GCC 原文同样是重载集 + decltype）。 */
      class _Pointer
      {
	template<typename _Up>
	  static char __test(typename _Up::pointer*);

	template<typename _Up>
	  static char (&__test(...))[2];

	typedef typename remove_reference<_Dp>::type _Del;

      public:
	typedef typename unique_ptr_detail::_PointerOf<
	  _Del, _Tp, (sizeof(__test<_Del>(0)) == 1)>::type type;
      };

      typedef unique_ptr_detail::_Unique_ptr_pair<typename _Pointer::type, _Dp>
								__tuple_type;
      __tuple_type						_M_t;

      template<typename _Up>
	struct __rm_cv
	{ typedef typename remove_cv<_Up>::type type; };

      // 类似 is_base_of<_Tp, _Up>，但无限定类型相同时为假。
      // （GCC 6.4 数组特化里保留了它但未使用；这里保留结构。）
      template<typename _Up>
	struct __is_derived_Tp
	  : unique_ptr_detail::__and_<
		is_base_of<_Tp, _Up>,
		unique_ptr_detail::__not_<
		  is_same<typename __rm_cv<_Tp>::type,
			  typename __rm_cv<_Up>::type> > >
	{ };

    public:
      typedef typename _Pointer::type	pointer;
      typedef _Tp			element_type;
      typedef _Dp			deleter_type;

      // 转换安全性检测（GCC 是带两条默认模板实参的别名模板）。
      template<typename _Up, typename _Ep,
	       typename _Up_up = unique_ptr<_Up, _Ep>,
	       typename _Up_element_type = typename _Up_up::element_type>
	struct __safe_conversion_up
	  : unique_ptr_detail::__and_<
	      is_array<_Up>,
	      is_same<pointer, element_type*>,
	      is_same<typename _Up_up::pointer, _Up_element_type*>,
	      is_convertible<_Up_element_type (*)[], element_type (*)[]>,
	      unique_ptr_detail::__or_<
		unique_ptr_detail::__and_<is_reference<deleter_type>,
					  is_same<deleter_type, _Ep> >,
		unique_ptr_detail::__and_<
		  unique_ptr_detail::__not_<is_reference<deleter_type> >,
		  is_convertible<_Ep, deleter_type> > > >
	{ };

      // 从裸指针安全转换的检测。GCC 原文还有 is_same<_Up, nullptr_t> 分支；
      // C++98 无 nullptr_t，该分支删除（其余保留）。
      template<typename _Up>
	struct __safe_conversion_raw
	  : unique_ptr_detail::__or_<
	      is_same<_Up, pointer>,
	      unique_ptr_detail::__and_<
		is_pointer<_Up>,
		is_same<pointer, element_type*>,
		is_convertible<typename remove_pointer<_Up>::type (*)[],
			       element_type (*)[]> > >
	{ };

      // 构造。

      /// 默认构造：不持有对象（GCC: constexpr unique_ptr() noexcept）
      unique_ptr()
      : _M_t()
      {
	CXX14_UNIQUE_PTR_STATIC_ASSERT((!is_pointer<deleter_type>::value),
			    constructed_with_null_function_pointer_deleter);
      }

      /** 接管一个指针。
       *
       * @param __p  指向可安全转换为 element_type 数组的指针
       *
       * 删除器将被值初始化。
       */
      template<typename _Up>
	explicit
	unique_ptr(_Up __p,
		   typename enable_if<
		     __safe_conversion_raw<_Up>::value>::type* = 0)
	: _M_t(__p, deleter_type())
	{
	  CXX14_UNIQUE_PTR_STATIC_ASSERT((!is_pointer<deleter_type>::value),
			      constructed_with_null_function_pointer_deleter);
	}

      /** 接管一个指针。
       *
       * @param __p  指向可安全转换的数组的指针
       * @param __d  删除器的引用
       *
       * 删除器用 @p __d 初始化。
       */
      template<typename _Up>
	unique_ptr(_Up __p,
		   typename unique_ptr_detail::_Deleter_param<
		     deleter_type>::type __d,
		   typename enable_if<
		     __safe_conversion_raw<_Up>::value>::type* = 0)
	: _M_t(__p, __d) { }

      /** 接管一个指针。
       *
       * @param __p  指向可安全转换的数组的指针
       * @param __d  被标记为可移动的删除器（GCC 的删除器右值引用形参）
       */
      template<typename _Up>
	unique_ptr(_Up __p,
		   const cxx14::tag<
		     typename remove_reference<deleter_type>::type>& __d,
		   typename enable_if<
		     __safe_conversion_raw<_Up>::value>::type* = 0)
	: _M_t(__p, __d)
	{
	  CXX14_UNIQUE_PTR_STATIC_ASSERT((!is_reference<deleter_type>::value),
			      rvalue_deleter_bound_to_reference);
	}

      /// 移动构造（GCC: unique_ptr(unique_ptr&&) noexcept）
      unique_ptr(const cxx14::tag<unique_ptr>& __u)
      : _M_t(__u.get().release(),
	     cxx14::move(__u.get().get_deleter()))
      { }

      /// 从另一类型转换移动构造
      template<typename _Up, typename _Ep>
	unique_ptr(const cxx14::tag<unique_ptr<_Up, _Ep> >& __u,
		   typename unique_ptr_detail::_Require<
		     __safe_conversion_up<_Up, _Ep> >::type* = 0)
	: _M_t(__u.get().release(),
	       cxx14::move(__u.get().get_deleter()))
	{ }

      /// 析构：存储指针非空时调用删除器
      ~unique_ptr()
      {
	pointer& __ptr = _M_t._M_ptr;
	if (__ptr != pointer())
	  get_deleter()(__ptr);
	__ptr = pointer();
      }

      // 赋值。

      /** @brief 移动赋值。
       *
       * @param __u  被转移所有权的对象
       */
      unique_ptr&
      operator=(const cxx14::tag<unique_ptr>& __u)
      {
	reset(__u.get().release());
	get_deleter() = __u.get().get_deleter();
	return *this;
      }

      /** @brief 从另一类型赋值。
       *
       * @param __u  被转移所有权的对象；其持有指向可转换数组的指针。
       */
      template<typename _Up, typename _Ep>
	typename enable_if<
	  unique_ptr_detail::__and_<
	    __safe_conversion_up<_Up, _Ep>,
	    is_convertible<_Ep, deleter_type> >::value,
	  unique_ptr&>::type
	operator=(const cxx14::tag<unique_ptr<_Up, _Ep> >& __u)
	{
	  reset(__u.get().release());
	  get_deleter() = __u.get().get_deleter();
	  return *this;
	}

      // 观察器。

      /// 访问所持有数组的元素
      typename add_lvalue_reference<element_type>::type
      operator[](std::size_t __i) const
      {
	assert(get() != pointer());
	return get()[__i];
      }

      /// 返回存储指针
      pointer
      get() const
      { return _M_t._M_ptr; }

      /// 返回删除器的引用
      typename add_lvalue_reference<deleter_type>::type
      get_deleter()
      { return _M_t._M_del; }

      /// 返回删除器的 const 引用
      typename unique_ptr_detail::_Const_deleter_ref<deleter_type>::type
      get_deleter() const
      { return _M_t._M_del; }

      // 修改器。

      /// 释放所有权（不调用删除器）
      pointer
      release()
      {
	pointer __p = get();
	_M_t._M_ptr = pointer();
	return __p;
      }

      /** @brief 替换存储指针。
       *
       * @param __p  可安全转换为 pointer 的新指针
       *
       * 若已持有指针则先调用删除器。
       */
      template<typename _Up>
	void
	reset(_Up __p,
	      typename unique_ptr_detail::_Require<
		unique_ptr_detail::__or_<
		  is_same<_Up, pointer>,
		  unique_ptr_detail::__and_<
		    is_same<pointer, element_type*>,
		    is_pointer<_Up>,
		    is_convertible<typename remove_pointer<_Up>::type (*)[],
				   element_type (*)[]> > > >::type* = 0)
	{
	  pointer __ptr = __p;
	  unique_ptr_detail::_Swap(_M_t._M_ptr, __ptr);
	  if (__ptr != pointer())
	    get_deleter()(__ptr);
	}

      /// 重置为空（GCC 的 reset(nullptr_t) 在 C++98 下的等价物）
      void
      reset()
      {
	reset(pointer());
      }

      /// 与另一对象交换指针与删除器
      void
      swap(unique_ptr& __u)
      {
	_M_t._M_swap(__u._M_t);
      }

    private:
      /// 安全布尔惯用法（同主模板）
      typedef void (unique_ptr::*_UnspecifiedBoolType)() const;

      void
      _M_bool_dummy() const { }

    public:
      /// 若存储指针非空则返回真
      operator _UnspecifiedBoolType() const
      {
	if (get() == pointer())
	  return 0;
	return &unique_ptr::_M_bool_dummy;
      }

    private:
      // 禁止从左值拷贝（GCC: = delete；C++98 写私有未定义声明）。
      unique_ptr(const unique_ptr&);
      unique_ptr& operator=(const unique_ptr&);
    };

  /// 交换（GCC: swap(unique_ptr&, unique_ptr&) noexcept）
  template<typename _Tp, typename _Dp>
    inline void
    swap(unique_ptr<_Tp, _Dp>& __x,
	 unique_ptr<_Tp, _Dp>& __y)
    { __x.swap(__y); }

  // 六个比较运算符（GCC 还另有六个 nullptr_t 重载；C++98 无 nullptr_t，
  // 那六个一并删除，见文件头降级说明）。

  template<typename _Tp, typename _Dp,
	   typename _Up, typename _Ep>
    inline bool
    operator==(const unique_ptr<_Tp, _Dp>& __x,
	       const unique_ptr<_Up, _Ep>& __y)
    { return __x.get() == __y.get(); }

  template<typename _Tp, typename _Dp,
	   typename _Up, typename _Ep>
    inline bool
    operator!=(const unique_ptr<_Tp, _Dp>& __x,
	       const unique_ptr<_Up, _Ep>& __y)
    { return __x.get() != __y.get(); }

  /* GCC 的 operator< 先求 std::common_type<pointer, pointer>，再用
     std::less。C++98 无 common_type，统一转换成 const void* 后比较（见
     _Less_ptr 的说明）。 */
  template<typename _Tp, typename _Dp,
	   typename _Up, typename _Ep>
    inline bool
    operator<(const unique_ptr<_Tp, _Dp>& __x,
	      const unique_ptr<_Up, _Ep>& __y)
    { return unique_ptr_detail::_Less_ptr(__x.get(), __y.get()); }

  template<typename _Tp, typename _Dp,
	   typename _Up, typename _Ep>
    inline bool
    operator<=(const unique_ptr<_Tp, _Dp>& __x,
	       const unique_ptr<_Up, _Ep>& __y)
    { return !(__y < __x); }

  template<typename _Tp, typename _Dp,
	   typename _Up, typename _Ep>
    inline bool
    operator>(const unique_ptr<_Tp, _Dp>& __x,
	      const unique_ptr<_Up, _Ep>& __y)
    { return (__y < __x); }

  template<typename _Tp, typename _Dp,
	   typename _Up, typename _Ep>
    inline bool
    operator>=(const unique_ptr<_Tp, _Dp>& __x,
	       const unique_ptr<_Up, _Ep>& __y)
    { return !(__x < __y); }

  /* GCC 里还有 std::hash<unique_ptr<_Tp, _Dp>> 特化；C++98 没有 std::hash
     的可用形态（也无 cxx14::hash 模块），该特化删除（见文件头降级说明）。 */

  // ==== make_unique ======================================================
  // GCC 6.4 的 make_unique 是 C++14 变参模板：
  //     template<typename _Tp, typename... _Args>
  //       inline typename _MakeUniq<_Tp>::__single_object
  //       make_unique(_Args&&... __args)
  //     { return unique_ptr<_Tp>(new _Tp(std::forward<_Args>(__args)...)); }
  // C++98 拆成 0~8 元固定重载，构造后端用 variadic::construct 的类型表
  // 分派；返回类型改为 cxx14::rvalue<unique_ptr<...> > 载体——因为 unique_ptr
  // 的拷贝被禁用、C++98 又没有移动构造，直接按值返回 unique_ptr 无法编译，
  // 而返回载体可以只搬指针（见 move.hpp 的“载体”说明）。
  // 调用点（载体经 tag 形态转换构造/移动赋值完成所有权转移）：
  //     cxx14::unique_ptr<X> p(cxx14::make_unique<X>(args...));  // 直接初始化
  //     cxx14::unique_ptr<X> p; p = cxx14::make_unique<X>(args...); // 赋值
  // 不能用 `unique_ptr<X> p = make_unique<X>(...)` 的拷贝初始化：C++98 在
  // 拷贝初始化中即使省略拷贝也要求拷贝构造可访问，而 unique_ptr 的拷贝
  // 构造按 unique_ptr 语义被禁用（见文件头限制 1）。

  template<typename _Tp>
    struct _MakeUniq
    { typedef unique_ptr<_Tp> __single_object; };

  template<typename _Tp>
    struct _MakeUniq<_Tp[]>
    { typedef unique_ptr<_Tp[]> __array; };

  template<typename _Tp, std::size_t _Bound>
    struct _MakeUniq<_Tp[_Bound]>
    { struct __invalid_type { }; };

  /// make_unique 单对象，0 元
  template<typename _Tp>
    inline cxx14::rvalue<typename _MakeUniq<_Tp>::__single_object>
    make_unique()
    {
      typedef typename _MakeUniq<_Tp>::__single_object __obj;
      return cxx14::rvalue<__obj>(new __obj(
	cxx14::variadic::construct<_Tp, cxx14::null_type>::apply()));
    }

  /// make_unique 单对象，1 元
  template<typename _Tp, typename _A1>
    inline cxx14::rvalue<typename _MakeUniq<_Tp>::__single_object>
    make_unique(const _A1& __a1)
    {
      typedef typename _MakeUniq<_Tp>::__single_object __obj;
      typedef CXX14_TYPELIST_1(_A1) __args;
      return cxx14::rvalue<__obj>(new __obj(
	cxx14::variadic::construct<_Tp, __args>::apply(__a1)));
    }

  /// make_unique 单对象，2 元
  template<typename _Tp, typename _A1, typename _A2>
    inline cxx14::rvalue<typename _MakeUniq<_Tp>::__single_object>
    make_unique(const _A1& __a1, const _A2& __a2)
    {
      typedef typename _MakeUniq<_Tp>::__single_object __obj;
      typedef CXX14_TYPELIST_2(_A1, _A2) __args;
      return cxx14::rvalue<__obj>(new __obj(
	cxx14::variadic::construct<_Tp, __args>::apply(__a1, __a2)));
    }

  /// make_unique 单对象，3 元
  template<typename _Tp, typename _A1, typename _A2, typename _A3>
    inline cxx14::rvalue<typename _MakeUniq<_Tp>::__single_object>
    make_unique(const _A1& __a1, const _A2& __a2, const _A3& __a3)
    {
      typedef typename _MakeUniq<_Tp>::__single_object __obj;
      typedef CXX14_TYPELIST_3(_A1, _A2, _A3) __args;
      return cxx14::rvalue<__obj>(new __obj(
	cxx14::variadic::construct<_Tp, __args>::apply(__a1, __a2, __a3)));
    }

  /// make_unique 单对象，4 元
  template<typename _Tp, typename _A1, typename _A2, typename _A3,
	   typename _A4>
    inline cxx14::rvalue<typename _MakeUniq<_Tp>::__single_object>
    make_unique(const _A1& __a1, const _A2& __a2, const _A3& __a3,
		const _A4& __a4)
    {
      typedef typename _MakeUniq<_Tp>::__single_object __obj;
      typedef CXX14_TYPELIST_4(_A1, _A2, _A3, _A4) __args;
      return cxx14::rvalue<__obj>(new __obj(
	cxx14::variadic::construct<_Tp, __args>::apply(__a1, __a2, __a3,
						       __a4)));
    }

  /// make_unique 单对象，5 元
  template<typename _Tp, typename _A1, typename _A2, typename _A3,
	   typename _A4, typename _A5>
    inline cxx14::rvalue<typename _MakeUniq<_Tp>::__single_object>
    make_unique(const _A1& __a1, const _A2& __a2, const _A3& __a3,
		const _A4& __a4, const _A5& __a5)
    {
      typedef typename _MakeUniq<_Tp>::__single_object __obj;
      typedef CXX14_TYPELIST_5(_A1, _A2, _A3, _A4, _A5) __args;
      return cxx14::rvalue<__obj>(new __obj(
	cxx14::variadic::construct<_Tp, __args>::apply(__a1, __a2, __a3,
						       __a4, __a5)));
    }

  /// make_unique 单对象，6 元（元数宏只到 5，用 concat 拼出 6 元类型表）
  template<typename _Tp, typename _A1, typename _A2, typename _A3,
	   typename _A4, typename _A5, typename _A6>
    inline cxx14::rvalue<typename _MakeUniq<_Tp>::__single_object>
    make_unique(const _A1& __a1, const _A2& __a2, const _A3& __a3,
		const _A4& __a4, const _A5& __a5, const _A6& __a6)
    {
      typedef typename _MakeUniq<_Tp>::__single_object __obj;
      typedef typename cxx14::concat<CXX14_TYPELIST_5(_A1, _A2, _A3, _A4, _A5),
				     CXX14_TYPELIST_1(_A6) >::type __args;
      return cxx14::rvalue<__obj>(new __obj(
	cxx14::variadic::construct<_Tp, __args>::apply(__a1, __a2, __a3,
						       __a4, __a5, __a6)));
    }

  /// make_unique 单对象，7 元
  template<typename _Tp, typename _A1, typename _A2, typename _A3,
	   typename _A4, typename _A5, typename _A6, typename _A7>
    inline cxx14::rvalue<typename _MakeUniq<_Tp>::__single_object>
    make_unique(const _A1& __a1, const _A2& __a2, const _A3& __a3,
		const _A4& __a4, const _A5& __a5, const _A6& __a6,
		const _A7& __a7)
    {
      typedef typename _MakeUniq<_Tp>::__single_object __obj;
      typedef typename cxx14::concat<CXX14_TYPELIST_5(_A1, _A2, _A3, _A4, _A5),
				     CXX14_TYPELIST_2(_A6, _A7) >::type __args;
      return cxx14::rvalue<__obj>(new __obj(
	cxx14::variadic::construct<_Tp, __args>::apply(__a1, __a2, __a3,
						       __a4, __a5, __a6,
						       __a7)));
    }

  /// make_unique 单对象，8 元（本实现的元数上限）
  template<typename _Tp, typename _A1, typename _A2, typename _A3,
	   typename _A4, typename _A5, typename _A6, typename _A7,
	   typename _A8>
    inline cxx14::rvalue<typename _MakeUniq<_Tp>::__single_object>
    make_unique(const _A1& __a1, const _A2& __a2, const _A3& __a3,
		const _A4& __a4, const _A5& __a5, const _A6& __a6,
		const _A7& __a7, const _A8& __a8)
    {
      typedef typename _MakeUniq<_Tp>::__single_object __obj;
      typedef typename cxx14::concat<CXX14_TYPELIST_5(_A1, _A2, _A3, _A4, _A5),
				     CXX14_TYPELIST_3(_A6, _A7, _A8) >::type
	__args;
      return cxx14::rvalue<__obj>(new __obj(
	cxx14::variadic::construct<_Tp, __args>::apply(__a1, __a2, __a3,
						       __a4, __a5, __a6,
						       __a7, __a8)));
    }

  /// make_unique 无界数组（GCC: make_unique(size_t __num)）
  template<typename _Tp>
    inline cxx14::rvalue<typename _MakeUniq<_Tp>::__array>
    make_unique(std::size_t __num)
    {
      typedef typename _MakeUniq<_Tp>::__array __obj;
      typedef typename remove_extent<_Tp>::type __elem;
      return cxx14::rvalue<__obj>(new __obj(new __elem[__num]()));
    }

  /** @brief 禁止已知长度数组的 make_unique。
   *
   * GCC: `template<typename _Tp, typename... _Args>
   *        typename _MakeUniq<_Tp>::__invalid_type
   *        make_unique(_Args&&...) = delete;`
   * C++98 没有 = delete，也没有变参：用“C 省略号形参”重载匹配任意实参，
   * 重载决议里省略号永远最差，所以只在有效重载被 SFINAE 掉（也就是 _Tp 是
   * 已知长度数组）时才会选中它，函数体内的静态断言随即报错。
   */
  template<typename _Tp>
    inline typename _MakeUniq<_Tp>::__invalid_type
    make_unique(...)
    {
      CXX14_UNIQUE_PTR_STATIC_ASSERT((sizeof(_Tp) == 0),
			  make_unique_for_array_of_known_bound_is_disabled);
      typedef typename _MakeUniq<_Tp>::__invalid_type __invalid;
      return __invalid();
    }

  // @} group pointer_abstractions

} // namespace cxx14

#endif /* _CXX14_UNIQUE_PTR_HPP */
