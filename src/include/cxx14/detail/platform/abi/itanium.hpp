// -*- C++ -*-
// ===========================================================================
// cxx14/detail/platform/abi/itanium.hpp —— Itanium C++ ABI（异常）后端
//
// 平台层差异优化方案 P4b：本文件是 Itanium EH 的 ABI 收拢点，内容自
// <cxx14/detail/exception/abi.hpp> **逐段迁移**（P4b 前该头是 detail 层的
// 自包含 ABI 声明；迁移只换位置/选择边界，布局/原型/符号声明逐字保留）：
//
//   * _Unwind_* 最小布局（libgcc unwinder 头 / Itanium C++ ABI §2.2.1）；
//   * __cxa_exception / __cxa_refcounted_exception / __cxa_eh_globals 布局
//     （libsupc++/unwind-cxx.h，GCC 6.4 C++14 分支；含 libc++abi 变体）；
//   * __cxa_allocate_exception/__cxa_free_exception/__cxa_throw/
//     __cxa_get_globals 等 C linkage 运行库原型（自声明，不 include ABI 头）；
//   * primary exception class（"GNUCC++\0"/"CLNGC++\0"）与引用计数/类型查询
//     辅助；
//   * 宿主 libstdc++ 的 C++11 exception_ptr ABI 入口声明（CXXABI_1.3.3 起；
//     符号前缀/调用约定差异见 abi/symbols.hpp）；
//   * exception_ptr ABI 操作原语（select/exception_ops.hpp 的接口实现）。
//
// 选择边界（P6b 起旧 detail/exception/abi.hpp 转发已删除）：本后端由
// <cxx14/detail/platform/abi/eh.hpp> 在
// CXX14_HAS_ITANIUM_EH==1 时 include；旧 include 路径
// <cxx14/detail/exception/abi.hpp> 是兼容转发。兼容宏 CXX14_HAS_ITANIUM_EH
// 的探测在 abi/select.hpp（语义与迁移前逐字一致，仍支持 -D 覆盖）。
//
// 公开 exception_ptr 类本体仍在 <cxx14/error/exception.hpp>：本头通过
// cxx14::__cxxabiv1 / cxx14::detail::exception 兼容别名继续为它提供原语，
// 因此**公开类布局/ABI 不变**（P4b 前后一致；P6b 再把类体切到
// exception_ptr_ops 分发）。
//
// 版权与许可 —— 本文件内容改造自 GCC 6.4 libstdc++ 的 ABI 相关声明（third_party
// 只读参考），属 GNU ISO C++ Library 的衍生作品，版权与许可随原文件：
//
// // Copyright (C) 2008-2016 Free Software Foundation, Inc.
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
// the GCC Runtime Library Exception along with this program; see the
// files COPYING3 and COPYING.RUNTIME respectively.  If not, see
// <http://www.gnu.org/licenses/>.
//
// 该头是 detail 内部实现，不承诺兼容；只允许库头包含（check_layout L5）。
// ===========================================================================

#ifndef _CXX14_DETAIL_PLATFORM_ABI_ITANIUM_HPP
#define _CXX14_DETAIL_PLATFORM_ABI_ITANIUM_HPP 1

// 与 GCC 6.4 原文一致：库头声明为 system header，抑制编译器在 ABI 布局
// 声明（位宽 typedef、__extension__ long long）上的诊断噪音。
#if defined(__GNUC__)
# pragma GCC system_header
#endif

#include <cxx14/detail/platform/abi/select.hpp>
#include <cxx14/detail/platform/abi/symbols.hpp>

#if CXX14_HAS_ITANIUM_EH

#include <cstddef>
#include <cstdlib>
#include <exception>
#include <typeinfo>

#include <cxx14/detail/platform/compiler/atomicity.hpp>

