// ===========================================================================
// cxx14/unique_ptr.hpp
//
// 改造自 GCC 6.4 libstdc++ 的 bits/unique_ptr.h（原始 C++14 源码 805 行，
// 仓库内参考副本：src/third_party/gcc-6.4/reference/bits/unique_ptr.h）。
//
// 【改造方式】直接以 GCC 原始文件为底稿逐行动刀：能逐字保留的 GCC 行一律
// 保留（含全部英文 Doxygen 注释、成员 typedef、构造函数初始化列表、
// std::tuple/std::get 的存储与访问器实现、inline 函数体、inline 比较运算符）；
// 只有 C++98 语言层缺失的设施才替换，替换点见下方清单。
//
// 【C++11 → C++98 替换点（除此之外均为 GCC 原文）】
//   std::move / std::forward          -> cxx14::move（tag 标记）
//   unique_ptr&& / _Ep&& 形参          -> const cxx14::tag<...>&
//   decltype(__test<_Del>(0))         -> unique_ptr_detail::_PointerOf 选型
//   __and_/__or_/__not_/_Require      -> unique_ptr_detail 定元数等价物
//   enable_if / is_* / remove_*       -> <cxx14/type_traits.hpp>
//   函数模板默认模板实参（C++11）     -> 类模板默认实参承载 SFINAE
//   std::tuple / std::get             -> cxx14::tuple / cxx14::get（垫片注入）
//   constexpr / noexcept / = default  -> 去掉 / 写 {} （=delete 写私有未定义声明）
//   explicit operator bool            -> 安全布尔惯用法（成员指针）
//   static_assert(cond, "msg")        -> 同名宏垫片 -> CXX14_STATIC_ASSERT_DEPENDENT
//   nullptr_t 相关重载                -> nullptr_t 垫片（指向不完整标记类型的指针）
//   __glibcxx_assert / _GLIBCXX_DEBUG_PEDASSERT -> 沿用 libstdc++ 定义；
//                                              非 libstdc++ 环境补 assert 版
//   std::hash<unique_ptr<...>>        -> cxx14::hash 最小实现（垫片注入 std）
//   make_unique 变参模板              -> 0~8 元固定重载 + variadic::construct
//
// 【已知降级 / 限制（C++98 语言限制所致）】
//   1) 不可拷贝（GCC 的 = delete 改为私有未定义声明），故不能按值返回；
//      make_unique 返回 cxx14::rvalue<unique_ptr<...> > 载体，调用点用
//      unique_ptr<X> p(make_unique<X>(...)) 或 p = make_unique<X>(...)。
//   2) 删除器在移动构造/赋值中按拷贝处理（C++98 无删除器移动语义）。
//   3) 引用形删除器 unique_ptr<T, D&> 不支持：GCC 源码依赖 C++11 引用折叠
//      （deleter_type& / const deleter_type&），C++98 无法表达。
//   4) 安全布尔允许 bool b = u;（GCC 的 explicit operator bool 不允许），
//      但禁止隐式转成算术类型；if/!/&&/|| 用法不变。
//   5) 函数模板默认模板实参、decltype 等改为类模板默认实参 / 探测选型，
//      调用点形状不变。
//   6) unique_ptr<T[]> 的模板裸指针构造额外接受整型空指针常量（0/NULL）：
//      C++98 无法从类型上区分字面量 0 与其他整数，故 int/long 实参都按
//      空指针处理（GCC 测试集 unique_ptr/cons/ptr_deleter 的要求）。
//
// 原始版权与许可声明（GCC 原文，逐字保留）：
// unique_ptr implementation -*- C++ -*-

// Copyright (C) 2008-2016 Free Software Foundation, Inc.
//
// This file is part of the GNU ISO C++ Library.  This library is free
// software; you can redistribute it and/or modify it under the
// terms of the GNU General Public License as published by the
// Free Software Foundation; either version 3, or (at your option)
// any later version.

// This library is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU General Public License for more details.

// Under Section 7 of GPL version 3, you are granted additional
// permissions described in the GCC Runtime Library Exception, version
// 3.1, as published by the Free Software Foundation.

// You should have received a copy of the GNU General Public License and
// a copy of the GCC Runtime Library Exception along with this program;
// see the files COPYING3 and COPYING.RUNTIME respectively.  If not, see
// <http://www.gnu.org/licenses/>.

/** @file bits/unique_ptr.h
 *  This is an internal header file, included by other library headers.
 *  Do not attempt to use it directly. @headername{memory}
 */

#ifndef _CXX14_UNIQUE_PTR_H
#define _CXX14_UNIQUE_PTR_H 1

#include <cstddef>
#include <cassert>
#include <algorithm>	// C++98 标准头：std::swap
#include <functional>	// C++98 标准头：std::less

#include <cxx14/type_traits.hpp>
#include <cxx14/move.hpp>
#include <cxx14/variadic.hpp>
#include <cxx14/tuple.hpp>


// ---------------------------------------------------------------------------
// C++98 兼容垫片（SHIM）
//
// GCC 原文里用到了若干 C++11 名字（std::tuple / std::get /
// std::add_lvalue_reference / std::common_type / std::hash / nullptr_t /
// static_assert / __glibcxx_assert / nullptr）。为了不改写 GCC 的对应行，
// 这里把它们接到 cxx14 的最小实现上：C++98 的 std 里没有这些名字，故用
// using 声明注入；宏垫片在文件末尾解除定义。本项目以 -std=c++98 构建。
// ---------------------------------------------------------------------------
#if __cplusplus <= 199711L

