// -*- C++ -*-
// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
//
// <exception> 扩展（exception_ptr / nested_exception 族）—— 由 GCC 6.4
// libstdc++ C++14 分支改造。
//
// 参考源（只读，C++14 分支）：
//   third_party/gcc-6.4/include/c++/6/exception
//   third_party/gcc-6.4/include/c++/6/bits/exception_ptr.h
//   third_party/gcc-6.4/include/c++/6/bits/nested_exception.h
//
// 改造口径：保留 exception_ptr / nested_exception 的类名、成员名、函数名、注释与
// 控制流；C++11 设施 C++98 化——`noexcept`→`CXX14_DETAIL_NOEXCEPT`、`[[noreturn]]`→
// CXX14_NORETURN、`override`→`CXX14_DETAIL_OVERRIDE`（C++14+ 展开，C++98/11 空）、
// `__is_final`→`CXX14_DETAIL_IS_FINAL`（内部兼容入口，见 override_spec.hpp）、
// `explicit operator bool`→安全 bool 惯用法（`__safe_bool`
// 成员指针）、移动构造/赋值→`cxx14::tag<exception_ptr>` 载体、`std::forward/_Tp&&`
// →按值/`const&` 拷贝语义（异常对象本身可拷贝）、traits 走 cxx14 type_traits、
// `initializer_list`/C++17 接口不实现。
//
// 异常传播 ABI：本头不直接接触 __cxa_* / __host_* / ABI 布局；所有操作经平台层
// exception_ptr_ops<platform_id> 分发。本文件定义**唯一**的 cxx14::exception_ptr /
// nested_exception 公共壳；detail/platform/abi/itanium.hpp 与 abi/msvc.hpp 只保留
// ABI 布局/符号/exception_ptr_abi_* 原语与 exception_ptr_abi_storage 存储适配类型，
// 不定义公开类。
//
// 公开布局/ABI 保持不变：Itanium = 单 void* 存储；MSVC = 宿主 std::exception_ptr
// 存储（x64 16B/x86 8B）。存储适配由 ABI 后端提供，公开壳只把存储地址透传给原语。
// 该头是模块聚合头的一部分；消费者包含 <cxx14/error/error.hpp> 或伞头。

#ifndef CXX14_ERROR_EXCEPTION_HPP
#define CXX14_ERROR_EXCEPTION_HPP 1


#include <cxx14/detail/platform/compiler/noexcept_spec.hpp>

#include <cstddef>
#include <cstdlib>
#include <exception>
#include <new>
#include <stdexcept>
#include <typeinfo>

// 编译器/平台归一化设施：CXX14_NORETURN / CXX14_PURE / CXX14_BUILTIN_ABORT
// 等一律经 platform/compiler 统一（本头不再出现 __builtin_* / __declspec 等）。
#include <cxx14/detail/platform/platform.hpp>
// addressof 唯一实现（rethrow_if_nested 等使用；不直连 std::__addressof）。
#include <cxx14/iterator/iterator.hpp>
#include <cxx14/type_traits/type_traits.hpp>
#include <cxx14/move/move.hpp>
// 异常 ABI 选择器：按平台归一化事实只选一个 ABI 后端（Itanium EH / MSVC EH），
// 由它提供 exception_ptr_abi_storage 存储适配类型与 exception_ptr_abi_* 原语；
// 能力宏 CXX14_HAS_ITANIUM_EH / CXX14_HAS_MSVC_EH 在本层归一化消费。
#include <cxx14/detail/error/abi_eh_include.hpp>
/* R18：MSVC /W4 的「模板实例化点 / 异常规范」专有告警面（C4702 不可达
 * 代码、C4244 同型转换、C4121 联合体成员对齐、C4290 忽略异常规范）。
 * 这些站点在 GCC/Clang 下无对应告警，且是 MSVC 的模板实例化产物而非库代码
 * 缺陷；按「库头不产生 MSVC 告警」边界，在本头作用域内定点关闭后恢复
 * （宏在非 MSVC 展开为空，公共头不含平台分支）。 */
CXX14_DIAGNOSTIC_PUSH_MSVC()
CXX14_DIAGNOSTIC_IGNORE_MSVC(4702)
CXX14_DIAGNOSTIC_IGNORE_MSVC(4244)
CXX14_DIAGNOSTIC_IGNORE_MSVC(4121)
CXX14_DIAGNOSTIC_IGNORE_MSVC(4290)

