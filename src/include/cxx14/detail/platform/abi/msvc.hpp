// -*- C++ -*-
// ===========================================================================
// cxx14/detail/platform/abi/msvc.hpp —— MSVC（MS ABI / SEH）异常 ABI 后端
//
// 平台层差异优化方案 P4b：本文件是 MSVC EH 的 ABI 收拢点，内容自
// <cxx14/detail/exception/msvc_exception.hpp> **迁移**（P4b 前该头同时承载
// ABI 解码与公开面；迁移后旧头只做兼容转发）：
//
//   * MS EH（SEH）只读 ABI 布局：EXCEPTION_RECORD 前缀、_ThrowInfo /
//     _CatchableTypeArray / _CatchableType（来源：MSVC 随附的
//     <ehdata_values.h>/<ehdata.h>/<ehdata_forceinclude.h>/<rttidata.h>、
//     <winnt.h>；x64 image-relative 偏移 / x86 绝对指针两套布局）；
//   * __cxa_exception_type() 的 MSVC 实现：解码 exception_ptr 记录里的
//     EXCEPTION_RECORD → _ThrowInfo → 首个 _CatchableType → pType
//     （_TypeDescriptor* 与 std::type_info 布局同构）；可用
//     -DCXX14_ABI_MSVC_EP_TYPEINFO=0 关闭该内部布局依赖；
//   * exception_ptr ABI 操作原语（select/exception_ops.hpp 的接口实现，
//     委托宿主 vcruntime 的 __ExceptionPtr* 稳定 ABI 入口与 std::exception_ptr）；
//   * 公开面（MSVC 专用）：cxx14::exception_ptr 轻量包装（单个
//     std::exception_ptr 成员，**布局/ABI 与 P4b 前逐字节一致**）、
//     current_exception/rethrow_exception/make_exception_ptr、nested_exception 族。
//
// 选择边界：本后端由 <cxx14/detail/platform/abi/eh.hpp> 在
// CXX14_HAS_MSVC_EH==1（MS ABI + /EH 开档）时 include；旧 include 路径
// <cxx14/detail/exception/msvc_exception.hpp> 兼容转发已在 P6b 删除。
//
// 可行性结论（MSVC 19.51 x64/x86 实测；详见迁移前的头注释历史）：
//   1) MSVC /std:c++14 自带完整 C++11 exception_ptr 族，由 <exception> 的
//      header-only 包装 + vcruntime 导出的稳定 ABI 入口实现：
//        __ExceptionPtrCreate/Destroy/Copy/Assign/Compare/ToBool/Swap/
//        CurrentException/Rethrow/CopyException
//      与 GNU 路径委托宿主 libstdc++ 的 C++11 ABI 入口**同一宿主依赖分层**：
//      后端依赖宿主运行库，不在 C++98 里重写 SEH。
//   2) std::exception_ptr 存储是**两个 void***（x64 16B / x86 8B；空 = 两空
//      指针）。非空时 _Data1 实测是 EXCEPTION_RECORD*：
//        ExceptionCode=0xE06D7363、NumberParameters=4(x64)/3(x86)、
//        ExceptionInformation[0]=EH magic 0x19930520/21/22、
//        [1]=异常对象指针、[2]=_ThrowInfo*、[3]=抛出模块 image base(仅 x64)。
//      公开类布局依赖该「两指针」存储（vcruntime 的 void* 形参 ABI 固定）。
//   3) 类型查询的跨 DLL 边界：返回抛出模块的 TypeDescriptor（动态类型正确）；
//      MSVC RTTI 每模块各自生成 TypeDescriptor，故跨 DLL 时与 &typeid(T) 的
//      指针相等不成立（type_info::operator== 按修饰名值比较成立）；同模块内
//      指针相等。P4b 前后行为不变。
//
// 限制（诚实边界）：
//   * 需要 VS2015+（_MSC_VER >= 1900）与 /EH 开档；直接包含本头而 /EHs- 时
//     给出明确 #error（公共路径 abi/eh.hpp 不会选本后端）。
//   * 与 GNU 路径不承诺 exception_ptr 二进制互通（跨 C++ 运行时边界不变）。
//
// 该头是 detail 内部实现，不承诺兼容；只允许库头包含（check_layout L5）。
// ===========================================================================

#ifndef _CXX14_DETAIL_PLATFORM_ABI_MSVC_HPP
#define _CXX14_DETAIL_PLATFORM_ABI_MSVC_HPP 1