// ---------------------------------------------------------------------------
// 异常运行库 ABI 变体（深度扫描：支持 libc++/libc++abi）
//
// Itanium C++ ABI 只规定了异常**语义**，运行库可以有两种实现布局：
//   * GNU C++ 运行库（libsupc++/libstdc++）：__cxa_exception 无前置字段，
//     exception_ptr 的引用计数放在单独的 __cxa_refcounted_exception 头里；
//   * LLVM C++ 运行库（libc++abi，libc++ 使用）：__cxa_exception **前面**多了
//     reserve + referenceCount 两个字段（LP64），引用计数内嵌，并通过
//     __cxa_increment/decrement_exception_refcount / __cxa_rethrow_primary_exception
//     提供异常对象引用计数原语。
// 两者对象-头部指针运算都要求本头的 __cxa_exception **尺寸/布局与对应运行库
// 完全一致**，否则 exception_ptr 会读写错位（libc++ 实测段错误）。故按
// _LIBCPP_VERSION（libc++ 的 <__config> 定义）分支。
// ---------------------------------------------------------------------------
#ifndef CXX14_ABI_LIBCXXABI
# if defined(_LIBCPP_VERSION) || defined(__LLVM_LIBCPP_VERSION__)
#  define CXX14_ABI_LIBCXXABI 1
# else
#  define CXX14_ABI_LIBCXXABI 0
# endif
#endif

// ---------------------------------------------------------------------------
// GNU 运行库：exception_ptr 委托宿主运行库（CXX14_ABI_GNU_HOST_EP，默认 1）
//
// C++98 没有 exception_ptr API，若自行复刻 libsupc++ 内部布局
// （__cxa_exception / __cxa_refcounted_exception），就把「宿主运行库内部异常
// 布局 = 目标版本 GCC 6.4」写死成隐式契约：GCC 4.x 老运行库（如 el6 的
// libstdc++.so.6.0.13）布局不同，引用计数会落错位置 → 跨线程重抛 UAF。
//
// 托管模式改为绑定宿主 libstdc++ **导出的 C++11 稳定 ABI 入口**
// （CXXABI_1.3.3 起）：
//   _ZSt17current_exceptionv                                      std::current_exception
//   _ZSt17rethrow_exceptionNSt15__exception_ptr13exception_ptrE   std::rethrow_exception
//   _ZNSt15__exception_ptr13exception_ptrC1ERKS0_                 exception_ptr 拷贝构造
//   _ZNSt15__exception_ptr13exception_ptrD1Ev                     exception_ptr 析构
//   _ZNKSt15__exception_ptr13exception_ptr20__cxa_exception_typeEv
// 这些是运行库为**用户代码**链接而导出、带 CXXABI 版本节点的入口（不是内部
// 实现细节），GCC 4.6+ / 现代 libstdc++ / MinGW libstdc++ 均提供；由运行库
// 自己按它的内部布局完成引用计数与 dependent exception 处理，本库不再碰布局。
//
// 布局前提：libstdc++ 的 exception_ptr 自 4.4.7 到 15 都是“单个 void* 成员、
// 无虚函数”，本库 exception_ptr 同样单指针，故按 void* 传址调用等价。
//
// 设 CXX14_ABI_GNU_HOST_EP=0 可回退旧的“按 GCC 6.4 布局自管引用计数”实现
// （仅研究/对照用；旧运行库上不安全）。libc++abi 分支不受影响。
// ---------------------------------------------------------------------------
#ifndef CXX14_ABI_GNU_HOST_EP
# if CXX14_ABI_LIBCXXABI
#  define CXX14_ABI_GNU_HOST_EP 0
# else
#  define CXX14_ABI_GNU_HOST_EP 1
# endif
#endif

// ===========================================================================
// 一、运行库原型（Itanium C++ ABI，C linkage 全局符号）
//
// 与 libstdc++ 的 C++ ABI 头/cxxabi 初始化头声明**同名同型**：
//   * 若本 TU 之前已包含该 ABI 头，本节是同一声明的重声明（合法）；
//   * 若本 TU 之后包含该 ABI 头，其声明与本节的类型一致（合法共存）；
//   * __cxa_eh_globals 只做前置声明：真正的布局见本头的 cxx14 内部同名
//     struct（该 ABI 头亦只前置声明该类型，二者不冲突）。
// ===========================================================================
namespace __cxxabiv1
{

// GCC 6.4 C++ ABI 头的 EH globals 前置声明（ABI 名字，全局命名空间）。
struct __cxa_eh_globals;

extern "C"
{
  void *
  __cxa_allocate_exception(::std::size_t) throw();

  void
  __cxa_free_exception(void *) throw();

  void
  __cxa_throw(void *, ::std::type_info *, void (*) (void *))
    __attribute__ ((__noreturn__));

  __cxa_eh_globals *
  __cxa_get_globals() throw() __attribute__ ((__const__));

#if CXX14_ABI_LIBCXXABI
  // libc++abi 的异常对象引用计数原语（Apple 扩展，libc++abi 导出）：
  // 由运行库维护 __cxa_exception::referenceCount，并在归零时析构/释放对象。
  void __cxa_increment_exception_refcount(void *) throw();
  void __cxa_decrement_exception_refcount(void *) throw();
  // 按 Itanium ABI 语义重抛 primary 异常对象（引用计数 +1、构造 dependent
  // 异常、清理由运行库负责）。
  void __cxa_rethrow_primary_exception(void *);
#endif
}

} // namespace __cxxabiv1