namespace cxx14
{
  // std::common_type 的最小替身：GCC 的 operator< 用它求两个 pointer 的
  // 公共类型。C++98 无 type_traits 版，这里按指针可转换性近似（够用）。
  template<typename _Tp, typename _Up,
	   bool = is_convertible<_Tp, _Up>::value
		  && is_convertible<_Up, _Tp>::value>
    struct _Common_type_impl
    {
      typedef typename conditional<is_convertible<_Tp, _Up>::value,
				   _Up, _Tp>::type type;
    };

  template<typename _Tp, typename _Up>
    struct _Common_type_impl<_Tp, _Up, true>
    {
      // 双向可转换（void* 与 T*、cv 混合）：优先 void*
      typedef typename conditional<
	is_void<typename remove_cv<
		  typename remove_pointer<_Tp>::type>::type>::value,
	_Tp, _Up>::type type;
    };

  template<typename _Tp, typename _Up>
    struct common_type
    { typedef typename _Common_type_impl<_Tp, _Up>::type type; };

  // std::hash 的最小替身：只为逐字保留 GCC 的 hash<unique_ptr<...>> 特化。
  template<typename _Tp>
    struct hash;

  template<typename _Tp>
    struct hash<_Tp*>
    {
      std::size_t
      operator()(_Tp* __p) const
      { return (std::size_t)__p; }
    };

  template<typename _Result, typename _Arg>
    struct __hash_base
    {
      typedef _Result result_type;
      typedef _Arg    argument_type;
    };

  // nullptr_t 的最小替身：GCC 用它表示空指针常量类型；C++98 没有。
  // 这里取"指向不完整标记类型的指针"：0（nullptr 宏垫片）能转换到它，
  // 而任意 T* 都不会意外转换到它（比 void* 安全），从而让 GCC 的
  // operator==(..., nullptr_t) 等重载可原样编译。
  struct _Nullptr_t;
  typedef _Nullptr_t* nullptr_t;
} // namespace cxx14

namespace std
{
  using cxx14::tuple;
  using cxx14::get;
  using cxx14::add_lvalue_reference;
  using cxx14::common_type;
  using cxx14::hash;
} // namespace std

// static_assert 宏垫片：参数与 GCC 的调用点完全一致（条件 + 消息字符串）；
// 消息字符串在 C++98 里无处可放，直接丢弃。展开为 CXX14_STATIC_ASSERT_DEPENDENT
// （依赖上下文需要 typename），tag 由宏内部拼接 __LINE__ 保证唯一。
#define static_assert(cond, msg) \
	CXX14_STATIC_ASSERT_DEPENDENT((cond), cxx14_static_assert_shim)

// __glibcxx_assert / _GLIBCXX_DEBUG_PEDASSERT：GCC 的调试断言宏。
// libstdc++ 的 <cstddef>/<algorithm> 已经定义好（发布配置下是空操作），
// 这里只在非 libstdc++ 环境下补一个 assert 版替身。
#ifndef __glibcxx_assert
# define __glibcxx_assert(cond) assert(cond)
#endif

#ifndef _GLIBCXX_DEBUG_PEDASSERT
# define _GLIBCXX_DEBUG_PEDASSERT(cond) assert(cond)
#endif

// nullptr 宏垫片：GCC 源码里的 nullptr 是 C++11 关键字；C++98 里写成 0
// 即可保持同一行文本（用法都是空指针常量语境）。
#define nullptr 0

#endif // __cplusplus <= 199711L


namespace cxx14
{

namespace unique_ptr_detail
{

// GCC 的 __and_ / __or_ / __not_ 是变参模板（C++11）；C++98 用定元数版本。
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

// GCC 的 _Require 是 C++11 别名模板：
//     template<typename... _Cond>
//       using _Require = typename enable_if<__and_<_Cond...>::value>::type;
// C++98 没有别名模板，用类模板 + ::type 复刻（条件为假时无 ::type -> SFINAE）。
template<typename _B1, typename _B2 = true_type, typename _B3 = true_type>
  struct _Require
  {
    typedef typename enable_if<__and_<_B1, _B2, _B3>::value>::type type;
  };

// GCC 的 _Pointer 用 decltype(__test<_Del>(0)) 取重载返回类型；C++98 没有
// decltype，这里做“删除器是否定义嵌套 pointer”的探测 + 选型，语义等价。
// （_Pointer 里 GCC 的两条 __test 声明仍逐字保留，作为结构与文档。）
template<typename _Up>
  struct _HasPointer
  {
    template<typename _V>
      static char __test(typename _V::pointer*);

    template<typename _V>
      static char (&__test(...))[2];

    enum { value = sizeof(__test<_Up>(0)) == 1 };
  };

template<typename _Del, typename _Tp, bool = _HasPointer<_Del>::value>
  struct _PointerOf
  { typedef _Tp* type; };

template<typename _Del, typename _Tp>
  struct _PointerOf<_Del, _Tp, true>
  { typedef typename _Del::pointer type; };

// C++98 无法从类型上区分字面量 0 与其他整数；而 GCC 测试集
// unique_ptr/cons/ptr_deleter 要求 unique_ptr<T[]> p(0, deleter) 能编译。
// 这里承接 GCC 原文 `is_same<_Up, nullptr_t>` 那一格：把 0/NULL 的整型
// 空指针常量当作 nullptr_t 形状。具体取值无法静态校验，非 0 的 int/long
// 也按空指针处理（见 src/tests/gcc/fail_lib_repros/unique_ptr_array_null_constant.cpp）。
template<typename _Up>
  struct _Is_null_pointer_const : false_type
  { };

template<>
  struct _Is_null_pointer_const<int> : true_type
  { };

template<>
  struct _Is_null_pointer_const<long> : true_type
  { };

} // namespace unique_ptr_detail

// 让 GCC 原文里的 __and_ / __or_ / __not_ / _Require 不用加限定名。
using unique_ptr_detail::__and_;
using unique_ptr_detail::__or_;
using unique_ptr_detail::__not_;
using unique_ptr_detail::_Require;
using unique_ptr_detail::_Is_null_pointer_const;

using std::size_t;