// 平台守卫：先做「直接包含」时的明确诊断（公共路径不会在这种情况下选本头），
// 再决定是否展开实现。
#if defined(_MSC_VER) && (_MSC_VER < 1900)
# error "cxx14 MSVC exception_ptr 后端要求 VS2015（_MSC_VER >= 1900）的 std::exception_ptr/vcruntime ABI"
#endif

#if defined(_MSC_VER) && !defined(_CPPUNWIND)
# error "cxx14 MSVC exception_ptr 后端要求开启 C++ 异常（/EHsc 等；_CPPUNWIND 未定义）"
#endif

#include <cxx14/detail/platform/abi/select.hpp>

#if CXX14_HAS_MSVC_EH

/* 与 Itanium 分支互斥：防止用户 -DCXX14_HAS_ITANIUM_EH=1 覆盖后两套公开面
 * 同时定义（与迁移前的互斥断言一致）。 */
#if CXX14_HAS_ITANIUM_EH
# error "cxx14/detail/platform/abi/msvc.hpp 与 Itanium ABI 分支互斥（CXX14_HAS_ITANIUM_EH 被覆盖为 1？）"
#endif

#include <cstddef>
#include <cstring>
#include <exception>
#include <typeinfo>
#include <utility>

#include <cxx14/move/move.hpp>

/* ABI 操作原语接口 + exception_ptr_ops 分发（select/exception_ops.hpp 经
 * platform.hpp 引入；这里显式 include 以说明依赖）。 */
#include <cxx14/detail/platform/select/exception_ops.hpp>

// __cxa_exception_type() 的 MSVC 实现策略（见文件头“可行性结论 3”）：
//   1 = 解码 vcruntime 的 EXCEPTION_RECORD/_ThrowInfo 只读布局（默认）；
//   0 = 不做内部布局依赖，__cxa_exception_type() 恒返回空（研究/保守回退）。
#ifndef CXX14_ABI_MSVC_EP_TYPEINFO
# define CXX14_ABI_MSVC_EP_TYPEINFO 1
#endif