namespace cxx14
{

// 让 `cxx14::exception` 可直接用作 C++98 标准异常基类（对齐 GCC 的
// std::exception 公开面；不重复定义）。
//
// D 类（不提供）：`uncaught_exception()`（C++17 废弃/C++20 移除）、
// `unexpected` / `unexpected_handler` / `set_unexpected`（C++11 废弃/C++17
// 移除）一律不实现、不转发、不 using —— 负向测试
// neg_exception_uncaught_exception.cpp / neg_exception_unexpected.cpp 覆盖。
// 库内部（如 concurrency/condition_variable.hpp 的 GCC 原文）需要判断栈展开时
// 直接调用宿主标准库入口、不经由 cxx14 公共面；纯 C++98 单标准政策：库内固定
// 使用 C++98 宿主入口（`std::uncaught_exception()`），不存在按语言版本切换的分支。
using ::std::exception;
using ::std::bad_exception;
using ::std::terminate;
using ::std::terminate_handler;
using ::std::set_terminate;

// 1.0.4 A-4（classification-summary §4.2 / runtime.csv error 的 A 实现 65 行）：
// 标准异常层级与辅助名的唯一实现口径——直接 using 宿主 C++98 标准库实体，与上面
// exception/bad_exception 同口径（A = 语义等价，即**同一实体**，不重复定义；
// 保证 `cxx14::bad_alloc`/`std::bad_alloc` 的 catch/typeid 跨模块一致）：
//   * <stdexcept>：logic_error / runtime_error 全族（logic_error、runtime_error、
//     domain_error、invalid_argument、length_error、out_of_range、
//     overflow_error、range_error、underflow_error）；
//   * <new>：bad_alloc、nothrow_t、nothrow、new_handler、set_new_handler；
//   * <typeinfo>：bad_cast、bad_typeid、type_info。
// 宿主 C++98 的 type_info 成员即 [type.info] 的 name/before/operator==/
// operator!=/~type_info；C++11 的 hash_code 不在 C++98 宿主面（C 类，负向
// neg_error_type_info_hash_code.cpp 锁定）。不提供（C/D 类，见契约 #51–#53）：
// get_new_handler（C++11 <new> 查询接口）、bad_array_new_length（C++11 新增，
// 政策 D）。负向 neg_error_get_new_handler.cpp / neg_error_bad_array_new_length.cpp
// 锁定不暴露。
using ::std::bad_alloc;
using ::std::bad_cast;
using ::std::bad_typeid;
using ::std::domain_error;
using ::std::invalid_argument;
using ::std::length_error;
using ::std::logic_error;
using ::std::out_of_range;
using ::std::overflow_error;
using ::std::range_error;
using ::std::runtime_error;
using ::std::type_info;
using ::std::underflow_error;
using ::std::nothrow_t;
using ::std::nothrow;
using ::std::new_handler;
using ::std::set_new_handler;

#if CXX14_HAS_ITANIUM_EH || CXX14_HAS_MSVC_EH

// exception_ptr（GCC: bits/exception_ptr.h 的 C++14 分支；唯一公开壳）
//
// 内部只有一块由 ABI 后端提供的 `exception_ptr_abi_storage` 存储；生命周期 /
// 引用计数 / 捕获 / 重抛 / 类型查询全部经 exception_ptr_ops 分发到当前 ABI
// 后端的 exception_ptr_abi_* 原语（Itanium: 单 void*；MSVC: 宿主
// std::exception_ptr）。本文件不出现 __cxa_*/__host_*/ABI 布局。
namespace __exception_ptr
{
class exception_ptr;
} // namespace __exception_ptr

using __exception_ptr::exception_ptr;

/** Obtain an exception_ptr to the currently handled exception. If there
 *  is none, or the currently handled exception is foreign, return the null
 *  value.
 */
exception_ptr current_exception() CXX14_DETAIL_NOEXCEPT;

/// Throw the object pointed to by the exception_ptr.
CXX14_NORETURN void rethrow_exception(exception_ptr);

namespace __exception_ptr
{

using cxx14::rethrow_exception;

/**
 *  @brief An opaque pointer to an arbitrary exception.
 *  @ingroup exceptions
 */
class exception_ptr
{
  /* 公开布局/ABI 存储适配：具体类型由选中的 ABI 后端给出
   * （Itanium: 单 void*；MSVC: 宿主 std::exception_ptr），公开壳不解释内容。 */
  ::cxx14::detail::platform::exception_ptr_abi_storage _M_storage;