  /**
   * @addtogroup pointer_abstractions
   * @{
   */


  /// Primary template of default_delete, used by unique_ptr
  template<typename _Tp>
    struct default_delete
    {
      /// Default constructor
      default_delete() { }

      /** @brief Converting constructor.
       *
       * Allows conversion from a deleter for arrays of another type, @p _Up,
       * only if @p _Up* is convertible to @p _Tp*.
       */
      // C++98 垫片：GCC 用函数模板的默认模板实参做 enable_if（C++11 特性），
      // C++98 不允许，改由类模板默认实参承载；声明行与 GCC 原文逐字一致。
      template<typename _Up, typename = typename
	       enable_if<is_convertible<_Up*, _Tp*>::value>::type>
	struct _Conv_enable
	{ typedef void type; };

      template<typename _Up>
        default_delete(const default_delete<_Up>&,
		       typename _Conv_enable<_Up>::type* = 0) { }

      /// Calls @c delete @p __ptr
      void
      operator()(_Tp* __ptr) const
      {
	static_assert(!is_void<_Tp>::value,
		      "can't delete pointer to incomplete type");
	static_assert(sizeof(_Tp)>0,
		      "can't delete pointer to incomplete type");
	delete __ptr;
      }
    };

  // _GLIBCXX_RESOLVE_LIB_DEFECTS
  // DR 740 - omit specialization for array objects with a compile time length
  /// Specialization for arrays, default_delete.
  template<typename _Tp>
    struct default_delete<_Tp[]>
    {
    public:
      /// Default constructor
      default_delete() { }

      /** @brief Converting constructor.
       *
       * Allows conversion from a deleter for arrays of another type, such as
       * a const-qualified version of @p _Tp.
       *
       * Conversions from types derived from @c _Tp are not allowed because
       * it is unsafe to @c delete[] an array of derived types through a
       * pointer to the base type.
       */
      // C++98 垫片：同主模板（函数模板默认实参 -> 类模板默认实参）。
      template<typename _Up, typename = typename
	       enable_if<is_convertible<_Up(*)[], _Tp(*)[]>::value>::type>
	struct _Conv_enable
	{ typedef void type; };

      template<typename _Up>
        default_delete(const default_delete<_Up[]>&,
		       typename _Conv_enable<_Up>::type* = 0) { }

      /// Calls @c delete[] @p __ptr
      template<typename _Up>
      typename enable_if<is_convertible<_Up(*)[], _Tp(*)[]>::value>::type
	operator()(_Up* __ptr) const
      {
	static_assert(sizeof(_Tp)>0,
		      "can't delete pointer to incomplete type");
	delete [] __ptr;
      }
    };

  /// 20.7.1.2 unique_ptr for single objects.
  template <typename _Tp, typename _Dp = default_delete<_Tp> >
    class unique_ptr
    {
      // use SFINAE to determine whether _Del::pointer exists
      class _Pointer
      {
	template<typename _Up>
	  static typename _Up::pointer __test(typename _Up::pointer*);

	template<typename _Up>
	  static _Tp* __test(...);

	typedef typename remove_reference<_Dp>::type _Del;

      public:
	typedef typename unique_ptr_detail::_PointerOf<_Del, _Tp>::type type;
      };

      typedef std::tuple<typename _Pointer::type, _Dp>  __tuple_type;
      __tuple_type                                      _M_t;

    public:
      typedef typename _Pointer::type   pointer;
      typedef _Tp                       element_type;
      typedef _Dp                       deleter_type;


      // helper template for detecting a safe conversion from another
      // unique_ptr
      template<typename _Up, typename _Ep>
	struct __safe_conversion_up
	: __and_<
	        is_convertible<typename unique_ptr<_Up, _Ep>::pointer, pointer>,
                __not_<is_array<_Up> >,
                __or_<__and_<is_reference<deleter_type>,
                             is_same<deleter_type, _Ep> >,
                      __and_<__not_<is_reference<deleter_type> >,
                             is_convertible<_Ep, deleter_type> >
                >
              >
	{ };

      // Constructors.

      /// Default constructor, creates a unique_ptr that owns nothing.
      unique_ptr()
      : _M_t()
      { static_assert(!is_pointer<deleter_type>::value,
		     "constructed with null function pointer deleter"); }

      /** Takes ownership of a pointer.
       *
       * @param __p  A pointer to an object of @c element_type
       *
       * The deleter will be value-initialized.
       */
      explicit
      unique_ptr(pointer __p)
      : _M_t()
      {
	std::get<0>(_M_t) = __p;
	static_assert(!is_pointer<deleter_type>::value,
		     "constructed with null function pointer deleter");
      }

      /** Takes ownership of a pointer.
       *
       * @param __p  A pointer to an object of @c element_type
       * @param __d  A reference to a deleter.
       *
       * The deleter will be initialized with @p __d
       */
      unique_ptr(pointer __p,
	  typename conditional<is_reference<deleter_type>::value,
	    deleter_type, const deleter_type&>::type __d)
      : _M_t(__p, __d) { }

      /** Takes ownership of a pointer.
       *
       * @param __p  A pointer to an object of @c element_type
       * @param __d  An rvalue reference to a deleter.
       *
       * The deleter will be initialized with @p std::move(__d)
       */
      unique_ptr(pointer __p,
	  const cxx14::tag<typename remove_reference<deleter_type>::type>& __d)
      : _M_t(__p, __d.get())
      { static_assert(!is_reference<deleter_type>::value,
		      "rvalue deleter bound to reference"); }