namespace cxx14
{
namespace detail
{
namespace exception
{

// ===========================================================================
// 二、_Unwind_* 最小布局（libgcc unwinder 头，Itanium C++ ABI §2.2.1）
//
// 位宽与 libgcc 的 mode 属性等价：
//   _Unwind_Word/_Unwind_Ptr = 机器字（LP64/LLP64 均 8 字节；32 位目标 4 字节）
//   _Unwind_Exception_Class  = 固定 8 字节（__mode__(__DI__)）
// 用 __SIZEOF_POINTER__ 选择与 __mode__(__unwind_word__/__pointer__) 等价的
// 整型；long long 用 __extension__ 抑制 C++98 -pedantic 告警。
// ===========================================================================
#if defined(__SIZEOF_POINTER__) && (__SIZEOF_POINTER__ == 8)
__extension__ typedef unsigned long long _Unwind_Word;
__extension__ typedef unsigned long long _Unwind_Ptr;
#else
typedef unsigned int _Unwind_Word;
typedef unsigned int _Unwind_Ptr;
#endif
__extension__ typedef unsigned long long _Unwind_Exception_Class;

/* The unwind interface uses reason codes in several contexts to
   identify the reasons for failures or other actions.  */
typedef enum
{
  _URC_NO_REASON = 0,
  _URC_FOREIGN_EXCEPTION_CAUGHT = 1,
  _URC_FATAL_PHASE2_ERROR = 2,
  _URC_FATAL_PHASE1_ERROR = 3,
  _URC_NORMAL_STOP = 4,
  _URC_END_OF_STACK = 5,
  _URC_HANDLER_FOUND = 6,
  _URC_INSTALL_CONTEXT = 7,
  _URC_CONTINUE_UNWIND = 8
} _Unwind_Reason_Code;

/* The unwind interface uses a pointer to an exception header object
   as its representation of an exception being thrown.  */
struct _Unwind_Exception;

typedef void (*_Unwind_Exception_Cleanup_Fn) (_Unwind_Reason_Code,
					      struct _Unwind_Exception *);

struct _Unwind_Exception
{
  _Unwind_Exception_Class exception_class;
  _Unwind_Exception_Cleanup_Fn exception_cleanup;

  /* Windows（MinGW-w64）的 SEH 异常模型是 Itanium unwinder 头里的**分支布局**：
     真实 libgcc unwinder 头在 `__SEH__ && !__USING_SJLJ_EXCEPTIONS__` 时用
     `_Unwind_Word private_[6]`（48 字节），其余用 private_1/private_2（16 字节）。
     若这里按 16 字节自声明，`__cxa_exception` 尾部偏移会与运行库不一致，
     exception_ptr 的 header 指针运算会错位（Windows 实测 error_system_error_test
     段错误）——故必须按运行库同款条件分支。 */
#if !defined (__USING_SJLJ_EXCEPTIONS__) && defined (__SEH__)
  _Unwind_Word private_[6];
#else
  _Unwind_Word private_1;
  _Unwind_Word private_2;
#endif