  /* ABI 操作分发：exception_ptr_ops<platform_id> → 当前 ABI 后端原语。
   * 公开壳里所有 ABI 相关操作都必须经过它（不再直接调用 __cxa_* / __host_* 等符号）。 */
  typedef ::cxx14::detail::platform::exception_ptr_ops<CXX14_PLATFORM_ID>
    _M_ops;

  void _M_safe_bool_dummy() CXX14_DETAIL_NOEXCEPT { }

  friend exception_ptr cxx14::current_exception() CXX14_DETAIL_NOEXCEPT;
  friend void cxx14::rethrow_exception(exception_ptr);

 public:
  exception_ptr() CXX14_DETAIL_NOEXCEPT;

  exception_ptr(const exception_ptr &) CXX14_DETAIL_NOEXCEPT;

  exception_ptr(const cxx14::tag<exception_ptr> &__o) CXX14_DETAIL_NOEXCEPT;

  typedef void (exception_ptr::*__safe_bool)();

  // For construction from nullptr or 0.
  exception_ptr(__safe_bool) CXX14_DETAIL_NOEXCEPT;

  exception_ptr &
  operator=(const exception_ptr &) CXX14_DETAIL_NOEXCEPT;

  exception_ptr &
  operator=(const cxx14::tag<exception_ptr> &__o) CXX14_DETAIL_NOEXCEPT;

  ~exception_ptr() CXX14_DETAIL_NOEXCEPT;

  void
  swap(exception_ptr &) CXX14_DETAIL_NOEXCEPT;

  bool operator!() const CXX14_DETAIL_NOEXCEPT CXX14_PURE;
  operator __safe_bool() const CXX14_DETAIL_NOEXCEPT;

  friend bool
  operator==(const exception_ptr &, const exception_ptr &) CXX14_DETAIL_NOEXCEPT
    CXX14_PURE;