      /// Creates a unique_ptr that owns nothing.
      unique_ptr(nullptr_t) : _M_t() { }

      // Move constructors.

      /// Move constructor.
      unique_ptr(const cxx14::tag<unique_ptr>& __u)
      : _M_t(__u.get().release(), __u.get().get_deleter()) { }

      /** @brief Converting constructor from another type
       *
       * Requires that the pointer owned by @p __u is convertible to the
       * type of pointer owned by this object, @p __u does not own an array,
       * and @p __u has a compatible deleter type.
       */
      template<typename _Up, typename _Ep>
	unique_ptr(const cxx14::tag<unique_ptr<_Up, _Ep> >& __u,
		   typename enable_if<
		     __and_<
		       __safe_conversion_up<_Up, _Ep>,
		       typename conditional<is_reference<_Dp>::value,
					    is_same<_Ep, _Dp>,
					    is_convertible<_Ep, _Dp> >::type
		     >::value>::type* = 0)
	: _M_t(__u.get().release(), __u.get().get_deleter())
	{ }


      /// Destructor, invokes the deleter if the stored pointer is not null.
      ~unique_ptr()
      {
	pointer& __ptr = std::get<0>(_M_t);
	if (__ptr != nullptr)
	  get_deleter()(__ptr);
	__ptr = pointer();
      }

      // Assignment.

      /** @brief Move assignment operator.
       *
       * @param __u  The object to transfer ownership from.
       *
       * Invokes the deleter first if this object owns a pointer.
       */
      unique_ptr&
      operator=(const cxx14::tag<unique_ptr>& __u)
      {
	reset(__u.get().release());
	get_deleter() = __u.get().get_deleter();
	return *this;
      }

      /** @brief Assignment from another type.
       *
       * @param __u  The object to transfer ownership from, which owns a
       *             convertible pointer to a non-array object.
       *
       * Invokes the deleter first if this object owns a pointer.
       */
      template<typename _Up, typename _Ep>
        typename enable_if< __and_<
          __safe_conversion_up<_Up, _Ep>,
          is_convertible<_Ep, deleter_type>
          >::value,
          unique_ptr&>::type
	operator=(const cxx14::tag<unique_ptr<_Up, _Ep> >& __u)
	{
	  reset(__u.get().release());
	  get_deleter() = __u.get().get_deleter();
	  return *this;
	}

      /// Reset the %unique_ptr to empty, invoking the deleter if necessary.
      unique_ptr&
      operator=(nullptr_t)
      {
	reset();
	return *this;
      }

      // Observers.

      /// Dereference the stored pointer.
      typename add_lvalue_reference<element_type>::type
      operator*() const
      {
	__glibcxx_assert(get() != pointer());
	return *get();
      }

      /// Return the stored pointer.
      pointer
      operator->() const
      {
	_GLIBCXX_DEBUG_PEDASSERT(get() != pointer());
	return get();
      }

      /// Return the stored pointer.
      pointer
      get() const
      { return std::get<0>(_M_t); }

      /// Return a reference to the stored deleter.
      deleter_type&
      get_deleter()
      { return std::get<1>(_M_t); }

      /// Return a reference to the stored deleter.
      const deleter_type&
      get_deleter() const
      { return std::get<1>(_M_t); }

      /// Return @c true if the stored pointer is not null.
      // C++98 无 explicit 转换函数：改用安全布尔惯用法（成员函数指针）。
      // 判定表达式原样保留在类尾的 _M_bool() 里。
      typedef void (unique_ptr::*_UnspecifiedBoolType)() const;
      operator _UnspecifiedBoolType() const
      { return _M_bool() ? &unique_ptr::_M_bool_dummy : 0; }

      // Modifiers.

      /// Release ownership of any stored pointer.
      pointer
      release()
      {
	pointer __p = get();
	std::get<0>(_M_t) = pointer();
	return __p;
      }

      /** @brief Replace the stored pointer.
       *
       * @param __p  The new pointer to store.
       *
       * The deleter will be invoked if a pointer is already owned.
       */
      void
      reset(pointer __p = pointer())
      {
	using std::swap;
	swap(std::get<0>(_M_t), __p);
	if (__p != pointer())
	  get_deleter()(__p);
      }

      /// Exchange the pointer and deleter with another object.
      void
      swap(unique_ptr& __u)
      {
	using std::swap;
	swap(_M_t, __u._M_t);
      }

    private:
      /// 安全布尔用：保留 GCC 原 operator bool 的判定表达式（逐字）。
      bool
      _M_bool() const
      { return get() == pointer() ? false : true; }

      void
      _M_bool_dummy() const { }

      // Disable copy from lvalue（GCC: = delete；C++98 写私有未定义声明）。
      unique_ptr(const unique_ptr&);
      unique_ptr& operator=(const unique_ptr&);
  };

  /// 20.7.1.3 unique_ptr for array objects with a runtime length
  // [unique.ptr.runtime]
  // _GLIBCXX_RESOLVE_LIB_DEFECTS
  // DR 740 - omit specialization for array objects with a compile time length
  template<typename _Tp, typename _Dp>
    class unique_ptr<_Tp[], _Dp>
    {
      // use SFINAE to determine whether _Del::pointer exists
      class _Pointer
      {
	template<typename _Up>
	  static typename _Up::pointer __test(typename _Up::pointer*);

	template<typename _Up>
	  static _Tp* __test(...);

	typedef typename remove_reference<_Dp>::type _Del;

      public:
	typedef typename unique_ptr_detail::_PointerOf<_Del, _Tp>::type type;
      };

      typedef std::tuple<typename _Pointer::type, _Dp>  __tuple_type;
      __tuple_type                                      _M_t;

      template<typename _Up>
	struct __rm_cv
	{ typedef typename remove_cv<_Up>::type type; };