namespace cxx14
{
namespace detail
{
namespace platform
{
namespace abi
{
namespace msvc
{


// ===========================================================================
// 一、宿主 std::exception_ptr 存储镜像（<exception> 的 _Data1/_Data2）
//
// 只做“按 void* 传址”的只读视图（vcruntime 的 __ExceptionPtr* 入口就是
// void* 形参，故该存储布局是 ABI 的一部分）；生命周期/引用计数完全由宿主
// std::exception_ptr 成员负责，本库不写该存储。
// ===========================================================================
struct host_exception_ptr
{
  void *data1; // vcruntime：EXCEPTION_RECORD*（非空时）
  void *data2; // vcruntime：记录块的附加字段（本库不读）
};

typedef char host_exception_ptr_size_check[
  sizeof(host_exception_ptr) == sizeof(::std::exception_ptr) ? 1 : -1];

#if CXX14_ABI_MSVC_EP_TYPEINFO

// ===========================================================================
// 二、MSVC EH 只读布局（来源：MSVC 随附的 <ehdata_values.h> / <ehdata.h> /
//     <ehdata_forceinclude.h> / <rttidata.h> / <winnt.h>，逐字对照）
//
// 只声明 exception_ptr 记录解码需要的字段；x64（含 ARM64）用 image-relative
// 偏移（_EH_RELATIVE_TYPEINFO=1），x86 用绝对指针（_EH_RELATIVE_TYPEINFO=0）。
// ===========================================================================

// winnt.h：EXCEPTION_RECORD.ExceptionCode（'msc' | 0xE0000000）
static const unsigned long eh_exception_number = 0xE06D7363UL;
// ehdata_values.h：EH_MAGIC_NUMBER1/2/3（ExceptionInformation[0]）
static const unsigned long eh_magic_number_1 = 0x19930520UL;
static const unsigned long eh_magic_number_2 = 0x19930521UL;
static const unsigned long eh_magic_number_3 = 0x19930522UL;
// ehdata_values.h：EH_EXCEPTION_PARAMETERS（x64 含 pThrowImageBase 为 4，x86 为 3）
#if defined(_M_X64) || defined(_M_ARM64)
enum { eh_exception_parameters = 4 };
typedef unsigned long long eh_info_word;
#else
enum { eh_exception_parameters = 3 };
typedef unsigned long eh_info_word;
#endif

#if defined(_M_X64) || defined(_M_ARM64)

// winnt.h EXCEPTION_RECORD 前缀（x64：字段 8 字节对齐；只用到前 4 个
// ExceptionInformation，实际数组 15 个，读前缀合法）。
struct exception_record
{
  unsigned long exception_code;
  unsigned long exception_flags;
  void *exception_record;
  void *exception_address;
  unsigned long number_parameters;
  unsigned long reserved; // 8 字节对齐填充
  eh_info_word information[4];
};

// ehdata_forceinclude.h _ThrowInfo（_EH_RELATIVE_TYPEINFO=1：PMFN=int，
// pForwardCompat/pCatchableTypeArray 均为 image-relative int 偏移）。
struct throw_info
{
  unsigned int attributes;
  int pmfn_unwind;
  int forward_compat;
  int catchable_type_array;
};

// ehdata_forceinclude.h _CatchableType（image-relative pType）。
struct catchable_type
{
  unsigned int properties;
  int type_descriptor;    // image-relative offset of _TypeDescriptor
  int this_displacement[3]; // PMD
  int size_or_offset;
  int copy_function;
};

// ehdata_forceinclude.h _CatchableTypeArray（变长，n 个 image-relative int）。
struct catchable_type_array
{
  int count;
  int array[1];
};

#else // x86 / 其它 32 位 Windows：_EH_RELATIVE_TYPEINFO=0（绝对指针）

struct exception_record
{
  unsigned long exception_code;
  unsigned long exception_flags;
  void *exception_record;
  void *exception_address;
  unsigned long number_parameters;
  eh_info_word information[3];
};

struct catchable_type
{
  unsigned int properties;
  // _TypeDescriptor* 与 std::type_info 布局同构（vftable + spare/未修饰名 +
  // 修饰名；见 rttidata.h / vcruntime_typeinfo.h），直接以 type_info* 视之。
  const ::std::type_info *type_descriptor;
  int this_displacement[3]; // PMD
  int size_or_offset;
  void (__cdecl *copy_function)(void *);
};

struct catchable_type_array
{
  int count;
  const catchable_type *array[1];
};

struct throw_info
{
  unsigned int attributes;
  void (__cdecl *pmfn_unwind)(void *);
  int (__cdecl *forward_compat)(...);
  const catchable_type_array *catchable_type_array;
};

#endif // _M_X64 || _M_ARM64

// 异常对象的动态类型（std::type_info*）；无法识别时返回 0。
//
// 只读：记录由 vcruntime 持有（本函数调用时宿主 exception_ptr 形参仍存活），
// 校验失败（非 C++ 异常 / magic 不符 / 参数数不符 / 首 CatchableType 缺失）
// 一律返回 0，绝不读未验证的偏移。
inline const ::std::type_info *
exception_type_of(const ::std::exception_ptr &__ep) throw()
{
  if (!__ep)
    return 0;

  host_exception_ptr __raw;
  ::std::memset(&__raw, 0, sizeof __raw);
  ::std::memcpy(&__raw, &__ep, sizeof __raw);
  if (!__raw.data1)
    return 0;

  const exception_record *__record =
    static_cast<const exception_record *>(__raw.data1);
  if (__record->exception_code != eh_exception_number)
    return 0;
  if (__record->number_parameters != eh_exception_parameters)
    return 0;

  const unsigned long __magic =
    static_cast<unsigned long>(__record->information[0]);
  if (__magic != eh_magic_number_1 && __magic != eh_magic_number_2
      && __magic != eh_magic_number_3)
    return 0;

#if defined(_M_X64) || defined(_M_ARM64)
  const void *__throw_info_raw =
    reinterpret_cast<const void *>(
      static_cast<eh_info_word>(__record->information[2]));
  const char *__image_base =
    reinterpret_cast<const char *>(
      static_cast<eh_info_word>(__record->information[3]));
  if (!__throw_info_raw || !__image_base)
    return 0;

  const throw_info *__throw_info =
    static_cast<const throw_info *>(__throw_info_raw);
  if (!__throw_info->catchable_type_array)
    return 0;

  const catchable_type_array *__types =
    reinterpret_cast<const catchable_type_array *>(
      __image_base + __throw_info->catchable_type_array);
  if (__types->count < 1 || __types->count > 64)
    return 0;

  const catchable_type *__type =
    reinterpret_cast<const catchable_type *>(
      __image_base + __types->array[0]);
  if (!__type || !__type->type_descriptor)
    return 0;
  return reinterpret_cast<const ::std::type_info *>(
    __image_base + __type->type_descriptor);
#else
  const throw_info *__throw_info =
    static_cast<const throw_info *>(
      reinterpret_cast<const void *>(
        static_cast<eh_info_word>(__record->information[2])));
  if (!__throw_info || !__throw_info->catchable_type_array)
    return 0;

  const catchable_type_array *__types = __throw_info->catchable_type_array;
  if (__types->count < 1 || __types->count > 64)
    return 0;

  const catchable_type *__type = __types->array[0];
  if (!__type || !__type->type_descriptor)
    return 0;
  return __type->type_descriptor;
#endif
}

#else // !CXX14_ABI_MSVC_EP_TYPEINFO

// 保守回退：不做 vcruntime 内部布局依赖，类型查询恒为空（与 libc++ 的
// exception_ptr 不提供类型查询同一边界）。
inline const ::std::type_info *
exception_type_of(const ::std::exception_ptr &) throw()
{
  return 0;
}

#endif // CXX14_ABI_MSVC_EP_TYPEINFO

} // namespace msvc
} // namespace abi

// ===========================================================================
// 三、exception_ptr ABI 原语（MSVC EH 实现；select/exception_ops.hpp 接口）
//
// 存储契约：storage 指向公开 exception_ptr 内部的 std::exception_ptr 成员
// （x64 16B/x86 8B 两指针存储；由 vcruntime 的 void* 形参 ABI 固定）。
// 生命周期/引用计数/重抛全部委托宿主 vcruntime；本库不碰 SEH 内部状态。
// ===========================================================================
inline void
exception_ptr_abi_create(void *__storage) throw()
{
  *static_cast< ::std::exception_ptr *>(__storage) = ::std::exception_ptr();
}

inline void
exception_ptr_abi_copy(void *__dst, const void *__src) throw()
{
  *static_cast< ::std::exception_ptr *>(__dst)
    = *static_cast<const ::std::exception_ptr *>(__src);
}

inline void
exception_ptr_abi_assign(void *__dst, const void *__src) throw()
{
  if (__dst == __src)
    return;
  *static_cast< ::std::exception_ptr *>(__dst)
    = *static_cast<const ::std::exception_ptr *>(__src);
}

/* 释放所持引用并把存储置空（等价于 std::exception_ptr 析构 + 空值；成员本体
 * 的自动析构仍由公开类负责，故这里不真正销毁对象）。 */
inline void
exception_ptr_abi_destroy(void *__storage) throw()
{
  *static_cast< ::std::exception_ptr *>(__storage) = ::std::exception_ptr();
}

inline void
exception_ptr_abi_swap(void *__lhs, void *__rhs) throw()
{
  ::std::swap(*static_cast< ::std::exception_ptr *>(__lhs),
              *static_cast< ::std::exception_ptr *>(__rhs));
}

inline bool
exception_ptr_abi_equal(const void *__lhs, const void *__rhs) throw()
{
  return *static_cast<const ::std::exception_ptr *>(__lhs)
         == *static_cast<const ::std::exception_ptr *>(__rhs);
}

inline bool
exception_ptr_abi_to_bool(const void *__storage) throw()
{
  return static_cast<bool>(
    *static_cast<const ::std::exception_ptr *>(__storage));
}

inline void
exception_ptr_abi_current(void *__storage) throw()
{
  *static_cast< ::std::exception_ptr *>(__storage) = ::std::current_exception();
}

inline void
exception_ptr_abi_rethrow(const void *__storage)
{
  ::std::rethrow_exception(
    *static_cast<const ::std::exception_ptr *>(__storage));
}

inline const void *
exception_ptr_abi_type(const void *__storage) throw()
{
  return ::cxx14::detail::platform::abi::msvc::exception_type_of(
    *static_cast<const ::std::exception_ptr *>(__storage));
}

} // namespace platform
} // namespace detail

// ===========================================================================
// 旧命名空间兼容：P4b 前 MSVC 的 ABI 解码在 cxx14::detail::exception::msvc
// 下（detail/exception/msvc_exception.hpp）。旧 include 路径现在转发到本头，
// 这里保留等价别名，避免既有 detail 使用者（无兼容承诺）因搬家中断。
// ===========================================================================
namespace detail
{
namespace exception
{
namespace msvc
{

typedef ::cxx14::detail::platform::abi::msvc::host_exception_ptr
  host_exception_ptr;
using ::cxx14::detail::platform::abi::msvc::exception_type_of;

} // namespace msvc
} // namespace exception
} // namespace detail

// ===========================================================================
// 四、公开面（与 GNU 分支逐名对齐；C++98 化口径见文件头）
// ===========================================================================

// 让 `cxx14::exception` 可直接用作 C++98 标准异常基类（对齐 GCC 的
// std::exception 公开面；不重复定义）。
using ::std::exception;
using ::std::bad_exception;
using ::std::terminate;
using ::std::terminate_handler;
using ::std::set_terminate;

namespace __exception_ptr
{
class exception_ptr;
} // namespace __exception_ptr

using __exception_ptr::exception_ptr;

/** Obtain an exception_ptr to the currently handled exception. If there
 *  is none, or the currently handled exception is foreign, return the null
 *  value.
 */
exception_ptr current_exception() throw();

/// Throw the object pointed to by the exception_ptr.
__declspec(noreturn) void rethrow_exception(exception_ptr);

namespace __exception_ptr
{

using cxx14::rethrow_exception;

/**
 *  @brief An opaque pointer to an arbitrary exception.
 *  @ingroup exceptions
 *
 *  MSVC 后端的轻量包装：内部只有宿主 std::exception_ptr 一个成员，引用计数/
 *  dependent exception/重抛全部由 vcruntime 完成；本类只补 C++98 的公开面。
 */
class exception_ptr
{
  ::std::exception_ptr _M_host;