  const class ::std::type_info *
  CXX14_EXCEPTION_TYPE_CXA() const CXX14_DETAIL_NOEXCEPT CXX14_PURE;
};

bool
operator==(const exception_ptr &, const exception_ptr &) CXX14_DETAIL_NOEXCEPT
  CXX14_PURE;

bool
operator!=(const exception_ptr &, const exception_ptr &) CXX14_DETAIL_NOEXCEPT
  CXX14_PURE;

/* 与空指针常量的比较（HUNT-R1-C7-01）。
 *
 * C++98 无 explicit operator bool，__safe_bool 同时承担「转换来源」
 * （operator __safe_bool()）与「转换目标」（非 explicit 的
 * exception_ptr(__safe_bool) 构造），于是 `p == 0` 在内建成员指针比较
 * （p → __safe_bool）与库 operator==(exception_ptr, exception_ptr)
 * （0 → __safe_bool → exception_ptr）之间二义。契约 #7 承诺 `p == 0`
 * 可编译且语义为空判断，直接提供与空指针值（void*）的比较重载收口二义。
 *
 * 取 void* 而非 int：0 / NULL（__null）/ nullptr 都是空指针常量，统一经
 * 空指针转换到 void*（标准转换），不触发 -Wconversion-null / -Wnull-conversion；
 * 若取 int，`p == NULL` 在严格档会因 NULL 转 int 告警。语义按「空值相等」
 * 定义：p == 空指针值 ⇔ p 为空；非空实参恒不相等。四个方向对称；
 * `!p`、`bool b = p`、`p == exception_ptr()` 的既有语义不受影响。 */
bool
operator==(const exception_ptr &, void *) CXX14_DETAIL_NOEXCEPT
  CXX14_PURE;

bool
operator==(void *, const exception_ptr &) CXX14_DETAIL_NOEXCEPT
  CXX14_PURE;

bool
operator!=(const exception_ptr &, void *) CXX14_DETAIL_NOEXCEPT
  CXX14_PURE;

bool
operator!=(void *, const exception_ptr &) CXX14_DETAIL_NOEXCEPT
  CXX14_PURE;

inline void
swap(exception_ptr &__lhs, exception_ptr &__rhs)
{ __lhs.swap(__rhs); }

} // namespace __exception_ptr

// 定义（GCC: libsupc++/eh_ptr.cc 的 C++14 语义；全部 inline 保持 header-only）
//
// 每个成员/自由函数只做两件事：把「公开壳的存储地址」交给
// exception_ptr_ops，再按 ABI 无关的 C++98 公开面返回。具体 ABI 语义
// （引用计数、宿主委托、SEH 解码）全部在 detail/platform/abi/ 后端。
inline
__exception_ptr::exception_ptr::exception_ptr() CXX14_DETAIL_NOEXCEPT
{
  _M_ops::create(static_cast<void *>(&_M_storage));
}

inline
__exception_ptr::exception_ptr::exception_ptr(
  const exception_ptr &__other) CXX14_DETAIL_NOEXCEPT
{
  _M_ops::copy(static_cast<void *>(&_M_storage),
               static_cast<const void *>(&__other._M_storage));
}

inline
__exception_ptr::exception_ptr::exception_ptr(
  const cxx14::tag<exception_ptr> &__o) CXX14_DETAIL_NOEXCEPT
{
  // C++14 的 exception_ptr(exception_ptr&&) 语义：把源搬空（tag<T> 是本库的
  // “右值引用”载体，见 <cxx14/move/move.hpp>）；移动原语不改变引用计数。
  _M_ops::move(static_cast<void *>(&_M_storage),
               static_cast<const void *>(&__o.get()._M_storage));
}

inline
__exception_ptr::exception_ptr::exception_ptr(__safe_bool) CXX14_DETAIL_NOEXCEPT
{
  _M_ops::create(static_cast<void *>(&_M_storage));
}

inline
__exception_ptr::exception_ptr::~exception_ptr() CXX14_DETAIL_NOEXCEPT
{
  _M_ops::destroy(static_cast<void *>(&_M_storage));
}

inline
__exception_ptr::exception_ptr &
__exception_ptr::exception_ptr::operator=(
  const exception_ptr &__other) CXX14_DETAIL_NOEXCEPT
{
  _M_ops::assign(static_cast<void *>(&_M_storage),
                 static_cast<const void *>(&__other._M_storage));
  return *this;
}

inline
__exception_ptr::exception_ptr &
__exception_ptr::exception_ptr::operator=(
  const cxx14::tag<exception_ptr> &__o) CXX14_DETAIL_NOEXCEPT
{
  exception_ptr(__o).swap(*this);
  return *this;
}

inline void
__exception_ptr::exception_ptr::swap(exception_ptr &__other) CXX14_DETAIL_NOEXCEPT
{
  _M_ops::swap(static_cast<void *>(&_M_storage),
               static_cast<void *>(&__other._M_storage));
}

// Retained for compatibility with CXXABI_1.3.
inline bool
__exception_ptr::exception_ptr::operator!() const CXX14_DETAIL_NOEXCEPT
{
  return !_M_ops::to_bool(static_cast<const void *>(&_M_storage));
}

// Retained for compatibility with CXXABI_1.3.
inline
__exception_ptr::exception_ptr::operator __safe_bool() const CXX14_DETAIL_NOEXCEPT
{
  return _M_ops::to_bool(static_cast<const void *>(&_M_storage))
           ? &exception_ptr::_M_safe_bool_dummy : 0;
}

inline
const ::std::type_info *
__exception_ptr::exception_ptr::CXX14_EXCEPTION_TYPE_CXA() const CXX14_DETAIL_NOEXCEPT
{
  return static_cast<const ::std::type_info *>(
    _M_ops::type(static_cast<const void *>(&_M_storage)));
}

inline bool
__exception_ptr::operator==(const exception_ptr &__lhs,
			    const exception_ptr &__rhs) CXX14_DETAIL_NOEXCEPT
{
  return ::cxx14::detail::platform::exception_ptr_ops<CXX14_PLATFORM_ID>
    ::equal(static_cast<const void *>(&__lhs._M_storage),
            static_cast<const void *>(&__rhs._M_storage));
}

inline bool
__exception_ptr::operator!=(const exception_ptr &__lhs,
			    const exception_ptr &__rhs) CXX14_DETAIL_NOEXCEPT
{
  return !(__lhs == __rhs);
}

/* 空指针值比较（声明见上；HUNT-R1-C7-01）：两侧为空值才相等。 */
inline bool
__exception_ptr::operator==(const exception_ptr &__lhs, void *__rhs) CXX14_DETAIL_NOEXCEPT
{
  return __rhs == 0 && !__lhs;
}

inline bool
__exception_ptr::operator==(void *__lhs, const exception_ptr &__rhs) CXX14_DETAIL_NOEXCEPT
{
  return __lhs == 0 && !__rhs;
}

inline bool
__exception_ptr::operator!=(const exception_ptr &__lhs, void *__rhs) CXX14_DETAIL_NOEXCEPT
{
  return !(__lhs == __rhs);
}

inline bool
__exception_ptr::operator!=(void *__lhs, const exception_ptr &__rhs) CXX14_DETAIL_NOEXCEPT
{
  return !(__lhs == __rhs);
}

inline exception_ptr
current_exception() CXX14_DETAIL_NOEXCEPT
{
  // exception_ptr_ops::current：交给当前 ABI 后端（GNU 宿主委托 / 运行库
  // __cxa_get_globals 读取 / MSVC vcruntime current_exception 均可）。
  exception_ptr __ret;
  ::cxx14::detail::platform::exception_ptr_ops<CXX14_PLATFORM_ID>::current(
    static_cast<void *>(&__ret._M_storage));
  return __ret;
}

inline void
rethrow_exception(exception_ptr __ep)
{
  // exception_ptr_ops::rethrow：交给当前 ABI 后端（宿主 libstdc++ /
  // __cxa_rethrow_primary_exception / __cxa_throw / vcruntime rethrow）。
  ::cxx14::detail::platform::exception_ptr_ops<CXX14_PLATFORM_ID>::rethrow(
    static_cast<const void *>(&__ep._M_storage));
  CXX14_BUILTIN_ABORT(); // 不会到达（重抛原语不返回）
}

/* R23：over-aligned 异常对象的 Itanium ABI 对齐上限（-Wunderaligned-exception-object）
 *
 * C++14 允许 throw 任意可拷贝类型，但 x86-64 Itanium 异常对象由
 * __cxa_allocate_exception 分配，仅保证 16 字节（max_align_t）对齐；对
 * alignof(T) > 16 的 over-aligned 类型，编译器不能保证异常对象地址满足
 * alignof(T)（GCC 6.4 与本机 g++ 15.2 均静默错位）。Clang 22 以
 * -Wunderaligned-exception-object 对 throw 站点告警。用户直接 `throw Over64()`
 * 的告警落在用户自己的 throw 表达式上、由用户侧处理（本头无关）；但
 * make_exception_ptr / __throw_with_nested_impl 的 throw 位于本库头内，
 * 用户合法调用会因 -Werror 失败于库头实例化点（宿主 std 头为 system header
 * 被抑制，cxx14 头经 -I 引入不抑制 → 跨编译器可观察差异）。
 *
 * 按「库头不产生告警」边界：此三处 throw 站点是本头对任意用户 _Tp 的透传，
 * 对齐语义归属 Itanium ABI/编译器环境限制（契约 §7 #14 登记 B，不承诺
 * alignof > 16 异常对象对齐，测试不伪造该保证），仅在此作用域内对支持该选项
 * 的 Clang 定点关闭告警；GCC 无该告警、旧 Clang 无该选项（__has_warning 守卫，
 * 不展开任何 pragma）。典型边界值见报告 §5。
 *
 * R5+（platform_guard）：公开业务头不得按编译器身份分支（CXX14_COMPILER_CLANG
 * 为身份宏），故外层用平台层已识别能力位 CXX14_COMPILER_KNOWN，再以
 * __has_warning 探测具体告警能力；只有 Clang 族定义 __has_warning（GCC/MSVC
 * 不定义，旧 Clang 对未知选项返回假），两者合取即等价于「支持该告警的 Clang」，
 * 不新增平台宏、不触碰 detail/platform/ 共享平台头。
 */
#if CXX14_COMPILER_KNOWN
# if defined(__has_warning)
#  if __has_warning("-Wunderaligned-exception-object")
#   pragma clang diagnostic push
#   pragma clang diagnostic ignored "-Wunderaligned-exception-object"
#  endif
# endif
#endif

/// Obtain an exception_ptr pointing to a copy of the supplied object.
//
// 已知边界（R22）：C++98 标准写法即「按值形参 + throw 表达式 + catch 取
// current_exception」；当 __ex 的拷贝构造在 throw 表达式求值中抛出时，
// GCC 4.4.7 前端会把该路径走成 terminate（`terminate called without an
// active exception`）。同一份头 + 同一 libstdc++ 4.4.7 下 clang 3.4 正常，
// 故不是本库 ABI 原语的问题，而是旧 GCC 的异常对象拷贝构造缺陷；库侧语义
// 与 libstdc++/libc++ 的 std::make_exception_ptr 完全一致，不做偏离标准的
// 改写（改写无法在本机验证且会改变可观察行为）。旧编译器上该用例按
// B 类环境限制记录。
template <typename _Ex>
exception_ptr
make_exception_ptr(_Ex __ex) CXX14_DETAIL_NOEXCEPT
{
  try
    {
      throw __ex;
    }
  catch (...)
    {
      return current_exception();
    }
}

// nested_exception（GCC: bits/nested_exception.h 的 C++14 分支）
//
// ABI 无关：只依赖上面的公共 exception_ptr，因此 Itanium/MSVC 两个 ABI 共用
// 本处的唯一一份定义。
/// Exception class with exception_ptr data member.
class nested_exception
{
  exception_ptr _M_ptr;