      // like is_base_of<_Tp, _Up> but false if unqualified types are the same
      template<typename _Up>
	struct __is_derived_Tp
	  : __and_< is_base_of<_Tp, _Up>,
		    __not_<is_same<typename __rm_cv<_Tp>::type,
				   typename __rm_cv<_Up>::type> > >
	{ };


    public:
      typedef typename _Pointer::type	pointer;
      typedef _Tp		 	element_type;
      typedef _Dp                       deleter_type;

      // helper template for detecting a safe conversion from another
      // unique_ptr
      template<typename _Up, typename _Ep,
               typename _Up_up = unique_ptr<_Up, _Ep>,
	       typename _Up_element_type = typename _Up_up::element_type>
	struct __safe_conversion_up
	: __and_<
          is_array<_Up>,
          is_same<pointer, element_type*>,
          is_same<typename _Up_up::pointer, _Up_element_type*>,
          is_convertible<_Up_element_type(*)[], element_type(*)[]>,
          __or_<__and_<is_reference<deleter_type>, is_same<deleter_type, _Ep> >,
                __and_<__not_<is_reference<deleter_type> >,
                       is_convertible<_Ep, deleter_type> > >
        >
	{ };

      // helper template for detecting a safe conversion from a raw pointer
      template<typename _Up>
	struct __safe_conversion_raw
	: __and_<
          __or_<__or_<is_same<_Up, pointer>,
                      _Is_null_pointer_const<_Up> >,
                __and_<is_pointer<_Up>,
                       is_same<pointer, element_type*>,
                       is_convertible<
                         typename remove_pointer<_Up>::type(*)[],
                         element_type(*)[]>
                >
          >
        >
	{ };

      // 把裸指针实参规约成 pointer：普通指针按隐式转换；整型空指针常量
      // （0/NULL）没有到 pointer 的隐式转换，直接给空 pointer（见上方
      // _Is_null_pointer_const 的说明）。
      template<typename _Up>
        static pointer
        _S_to_pointer(_Up __p, false_type)
        { return __p; }

      template<typename _Up>
        static pointer
        _S_to_pointer(_Up, true_type)
        { return pointer(); }

      template<typename _Up>
        static pointer
        _S_to_pointer(_Up __p)
        { return _S_to_pointer(__p, _Is_null_pointer_const<_Up>()); }

      // Constructors.

      /// Default constructor, creates a unique_ptr that owns nothing.
      unique_ptr()
      : _M_t()
      { static_assert(!is_pointer<deleter_type>::value,
		      "constructed with null function pointer deleter"); }

      /** Takes ownership of a pointer.
       *
       * @param __p  A pointer to an array of a type safely convertible
       * to an array of @c element_type
       *
       * The deleter will be value-initialized.
       */
      // C++98 垫片：GCC 用函数模板默认模板实参做 enable_if（C++11 特性），
      // C++98 不允许，改由类模板默认实参承载；声明行与 GCC 原文逐字一致。
      template<typename _Up,
               typename = typename enable_if<
                 __safe_conversion_raw<_Up>::value, bool>::type>
        struct _Raw_enable
        { typedef void type; };

      /// 构造：以下三个构造函数都用 _Raw_enable 做 SFINAE。
      template<typename _Up>
      explicit
      unique_ptr(_Up __p, typename _Raw_enable<_Up>::type* = 0)
      : _M_t(_S_to_pointer(__p), deleter_type())
      { static_assert(!is_pointer<deleter_type>::value,
		      "constructed with null function pointer deleter"); }

      /** Takes ownership of a pointer.
       *
       * @param __p  A pointer to an array of a type safely convertible
       * to an array of @c element_type
       * @param __d  A reference to a deleter.
       *
       * The deleter will be initialized with @p __d
       */
      template<typename _Up>
      unique_ptr(_Up __p,
                 typename conditional<is_reference<deleter_type>::value,
                deleter_type, const deleter_type&>::type __d,
		 typename _Raw_enable<_Up>::type* = 0)
      : _M_t(_S_to_pointer(__p), __d) { }

      /** Takes ownership of a pointer.
       *
       * @param __p  A pointer to an array of a type safely convertible
       * to an array of @c element_type
       * @param __d  A reference to a deleter.
       *
       * The deleter will be initialized with @p std::move(__d)
       */
      template<typename _Up>
      unique_ptr(_Up __p, typename
		 cxx14::tag<typename remove_reference<deleter_type>::type> const& __d,
		 typename _Raw_enable<_Up>::type* = 0)
      : _M_t(_S_to_pointer(__p), __d.get())
      { static_assert(!is_reference<deleter_type>::value,
		      "rvalue deleter bound to reference"); }

      /// Move constructor.
      unique_ptr(const cxx14::tag<unique_ptr>& __u)
      : _M_t(__u.get().release(), __u.get().get_deleter()) { }

      /// Creates a unique_ptr that owns nothing.
      unique_ptr(nullptr_t) : _M_t() { }

      template<typename _Up, typename _Ep>
	unique_ptr(const cxx14::tag<unique_ptr<_Up, _Ep> >& __u,
		   typename enable_if<
		     __safe_conversion_up<_Up, _Ep>::value>::type* = 0)
	: _M_t(__u.get().release(), __u.get().get_deleter())
	{ }

      /// Destructor, invokes the deleter if the stored pointer is not null.
      ~unique_ptr()
      {
	pointer& __ptr = std::get<0>(_M_t);
	if (__ptr != nullptr)
	  get_deleter()(__ptr);
	__ptr = pointer();
      }

      // Assignment.

      /** @brief Move assignment operator.
       *
       * @param __u  The object to transfer ownership from.
       *
       * Invokes the deleter first if this object owns a pointer.
       */
      unique_ptr&
      operator=(const cxx14::tag<unique_ptr>& __u)
      {
	reset(__u.get().release());
	get_deleter() = __u.get().get_deleter();
	return *this;
      }