  /* ABI 操作经平台层分发：exception_ptr_ops<platform_id> → 当前 ABI 原语
   * （MSVC EH 后端在 detail/platform/abi/msvc.hpp 实现）。
   * 公开布局/ABI 不变：成员仍是单个 std::exception_ptr（x64 16B/x86 8B）。 */
  typedef ::cxx14::detail::platform::exception_ptr_ops<CXX14_PLATFORM_ID>
    _M_ops;

  void _M_safe_bool_dummy() throw() { }

  // 仅供本命名空间内的 current_exception 使用（不要把 std::exception_ptr
  // 变成公开的隐式转换入口）。
  explicit exception_ptr(const ::std::exception_ptr &__host) throw()
    : _M_host(__host)
  { }

  friend exception_ptr cxx14::current_exception() throw();
  friend void cxx14::rethrow_exception(exception_ptr);

 public:
  exception_ptr() throw() : _M_host() { }

  exception_ptr(const exception_ptr &__o) throw() : _M_host()
  { _M_ops::copy(&_M_host, &__o._M_host); }

  // C++14 的 exception_ptr(exception_ptr&&) 语义：把源搬空（tag<T> 是
  // 本库的“右值引用”载体，见 <cxx14/move/move.hpp>）。
  exception_ptr(const cxx14::tag<exception_ptr> &__o) throw()
    : _M_host()
  {
    _M_ops::copy(&_M_host, &__o.get()._M_host);
    _M_ops::create(&__o.get()._M_host);
  }