  /* @@@ The IA-64 ABI says that this structure must be double-word aligned.
     Taking that literally does not make much sense generically.  Instead we
     provide the maximum alignment required by any type for the machine.  */
} __attribute__ ((__aligned__));

// ===========================================================================
// 三、__cxa_* 布局（libsupc++/unwind-cxx.h，GCC 6.4 C++14 分支；仅取
// exception_ptr 需要的字段）。布局必须与运行库一致，故整体拷贝并标注来源。
// ===========================================================================
struct __cxa_exception
{
#if CXX14_ABI_LIBCXXABI
  // libc++abi（LLVM 21 libcxxabi/src/cxa_exception.h）：
  //   LP64/LLP64 上 __cxa_exception 以 reserve + referenceCount 前置（为了
  //   __attribute__((aligned)) 与 exception_ptr 引用计数的二进制兼容）。
# if defined(__LP64__) || defined(_WIN64) || defined(_LIBCXXABI_ARM_EHABI)
  void *reserve;
  ::std::size_t referenceCount;
# endif
#endif
  // Manage the exception object itself.
  ::std::type_info *exceptionType;
  void (*exceptionDestructor)(void *);

  // The C++ standard has entertaining rules wrt calling set_terminate
  // and set_unexpected in the middle of the exception cleanup process.
  //
  // 合规说明（D 类）：C++11 起废弃、C++17 移除的 `std::unexpected_handler`
  // 不作为本库接口提供/转发；此处字段只是 __cxa_exception 的 ABI 布局镜像，
  // 用与 libsupc++/unwind-cxx.h 中 `unexpected_handler` 完全等价的函数指针
  // 类型（`void (*)()`）直接书写，布局/对齐不变。
  void (*unexpectedHandler)();
  ::std::terminate_handler terminateHandler;

  // The caught exception stack threads through here.
  __cxa_exception *nextException;

  // How many nested handlers have caught this exception.  A negated
  // value is a signal that this object has been rethrown.
  int handlerCount;

#ifdef __ARM_EABI_UNWINDER__
  // Stack of exceptions in cleanups.
  __cxa_exception* nextPropagatingException;

  // The nuber of active cleanup handlers for this exception.
  int propagationCount;
#else
  // Cache parsed handler data from the personality routine Phase 1
  // for Phase 2 and __cxa_call_unexpected.
  int handlerSwitchValue;
  const unsigned char *actionRecord;
  const unsigned char *languageSpecificData;
  _Unwind_Ptr catchTemp;
  void *adjustedPtr;
#endif

#if CXX14_ABI_LIBCXXABI
  // 32 位（非 LP64/WIN64/ARM EHABI）时 libc++abi 把 referenceCount 放在
  // unwindHeader 前（编译器原本的对齐填充位置）。
# if !defined(__LP64__) && !defined(_WIN64) && !defined(_LIBCXXABI_ARM_EHABI)
  ::std::size_t referenceCount;
# endif
#endif

