// cxx14/smart_ptr/unique_ptr.hpp
//
// 改造自 GCC 6.4 libstdc++ bits/unique_ptr.h：能逐字保留的 GCC 行一律保留（含英文
// Doxygen 注释、成员 typedef、构造函数初始化列表、cxx14::tuple 存储与 get 访问器、
// 内联函数体、六个比较运算符）；只替换 C++98 语言层缺失的设施。
//
// C++11 -> C++98 替换点（除此之外均为 GCC 原文）：move/forward → cxx14::move（tag）；
// unique_ptr&& → const cxx14::tag<...>&；decltype/__and_/__or_ → 定元数选型；
// constexpr/noexcept/= default → 去掉/写 {}/私有未定义声明；explicit operator bool →
// 安全布尔惯用法；static_assert → 文件私有宏 CXX14_UNIQUE_PTR_STATIC_ASSERT（消息
// 字符串保留 GCC 原文，文件末 #undef）；nullptr → 空指针常量 0 + _Sp_nullptr_t*
// 类型替身；make_unique 变参 → 0~8 元固定重载 + variadic::construct。
//
// B 类边界（docs/cxx14模拟-03-智能指针.md §2）：B1) make_unique 变参元数上限 8（9 元
// 及以上无重载，由负向用例固化）；B2) 移动语义一律用 cxx14::tag<T> 载体，调用点写
// cxx14::move(x)，不伪造 T&&；B3) 独占所有权不依赖引用计数，不涉及原子。D 类不提供：
// auto_ptr 不在本库任何头中定义（::std::auto_ptr 亦不转发）。
//
// 已知降级：不可拷贝（= delete → 私有未定义声明），make_unique 返回
// cxx14::rvalue<unique_ptr<...> > 载体；删除器在移动构造/赋值中按拷贝处理；安全布尔
// 允许 bool b = u;（禁止隐式转算术类型）；C++98 无 nullptr 关键字（库内用空指针
// 常量 0，代价是 u = 任意 T* 也能编译，GCC 会拒绝）；数组形态的裸指针构造额外接受
// 整型空指针常量 0/NULL（GCC 测试集要求）。
//
// 原始版权与许可声明（GCC 原文，逐字保留）：
// unique_ptr implementation -*- C++ -*-

// 版权与许可 —— 本文件改造自 GCC 6.4 libstdc++ <对应 GCC 6.4 libstdc++ 头>（third_party 只读参考），
// 属 GNU ISO C++ Library 的衍生作品，版权与许可随原文件：
//
// Copyright (C) 2008-2016 Free Software Foundation, Inc.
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

/** @file bits/unique_ptr.h
 *  This is an internal header file, included by other library headers.
 *  Do not attempt to use it directly. @headername{memory}
 */

#ifndef CXX14_UNIQUE_PTR_H
#define CXX14_UNIQUE_PTR_H 1


#include <cxx14/detail/platform/compiler/noexcept_spec.hpp>

#include <cstddef>
// cxx14::hash 唯一实体（主模板 + 全部特化，含 hash<_Tp*> 指针偏特化）经本模块私有
// 顶层 detail adapter（detail/smart_ptr/hash_include.hpp）引入：公共头不直接 include
// 容器模块 detail，adapter 自足、可单头编译。
#include <cxx14/detail/smart_ptr/hash_include.hpp>
#include <cxx14/detail/smart_ptr/compare_ops.hpp>
#include <cxx14/detail/smart_ptr/unwrap_ref.hpp>
#include <cxx14/detail/smart_ptr/nullptr_marker.hpp>
#include <cxx14/smart_ptr/detail/pre47_compat_include.hpp>
#include <cassert>
#include <algorithm>	// C++98 标准头：std::swap
#include <functional>	// C++98 标准头：std::less

#include <cxx14/type_traits/type_traits.hpp>
#include <cxx14/smart_ptr/detail/default_delete.hpp>  // default_delete 唯一实现源
#include <cxx14/move/move.hpp>
#include <cxx14/variadic/variadic.hpp>
#include <cxx14/smart_ptr/detail/tuple_include.hpp>

// C++98 兼容原则
//
// 不向 std 注入任何名字、不定义 nullptr/static_assert 之类的宏。GCC 原文用到的
// C++11 名字用 cxx14 自身实现（tuple/get/add_lvalue_reference；common_type 由类型
// 萃取模块统一提供；hash 唯一实体在 detail/container/functional_hash.hpp），GCC
// 原文对应行的前缀改为 cxx14::；nullptr token 改写为空指针常量 0，nullptr_t 取
// _Sp_nullptr_t* 标记类型（收在 detail::smart_ptr）。unique_ptr(nullptr_t) 即
// unique_ptr(空指针常量)；主模板
// 不提供该构造（否则与 Base* 间二义），数组形态保留。
// 1.0.3 公开面收缩（L10）：空指针标记类型只在
// <cxx14/detail/smart_ptr/nullptr_marker.hpp> 的 detail::smart_ptr 内定义；
// cxx14::nullptr_t 不提供（cstddef 契约 #20）。

// GCC 原文 9 处 static_assert 的条件行改为本文件私有宏（不定义 static_assert
// 宏）。第三个实参是 GCC 的消息字符串，不参与展开，只为让消息行保持原文；
// 文件末尾 #undef，不污染下游。
#define CXX14_UNIQUE_PTR_STATIC_ASSERT(cond, tag, msg) \
	CXX14_STATIC_ASSERT_DEPENDENT((cond), tag)

namespace cxx14
{
  // std::common_type：GCC 的 operator< 用它求两个 pointer 的公共类型；公共
  // cxx14::common_type 由类型萃取模块统一提供（全库只有一个定义）。
  // std::hash<unique_ptr<...>> 显式特化在本模块私有 detail
  // <cxx14/detail/smart_ptr/hash_include.hpp>（本头顶部 include）。
} // namespace cxx14