 public:
  nested_exception() CXX14_DETAIL_NOEXCEPT : _M_ptr(current_exception()) { }

  nested_exception(const nested_exception &__o) CXX14_DETAIL_NOEXCEPT
    : _M_ptr(__o._M_ptr) { }

  nested_exception &operator=(const nested_exception &__o) CXX14_DETAIL_NOEXCEPT
  { _M_ptr = __o._M_ptr; return *this; }

  virtual ~nested_exception() CXX14_DETAIL_NOEXCEPT { }

  CXX14_NORETURN void
  rethrow_nested() const
  {
    if (_M_ptr)
      rethrow_exception(_M_ptr);
    terminate();
  }

  exception_ptr
  nested_ptr() const CXX14_DETAIL_NOEXCEPT
  { return _M_ptr; }
};

template <typename _Except>
struct _Nested_exception : public _Except, public nested_exception
{
  explicit _Nested_exception(const _Except &__ex)
    : _Except(__ex)
  { }

  // cxx14 适配：GCC 6.4 原文在 C++11 下由隐式析构承担
  // 重写 nested_exception 的 virtual 析构；C++98 里"用户声明但未写异常规范"
  // 的析构被视为可抛（may-throw），隐式 ~_Nested_exception() 的异常规范成为
  // 各基类析构的并集（更松），重写基类 `virtual ~nested_exception() CXX14_DETAIL_NOEXCEPT`
  // 直接非法（GCC: looser exception specification / Clang: more lax than
  // base version）。此处显式声明 CXX14_DETAIL_NOEXCEPT 复现 C++11 语义：参考实现的隐式
  // 析构同样只能覆盖 CXX14_DETAIL_NOEXCEPT，真正 may-throw 的基类析构在 C++11 参考实现中
  // 亦非法。
  // 1.1.7：补 CXX14_DETAIL_OVERRIDE（C++14+ 展开 override，C++98/C++11 空），由编译器
  // 在 C++14 档校验该析构确实覆盖 nested_exception 的虚析构（异常规范仍为 noexcept）。
  ~_Nested_exception() CXX14_DETAIL_NOEXCEPT CXX14_DETAIL_OVERRIDE { }
};

// [except.nested]/8
// Throw an exception of unspecified type that is publicly derived from
// both remove_reference_t<_Tp> and nested_exception.
template <typename _Tp>
inline void
__throw_with_nested_impl(const _Tp &__t, cxx14::true_type)
{
  throw __t;
}

template <typename _Tp>
inline void
__throw_with_nested_impl(const _Tp &__t, cxx14::false_type)
{
  throw _Nested_exception<_Tp>(__t);
}

/// If @p __t is derived from nested_exception, throws @p __t.
/// Else, throws an implementation-defined object derived from both.
template <typename _Tp>
CXX14_NORETURN inline void
throw_with_nested(const _Tp &__t)
{
  // cxx14 适配：与 GCC 6.4 原文 bits/nested_exception.h 的
  //   __nest = is_class<_Up> && !__is_final(_Up) && !is_base_of<nested_exception,_Up>
  // 判定完全等价：GCC 的 true_type 分支包装为 _Nested_exception，false_type 分支
  // 原样 throw；本实现的 true_type 分支是「不包装、直接 throw __t」，false_type 分支
  // 是「包装为 _Nested_exception<_Tp>」，故不包装条件取 GCC 条件的否定并三项并列：
  //   * 非类类型直接 throw __t（std 语义），不得实例化 _Nested_exception<T>
  //     （否则 `public int` 硬错误）；
  //   * 已派生自 nested_exception 的类型原样抛出；
  //   * final 类不可作为 _Nested_exception 的基类，按 GCC 6.4 的 !__is_final 守卫
  //     原样抛出（1.1.7 P0 修复：此前 final 用户类型会让 throw_with_nested 实例化在
  //     `struct _Nested_exception : public _Except` 处编译失败）。C++98/11 档宏展开为
  //     `__is_final` 内建（GCC<4.7 回退 0，与 C++98 无 final 语义一致）。
  __throw_with_nested_impl(
    __t, cxx14::integral_constant<bool,
	   !cxx14::is_class<_Tp>::value
	   || cxx14::is_base_of<nested_exception, _Tp>::value
	   || CXX14_DETAIL_IS_FINAL(_Tp)>());
  terminate();
}

#if CXX14_COMPILER_KNOWN
# if defined(__has_warning)
#  if __has_warning("-Wunderaligned-exception-object")
#   pragma clang diagnostic pop
#  endif
# endif
#endif

// Determine if dynamic_cast<const nested_exception&> would be well-formed.
// cxx14 适配：GCC 6.4 原文的 SFINAE 守卫
//   enable_if<is_polymorphic<_Tp>
//             && (!is_base_of<nested_exception,_Tp>
//                 || is_convertible<_Tp*, nested_exception*>)>
// 仅对 dynamic_cast 良构的类型生成该重载；非多态/非类类型走下面的
// const void* 空实现（无效果），不再产生 dynamic_cast 硬错误。
// 用 partial specialization 延迟 is_base_of/is_convertible 的实例化，使非多态
// 类型完全不触碰这两个 trait（C++98 实现里非类类型进入转换探针无意义）。
template <typename _Ex, bool = cxx14::is_polymorphic<_Ex>::value>
struct __rethrow_if_nested_cond : cxx14::false_type
{
};

template <typename _Ex>
struct __rethrow_if_nested_cond<_Ex, true>
  : cxx14::integral_constant<bool,
      !cxx14::is_base_of<nested_exception, _Ex>::value
      || cxx14::is_convertible<_Ex *, nested_exception *>::value>
{
};

template <typename _Ex>
inline typename cxx14::enable_if<__rethrow_if_nested_cond<_Ex>::value>::type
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
  // addressof 唯一实现（绕过重载 operator&；GCC 原文此处用
  // std::__addressof）。
  __rethrow_if_nested_impl(::cxx14::addressof(__ex));
}