  // The generic exception header.  Must be last.
  _Unwind_Exception unwindHeader;
};

#if !CXX14_ABI_LIBCXXABI
struct __cxa_refcounted_exception
{
  // Manage this header.
  _Atomic_word referenceCount;
  // __cxa_exception must be last, and no padding can be after it.
  __cxa_exception exc;
};
#endif // !CXX14_ABI_LIBCXXABI

struct __cxa_eh_globals
{
  __cxa_exception *caughtExceptions;
  unsigned int uncaughtExceptions;
#ifdef __ARM_EABI_UNWINDER__
  __cxa_exception* propagatingExceptions;
#endif
};

// Acquire the C++ exception header from the C++ object.
static inline __cxa_exception *
__get_exception_header_from_obj (void *ptr)
{
  return reinterpret_cast<__cxa_exception *>(ptr) - 1;
}

#if !CXX14_ABI_LIBCXXABI
// Acquire the C++ refcounted exception header from the C++ object.
// （仅 GNU 运行库：libc++abi 把引用计数内嵌在 __cxa_exception 里，用运行库
//   原语操作，没有独立的 refcounted 头。）
static inline __cxa_refcounted_exception *
__get_refcounted_exception_header_from_obj (void *ptr)
{
  return reinterpret_cast<__cxa_refcounted_exception *>(ptr) - 1;
}
#endif

static inline void *
__get_object_from_ue(_Unwind_Exception *eo) throw()
{
  return eo + 1;
}

static inline void *
__get_object_from_ambiguous_exception(__cxa_exception *p_or_d) throw()
{
  return __get_object_from_ue (&p_or_d->unwindHeader);
}

// exception_ptr 的引用计数操作（两种运行库 ABI 统一入口）。
inline void
__exception_refcount_addref(void *__obj) throw()
{
#if CXX14_ABI_LIBCXXABI
  ::__cxxabiv1::__cxa_increment_exception_refcount(__obj);
#else
  __cxa_refcounted_exception *eh =
    __get_refcounted_exception_header_from_obj (__obj);
  __sync_add_and_fetch (&eh->referenceCount, 1);
#endif
}

// 减引用；返回 true 表示本函数已负责析构/释放（GNU ABI 的归零路径）。
inline bool
__exception_refcount_release(void *__obj) throw()
{
#if CXX14_ABI_LIBCXXABI
  ::__cxxabiv1::__cxa_decrement_exception_refcount(__obj);
  return false; // 释放由运行库在归零时完成
#else
  __cxa_refcounted_exception *eh =
    __get_refcounted_exception_header_from_obj (__obj);
  if (__sync_sub_and_fetch (&eh->referenceCount, 1) == 0)
    {
      if (eh->exc.exceptionDestructor)
	eh->exc.exceptionDestructor (__obj);
      __cxxabiv1::__cxa_free_exception (__obj);
      return true;
    }
  return false;
#endif
}

// 取异常对象的 type_info（两 ABI 的 __cxa_exception 都以此字段名/位置存）。
inline ::std::type_info *
__exception_type_of(void *__obj) throw()
{
  return __get_exception_header_from_obj (__obj)->exceptionType;
}


// Clang + libc++abi 用 "CLNGC++\0" 作为 primary exception class（GCC 用
// "GNUCC++\0"）。两者的字节序构造方式相同（高字节起存字符串，内存中为逆序），
// 以便 exception_ptr 的 current_exception 同时接受两种运行库抛出的异常。
const _Unwind_Exception_Class __clang_primary_exception_class
= ((((((((_Unwind_Exception_Class) 'C'
	 << 8 | (_Unwind_Exception_Class) 'L')
	<< 8 | (_Unwind_Exception_Class) 'N')
       << 8 | (_Unwind_Exception_Class) 'G')
      << 8 | (_Unwind_Exception_Class) 'C')
     << 8 | (_Unwind_Exception_Class) '+')
    << 8 | (_Unwind_Exception_Class) '+')
   << 8 | (_Unwind_Exception_Class) '\0');

// This is the primary exception class we report -- "GNUCC++\0".
const _Unwind_Exception_Class __gxx_primary_exception_class
= ((((((((_Unwind_Exception_Class) 'G'
	 << 8 | (_Unwind_Exception_Class) 'N')
	<< 8 | (_Unwind_Exception_Class) 'U')
       << 8 | (_Unwind_Exception_Class) 'C')
      << 8 | (_Unwind_Exception_Class) 'C')
     << 8 | (_Unwind_Exception_Class) '+')
    << 8 | (_Unwind_Exception_Class) '+')
   << 8 | (_Unwind_Exception_Class) '\0');

static inline bool
__is_gxx_exception_class(_Unwind_Exception_Class c)
{
  // 接受 GNUCC++（GCC/libsupc++）与 CLNGC++（Clang/libc++abi）两种 class：
  // 二者都是带 __cxa_exception 引用计数头的 C++ 异常，可由 exception_ptr 管理。
  return c == __gxx_primary_exception_class
      || c == __clang_primary_exception_class;
}

#if !CXX14_ABI_LIBCXXABI && CXX14_ABI_GNU_HOST_EP
// ---------------------------------------------------------------------------
// 宿主 libstdc++ 的 exception_ptr 标准 ABI 入口（托管模式）
//
// 声明为等价的“内存/指针”形式（Itanium C++ ABI 调用约定）：
//   * current_exception：返回 non-trivial 类型 → sret（RDI = 返回缓冲地址）
//   * rethrow_exception：按值传递 non-trivial 类型 → 实参按引用传递（RDI = 对象地址）
//   * 拷贝构造/析构/__cxa_exception_type：成员函数（this 在 RDI）
//
// 平台差异（PE 32 前导下划线、Mach-O 前导下划线、MinGW32 thiscall、i386 SysV
// 隐藏返回指针 callee-pops）统一由 <cxx14/detail/platform/abi/symbols.hpp>
// 归一化为 CXX14_ABI_ASM_SYMBOL / CXX14_ABI_THIS_CALL / CXX14_ABI_SRET_CALLEE_POPS。
// 因此无需知道宿主内部类型名/布局，只依赖其导出的带版本 ABI 符号。
// ---------------------------------------------------------------------------
#if defined(__i386__) && !defined(_WIN32) && (defined(__GNUC__) || defined(__clang__))
/* i386 SysV：返回非平凡类的函数由**被调用方**弹出隐藏返回指针
   （libstdc++.so 的 current_exception 以 ret $4 返回）。这里必须用
   callee-pops 约定声明，否则调用方再清一次栈会把 esp 弄错（clang 32 位
   实测在宿主 __cxa_exception_type 中崩溃）。x86_64 无此问题。 */
CXX14_ABI_SRET_CALLEE_POPS
#endif
void
__host_current_exception(void *__ret)
  __asm__(CXX14_ABI_ASM_SYMBOL("_ZSt17current_exceptionv"));

void
__host_rethrow_exception(void *__ep)
  __asm__(CXX14_ABI_ASM_SYMBOL("_ZSt17rethrow_exceptionNSt15__exception_ptr13exception_ptrE"));

CXX14_ABI_THIS_CALL
void
__host_exception_ptr_copy_construct(void *__this, const void *__src)
  __asm__(CXX14_ABI_ASM_SYMBOL("_ZNSt15__exception_ptr13exception_ptrC1ERKS0_"));

CXX14_ABI_THIS_CALL
void
__host_exception_ptr_destroy(void *__this)
  __asm__(CXX14_ABI_ASM_SYMBOL("_ZNSt15__exception_ptr13exception_ptrD1Ev"));

CXX14_ABI_THIS_CALL
const ::std::type_info *
__host_exception_ptr_type(const void *__this)
  __asm__(CXX14_ABI_ASM_SYMBOL("_ZNKSt15__exception_ptr13exception_ptr20__cxa_exception_typeEv"));
#endif

} // namespace exception
} // namespace detail

// ===========================================================================
// 四、exception_ptr ABI 原语（Itanium EH 实现）
//
// select/exception_ops.hpp 声明接口、exception_ptr_ops<platform_id> 按
// platform_id 转发；本后端是「当前 ABI」的实现。存储契约见
// select/exception_ops.hpp 文件头：Itanium 后端的 storage 指向公开
// exception_ptr 的 ABI 存储单元（单 void* 成员，对象地址 == 成员地址）。
//
// 说明：P4b 只把操作收进平台层；公开类本体仍在 <cxx14/error/exception.hpp>
// （其布局/ABI 不变），P6b 再把类成员函数体切换为经 exception_ptr_ops 分发。
// 本节的实现与业务头现有内联实现逐条等价（引用计数/类型查询/宿主入口），
// 供 P6b 直接复用。
// ===========================================================================
namespace detail
{
namespace platform
{

/* 置空（不释放旧值；storage 视为尚未持有引用）。 */
inline void
exception_ptr_abi_create(void *__storage) throw()
{
  *static_cast<void **>(__storage) = 0;
}

/* 拷贝构造语义：从 __src 建立一份新引用到 __dst。
 * 托管模式委托宿主 libstdc++ 的拷贝构造（它自己按其内部布局加引用计数）；
 * 否则复制对象指针并做 ABI 引用计数 +1。 */
inline void
exception_ptr_abi_copy(void *__dst, const void *__src) throw()
{
#if !CXX14_ABI_LIBCXXABI && CXX14_ABI_GNU_HOST_EP
  ::cxx14::detail::exception::__host_exception_ptr_copy_construct(__dst, __src);
#else
  void *__obj = *static_cast<void *const *>(__src);
  *static_cast<void **>(__dst) = __obj;
  if (__obj)
    ::cxx14::detail::exception::__exception_refcount_addref(__obj);
#endif
}

/* 拷贝赋值语义：先释放旧引用再拷贝（自赋值安全）。 */
inline void
exception_ptr_abi_assign(void *__dst, const void *__src) throw()
{
  if (__dst == __src)
    return;
  exception_ptr_abi_destroy(__dst);
  exception_ptr_abi_copy(__dst, __src);
}

/* 析构/释放语义：释放所持引用并把存储置空。 */
inline void
exception_ptr_abi_destroy(void *__storage) throw()
{
  void *__obj = *static_cast<void *const *>(__storage);
  if (!__obj)
    return;
#if !CXX14_ABI_LIBCXXABI && CXX14_ABI_GNU_HOST_EP
  ::cxx14::detail::exception::__host_exception_ptr_destroy(__storage);
#else
  ::cxx14::detail::exception::__exception_refcount_release(__obj);
#endif
  *static_cast<void **>(__storage) = 0;
}

/* swap：交换两个存储（不改变引用计数归属）。 */
inline void
exception_ptr_abi_swap(void *__lhs, void *__rhs) throw()
{
  void *__tmp = *static_cast<void **>(__lhs);
  *static_cast<void **>(__lhs) = *static_cast<void **>(__rhs);
  *static_cast<void **>(__rhs) = __tmp;
}

inline bool
exception_ptr_abi_equal(const void *__lhs, const void *__rhs) throw()
{
  return *static_cast<void *const *>(__lhs)
         == *static_cast<void *const *>(__rhs);
}

inline bool
exception_ptr_abi_to_bool(const void *__storage) throw()
{
  return *static_cast<void *const *>(__storage) != 0;
}

/* 捕获当前异常到 storage（current_exception 语义）。 */
inline void
exception_ptr_abi_current(void *__storage) throw()
{
#if !CXX14_ABI_LIBCXXABI && CXX14_ABI_GNU_HOST_EP
  // 托管模式：宿主 current_exception 的 sret 缓冲即 storage（exception_ptr
  // 对象地址；宿主 exception_ptr 与本体同为单 void* 存储）。
  ::cxx14::detail::exception::__host_current_exception(__storage);
#else
  // 运行库的 ::__cxxabiv1::__cxa_get_globals() 只以 ABI 前置声明暴露；本库
  // 内部同名 struct 与 ABI 布局逐字一致，故做布局等价的指针转换后读取
  // （与旧业务头内联实现逐字一致）。
  ::cxx14::detail::exception::__cxa_eh_globals *__globals =
    reinterpret_cast< ::cxx14::detail::exception::__cxa_eh_globals *>(
      static_cast<void *>(::__cxxabiv1::__cxa_get_globals()));
  ::cxx14::detail::exception::__cxa_exception *__header =
    __globals->caughtExceptions;
  if (!__header)
    {
      *static_cast<void **>(__storage) = 0;
      return;
    }
  if (!::cxx14::detail::exception::__is_gxx_exception_class(
        __header->unwindHeader.exception_class))
    {
      // 外来异常（非 C++ 运行库抛出的）无法计数，返回空。
      *static_cast<void **>(__storage) = 0;
      return;
    }
  void *__obj =
    ::cxx14::detail::exception::__get_object_from_ambiguous_exception(
      __header);
  *static_cast<void **>(__storage) = __obj;
  ::cxx14::detail::exception::__exception_refcount_addref(__obj);
#endif
}

/* 重抛 storage 中的异常（rethrow_exception 语义；不返回）。 */
inline void
exception_ptr_abi_rethrow(const void *__storage)
{
#if !CXX14_ABI_LIBCXXABI && CXX14_ABI_GNU_HOST_EP
  // 托管模式：调用宿主 libstdc++ 的 std::rethrow_exception。按 Itanium ABI，
  // 按值传递的 non-trivial 形参由**调用方**负责销毁：宿主只读取该
  // exception_ptr，异常展开时调用方形参的析构释放其引用。
  ::cxx14::detail::exception::__host_rethrow_exception(
    const_cast<void *>(__storage));
  ::abort(); // 不会到达（宿主原语不返回）
#elif CXX14_ABI_LIBCXXABI
  // libc++abi 提供 __cxa_rethrow_primary_exception：按 Itanium ABI 语义增加
  // 引用计数并重抛（内部构造 dependent 异常、catch 结束时清理由运行库负责）。
  ::__cxxabiv1::__cxa_rethrow_primary_exception(
    *static_cast<void *const *>(__storage));
  ::abort(); // 不会到达（原语不返回）
#else
  // GNU 运行库（libsupc++/libstdc++）未导出 dependent-exception 符号：直接
  // 重抛 primary 异常对象并转移所有权（storage 不再释放；catch/end_catch
  // 清理路径负责最终释放）。这是既有文档化的 ABI 边界。
  void *__obj = *static_cast<void *const *>(__storage);
  ::cxx14::detail::exception::__cxa_exception *__eh =
    ::cxx14::detail::exception::__get_exception_header_from_obj(__obj);
  *static_cast<void **>(const_cast<void *>(__storage)) = 0;
  ::__cxxabiv1::__cxa_throw(__obj, __eh->exceptionType,
                            __eh->exceptionDestructor);
#endif
}

/* 动态类型查询（__cxa_exception_type 语义）；空指针返回 0。 */
inline const void *
exception_ptr_abi_type(const void *__storage) throw()
{
  if (!*static_cast<void *const *>(__storage))
    return 0;
#if !CXX14_ABI_LIBCXXABI && CXX14_ABI_GNU_HOST_EP
  // 托管模式：宿主 libstdc++ 的 exception_ptr 成员函数（this 在 storage）。
  return ::cxx14::detail::exception::__host_exception_ptr_type(__storage);
#else
  return ::cxx14::detail::exception::__exception_type_of(
    *static_cast<void *const *>(__storage));
#endif
}

} // namespace platform
} // namespace detail

// ===========================================================================
// 五、内部兼容别名
//
// 本库其余代码（error/exception.hpp 及其历史注释）以 `cxx14::__cxxabiv1::`
// 命名访问这些 ABI 布局；运行库原型从全局 ::__cxxabiv1 引入（C linkage 的
// 同名符号）。布局类型只在本库内部命名空间出现，不与系统 ABI 头冲突。
// ===========================================================================
namespace __cxxabiv1
{

using detail::exception::_Unwind_Word;
using detail::exception::_Unwind_Ptr;
using detail::exception::_Unwind_Exception_Class;
using detail::exception::_Unwind_Reason_Code;
using detail::exception::_Unwind_Exception_Cleanup_Fn;
using detail::exception::_Unwind_Exception;
using detail::exception::__cxa_exception;
#if !CXX14_ABI_LIBCXXABI
using detail::exception::__cxa_refcounted_exception;
#endif
using detail::exception::__cxa_eh_globals;
using detail::exception::__exception_refcount_addref;
using detail::exception::__exception_refcount_release;
using detail::exception::__exception_type_of;
using detail::exception::__get_exception_header_from_obj;
#if !CXX14_ABI_LIBCXXABI
using detail::exception::__get_refcounted_exception_header_from_obj;
#endif
using detail::exception::__get_object_from_ue;
using detail::exception::__get_object_from_ambiguous_exception;
using detail::exception::__gxx_primary_exception_class;
using detail::exception::__clang_primary_exception_class;
using detail::exception::__is_gxx_exception_class;

#if !CXX14_ABI_LIBCXXABI && CXX14_ABI_GNU_HOST_EP
// 托管模式：宿主 libstdc++ 的 exception_ptr 标准 ABI 入口
using detail::exception::__host_current_exception;
using detail::exception::__host_rethrow_exception;
using detail::exception::__host_exception_ptr_copy_construct;
using detail::exception::__host_exception_ptr_destroy;
using detail::exception::__host_exception_ptr_type;
#endif

using ::__cxxabiv1::__cxa_allocate_exception;
using ::__cxxabiv1::__cxa_free_exception;
#if CXX14_ABI_LIBCXXABI
using ::__cxxabiv1::__cxa_increment_exception_refcount;
using ::__cxxabiv1::__cxa_decrement_exception_refcount;
using ::__cxxabiv1::__cxa_rethrow_primary_exception;
#endif
using ::__cxxabiv1::__cxa_throw;
using ::__cxxabiv1::__cxa_get_globals;

} // namespace __cxxabiv1

} // namespace cxx14

#endif // CXX14_HAS_ITANIUM_EH

#endif // _CXX14_DETAIL_PLATFORM_ABI_ITANIUM_HPP