namespace cxx14
{

namespace detail
{
namespace smart_ptr
{

// GCC 的 __and_ / __or_ / __not_ 是变参模板（C++11）；C++98 用定元数版本。
template<typename _B1, typename _B2 = true_type, typename _B3 = true_type,
	 typename _B4 = true_type, typename _B5 = true_type,
	 typename _B6 = true_type>
  struct __and_
  : integral_constant<bool, _B1::value && _B2::value && _B3::value && _B4::value
		  && _B5::value && _B6::value>
  { };

template<typename _B1, typename _B2 = false_type, typename _B3 = false_type,
	 typename _B4 = false_type, typename _B5 = false_type,
	 typename _B6 = false_type>
  struct __or_
  : integral_constant<bool, _B1::value || _B2::value || _B3::value || _B4::value
		  || _B5::value || _B6::value>
  { };

template<typename _B>
  struct __not_ : integral_constant<bool, !_B::value>
  { };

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
// 也按空指针处理（见 tests/gcc/fail_lib_repros/unique_ptr_array_null_constant.cpp）。
template<typename _Up>
  struct _Is_null_pointer_const : false_type
  { };

template<>
  struct _Is_null_pointer_const<int> : true_type
  { };

template<>
  struct _Is_null_pointer_const<long> : true_type
  { };

// C++11+ 的 std::nullptr_t 形状：基本类型里既非 void 也非算术类型者只有
// std::nullptr_t（[basic.fundamental]）；C++98 类型空间里没有这种类型，
// 本判定恒 false，因此不需要标准版本宏分档（契约 smart_ptr.md:28）。
// 1.1.6：只用来识别 nullptr_t；0/NULL 仍走 _Is_null_pointer_const 既有路径。
template<typename _Up>
  struct _Is_nullptr_t
  : __and_<is_fundamental<_Up>, __not_<is_void<_Up> >,
	   __not_<is_arithmetic<_Up> > >
  { };

// 1.1.6：nullptr_t 构造的启用垫片，沿用本模块既有“默认标签形参”惯例
// （同 shared_ptr 的 __sp_convertible_enable）。enable_if 失败时不生成 type，
// 构造从候选集剔除（SFINAE）；成功时把 type 定义为标签类型并按值传递默认实参。
// 不用 `int* = 0` 之类的指针默认形参，避免放大 is_constructible 的可接受实参集。
struct _Nullptr_ctor_tag { };

template<typename _Up>
  struct _Nullptr_ctor_enable
  : ::cxx14::enable_if< _Is_nullptr_t<_Up>::value, _Nullptr_ctor_tag >
  { };

// C++98 没有引用折叠：删除器类型为 D& 时 std::tuple 无法存放引用成员，
// 用一个显式的引用存储替身替代（只在本文件内部使用）。
template<typename _T1, typename _T2>
  struct _Ref_tuple
  {
    _T1 _M_first;
    _T2 _M_second;	// 引用类型成员（删除器为 D&）

    _Ref_tuple(_T1 __a, _T2 __b) : _M_first(__a), _M_second(__b) { }
  };

template<typename _T1, typename _T2>
  inline void
  swap(_Ref_tuple<_T1, _T2>& __a, _Ref_tuple<_T1, _T2>& __b)
  {
    std::swap(__a._M_first, __b._M_first);
    std::swap(__a._M_second, __b._M_second);
  }

template<int _I, typename _T1, typename _T2>
  struct _Ref_tuple_get;	// 只支持 0 / 1

template<typename _T1, typename _T2>
  struct _Ref_tuple_get<0, _T1, _T2>
  {
    static _T1& get(_Ref_tuple<_T1, _T2>& __t) { return __t._M_first; }
    static const _T1& get(const _Ref_tuple<_T1, _T2>& __t) { return __t._M_first; }
  };

template<typename _T1, typename _T2>
  struct _Ref_tuple_get<1, _T1, _T2>
  {
    // _T2 本身是引用类型（D&），直接返回 _T2 即可，不能再加 &。
    static _T2 get(_Ref_tuple<_T1, _T2>& __t) { return __t._M_second; }
    static _T2 get(const _Ref_tuple<_T1, _T2>& __t) { return __t._M_second; }
  };

template<int _I, typename _T1, typename _T2>
  struct _Ref_tuple_ref;

template<typename _T1, typename _T2>
  struct _Ref_tuple_ref<0, _T1, _T2> { typedef _T1& type; };

template<typename _T1, typename _T2>
  struct _Ref_tuple_ref<1, _T1, _T2> { typedef _T2 type; };

template<int _I, typename _T1, typename _T2>
  struct _Ref_tuple_cref;

template<typename _T1, typename _T2>
  struct _Ref_tuple_cref<0, _T1, _T2> { typedef const _T1& type; };

template<typename _T1, typename _T2>
  struct _Ref_tuple_cref<1, _T1, _T2> { typedef _T2 type; };

// 非引用删除器用 cxx14::tuple；引用删除器用 _Ref_tuple（tuple 不能存引用）。
template<typename _T1, typename _T2, bool = is_reference<_T2>::value>
  struct _Tuple_equiv
  { typedef cxx14::tuple<_T1, _T2> type; };

template<typename _T1, typename _T2>
  struct _Tuple_equiv<_T1, _T2, true>
  { typedef _Ref_tuple<_T1, _T2> type; };

// 删除器形参：非引用 D -> const D&；引用 D& -> D&（C++11 引用折叠的等价展开）。
template<typename _Dp, bool = is_reference<_Dp>::value>
  struct _Deleter_arg
  { typedef const _Dp& type; };

template<typename _Dp>
  struct _Deleter_arg<_Dp, true>
  { typedef _Dp type; };

// get_deleter() const 的返回类型：非引用 D -> const D&；引用 D& -> D&
// （C++11 引用折叠：const 作用在引用上被忽略）。
template<typename _Dp, bool = is_reference<_Dp>::value>
  struct _Const_deleter_ref
  { typedef const _Dp& type; };

template<typename _Dp>
  struct _Const_deleter_ref<_Dp, true>
  { typedef _Dp type; };

} // namespace smart_ptr
} // namespace detail

// 让 GCC 原文里的 __and_ / __or_ / __not_ 不用加限定名。
using detail::smart_ptr::__and_;
using detail::smart_ptr::__or_;
using detail::smart_ptr::__not_;
using detail::smart_ptr::_Is_null_pointer_const;

// GCC 的 std::get 改前缀为 cxx14::get；引用存储（_Ref_tuple）的重载在这里补。
template<int _I, typename _T1, typename _T2>
  inline typename detail::smart_ptr::_Ref_tuple_ref<_I, _T1, _T2>::type
  get(detail::smart_ptr::_Ref_tuple<_T1, _T2>& __t)
  { return detail::smart_ptr::_Ref_tuple_get<_I, _T1, _T2>::get(__t); }

template<int _I, typename _T1, typename _T2>
  inline typename detail::smart_ptr::_Ref_tuple_cref<_I, _T1, _T2>::type
  get(const detail::smart_ptr::_Ref_tuple<_T1, _T2>& __t)
  { return detail::smart_ptr::_Ref_tuple_get<_I, _T1, _T2>::get(__t); }

using std::size_t;


  /**
   * @addtogroup pointer_abstractions
   * @{
   */


  // default_delete / default_delete<T[]> 的实现已移到
  // <cxx14/smart_ptr/detail/default_delete.hpp>（唯一实现源），
  // 本头只沿用其 cxx14 顶层 using 实体，保证与 <memory> 任意顺序。