      /** @brief Assignment from another type.
       *
       * @param __u  The object to transfer ownership from, which owns a
       *             convertible pointer to an array object.
       *
       * Invokes the deleter first if this object owns a pointer.
       */
      template<typename _Up, typename _Ep>
	typename
	enable_if<__and_<__safe_conversion_up<_Up, _Ep>,
                         is_convertible<_Ep, deleter_type>
                  >::value,
                  unique_ptr&>::type
	operator=(const cxx14::tag<unique_ptr<_Up, _Ep> >& __u)
	{
	  reset(__u.get().release());
	  get_deleter() = __u.get().get_deleter();
	  return *this;
	}

      /// Reset the %unique_ptr to empty, invoking the deleter if necessary.
      unique_ptr&
      operator=(nullptr_t)
      {
	reset();
	return *this;
      }

      // Observers.

      /// Access an element of owned array.
      typename std::add_lvalue_reference<element_type>::type
      operator[](size_t __i) const
      {
	__glibcxx_assert(get() != pointer());
	return get()[__i];
      }

      /// Return the stored pointer.
      pointer
      get() const
      { return std::get<0>(_M_t); }

      /// Return a reference to the stored deleter.
      deleter_type&
      get_deleter()
      { return std::get<1>(_M_t); }

      /// Return a reference to the stored deleter.
      const deleter_type&
      get_deleter() const
      { return std::get<1>(_M_t); }

      /// Return @c true if the stored pointer is not null.
      // C++98 无 explicit 转换函数：安全布尔惯用法（同主模板）。
      typedef void (unique_ptr::*_UnspecifiedBoolType)() const;
      operator _UnspecifiedBoolType() const
      { return _M_bool() ? &unique_ptr::_M_bool_dummy : 0; }

      // Modifiers.

      /// Release ownership of any stored pointer.
      pointer
      release()
      {
	pointer __p = get();
	std::get<0>(_M_t) = pointer();
	return __p;
      }

      /** @brief Replace the stored pointer.
       *
       * @param __p  The new pointer to store.
       *
       * The deleter will be invoked if a pointer is already owned.
       */
      // C++98 垫片：GCC 用函数模板默认模板实参做 _Require（C++11 特性），
      // 改由类模板默认实参承载；声明行与 GCC 原文逐字一致。
      // （默认实参直接落到 enable_if<...>::type 上，条件不成立时才是
      //   SFINAE 友好的；经由 _Require::type 的间接层会变成硬错误。）
      template <typename _Up,
                typename = typename enable_if<
                  __or_<is_same<_Up, pointer>,
                        __and_<is_same<pointer, element_type*>,
                               is_pointer<_Up>,
                               is_convertible<
                                 typename remove_pointer<_Up>::type(*)[],
                                 element_type(*)[]
                               >
                        >
                  >::value>::type>
        struct _Reset_enable
        { typedef void type; };

      template <typename _Up>
      void
      reset(_Up __p, typename _Reset_enable<_Up>::type* = 0)
      {
	pointer __ptr = __p;
	using std::swap;
	swap(std::get<0>(_M_t), __ptr);
	if (__ptr != nullptr)
	  get_deleter()(__ptr);
      }

      void reset(nullptr_t = nullptr)
      {
        reset(pointer());
      }

      /// Exchange the pointer and deleter with another object.
      void
      swap(unique_ptr& __u)
      {
	using std::swap;
	swap(_M_t, __u._M_t);
      }

    private:
      /// 安全布尔用：保留 GCC 原 operator bool 的判定表达式（逐字）。
      bool
      _M_bool() const
      { return get() == pointer() ? false : true; }

      void
      _M_bool_dummy() const { }

      // Disable copy from lvalue（GCC: = delete；C++98 写私有未定义声明）。
      unique_ptr(const unique_ptr&);
      unique_ptr& operator=(const unique_ptr&);
    };

  template<typename _Tp, typename _Dp>
    inline void
    swap(unique_ptr<_Tp, _Dp>& __x,
	 unique_ptr<_Tp, _Dp>& __y)
    { __x.swap(__y); }

  template<typename _Tp, typename _Dp,
	   typename _Up, typename _Ep>
    inline bool
    operator==(const unique_ptr<_Tp, _Dp>& __x,
	       const unique_ptr<_Up, _Ep>& __y)
    { return __x.get() == __y.get(); }

  template<typename _Tp, typename _Dp>
    inline bool
    operator==(const unique_ptr<_Tp, _Dp>& __x, nullptr_t)
    { return !__x; }

  template<typename _Tp, typename _Dp>
    inline bool
    operator==(nullptr_t, const unique_ptr<_Tp, _Dp>& __x)
    { return !__x; }

  template<typename _Tp, typename _Dp,
	   typename _Up, typename _Ep>
    inline bool
    operator!=(const unique_ptr<_Tp, _Dp>& __x,
	       const unique_ptr<_Up, _Ep>& __y)
    { return __x.get() != __y.get(); }

  template<typename _Tp, typename _Dp>
    inline bool
    operator!=(const unique_ptr<_Tp, _Dp>& __x, nullptr_t)
    { return (bool)__x; }

  template<typename _Tp, typename _Dp>
    inline bool
    operator!=(nullptr_t, const unique_ptr<_Tp, _Dp>& __x)
    { return (bool)__x; }

  template<typename _Tp, typename _Dp,
	   typename _Up, typename _Ep>
    inline bool
    operator<(const unique_ptr<_Tp, _Dp>& __x,
	      const unique_ptr<_Up, _Ep>& __y)
    {
      typedef typename
	std::common_type<typename unique_ptr<_Tp, _Dp>::pointer,
	                 typename unique_ptr<_Up, _Ep>::pointer>::type _CT;
      return std::less<_CT>()(__x.get(), __y.get());
    }