#else // 无可用异常 ABI 后端

// 无可用异常 ABI（CXX14_HAS_ITANIUM_EH == 0 且 CXX14_HAS_MSVC_EH == 0）
//
// 场景：非 Itanium 异常 ABI 且非 MSVC；或 MSVC /EHs-；或 Itanium 族
// -fno-exceptions（__EXCEPTIONS 未定义）。本扩展不提供 exception_ptr /
// nested_exception 族（C++98 本身无此设施，C++11 起才有）——等价的 ABI 原语
// （__cxa_*/宿主 C++11 入口/vcruntime SEH）不存在，不做伪实现。
//
// 本平台上的 <cxx14/error/error.hpp> 仍可用（system_error/error_code 等不依赖
// 异常传播 ABI）；<cxx14/concurrency/future.hpp> 会以 #error 明确拒绝。
// cxx14 适配：Itanium 族 -fno-exceptions 时 error 模块的
// __throw_* 助手（detail/error/throw_helpers.hpp、__throw_system_error）按
// CXX14_COMPILER_HAS_EXCEPTIONS 退化为 abort()，故本降级下 error.hpp 的
// 非抛路径完全可用（见 docs/cxx14兼容说明.md 的编译器开关边界）。

#endif // CXX14_HAS_ITANIUM_EH || CXX14_HAS_MSVC_EH

} // namespace cxx14

CXX14_DIAGNOSTIC_POP_MSVC()
#endif // CXX14_ERROR_EXCEPTION_HPP