  namespace detail
  {
  namespace smart_ptr
  {
  // 主模板/数组特化共用的存储操作 helper。
  //
  // 只对 __tuple_type（pointer + deleter）做读写，本身不含任何数据成员，两个特化的
  // _M_t 成员类型/顺序/大小均不变（布局、sizeof、对齐不变）；成员函数体收敛为对
  // helper 的一次调用。
  template<typename _Pointer, typename _Dp>
    struct _Unique_ptr_ops
    {
      typedef _Pointer pointer;
      typedef typename _Tuple_equiv<pointer, _Dp>::type __tuple_type;
      typedef typename add_lvalue_reference<_Dp>::type deleter_ref;
      typedef typename _Const_deleter_ref<_Dp>::type const_deleter_ref;

      static pointer
      get(const __tuple_type& __t)
      { return cxx14::get<0>(__t); }

      static deleter_ref
      get_deleter(__tuple_type& __t)
      { return cxx14::get<1>(__t); }

      static const_deleter_ref
      get_deleter(const __tuple_type& __t)
      { return cxx14::get<1>(__t); }

      static pointer
      release(__tuple_type& __t)
      {
	pointer __p = cxx14::get<0>(__t);
	cxx14::get<0>(__t) = pointer();
	return __p;
      }

      // 析构：非空则调用删除器，随后置空。空值判定用 pointer()：pointer 可以
      // 是类类型（花式指针），C++98 侧 nullptr 替身（_Nullptr_obj）无法转换到
      // 类类型，只能与 pointer() 比较。
      static void
      destroy(__tuple_type& __t)
      {
	pointer& __ptr = cxx14::get<0>(__t);
	if (__ptr != pointer())
	  cxx14::get<1>(__t)(__ptr);
	__ptr = pointer();
      }

      // reset(pointer)：先取出并清空旧指针，再删除旧指针，最后写入新指针。
      // 删除器抛出（reset 无条件 CXX14_DETAIL_NOEXCEPT → terminate）时对象已置空：GCC/Clang
      // 立即 terminate；MSVC 在 terminate 前可能展开调用方栈，此时析构不再二次
      // 删除（避免删除器被调用两次）。删除正常时语义与 GCC 原文一致。
      static void
      reset(__tuple_type& __t, pointer __p)
      {
	pointer __old = cxx14::get<0>(__t);
	cxx14::get<0>(__t) = pointer();
	if (__old != pointer())
	  cxx14::get<1>(__t)(__old);
	cxx14::get<0>(__t) = __p;
      }

      static void
      swap_storage(__tuple_type& __a, __tuple_type& __b)
      {
	using std::swap;
	swap(__a, __b);
      }

      // 同类型移动构造：删除器已由调用方拷贝构造，这里只搬运指针并置空源。
      static void
      move_from(__tuple_type& __t, __tuple_type& __u)
      {
	cxx14::get<0>(__t) = cxx14::get<0>(__u);
	cxx14::get<0>(__u) = pointer();
      }

      // 异类型（转换）构造：接管 __src 的指针并置空源。
      template<typename _Other>
	static void
	adopt(__tuple_type& __t, _Other& __src)
	{
	  cxx14::get<0>(__t) = __src.get();
	  __src.release();
	}

      // 异类型（转换）赋值：reset(release(src)) + 删除器转换/赋值。
      template<typename _Other>
	static void
	adopt_from(__tuple_type& __t, _Other& __src)
	{
	  reset(__t, __src.release());
	  cxx14::get<1>(__t) = __src.get_deleter();
	}

      // 同类型移动赋值：reset(release(src)) + 删除器赋值。
      static void
      assign_from(__tuple_type& __t, __tuple_type& __u)
      {
	reset(__t, release(__u));
	cxx14::get<1>(__t) = cxx14::get<1>(__u);
      }