  template<typename _Tp, typename _Dp>
    inline bool
    operator<(const unique_ptr<_Tp, _Dp>& __x, nullptr_t)
    { return std::less<typename unique_ptr<_Tp, _Dp>::pointer>()(__x.get(),
								 nullptr); }

  template<typename _Tp, typename _Dp>
    inline bool
    operator<(nullptr_t, const unique_ptr<_Tp, _Dp>& __x)
    { return std::less<typename unique_ptr<_Tp, _Dp>::pointer>()(nullptr,
								 __x.get()); }

  template<typename _Tp, typename _Dp,
	   typename _Up, typename _Ep>
    inline bool
    operator<=(const unique_ptr<_Tp, _Dp>& __x,
	       const unique_ptr<_Up, _Ep>& __y)
    { return !(__y < __x); }

  template<typename _Tp, typename _Dp>
    inline bool
    operator<=(const unique_ptr<_Tp, _Dp>& __x, nullptr_t)
    { return !(nullptr < __x); }

  template<typename _Tp, typename _Dp>
    inline bool
    operator<=(nullptr_t, const unique_ptr<_Tp, _Dp>& __x)
    { return !(__x < nullptr); }

  template<typename _Tp, typename _Dp,
	   typename _Up, typename _Ep>
    inline bool
    operator>(const unique_ptr<_Tp, _Dp>& __x,
	      const unique_ptr<_Up, _Ep>& __y)
    { return (__y < __x); }

  template<typename _Tp, typename _Dp>
    inline bool
    operator>(const unique_ptr<_Tp, _Dp>& __x, nullptr_t)
    { return std::less<typename unique_ptr<_Tp, _Dp>::pointer>()(nullptr,
								 __x.get()); }

  template<typename _Tp, typename _Dp>
    inline bool
    operator>(nullptr_t, const unique_ptr<_Tp, _Dp>& __x)
    { return std::less<typename unique_ptr<_Tp, _Dp>::pointer>()(__x.get(),
								 nullptr); }

  template<typename _Tp, typename _Dp,
	   typename _Up, typename _Ep>
    inline bool
    operator>=(const unique_ptr<_Tp, _Dp>& __x,
	       const unique_ptr<_Up, _Ep>& __y)
    { return !(__x < __y); }

  template<typename _Tp, typename _Dp>
    inline bool
    operator>=(const unique_ptr<_Tp, _Dp>& __x, nullptr_t)
    { return !(__x < nullptr); }

  template<typename _Tp, typename _Dp>
    inline bool
    operator>=(nullptr_t, const unique_ptr<_Tp, _Dp>& __x)
    { return !(nullptr < __x); }

  /// std::hash specialization for unique_ptr.
  template<typename _Tp, typename _Dp>
    struct hash<unique_ptr<_Tp, _Dp> >
    : public __hash_base<size_t, unique_ptr<_Tp, _Dp> >
    {
      size_t
      operator()(const unique_ptr<_Tp, _Dp>& __u) const
      {
	typedef unique_ptr<_Tp, _Dp> _UP;
	return std::hash<typename _UP::pointer>()(__u.get());
      }
    };

  // make_unique（GCC 6.4 原文是 C++14 变参模板 + = delete；C++98 展开为
  // 0~8 元固定重载 + 无界数组重载，构造后端用 cxx14::variadic::construct）。
  // 返回类型是 cxx14::rvalue<unique_ptr<...> > 载体：unique_ptr 不可拷贝、
  // C++98 又无移动构造，故工厂函数只能返回可转移所有权的载体；
  // 调用点写作 unique_ptr<X> p(make_unique<X>(...)) 或 p = make_unique<X>(...)。

  template<typename _Tp>
    struct _MakeUniq
    { typedef unique_ptr<_Tp> __single_object; };

  template<typename _Tp>
    struct _MakeUniq<_Tp[]>
    { typedef unique_ptr<_Tp[]> __array; };

  template<typename _Tp, size_t _Bound>
    struct _MakeUniq<_Tp[_Bound]>
    { struct __invalid_type { }; };

  /// make_unique for single objects（0 元）
  template<typename _Tp>
    inline cxx14::rvalue<typename _MakeUniq<_Tp>::__single_object>
    make_unique()
    {
      typedef typename _MakeUniq<_Tp>::__single_object __obj;
      return cxx14::rvalue<__obj>(new __obj(
	cxx14::variadic::construct<_Tp, cxx14::null_type>::apply()));
    }

  /// make_unique for single objects（1~8 元，固定元数展开）
  template<typename _Tp, typename _A1>
    inline cxx14::rvalue<typename _MakeUniq<_Tp>::__single_object>
    make_unique(const _A1& __a1)
    {
      typedef typename _MakeUniq<_Tp>::__single_object __obj;
      typedef CXX14_TYPELIST_1(_A1) __args;
      return cxx14::rvalue<__obj>(new __obj(
	variadic::construct<_Tp, __args>::apply(__a1)));
    }

  template<typename _Tp, typename _A1, typename _A2>
    inline cxx14::rvalue<typename _MakeUniq<_Tp>::__single_object>
    make_unique(const _A1& __a1, const _A2& __a2)
    {
      typedef typename _MakeUniq<_Tp>::__single_object __obj;
      typedef CXX14_TYPELIST_2(_A1, _A2) __args;
      return cxx14::rvalue<__obj>(new __obj(
	variadic::construct<_Tp, __args>::apply(__a1, __a2)));
    }