  typedef void (exception_ptr::*__safe_bool)();

  // For construction from nullptr or 0.
  exception_ptr(__safe_bool) throw() : _M_host() { }

  exception_ptr &operator=(const exception_ptr &__o) throw()
  {
    _M_ops::assign(&_M_host, &__o._M_host);
    return *this;
  }

  exception_ptr &operator=(const cxx14::tag<exception_ptr> &__o) throw()
  {
    exception_ptr(__o).swap(*this);
    return *this;
  }

  ~exception_ptr() throw() { }

  void swap(exception_ptr &__o) throw()
  {
    _M_ops::swap(&_M_host, &__o._M_host);
  }

  bool operator!() const throw() { return !_M_ops::to_bool(&_M_host); }

  operator __safe_bool() const throw()
  {
    return _M_ops::to_bool(&_M_host) ? &exception_ptr::_M_safe_bool_dummy : 0;
  }

  friend bool operator==(const exception_ptr &__lhs,
                         const exception_ptr &__rhs) throw()
  {
    return _M_ops::equal(&__lhs._M_host, &__rhs._M_host);
  }

  const ::std::type_info *
  __cxa_exception_type() const throw()
  {
    return static_cast<const ::std::type_info *>(_M_ops::type(&_M_host));
  }
};

inline bool
operator!=(const exception_ptr &__lhs, const exception_ptr &__rhs) throw()
{
  return !(__lhs == __rhs);
}

inline void
swap(exception_ptr &__lhs, exception_ptr &__rhs)
{
  __lhs.swap(__rhs);
}

} // namespace __exception_ptr

inline exception_ptr
current_exception() throw()
{
  // ABI 操作经平台层分发（exception_ptr_ops<platform_id> → 当前 ABI 原语）。
  // MSVC 原语委托 vcruntime 读取当前 caught 异常并建立引用计数。
  exception_ptr __ret;
  ::cxx14::detail::platform::exception_ptr_ops<CXX14_PLATFORM_ID>::current(
    static_cast<void *>(&__ret._M_host));
  return __ret;
}

inline void
rethrow_exception(exception_ptr __ep)
{
  // ABI 操作经平台层分发（exception_ptr_ops<platform_id> → 当前 ABI 原语）。
  // 按值形参在展开时由本函数析构正常释放其引用（vcruntime 按引用计数/
  // 依赖异常机制处理）。
  ::cxx14::detail::platform::exception_ptr_ops<CXX14_PLATFORM_ID>::rethrow(
    static_cast<const void *>(&__ep._M_host));
}

/// Obtain an exception_ptr pointing to a copy of the supplied object.
template <typename _Ex>
exception_ptr
make_exception_ptr(_Ex __ex) throw()
{
  // 与 GNU 分支同形：throw 一次拿动态类型，再由 current_exception 建立宿主
  // 引用计数（MSVC 的 std::make_exception_ptr 走同一语义；本库保持与
  // libstdc++ 分支一致的实现形态）。
  try
    {
      throw __ex;
    }
  catch (...)
    {
      return current_exception();
    }
}

// ---------------------------------------------------------------------------
// nested_exception（GCC: bits/nested_exception.h 的 C++14 分支；ABI 无关）
// ---------------------------------------------------------------------------
/// Exception class with exception_ptr data member.
class nested_exception
{
  exception_ptr _M_ptr;