      static bool
      is_nonnull(const __tuple_type& __t)
      { return cxx14::get<0>(__t) == pointer() ? false : true; }
    };
  } // namespace smart_ptr
  } // namespace detail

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
	typedef typename detail::smart_ptr::_PointerOf<_Del, _Tp>::type type;
      };

      typedef typename detail::smart_ptr::_Tuple_equiv<typename _Pointer::type, _Dp>::type __tuple_type;
      __tuple_type                                      _M_t;
      // 主/数组特化共用的存储操作 helper（无数据成员）。
      typedef detail::smart_ptr::_Unique_ptr_ops<typename _Pointer::type, _Dp> _Ops;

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
      CXX14_DETAIL_CONSTEXPR unique_ptr() CXX14_DETAIL_NOEXCEPT
      : _M_t()
      { CXX14_UNIQUE_PTR_STATIC_ASSERT(!is_pointer<deleter_type>::value, uptr_no_fn_ptr,
		     "constructed with null function pointer deleter"); }

      /// Creates a unique_ptr that owns nothing from std::nullptr_t.
      // 1.1.6：C++11+ 下 std::nullptr_t 是独立类型，_Is_nullptr_t 仅对其为真；
      // C++98 无 nullptr，该构造不参与重载；0/NULL 仍由 unique_ptr(pointer)
      // 承接。声明形态对齐 GCC 6.4 / 标准 unique_ptr(nullptr_t)：非 explicit、
      // C++14 下 constexpr、noexcept。注意 copy-init `unique_ptr<T> p = nullptr;`
      // 仍受私有拷贝构造与 tag 移动载体限制（B-1 族）；可直接使用的是直接
      // 初始化 `unique_ptr<T> p(nullptr);`。
      template<typename _Up>
	CXX14_DETAIL_CONSTEXPR
	unique_ptr(_Up,
		   typename detail::smart_ptr::_Nullptr_ctor_enable<_Up>::type
		   = detail::smart_ptr::_Nullptr_ctor_tag())
	CXX14_DETAIL_NOEXCEPT
	: _M_t()
	{ CXX14_UNIQUE_PTR_STATIC_ASSERT(!is_pointer<deleter_type>::value, uptr_nullptr_ctor,
		     "constructed with null function pointer deleter"); }

      /** Takes ownership of a pointer.
       *
       * @param __p  A pointer to an object of @c element_type
       *
       * The deleter will be value-initialized.
       */
      explicit
      unique_ptr(pointer __p) CXX14_DETAIL_NOEXCEPT
      : _M_t()
      {
	cxx14::get<0>(_M_t) = __p;
	CXX14_UNIQUE_PTR_STATIC_ASSERT(!is_pointer<deleter_type>::value, uptr_no_fn_ptr2,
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
	  typename detail::smart_ptr::_Deleter_arg<_Dp>::type __d) CXX14_DETAIL_NOEXCEPT
      : _M_t(__p, __d) { }

      /** Takes ownership of a pointer.
       *
       * @param __p  A pointer to an object of @c element_type
       * @param __d  An rvalue reference to a deleter.
       *
       * The deleter will be initialized with @p std::move(__d)
       */
      unique_ptr(pointer __p,
	  const cxx14::tag<typename remove_reference<deleter_type>::type>& __d) CXX14_DETAIL_NOEXCEPT
      : _M_t(__p, __d.get())
      { CXX14_UNIQUE_PTR_STATIC_ASSERT(!is_reference<deleter_type>::value, uptr_rvalue_del,
		      "rvalue deleter bound to reference"); }

      /// Creates a unique_ptr that owns nothing.
      // C++98 侧空指针 marker 是 _Sp_nullptr_t*：unique_ptr(nullptr_t) 即 unique_ptr(空指针常量)，
      // 与 unique_ptr(pointer) 对 unique_ptr<Base>(new Derived) 会二义，故主模板
      // 不提供该构造函数；空指针构造走 unique_ptr(pointer)（0/NULL 是空指针常量）。

      // Move constructors.

      /// Move constructor.
      // 异常安全：GCC 原文是 noexcept 移动构造（release() 后直接构造 tuple），
      // C++98 没有 noexcept；这里改为“先用空指针 + 拷贝删除器构造存储，再搬运
      // 指针并置空源”。删除器拷贝抛出时源对象尚未被改动（不泄漏、源仍可用）。
      unique_ptr(const cxx14::tag<unique_ptr>& __u) CXX14_DETAIL_NOEXCEPT
      : _M_t(pointer(), __u.get().get_deleter())
      {
	_Ops::move_from(_M_t, __u.get()._M_t);
      }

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
		     >::value>::type* = 0) CXX14_DETAIL_NOEXCEPT
	: _M_t(pointer(), __u.get().get_deleter())
	{
	  // 同移动构造：删除器（转换/拷贝）先于取指针求值，抛出时源对象未动。
	  _Ops::adopt(_M_t, __u.get());
	}


      /// Destructor, invokes the deleter if the stored pointer is not null.
      ~unique_ptr() CXX14_DETAIL_NOEXCEPT
      {
	_Ops::destroy(_M_t);
      }

      // Assignment.

      /** @brief Move assignment operator.
       *
       * @param __u  The object to transfer ownership from.
       *
       * Invokes the deleter first if this object owns a pointer.
       */
      unique_ptr&
      operator=(const cxx14::tag<unique_ptr>& __u) CXX14_DETAIL_NOEXCEPT
      {
	_Ops::assign_from(_M_t, __u.get()._M_t);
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
	operator=(const cxx14::tag<unique_ptr<_Up, _Ep> >& __u) CXX14_DETAIL_NOEXCEPT
	{
	  _Ops::adopt_from(_M_t, __u.get());
	  return *this;
	}

      /// Reset the %unique_ptr to empty, invoking the deleter if necessary.
      unique_ptr&
      operator=(detail::smart_ptr::nullptr_t) CXX14_DETAIL_NOEXCEPT
      {
	reset();
	return *this;
      }

      // Observers.

      /// Dereference the stored pointer.
      // GCC 6.4 unique_ptr.h:285 未标 noexcept（宿主 libstdc++ 13 后加）；对自定义
      // pointer 的 operator* 可能抛出，标 CXX14_DETAIL_NOEXCEPT 属伪 noexcept，故不标。
      typename add_lvalue_reference<element_type>::type
      operator*() const
      {
	assert(get() != pointer());
	return *get();
      }

      /// Return the stored pointer.
      pointer
      operator->() const CXX14_DETAIL_NOEXCEPT
      {
	return get();
      }

      /// Return the stored pointer.
      pointer
      get() const CXX14_DETAIL_NOEXCEPT
      { return _Ops::get(_M_t); }

      /// Return a reference to the stored deleter.
      typename add_lvalue_reference<deleter_type>::type
      get_deleter() CXX14_DETAIL_NOEXCEPT
      { return _Ops::get_deleter(_M_t); }

      /// Return a reference to the stored deleter.
      typename detail::smart_ptr::_Const_deleter_ref<deleter_type>::type
      get_deleter() const CXX14_DETAIL_NOEXCEPT
      { return _Ops::get_deleter(_M_t); }

      /// Return @c true if the stored pointer is not null.
      // C++98 无 explicit 转换函数：改用安全布尔惯用法（成员函数指针）。
      // 判定表达式原样保留在类尾的 _M_bool() 里。
      typedef void (unique_ptr::*_UnspecifiedBoolType)() const;
      operator _UnspecifiedBoolType() const CXX14_DETAIL_NOEXCEPT
      { return _M_bool() ? &unique_ptr::_M_bool_dummy : 0; }

      // Modifiers.

      /// Release ownership of any stored pointer.
      pointer
      release() CXX14_DETAIL_NOEXCEPT
      { return _Ops::release(_M_t); }

      /** @brief Replace the stored pointer.
       *
       * @param __p  The new pointer to store.
       *
       * The deleter will be invoked if a pointer is already owned.
       */
      void
      reset(pointer __p = pointer()) CXX14_DETAIL_NOEXCEPT
      { _Ops::reset(_M_t, __p); }

      /// Exchange the pointer and deleter with another object.
      void
      swap(unique_ptr& __u) CXX14_DETAIL_NOEXCEPT
      { _Ops::swap_storage(_M_t, __u._M_t); }

    private:
      /// 安全布尔用：保留 GCC 原 operator bool 的判定表达式（逐字）。
      bool
      _M_bool() const
      { return _Ops::is_nonnull(_M_t); }

      void
      _M_bool_dummy() const { }

      // Disable copy from lvalue（GCC: = delete；C++98 写私有未定义声明）。
      unique_ptr(const unique_ptr&);
      unique_ptr& operator=(const unique_ptr&);
  };

  /// 20.7.1.3 unique_ptr for array objects with a runtime length
  // [unique.ptr.runtime]
  // LWG 缺陷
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
	typedef typename detail::smart_ptr::_PointerOf<_Del, _Tp>::type type;
      };

      typedef typename detail::smart_ptr::_Tuple_equiv<typename _Pointer::type, _Dp>::type __tuple_type;
      __tuple_type                                      _M_t;
      // 主/数组特化共用的存储操作 helper（无数据成员）。
      typedef detail::smart_ptr::_Unique_ptr_ops<typename _Pointer::type, _Dp> _Ops;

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
      CXX14_DETAIL_CONSTEXPR unique_ptr() CXX14_DETAIL_NOEXCEPT
      : _M_t()
      { CXX14_UNIQUE_PTR_STATIC_ASSERT(!is_pointer<deleter_type>::value, uptr_arr_no_fn_ptr,
		      "constructed with null function pointer deleter"); }

      /// Creates a unique_ptr that owns nothing from std::nullptr_t.
      // 1.1.6：与主模板同一垫片，仅 C++14 的 std::nullptr_t 参与重载；C++98
      // 下的 0/NULL 仍走下面 _Raw_enable/_Raw_enable_del 的模板构造，不引入
      // 新的可接受实参（避免 0u/false 等整型常量经指针形参误接）。
      template<typename _Up>
	CXX14_DETAIL_CONSTEXPR
	unique_ptr(_Up,
		   typename detail::smart_ptr::_Nullptr_ctor_enable<_Up>::type
		   = detail::smart_ptr::_Nullptr_ctor_tag())
	CXX14_DETAIL_NOEXCEPT
      : _M_t()
      { CXX14_UNIQUE_PTR_STATIC_ASSERT(!is_pointer<deleter_type>::value, uptr_arr_nullptr_ctor,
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

      // 2 参构造专用：在 _Raw_enable 基础上放行 nullptr_t（C++14 允许
      // unique_ptr<T[]>(nullptr, deleter)；对应 GCC 原文 is_same<_Up, nullptr_t>
      // 那一格，_S_to_pointer(nullptr) 经 nullptr_t -> pointer 隐式转换得空指针）。
      template<typename _Up,
               typename = typename enable_if<
                 __or_<__safe_conversion_raw<_Up>,
                       detail::smart_ptr::_Is_nullptr_t<_Up> >::value,
                 bool>::type>
        struct _Raw_enable_del
        { typedef void type; };

      /// 构造：以下三个构造函数用 _Raw_enable/_Raw_enable_del 做 SFINAE
      /// （2 参形态额外放行 nullptr_t，见 _Raw_enable_del）。
      template<typename _Up>
      explicit
      unique_ptr(_Up __p, typename _Raw_enable<_Up>::type* = 0) CXX14_DETAIL_NOEXCEPT
      : _M_t(_S_to_pointer(__p), deleter_type())
      { CXX14_UNIQUE_PTR_STATIC_ASSERT(!is_pointer<deleter_type>::value, uptr_arr_ptr_ctor,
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
                 typename detail::smart_ptr::_Deleter_arg<_Dp>::type __d,
		 typename _Raw_enable_del<_Up>::type* = 0) CXX14_DETAIL_NOEXCEPT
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
		 typename _Raw_enable_del<_Up>::type* = 0) CXX14_DETAIL_NOEXCEPT
      : _M_t(_S_to_pointer(__p), __d.get())
      { CXX14_UNIQUE_PTR_STATIC_ASSERT(!is_reference<deleter_type>::value, uptr_arr_rvalue2,
		      "rvalue deleter bound to reference"); }

      /// Move constructor.
      // 异常安全：GCC 原文是 noexcept 移动构造（release() 后直接构造 tuple），
      // C++98 没有 noexcept；这里改为“先用空指针 + 拷贝删除器构造存储，再搬运
      // 指针并置空源”。删除器拷贝抛出时源对象尚未被改动（不泄漏、源仍可用）。
      unique_ptr(const cxx14::tag<unique_ptr>& __u) CXX14_DETAIL_NOEXCEPT
      : _M_t(pointer(), __u.get().get_deleter())
      {
	_Ops::move_from(_M_t, __u.get()._M_t);
      }

      /// Creates a unique_ptr that owns nothing.
      // C++98 侧空指针 marker 是 _Sp_nullptr_t*，若保留 unique_ptr(void*) 构造，任意 T*
      // 都会经 void* 转换被误当成空指针（绕过数组裸指针构造的 SFINAE），故不提供；
      // 空指针构造统一走模板构造（0/NULL 由 _Is_null_pointer_const 放行）。

      template<typename _Up, typename _Ep>
	unique_ptr(const cxx14::tag<unique_ptr<_Up, _Ep> >& __u,
		   typename enable_if<
		     __safe_conversion_up<_Up, _Ep>::value>::type* = 0) CXX14_DETAIL_NOEXCEPT
	: _M_t(pointer(), __u.get().get_deleter())
	{
	  // 同主模板：删除器转换/拷贝抛出时源对象未被改动。
	  _Ops::adopt(_M_t, __u.get());
	}

      /// Destructor, invokes the deleter if the stored pointer is not null.
      // GCC 6.4 unique_ptr.h:498 的数组特化析构未显式 noexcept（隐式规范仍随成员，
      // 普通删除器下为 noexcept(true)）；主模板 230 行才显式 noexcept。
      ~unique_ptr()
      {
	_Ops::destroy(_M_t);
      }

      // Assignment.

      /** @brief Move assignment operator.
       *
       * @param __u  The object to transfer ownership from.
       *
       * Invokes the deleter first if this object owns a pointer.
       */
      unique_ptr&
      operator=(const cxx14::tag<unique_ptr>& __u) CXX14_DETAIL_NOEXCEPT
      {
	_Ops::assign_from(_M_t, __u.get()._M_t);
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
	operator=(const cxx14::tag<unique_ptr<_Up, _Ep> >& __u) CXX14_DETAIL_NOEXCEPT
	{
	  _Ops::adopt_from(_M_t, __u.get());
	  return *this;
	}

      /// Reset the %unique_ptr to empty, invoking the deleter if necessary.
      unique_ptr&
      operator=(detail::smart_ptr::nullptr_t) CXX14_DETAIL_NOEXCEPT
      {
	reset();
	return *this;
      }

      // Observers.

      /// Access an element of owned array.
      typename cxx14::add_lvalue_reference<element_type>::type
      operator[](size_t __i) const
      {
	assert(get() != pointer());
	return get()[__i];
      }

      /// Return the stored pointer.
      pointer
      get() const CXX14_DETAIL_NOEXCEPT
      { return _Ops::get(_M_t); }

      /// Return a reference to the stored deleter.
      typename add_lvalue_reference<deleter_type>::type
      get_deleter() CXX14_DETAIL_NOEXCEPT
      { return _Ops::get_deleter(_M_t); }

      /// Return a reference to the stored deleter.
      typename detail::smart_ptr::_Const_deleter_ref<deleter_type>::type
      get_deleter() const CXX14_DETAIL_NOEXCEPT
      { return _Ops::get_deleter(_M_t); }

      /// Return @c true if the stored pointer is not null.
      // C++98 无 explicit 转换函数：安全布尔惯用法（同主模板）。
      typedef void (unique_ptr::*_UnspecifiedBoolType)() const;
      operator _UnspecifiedBoolType() const CXX14_DETAIL_NOEXCEPT
      { return _M_bool() ? &unique_ptr::_M_bool_dummy : 0; }

      // Modifiers.

      /// Release ownership of any stored pointer.
      pointer
      release() CXX14_DETAIL_NOEXCEPT
      { return _Ops::release(_M_t); }

      /** @brief Replace the stored pointer.
       *
       * @param __p  The new pointer to store.
       *
       * The deleter will be invoked if a pointer is already owned.
       */
      // C++98 垫片：GCC 用函数模板默认模板实参做 _Require（C++11 特性），
      // 改由类模板默认实参承载；声明行与 GCC 原文逐字一致。
      // （默认实参直接落到 enable_if<...>::type 上，条件不成立时才是
      //   SFINAE 友好的；经由中间类模板的 ::type 会变成硬错误。）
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
      reset(_Up __p, typename _Reset_enable<_Up>::type* = 0) CXX14_DETAIL_NOEXCEPT
      { _Ops::reset(_M_t, pointer(__p)); }

      void reset(detail::smart_ptr::nullptr_t = 0) CXX14_DETAIL_NOEXCEPT
      {
        reset(pointer());
      }

      /// Exchange the pointer and deleter with another object.
      void
      swap(unique_ptr& __u) CXX14_DETAIL_NOEXCEPT
      { _Ops::swap_storage(_M_t, __u._M_t); }

    private:
      /// 安全布尔用：保留 GCC 原 operator bool 的判定表达式（逐字）。
      bool
      _M_bool() const
      { return _Ops::is_nonnull(_M_t); }

      void
      _M_bool_dummy() const { }

      // Disable copy from lvalue（GCC: = delete；C++98 写私有未定义声明）。
      unique_ptr(const unique_ptr&);
      unique_ptr& operator=(const unique_ptr&);
    };

  template<typename _Tp, typename _Dp>
    inline void
    swap(unique_ptr<_Tp, _Dp>& __x,
	 unique_ptr<_Tp, _Dp>& __y) CXX14_DETAIL_NOEXCEPT
    { __x.swap(__y); }

  template<typename _Tp, typename _Dp,
	   typename _Up, typename _Ep>
    inline bool
    operator==(const unique_ptr<_Tp, _Dp>& __x,
	       const unique_ptr<_Up, _Ep>& __y)
    { return detail::smart_ptr_compare::eq_ptr(__x.get(), __y.get()); }

  template<typename _Tp, typename _Dp>
    inline bool
    operator==(const unique_ptr<_Tp, _Dp>& __x, detail::smart_ptr::nullptr_t) CXX14_DETAIL_NOEXCEPT
    { return detail::smart_ptr_compare::eq_null_ptr(__x.get(), 0); }

  template<typename _Tp, typename _Dp>
    inline bool
    operator==(detail::smart_ptr::nullptr_t, const unique_ptr<_Tp, _Dp>& __x) CXX14_DETAIL_NOEXCEPT
    { return detail::smart_ptr_compare::eq_null_ptr(__x.get(), 0); }

  template<typename _Tp, typename _Dp,
	   typename _Up, typename _Ep>
    inline bool
    operator!=(const unique_ptr<_Tp, _Dp>& __x,
	       const unique_ptr<_Up, _Ep>& __y)
    { return detail::smart_ptr_compare::ne_ptr(__x.get(), __y.get()); }

  template<typename _Tp, typename _Dp>
    inline bool
    operator!=(const unique_ptr<_Tp, _Dp>& __x, detail::smart_ptr::nullptr_t) CXX14_DETAIL_NOEXCEPT
    { return detail::smart_ptr_compare::ne_null_ptr(__x.get(), 0); }

  template<typename _Tp, typename _Dp>
    inline bool
    operator!=(detail::smart_ptr::nullptr_t, const unique_ptr<_Tp, _Dp>& __x) CXX14_DETAIL_NOEXCEPT
    { return detail::smart_ptr_compare::ne_null_ptr(__x.get(), 0); }

  template<typename _Tp, typename _Dp,
	   typename _Up, typename _Ep>
    inline bool
    operator<(const unique_ptr<_Tp, _Dp>& __x,
	      const unique_ptr<_Up, _Ep>& __y)
    { return detail::smart_ptr_compare::lt_ptr(__x.get(), __y.get()); }

  template<typename _Tp, typename _Dp>
    inline bool
    operator<(const unique_ptr<_Tp, _Dp>& __x, detail::smart_ptr::nullptr_t)
    { return detail::smart_ptr_compare::lt_null_ptr(__x.get(), 0); }

  template<typename _Tp, typename _Dp>
    inline bool
    operator<(detail::smart_ptr::nullptr_t, const unique_ptr<_Tp, _Dp>& __x)
    { return detail::smart_ptr_compare::lt_null_ptr_rev(__x.get(), 0); }

  template<typename _Tp, typename _Dp,
	   typename _Up, typename _Ep>
    inline bool
    operator<=(const unique_ptr<_Tp, _Dp>& __x,
	       const unique_ptr<_Up, _Ep>& __y)
    { return detail::smart_ptr_compare::le_ptr(__x.get(), __y.get()); }

  template<typename _Tp, typename _Dp>
    inline bool
    operator<=(const unique_ptr<_Tp, _Dp>& __x, detail::smart_ptr::nullptr_t)
    { return detail::smart_ptr_compare::le_null_ptr(__x.get(), 0); }

  template<typename _Tp, typename _Dp>
    inline bool
    operator<=(detail::smart_ptr::nullptr_t, const unique_ptr<_Tp, _Dp>& __x)
    { return detail::smart_ptr_compare::le_null_ptr_rev(__x.get(), 0); }

  template<typename _Tp, typename _Dp,
	   typename _Up, typename _Ep>
    inline bool
    operator>(const unique_ptr<_Tp, _Dp>& __x,
	      const unique_ptr<_Up, _Ep>& __y)
    { return detail::smart_ptr_compare::gt_ptr(__x.get(), __y.get()); }

  template<typename _Tp, typename _Dp>
    inline bool
    operator>(const unique_ptr<_Tp, _Dp>& __x, detail::smart_ptr::nullptr_t)
    { return detail::smart_ptr_compare::gt_null_ptr(__x.get(), 0); }

  template<typename _Tp, typename _Dp>
    inline bool
    operator>(detail::smart_ptr::nullptr_t, const unique_ptr<_Tp, _Dp>& __x)
    { return detail::smart_ptr_compare::gt_null_ptr_rev(__x.get(), 0); }

  template<typename _Tp, typename _Dp,
	   typename _Up, typename _Ep>
    inline bool
    operator>=(const unique_ptr<_Tp, _Dp>& __x,
	       const unique_ptr<_Up, _Ep>& __y)
    { return detail::smart_ptr_compare::ge_ptr(__x.get(), __y.get()); }

  template<typename _Tp, typename _Dp>
    inline bool
    operator>=(const unique_ptr<_Tp, _Dp>& __x, detail::smart_ptr::nullptr_t)
    { return detail::smart_ptr_compare::ge_null_ptr(__x.get(), 0); }

  template<typename _Tp, typename _Dp>
    inline bool
    operator>=(detail::smart_ptr::nullptr_t, const unique_ptr<_Tp, _Dp>& __x)
    { return detail::smart_ptr_compare::ge_null_ptr_rev(__x.get(), 0); }

  /// std::hash specialization for unique_ptr.
  // 特化留在本头（公共头自足，单头编译通过）；其依赖的 cxx14::hash 主模板经本模块
  // 私有顶层 detail adapter 引入。
  template<typename _Tp, typename _Dp>
    struct hash<unique_ptr<_Tp, _Dp> >
      // 注：GCC 原版本行在此处继承 __hash_base<size_t, unique_ptr<...>>；
      // 本库 hash 特化不依赖该基类成员 typedef，故不继承。
    {
      size_t
      operator()(const unique_ptr<_Tp, _Dp>& __u) const CXX14_DETAIL_NOEXCEPT
      {
	typedef unique_ptr<_Tp, _Dp> _UP;
	return cxx14::hash<typename _UP::pointer>()(__u.get());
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
      __obj __p(
	cxx14::variadic::construct<_Tp, cxx14::null_type>::apply());
      return cxx14::rvalue<__obj>(__p);
    }

  /// make_unique for single objects（1~8 元，固定元数展开）
  template<typename _Tp, typename _A1>
    inline cxx14::rvalue<typename _MakeUniq<_Tp>::__single_object>
    make_unique(const _A1& __a1)
    {
      typedef typename _MakeUniq<_Tp>::__single_object __obj;
      typedef cxx14::detail::smart_ptr::_Unwrap_ref<_A1> _Unwrap1;
      typedef typename _Unwrap1::type _U1;
      typedef CXX14_TYPELIST_1(_U1) __args;
      __obj __p(
	variadic::construct<_Tp, __args>::apply(_Unwrap1::apply(__a1)));
      return cxx14::rvalue<__obj>(__p);
    }

  template<typename _Tp, typename _A1, typename _A2>
    inline cxx14::rvalue<typename _MakeUniq<_Tp>::__single_object>
    make_unique(const _A1& __a1, const _A2& __a2)
    {
      typedef typename _MakeUniq<_Tp>::__single_object __obj;
      typedef cxx14::detail::smart_ptr::_Unwrap_ref<_A1> _Unwrap1;
      typedef cxx14::detail::smart_ptr::_Unwrap_ref<_A2> _Unwrap2;
      typedef typename _Unwrap1::type _U1;
      typedef typename _Unwrap2::type _U2;
      typedef CXX14_TYPELIST_2(_U1, _U2) __args;
      __obj __p(
	variadic::construct<_Tp, __args>::apply(_Unwrap1::apply(__a1), _Unwrap2::apply(__a2)));
      return cxx14::rvalue<__obj>(__p);
    }

  template<typename _Tp, typename _A1, typename _A2, typename _A3>
    inline cxx14::rvalue<typename _MakeUniq<_Tp>::__single_object>
    make_unique(const _A1& __a1, const _A2& __a2, const _A3& __a3)
    {
      typedef typename _MakeUniq<_Tp>::__single_object __obj;
      typedef cxx14::detail::smart_ptr::_Unwrap_ref<_A1> _Unwrap1;
      typedef cxx14::detail::smart_ptr::_Unwrap_ref<_A2> _Unwrap2;
      typedef cxx14::detail::smart_ptr::_Unwrap_ref<_A3> _Unwrap3;
      typedef typename _Unwrap1::type _U1;
      typedef typename _Unwrap2::type _U2;
      typedef typename _Unwrap3::type _U3;
      typedef CXX14_TYPELIST_3(_U1, _U2, _U3) __args;
      __obj __p(
	variadic::construct<_Tp, __args>::apply(_Unwrap1::apply(__a1), _Unwrap2::apply(__a2), _Unwrap3::apply(__a3)));
      return cxx14::rvalue<__obj>(__p);
    }

  template<typename _Tp, typename _A1, typename _A2, typename _A3,
	   typename _A4>
    inline cxx14::rvalue<typename _MakeUniq<_Tp>::__single_object>
    make_unique(const _A1& __a1, const _A2& __a2, const _A3& __a3,
		const _A4& __a4)
    {
      typedef typename _MakeUniq<_Tp>::__single_object __obj;
      typedef cxx14::detail::smart_ptr::_Unwrap_ref<_A1> _Unwrap1;
      typedef cxx14::detail::smart_ptr::_Unwrap_ref<_A2> _Unwrap2;
      typedef cxx14::detail::smart_ptr::_Unwrap_ref<_A3> _Unwrap3;
      typedef cxx14::detail::smart_ptr::_Unwrap_ref<_A4> _Unwrap4;
      typedef typename _Unwrap1::type _U1;
      typedef typename _Unwrap2::type _U2;
      typedef typename _Unwrap3::type _U3;
      typedef typename _Unwrap4::type _U4;
      typedef CXX14_TYPELIST_4(_U1, _U2, _U3, _U4) __args;
      __obj __p(
	variadic::construct<_Tp, __args>::apply(_Unwrap1::apply(__a1), _Unwrap2::apply(__a2), _Unwrap3::apply(__a3), _Unwrap4::apply(__a4)));
      return cxx14::rvalue<__obj>(__p);
    }

  template<typename _Tp, typename _A1, typename _A2, typename _A3,
	   typename _A4, typename _A5>
    inline cxx14::rvalue<typename _MakeUniq<_Tp>::__single_object>
    make_unique(const _A1& __a1, const _A2& __a2, const _A3& __a3,
		const _A4& __a4, const _A5& __a5)
    {
      typedef typename _MakeUniq<_Tp>::__single_object __obj;
      typedef cxx14::detail::smart_ptr::_Unwrap_ref<_A1> _Unwrap1;
      typedef cxx14::detail::smart_ptr::_Unwrap_ref<_A2> _Unwrap2;
      typedef cxx14::detail::smart_ptr::_Unwrap_ref<_A3> _Unwrap3;
      typedef cxx14::detail::smart_ptr::_Unwrap_ref<_A4> _Unwrap4;
      typedef cxx14::detail::smart_ptr::_Unwrap_ref<_A5> _Unwrap5;
      typedef typename _Unwrap1::type _U1;
      typedef typename _Unwrap2::type _U2;
      typedef typename _Unwrap3::type _U3;
      typedef typename _Unwrap4::type _U4;
      typedef typename _Unwrap5::type _U5;
      typedef CXX14_TYPELIST_5(_U1, _U2, _U3, _U4, _U5) __args;
      __obj __p(
	variadic::construct<_Tp, __args>::apply(_Unwrap1::apply(__a1), _Unwrap2::apply(__a2), _Unwrap3::apply(__a3), _Unwrap4::apply(__a4), _Unwrap5::apply(__a5)));
      return cxx14::rvalue<__obj>(__p);
    }

  template<typename _Tp, typename _A1, typename _A2, typename _A3,
	   typename _A4, typename _A5, typename _A6>
    inline cxx14::rvalue<typename _MakeUniq<_Tp>::__single_object>
    make_unique(const _A1& __a1, const _A2& __a2, const _A3& __a3,
		const _A4& __a4, const _A5& __a5, const _A6& __a6)
    {
      typedef typename _MakeUniq<_Tp>::__single_object __obj;
      typedef cxx14::detail::smart_ptr::_Unwrap_ref<_A1> _Unwrap1;
      typedef cxx14::detail::smart_ptr::_Unwrap_ref<_A2> _Unwrap2;
      typedef cxx14::detail::smart_ptr::_Unwrap_ref<_A3> _Unwrap3;
      typedef cxx14::detail::smart_ptr::_Unwrap_ref<_A4> _Unwrap4;
      typedef cxx14::detail::smart_ptr::_Unwrap_ref<_A5> _Unwrap5;
      typedef cxx14::detail::smart_ptr::_Unwrap_ref<_A6> _Unwrap6;
      typedef typename _Unwrap1::type _U1;
      typedef typename _Unwrap2::type _U2;
      typedef typename _Unwrap3::type _U3;
      typedef typename _Unwrap4::type _U4;
      typedef typename _Unwrap5::type _U5;
      typedef typename _Unwrap6::type _U6;
      typedef typename concat<CXX14_TYPELIST_5(_U1, _U2, _U3, _U4, _U5),
			      CXX14_TYPELIST_1(_U6) >::type __args;
      __obj __p(
	variadic::construct<_Tp, __args>::apply(_Unwrap1::apply(__a1), _Unwrap2::apply(__a2), _Unwrap3::apply(__a3), _Unwrap4::apply(__a4), _Unwrap5::apply(__a5), _Unwrap6::apply(__a6)));
      return cxx14::rvalue<__obj>(__p);
    }

  template<typename _Tp, typename _A1, typename _A2, typename _A3,
	   typename _A4, typename _A5, typename _A6, typename _A7>
    inline cxx14::rvalue<typename _MakeUniq<_Tp>::__single_object>
    make_unique(const _A1& __a1, const _A2& __a2, const _A3& __a3,
		const _A4& __a4, const _A5& __a5, const _A6& __a6,
		const _A7& __a7)
    {
      typedef typename _MakeUniq<_Tp>::__single_object __obj;
      typedef cxx14::detail::smart_ptr::_Unwrap_ref<_A1> _Unwrap1;
      typedef cxx14::detail::smart_ptr::_Unwrap_ref<_A2> _Unwrap2;
      typedef cxx14::detail::smart_ptr::_Unwrap_ref<_A3> _Unwrap3;
      typedef cxx14::detail::smart_ptr::_Unwrap_ref<_A4> _Unwrap4;
      typedef cxx14::detail::smart_ptr::_Unwrap_ref<_A5> _Unwrap5;
      typedef cxx14::detail::smart_ptr::_Unwrap_ref<_A6> _Unwrap6;
      typedef cxx14::detail::smart_ptr::_Unwrap_ref<_A7> _Unwrap7;
      typedef typename _Unwrap1::type _U1;
      typedef typename _Unwrap2::type _U2;
      typedef typename _Unwrap3::type _U3;
      typedef typename _Unwrap4::type _U4;
      typedef typename _Unwrap5::type _U5;
      typedef typename _Unwrap6::type _U6;
      typedef typename _Unwrap7::type _U7;
      typedef typename concat<CXX14_TYPELIST_5(_U1, _U2, _U3, _U4, _U5),
			      CXX14_TYPELIST_2(_U6, _U7) >::type __args;
      __obj __p(
	variadic::construct<_Tp, __args>::apply(_Unwrap1::apply(__a1), _Unwrap2::apply(__a2), _Unwrap3::apply(__a3), _Unwrap4::apply(__a4), _Unwrap5::apply(__a5), _Unwrap6::apply(__a6), _Unwrap7::apply(__a7)));
      return cxx14::rvalue<__obj>(__p);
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
      typedef cxx14::detail::smart_ptr::_Unwrap_ref<_A1> _Unwrap1;
      typedef cxx14::detail::smart_ptr::_Unwrap_ref<_A2> _Unwrap2;
      typedef cxx14::detail::smart_ptr::_Unwrap_ref<_A3> _Unwrap3;
      typedef cxx14::detail::smart_ptr::_Unwrap_ref<_A4> _Unwrap4;
      typedef cxx14::detail::smart_ptr::_Unwrap_ref<_A5> _Unwrap5;
      typedef cxx14::detail::smart_ptr::_Unwrap_ref<_A6> _Unwrap6;
      typedef cxx14::detail::smart_ptr::_Unwrap_ref<_A7> _Unwrap7;
      typedef cxx14::detail::smart_ptr::_Unwrap_ref<_A8> _Unwrap8;
      typedef typename _Unwrap1::type _U1;
      typedef typename _Unwrap2::type _U2;
      typedef typename _Unwrap3::type _U3;
      typedef typename _Unwrap4::type _U4;
      typedef typename _Unwrap5::type _U5;
      typedef typename _Unwrap6::type _U6;
      typedef typename _Unwrap7::type _U7;
      typedef typename _Unwrap8::type _U8;
      typedef typename concat<CXX14_TYPELIST_5(_U1, _U2, _U3, _U4, _U5),
			      CXX14_TYPELIST_3(_U6, _U7, _U8) >::type __args;
      __obj __p(
	variadic::construct<_Tp, __args>::apply(_Unwrap1::apply(__a1), _Unwrap2::apply(__a2), _Unwrap3::apply(__a3), _Unwrap4::apply(__a4), _Unwrap5::apply(__a5), _Unwrap6::apply(__a6), _Unwrap7::apply(__a7), _Unwrap8::apply(__a8)));
      return cxx14::rvalue<__obj>(__p);
    }

  /// make_unique for arrays of unknown bound
  template<typename _Tp>
    inline cxx14::rvalue<typename _MakeUniq<_Tp>::__array>
    make_unique(size_t __num)
    {
      typedef typename _MakeUniq<_Tp>::__array __obj;
      typedef typename remove_extent<_Tp>::type __elem;
      __obj __p(new __elem[__num]());
      return cxx14::rvalue<__obj>(__p);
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

  /// make_unique 在 cxx14::memory 下的同名转发（<memory> 语义）。
  namespace memory
  {
  using ::cxx14::make_unique;
  } // namespace memory


  // @} group pointer_abstractions


} // namespace


#endif /* CXX14_UNIQUE_PTR_H */

#undef CXX14_UNIQUE_PTR_STATIC_ASSERT
