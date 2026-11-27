// -*- C++ -*-
// GCC 4.4.7（CentOS 6 el6）testsuite 兼容 shim：<ext/alloc_traits.h>
//
// 背景
//   GCC 6.4 testsuite 的 util/testsuite_allocator.h 第 32 行
//       #include <ext/alloc_traits.h>
//   并使用 __gnu_cxx::__alloc_traits<Alloc>（tracker_allocator / uneq_allocator
//   的 C++98 分支）。该头与 __gnu_cxx::__alloc_traits 是 GCC 4.5 才引入的；
//   GCC 4.4.7 没有，导致 testsuite_allocator.cc 与引用它的
//   shared_ptr/cons/alloc、shared_ptr/modifiers/reset_alloc 编不过。
//
// 本 shim 的职责（仅测试设施兼容，不改 GCC 测试源码原文，不改库语义）
//   * 新编译器（GCC >= 4.5 / clang + 新 libstdc++）：#include_next 真实头；
//   * GCC 4.4：提供与 GCC 6.4 该头 C++98 分支接口一致的
//     __gnu_cxx::__alloc_traits 实现，并补齐 testsuite_allocator.h 用到的
//     _GLIBCXX_USE_NOEXCEPT（GCC 4.6+ 才有的宏）的 C++98 等价定义。
//
// 用法：由 src/tools/replay_adapted_tests.py 把 testsuite/compat 加入 -I。
//
#ifndef _CXX14_GCC44_COMPAT_EXT_ALLOC_TRAITS_H
#define _CXX14_GCC44_COMPAT_EXT_ALLOC_TRAITS_H 1

#pragma GCC system_header

// clang 的 __GNUC__ 固定为 4.2，不能作为 libstdc++ 版本判据；本矩阵中 clang
// 均搭配新 libstdc++（有真实头），故 clang 直接 include_next。
// GCC 4.5 起有 <ext/alloc_traits.h>；GCC 4.4 走下面的 C++98 兼容实现。
#if defined(__clang__) \
    || (defined(__GNUC__) \
        && (__GNUC__ > 4 || (__GNUC__ == 4 && __GNUC_MINOR__ >= 5)))
# include_next <ext/alloc_traits.h>
#else

// GCC 4.4 的 <bits/allocator.h> 提供 std::__alloc_swap（本实现的 _S_on_swap 用）。
#include <bits/allocator.h>

// testsuite_allocator.h 的 C++98 分支在函数声明/定义上使用
// _GLIBCXX_USE_NOEXCEPT；GCC 4.4 的 <bits/c++config.h> 没有这个宏。
// C++98 下等价写法是 throw()（不抛异常规格），语义一致。
#ifndef _GLIBCXX_USE_NOEXCEPT
# define _GLIBCXX_USE_NOEXCEPT throw()
#endif

namespace __gnu_cxx
{
  // 与 GCC 6.4 <ext/alloc_traits.h> 的 C++98 分支逐项对齐（见该文件
  // #else 分支）：allocator_type / pointer / const_pointer / value_type /
  // reference / const_reference / size_type / difference_type /
  // allocate / deallocate / construct / destroy / max_size /
  // _S_select_on_copy / _S_on_swap / rebind。
  template<typename _Alloc>
    struct __alloc_traits
    {
      typedef _Alloc                                  allocator_type;
      typedef typename _Alloc::pointer                pointer;
      typedef typename _Alloc::const_pointer          const_pointer;
      typedef typename _Alloc::value_type             value_type;
      typedef typename _Alloc::reference              reference;
      typedef typename _Alloc::const_reference        const_reference;
      typedef typename _Alloc::size_type              size_type;
      typedef typename _Alloc::difference_type        difference_type;

      static pointer
      allocate(_Alloc& __a, size_type __n)
      { return __a.allocate(__n); }

      static void
      deallocate(_Alloc& __a, pointer __p, size_type __n)
      { __a.deallocate(__p, __n); }

      template<typename _Tp>
        static void
        construct(_Alloc& __a, pointer __p, const _Tp& __arg)
        { __a.construct(__p, __arg); }

      static void
      destroy(_Alloc& __a, pointer __p)
      { __a.destroy(__p); }

      static size_type
      max_size(const _Alloc& __a)
      { return __a.max_size(); }

      static const _Alloc&
      _S_select_on_copy(const _Alloc& __a)
      { return __a; }

      static void
      _S_on_swap(_Alloc& __a, _Alloc& __b)
      {
        // _GLIBCXX_RESOLVE_LIB_DEFECTS
        // 431. Swapping containers with unequal allocators.
        std::__alloc_swap<_Alloc>::_S_do_it(__a, __b);
      }

      template<typename _Tp>
        struct rebind
        { typedef typename _Alloc::template rebind<_Tp>::other other; };
    };
} // namespace __gnu_cxx

#endif // GCC 4.4 兼容分支
#endif // _CXX14_GCC44_COMPAT_EXT_ALLOC_TRAITS_H