 public:
  nested_exception() throw() : _M_ptr(current_exception()) { }

  nested_exception(const nested_exception &__o) throw()
    : _M_ptr(__o._M_ptr) { }

  nested_exception &operator=(const nested_exception &__o) throw()
  { _M_ptr = __o._M_ptr; return *this; }

  virtual ~nested_exception() throw() { }

  __declspec(noreturn) void
  rethrow_nested() const
  {
    if (_M_ptr)
      rethrow_exception(_M_ptr);
    terminate();
  }

  exception_ptr
  nested_ptr() const throw()
  { return _M_ptr; }
};

template <typename _Except>
struct _Nested_exception : public _Except, public nested_exception
{
  explicit _Nested_exception(const _Except &__ex)
    : _Except(__ex)
  { }
};

// [except.nested]/8
// Throw an exception of unspecified type that is publicly derived from
// both remove_reference_t<_Tp> and nested_exception.
template <typename _Tp>
inline void
__throw_with_nested_impl(const _Tp &__t, const nested_exception *)
{
  // _Tp 派生自 nested_exception：原样抛出（指针重载优先于 ... 重载）。
  throw __t;
}

template <typename _Tp>
inline void
__throw_with_nested_impl(const _Tp &__t, ...)
{
  throw _Nested_exception<_Tp>(__t);
}

/// If @p __t is derived from nested_exception, throws @p __t.
/// Else, throws an implementation-defined object derived from both.
template <typename _Tp>
__declspec(noreturn) inline void
throw_with_nested(const _Tp &__t)
{
  __throw_with_nested_impl(__t, &__t);
  terminate();
}

// Determine if dynamic_cast<const nested_exception&> would be well-formed.
template <typename _Ex>
inline void
__rethrow_if_nested_impl(const _Ex *__ptr)
{
  const nested_exception *__ne_ptr =
    dynamic_cast<const nested_exception *>(__ptr);
  if (__ne_ptr)
    __ne_ptr->rethrow_nested();
}

// Otherwise, no effects.
inline void
__rethrow_if_nested_impl(const void *)
{ }

/// If @p __ex is derived from nested_exception, @p __ex.rethrow_nested().
template <typename _Ex>
inline void
rethrow_if_nested(const _Ex &__ex)
{
  __rethrow_if_nested_impl(&__ex);
}

} // namespace cxx14

#endif // CXX14_HAS_MSVC_EH

#endif // _CXX14_DETAIL_PLATFORM_ABI_MSVC_HPP