  template<typename _Tp, typename _A1, typename _A2, typename _A3>
    inline cxx14::rvalue<typename _MakeUniq<_Tp>::__single_object>
    make_unique(const _A1& __a1, const _A2& __a2, const _A3& __a3)
    {
      typedef typename _MakeUniq<_Tp>::__single_object __obj;
      typedef CXX14_TYPELIST_3(_A1, _A2, _A3) __args;
      return cxx14::rvalue<__obj>(new __obj(
	variadic::construct<_Tp, __args>::apply(__a1, __a2, __a3)));
    }

  template<typename _Tp, typename _A1, typename _A2, typename _A3,
	   typename _A4>
    inline cxx14::rvalue<typename _MakeUniq<_Tp>::__single_object>
    make_unique(const _A1& __a1, const _A2& __a2, const _A3& __a3,
		const _A4& __a4)
    {
      typedef typename _MakeUniq<_Tp>::__single_object __obj;
      typedef CXX14_TYPELIST_4(_A1, _A2, _A3, _A4) __args;
      return cxx14::rvalue<__obj>(new __obj(
	variadic::construct<_Tp, __args>::apply(__a1, __a2, __a3, __a4)));
    }

  template<typename _Tp, typename _A1, typename _A2, typename _A3,
	   typename _A4, typename _A5>
    inline cxx14::rvalue<typename _MakeUniq<_Tp>::__single_object>
    make_unique(const _A1& __a1, const _A2& __a2, const _A3& __a3,
		const _A4& __a4, const _A5& __a5)
    {
      typedef typename _MakeUniq<_Tp>::__single_object __obj;
      typedef CXX14_TYPELIST_5(_A1, _A2, _A3, _A4, _A5) __args;
      return cxx14::rvalue<__obj>(new __obj(
	variadic::construct<_Tp, __args>::apply(__a1, __a2, __a3, __a4,
						__a5)));
    }

  template<typename _Tp, typename _A1, typename _A2, typename _A3,
	   typename _A4, typename _A5, typename _A6>
    inline cxx14::rvalue<typename _MakeUniq<_Tp>::__single_object>
    make_unique(const _A1& __a1, const _A2& __a2, const _A3& __a3,
		const _A4& __a4, const _A5& __a5, const _A6& __a6)
    {
      typedef typename _MakeUniq<_Tp>::__single_object __obj;
      typedef typename concat<CXX14_TYPELIST_5(_A1, _A2, _A3, _A4, _A5),
			      CXX14_TYPELIST_1(_A6) >::type __args;
      return cxx14::rvalue<__obj>(new __obj(
	variadic::construct<_Tp, __args>::apply(__a1, __a2, __a3, __a4,
						__a5, __a6)));
    }

  template<typename _Tp, typename _A1, typename _A2, typename _A3,
	   typename _A4, typename _A5, typename _A6, typename _A7>
    inline cxx14::rvalue<typename _MakeUniq<_Tp>::__single_object>
    make_unique(const _A1& __a1, const _A2& __a2, const _A3& __a3,
		const _A4& __a4, const _A5& __a5, const _A6& __a6,
		const _A7& __a7)
    {
      typedef typename _MakeUniq<_Tp>::__single_object __obj;
      typedef typename concat<CXX14_TYPELIST_5(_A1, _A2, _A3, _A4, _A5),
			      CXX14_TYPELIST_2(_A6, _A7) >::type __args;
      return cxx14::rvalue<__obj>(new __obj(
	variadic::construct<_Tp, __args>::apply(__a1, __a2, __a3, __a4,
						__a5, __a6, __a7)));
    }

  template<typename _Tp, typename _A1, typename _A2, typename _A3,
	   typename _A4, typename _A5, typename _A6, typename _A7,
	   typename _A8>
    inline cxx14::rvalue<typename _MakeUniq<_Tp>::__single_object>
    make_unique(const _A1& __a1, const _A2& __a2, const _A3& __a3,
		const _A4& __a4, const _A5& __a5, const _A6& __a6,
		const _A7& __a7, const _A8& __a8)
    {
      typedef typename _MakeUniq<_Tp>::__single_object __obj;
      typedef typename concat<CXX14_TYPELIST_5(_A1, _A2, _A3, _A4, _A5),
			      CXX14_TYPELIST_3(_A6, _A7, _A8) >::type __args;
      return cxx14::rvalue<__obj>(new __obj(
	variadic::construct<_Tp, __args>::apply(__a1, __a2, __a3, __a4,
						__a5, __a6, __a7, __a8)));
    }

  /// make_unique for arrays of unknown bound
  template<typename _Tp>
    inline cxx14::rvalue<typename _MakeUniq<_Tp>::__array>
    make_unique(size_t __num)
    {
      typedef typename _MakeUniq<_Tp>::__array __obj;
      typedef typename remove_extent<_Tp>::type __elem;
      return cxx14::rvalue<__obj>(new __obj(new __elem[__num]()));
    }

  /// Disable make_unique for arrays of known bound（GCC 用 = delete + 变参、
  /// C++98 用 C 省略号重载 + 静态断言：重载决议里省略号最差，只有在有效
  /// 重载都被 SFINAE 掉（_Tp 是已知长度数组）时才会命中它）
  template<typename _Tp>
    inline typename _MakeUniq<_Tp>::__invalid_type
    make_unique(...)
    {
      CXX14_STATIC_ASSERT_DEPENDENT((sizeof(_Tp) == 0),
			  make_unique_for_array_of_known_bound_is_disabled);
      typedef typename _MakeUniq<_Tp>::__invalid_type __invalid;
      return __invalid();
    }


  // @} group pointer_abstractions


} // namespace

#endif /* _CXX14_UNIQUE_PTR_H */

#if __cplusplus <= 199711L
#undef static_assert
#undef nullptr
#endif
