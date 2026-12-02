// ===========================================================================
// cxx14/detail/ext_shim.hpp —— 让 GCC 6.4 libstdc++ 源码行「原样保留」的 C++98 兼容层
//
// 背景
//   本项目的目标不是重写一套玩具智能指针，而是**直接在 GCC 6.4 源码上动刀**：
//   能逐字保留的行尽量逐字保留，只替换 C++98 里根本不存在的东西。
//   GCC 的 bits/shared_ptr*.h 依赖三类设施：
//     (1) libstdc++ 内部扩展：__gnu_cxx::_Atomic_word / _Lock_policy /
//         __atomic_add_dispatch / __exchange_and_add_dispatch / __mutex /
//         __scoped_lock / __aligned_buffer；
//     (2) libstdc++ 内部名字：__allocated_ptr / __allocate_guarded /
//         __alloc_rebind / __hash_base / allocator_traits / _GLIBCXX_* 宏 /
//         __try / __catch / __throw_exception_again / __glibcxx_assert 等；
//     (3) 标准设施：std::less / std::allocator / std::swap / std::nothrow /
//         std::type_info / std::__addressof / std::hash / std::common_type ...
//
//   本头把 (1)(2)(3) 的 C++98 等价物集中提供出来，于是改造版头文件可以写
//
//        _M_add_ref_copy()
//        { __gnu_cxx::__atomic_add_dispatch(&_M_use_count, 1); }
//
//   这种和 GCC 原文一字不差的行，审计（src/tools/port_audit.py）的逐字保留率
//   才能上去。
//
// 实现要点
//   * cxx14::__gnu_cxx  : libstdc++ 扩展设施（原子计数、锁、对齐缓冲区）。
//   * cxx14::std        : 在 cxx14 内嵌一个名为 std 的子命名空间，使 GCC 原文里
//                         的 `std::less` / `std::common_type` / `std::hash` /
//                         `std::__addressof` ... 在 namespace cxx14 内解析到本
//                         shim；真实 std 的名字用 using 声明导入。这不是改标准库，
//                         只是给 cxx14 一个「同名兼容层」（C++98 允许）。
//   * cxx14 顶层名字     : __allocated_ptr / __allocate_guarded / __alloc_rebind /
//                         allocator_traits / allocator / less / hash / __hash_base /
//                         size_t / nullptr_t / _Atomic_word / __atomic_* 包装。
//   * 宏                 : _GLIBCXX_*、__try/__catch、__glibcxx_assert 等映射到
//                         C++98 写法；nullptr 在 C++98 下映射为 0（C++11 以上模式
//                         保留原生 nullptr）。
//
// 宏作用域（重要）
//   本头会把 GCC 原文依赖的宏临时定义/改写（nullptr、final、_GLIBCXX_*、
//   __glibcxx_assert 等）。为了不污染下游 TU，本头只负责「push + 定义」，
//   由配套的 <cxx14/detail/ext_shim_end.hpp> 在公开头文件末尾「pop」恢复。
//   公开头（shared_ptr_base/shared_ptr/shared_ptr_atomic）用
//   CXX14_EXT_SHIM_OWNER_* 标记自己是否拥有 shim，因此本头可以被嵌套包含，
//   也可被单独包含（拥有者自己恢复宏）。#include 我们的头前后，用户 TU 的
//   宏状态保持一致。
//
// nullptr_t（C++98 分支）
//   不直接用 void*（那会让 shared_ptr<T> p = (void*)ptr; 这类错误代码被当成
//   “空指针”接受），而是用专用标记类型 _Sp_nullptr_t 的指针：
//   只有空指针常量 0/NULL 能转换到 nullptr_t，任意对象指针都不行。
//   C++11 及以上模式仍用 ::std::nullptr_t。
//
// 只允许 include C++98 标准头；不依赖 libstdc++ 内部头（<bits/...>）。
// ===========================================================================

#ifndef _CXX14_EXT_SHIM_BOOTSTRAP
#define _CXX14_EXT_SHIM_BOOTSTRAP 1
#include <cstddef>
#include <cstdlib>
#include <new>
#include <typeinfo>
#include <exception>
#include <functional>
#include <ostream>

#include <cxx14/type_traits/type_traits.hpp>
#include <cxx14/variadic/variadic.hpp>
#include <cxx14/move/move.hpp>
#include <cxx14/atomic/atomic.hpp>

// 函数对象基座（less / reference_wrapper 的唯一实现；与 functional 模块共享）
#include <cxx14/detail/function_base.hpp>
#include <cxx14/detail/compiler/compiler.hpp>
#endif // _CXX14_EXT_SHIM_BOOTSTRAP

// ===========================================================================
// 0. 宏 shim（每次「拥有者」包含本头时执行一次；由 ext_shim_end.hpp 恢复）
// ===========================================================================

#ifndef CXX14_EXT_SHIM_ACTIVE
#define CXX14_EXT_SHIM_ACTIVE 1
#if defined(__GNUC__)
# pragma push_macro("nullptr")
# pragma push_macro("final")
# pragma push_macro("CXX14_BEGIN_NAMESPACE_VERSION")
# pragma push_macro("CXX14_END_NAMESPACE_VERSION")
# pragma push_macro("CXX14_THROW_OR_ABORT")
# pragma push_macro("CXX14_SYNCHRONIZATION_HAPPENS_BEFORE")
# pragma push_macro("CXX14_SYNCHRONIZATION_HAPPENS_AFTER")
# pragma push_macro("CXX14_DEBUG_PEDASSERT")
# pragma push_macro("__glibcxx_assert")
# pragma push_macro("__glibcxx_function_requires")
# pragma push_macro("__try")
# pragma push_macro("__catch")
# pragma push_macro("__throw_exception_again")
# pragma push_macro("CXX14_GTHREADS")
# pragma push_macro("CXX14_HAS_RTTI")
#endif
// ---------------------------------------------------------------------------
// 1. libstdc++ / GCC 宏的 C++98 等价物
// ---------------------------------------------------------------------------

#ifndef CXX14_BEGIN_NAMESPACE_VERSION
# define CXX14_BEGIN_NAMESPACE_VERSION
#endif
#ifndef CXX14_END_NAMESPACE_VERSION
# define CXX14_END_NAMESPACE_VERSION
#endif

// GCC: CXX14_THROW_OR_ABORT(bad_weak_ptr()); 本移植不支持 -fno-exceptions。
// 宿主 libstdc++ 已定义同名宏时直接用它的（语义相同）。
#ifndef CXX14_THROW_OR_ABORT
# define CXX14_THROW_OR_ABORT(EXC) (throw EXC)
#endif

// 供 ThreadSanitizer 识别同步点的注解；本移植无对应设施，置空。
#ifndef CXX14_SYNCHRONIZATION_HAPPENS_BEFORE
# define CXX14_SYNCHRONIZATION_HAPPENS_BEFORE(ADDR) ((void)0)
#endif
#ifndef CXX14_SYNCHRONIZATION_HAPPENS_AFTER
# define CXX14_SYNCHRONIZATION_HAPPENS_AFTER(ADDR) ((void)0)
#endif

// 调试断言（GCC 头里由 <debug/assertions.h> 提供）；release 构建下本来就是空。
// 宿主 libstdc++ 在 C++98 模式下可能把 __glibcxx_assert 展开成带运行期检查的
// 版本，这里强制换成空宏（libstdc++ release 构建的语义）。
#undef CXX14_DEBUG_PEDASSERT
#define CXX14_DEBUG_PEDASSERT(COND) ((void)0)
#undef __glibcxx_assert
#define __glibcxx_assert(COND) ((void)0)

// GCC 的「概念检查」在标准库里是空宏；调用处实参含逗号，必须用可变参数宏。
// 定义隔离在 <cxx14/detail/ext_shim_variadic.hpp>（system_header）里：
// -std=c++98 -pedantic 会对变参宏**定义**告警，而 GCC 4.4 不支持
// #pragma GCC diagnostic，无法就地屏蔽。
#include <cxx14/detail/ext_shim_variadic.hpp>

// GCC 头里的异常宏（<bits/c++config.h> 定义）；C++98 用最直接的等价写法。
#ifndef __try
# define __try try
#endif
#ifndef __catch
# define __catch(EXC) catch (EXC)
#endif
#ifndef __throw_exception_again
# define __throw_exception_again throw
#endif

// RTTI 能力：优先沿用 compiler.hpp 的探测结果（MSVC/clang-cl 用 _CPPRTTI，
// GCC/Clang 用 __GXX_RTTI）；本文件不再无条件覆盖——MSVC 上 __GXX_RTTI 永不
// 定义，旧写法会把 compiler.hpp 已探测出的 1 覆盖成 0，使 typeid 路径
// （get_deleter / function 的 target 等）在 /GR 默认开启时被误关。
// 仅在尚未定义时兜底探测。-fno-rtti 时必须走无 RTTI 分支（58594-no-rtti /
// 42019）。不用 __cpp_rtti 作开关：它是编译器/libstdc++ 的内建宏，#undef 会被
// -Wbuiltin-macro-redefined 告警。
#ifndef CXX14_HAS_RTTI
# if defined(__GXX_RTTI) || defined(_CPPRTTI)
#  define CXX14_HAS_RTTI 1
# else
#  define CXX14_HAS_RTTI 0
# endif
#endif

// GCC 的线程能力探测宏；本移植的锁后端总是可用（atomic.hpp 自旋锁）。
#ifndef CXX14_GTHREADS
# define CXX14_GTHREADS 1
#endif

// C++98 没有 nullptr 关键字，但 nullptr 在 C++98 里是合法标识符：
// 用宏把它映射成空指针常量，这样 GCC 原文里的 nullptr 行可以原样保留。
#if __cplusplus < 201103L
// 宿主标准库可能已在 C++98/C++03 模式下把 nullptr 定义成宏（libc++ 的
// <__config> 会做 `#define nullptr __nullptr`）；此时不覆盖，GCC 原文里的
// nullptr 令牌会展开成宿主的空指针关键字/宏，语义等价。
# ifndef nullptr
#  define nullptr 0
# endif
// C++98 没有 final：定义成空宏，GCC 原文的 `class X final : public Y` 行可原样保留。
# ifndef final
#  define final
# endif
#endif
#endif // CXX14_EXT_SHIM_ACTIVE

// ===========================================================================
// 1. shim 正文（同一 TU 内只定义一次）
// ===========================================================================
#ifndef _CXX14_EXT_SHIM_HPP
#define _CXX14_EXT_SHIM_HPP 1

namespace cxx14
{

// 供 cxx14::std 里的 using/别名使用的前置声明。
// 若 <cxx14/memory/memory.hpp> 已先包含，cxx14::allocator 是
// detail::container::allocator 的顶层 using 实体（规范面），此处不得再声明/定义
// 同名 class（模块级包含顺序契约，见兼容说明 §10）。
#ifndef _CXX14_MEMORY_ALLOCATOR_HPP
template<typename _Tp> class allocator;
#endif
template<typename _Tp> struct less;
template<typename _Tp> struct hash;
template<typename _Alloc> class __allocated_ptr;

// ---------------------------------------------------------------------------
// 2. 自研基础件（供上面的 shim 使用；不暴露给智能指针源码）
// ---------------------------------------------------------------------------
namespace _Sp_impl
{

// 最简 C++98 分配器（替代 std::allocator，不 include <memory>）。
// ---------------------------------------------------------------------------
// 扩展对齐（over-aligned）分配助手。
// C++98 的 ::operator new / malloc 只保证基础对齐（x86-64 上 16 字节）；
// 对齐要求高于基础对齐的类型（如 __attribute__((aligned(64))) 的用户类型）
// 若直接 new 会得到错位地址，是 UB（UBSan -fsanitize=alignment 可检出）。
// make_shared/allocate_shared 把用户对象就地放进控制块，控制块的类型对齐
// 等于用户类型的对齐，因此这里给 _Sp_default_allocator 增加按需手工对齐：
// 只对 CXX14_ALIGNOF(_Tp) > 基础对齐的类型走 malloc + 手工对齐路径，其它类型
// 仍走原来的 ::operator new，行为/开销不变。
// ---------------------------------------------------------------------------
inline std::size_t
_Sp_default_alignment()
{ return CXX14_ALIGNOF(long double); }

inline void*
_Sp_aligned_alloc(std::size_t __bytes, std::size_t __align)
{
  // 多要 __align 字节 + 一个指针槽：把原始 malloc 指针藏在返回地址前。
  void* __raw = std::malloc(__bytes + __align + sizeof(void*));
  if (__raw == 0)
    throw std::bad_alloc();
  std::size_t __p = reinterpret_cast<std::size_t>(__raw) + sizeof(void*);
  std::size_t __aligned = (__p + (__align - 1)) & ~(__align - 1);
  *reinterpret_cast<void**>(__aligned - sizeof(void*)) = __raw;
  return reinterpret_cast<void*>(__aligned);
}

inline void
_Sp_aligned_free(void* __p)
{ std::free(*reinterpret_cast<void**>(static_cast<char*>(__p) - sizeof(void*))); }

template<typename _Tp>
class _Sp_default_allocator
{
public:
  typedef _Tp             value_type;
  typedef std::size_t     size_type;
  typedef std::ptrdiff_t  difference_type;
  typedef _Tp*            pointer;
  typedef const _Tp*      const_pointer;
  typedef _Tp&            reference;
  typedef const _Tp&      const_reference;

  template<typename _Up>
  struct rebind
  {
    typedef _Sp_default_allocator<_Up> other;
  };

  _Sp_default_allocator() { }
  _Sp_default_allocator(const _Sp_default_allocator&) { }

  template<typename _Up>
  _Sp_default_allocator(const _Sp_default_allocator<_Up>&) { }

  pointer
  allocate(size_type __n, const void* = 0)
  {
    // 扩展对齐类型（见上）：C++98 的 operator new 不保证 > 基础的地址对齐。
    if (CXX14_ALIGNOF(_Tp) > _Sp_default_alignment())
      return static_cast<pointer>(_Sp_aligned_alloc(__n * sizeof(_Tp),
                                                    CXX14_ALIGNOF(_Tp)));
    return static_cast<pointer>(::operator new(__n * sizeof(_Tp)));
  }

  void
  deallocate(pointer __p, size_type)
  {
    if (CXX14_ALIGNOF(_Tp) > _Sp_default_alignment())
      _Sp_aligned_free(__p);
    else
      ::operator delete(__p);
  }

  size_type
  max_size() const
  {
    return size_type(-1) / sizeof(_Tp);
  }
};

template<>
class _Sp_default_allocator<void>
{
public:
  typedef void value_type;

  template<typename _Up>
  struct rebind
  {
    typedef _Sp_default_allocator<_Up> other;
  };
};

// 对齐缓冲区（替代 __gnu_cxx::__aligned_buffer 的存储部分）。
// 按 CXX14_ALIGNOF(_Tp) 强制对齐（扩展对齐类型也支持），配合 _Sp_default_allocator
// 的扩展对齐分配即可让 make_shared<over-aligned T> 得到正确对齐的对象。
// 强制对齐标记：sizeof=对齐值、对象地址满足 CXX14_ALIGNOF(_Tp) 对齐要求。
template<typename _Tp>
struct CXX14_ALIGNAS(CXX14_ALIGNOF(_Tp)) _Sp_aligned_marker
{
  char _M_c;
};

template<typename _Tp>
struct _Sp_aligned_buffer
{
  union _Storage
  {
    char        _M_bytes[sizeof(_Tp)];
    long double _M_align_long_double;
    double      _M_align_double;
    void*       _M_align_pointer;
    long        _M_align_long;
    // 关键：让 union/结构体的对齐 ≥ CXX14_ALIGNOF(_Tp)（含 over-aligned 类型）。
    _Sp_aligned_marker<_Tp> _M_align_marker;
  };

  _Storage _M_storage;

  void*
  _M_addr()
  { return &_M_storage; }

  const void*
  _M_addr() const
  { return &_M_storage; }

  _Tp*
  _M_ptr()
  { return static_cast<_Tp*>(_M_addr()); }

  const _Tp*
  _M_ptr() const
  { return static_cast<const _Tp*>(_M_addr()); }
};

// _Sp_locker（shared_ptr_atomic.hpp）用的自旋锁池：按地址散列，64 把。
// 用类模板静态成员实现「头文件里只定义一次」的池（模板静态成员允许在头文件
// 定义，动态初始化发生在 main 之前）。
template<typename _Tag>
struct _Sp_lock_pool
{
  enum { _S_count = 64 };

  static spinlock _S_locks[_S_count];

  static unsigned char
  _S_key(const void* __p)
  {
    std::size_t __i = reinterpret_cast<std::size_t>(__p) >> 4;
    return static_cast<unsigned char>(__i & (_S_count - 1));
  }

  static spinlock&
  _S_lock(unsigned char __key)
  { return _S_locks[__key]; }
};

template<typename _Tag>
spinlock _Sp_lock_pool<_Tag>::_S_locks[_Sp_lock_pool<_Tag>::_S_count];

struct _Sp_lock_pool_tag { };
typedef _Sp_lock_pool<_Sp_lock_pool_tag> _Sp_lock_pool_t;

} // namespace _Sp_impl

// ---------------------------------------------------------------------------
// 3. cxx14::std —— GCC 原文 `std::` 限定名的 C++98 等价物
// ---------------------------------------------------------------------------
// 注意：这里定义的是 cxx14 内部的子命名空间 std，而非全局 ::std。
// GCC 原文（已整体放进 namespace cxx14）里的 `std::xxx` 会先找到它。
namespace std
{

// 真实标准库里 C++98 就有的名字，直接 using 导入。
using ::std::size_t;
using ::std::ptrdiff_t;
using ::std::exception;
// C++98 <exception> 的其余名字：其它域的移植头（error/exception.hpp 等）
// 在 namespace cxx14 内 `using std::xxx` 会先找到本 shim，故须齐备，
// 否则「先包含 smart_ptr 再包含伞头/错误头」的头序会失败（包含顺序门禁）。
using ::std::bad_exception;
using ::std::terminate;
using ::std::terminate_handler;
using ::std::set_terminate;
using ::std::type_info;
using ::std::bad_alloc;
using ::std::nothrow;
using ::std::nothrow_t;
using ::std::less;

// GCC 6.4 原文的 _Sp_less/_Sp_owner_less 继承 binary_function。C++11 起
// std::binary_function 被弃用（C++17 起移除），用户以 C++11/14/17 编译本库
// 会触发 -Wdeprecated-declarations。这里在 C++11+ 模式改用等价的本地定义
// （成员 typedef 与原 std::binary_function 完全一致），C++98 保持原语义。
#if __cplusplus >= 201103L
template<typename _Arg1, typename _Arg2, typename _Result>
  struct binary_function
  {
    typedef _Arg1 first_argument_type;
    typedef _Arg2 second_argument_type;
    typedef _Result result_type;
  };
#else
using ::std::binary_function;
#endif
using ::std::swap;
using ::std::basic_ostream;
using ::std::char_traits;

// std::remove_cv：no-RTTI 的 make_shared 分支（__traits::rebind_traits）用到。
using ::cxx14::remove_cv;

// std::remove_const：C++98 的 <functional> 没有它，用自研 type_traits 等价物。
template<typename _Tp>
struct remove_const
{
  typedef typename ::cxx14::remove_const<_Tp>::type type;
};

// GCC 原文 __make_shared 里写 std::allocator<_Tp_nc>；把它指到自研分配器。
using ::cxx14::allocator;

// std::add_lvalue_reference / std::remove_const 的等价物（GCC 原文 operator* /
// __make_shared 里用到；C++98 <functional> 没有它们）。
using ::cxx14::add_lvalue_reference;

// std::move / std::forward：C++98 没有移动语义，这里给「恒等转发」，
// 供 GCC 原文里 std::move(deleter)/std::move(allocator) 这类行原样保留
// （拷贝语义完全够用）。shared_ptr 自身的移动由 cxx14::tag 实现。
template<typename _Tp>
inline const _Tp&
move(const _Tp& __x)
{ return __x; }

template<typename _Tp>
inline
typename ::cxx14::remove_reference<_Tp>::type&
forward(typename ::cxx14::remove_reference<_Tp>::type& __x)
{ return __x; }

// std::hash<T*>：C++98 没有 std::hash，这里给指针一个与 libstdc++ 一致语义的
// 哈希（对地址做 reinterpret_cast）。GCC 原文的 hash 特化体里用到它。
template<typename _Tp>
struct hash;

template<typename _Tp>
struct hash<_Tp*>
{
  std::size_t
  operator()(_Tp* __p) const
  { return reinterpret_cast<std::size_t>(__p); }
};

// std::common_type<_Tp1*, _Tp2*>：GCC 的 operator< 用它把两个指针统一到公共
// 类型再比较。C++98 没有 common_type；同型保留原指针类型（配合 std::less
// 得到与 libstdc++ 完全一致的全序），异型退化为 const void*（仍是一个合法的
// 严格弱序，用于容器比较足够）。
template<typename _Tp1, typename _Tp2>
struct common_type;

template<typename _Tp>
struct common_type<_Tp*, _Tp*>
{
  typedef _Tp* type;
};

template<typename _Tp1, typename _Tp2>
struct common_type<_Tp1*, _Tp2*>
{
  typedef const void* type;
};

// std::__addressof：绕过用户重载 operator&（GCC 原文 get_deleter 用）。
template<typename _Tp>
inline _Tp*
__addressof(_Tp& __r)
{
  return reinterpret_cast<_Tp*>(
      &const_cast<char&>(reinterpret_cast<const volatile char&>(__r)));
}

// std::__allocate_guarded：分配 1 个元素并交给 __allocated_ptr 守卫。
template<typename _Alloc>
inline ::cxx14::__allocated_ptr<_Alloc>
__allocate_guarded(_Alloc& __a)
{
  return ::cxx14::__allocated_ptr<_Alloc>(__a, __a.allocate(1));
}

} // namespace std

// ---------------------------------------------------------------------------
// 4. cxx14::__gnu_cxx —— libstdc++ 扩展设施的 C++98 等价物
// ---------------------------------------------------------------------------
namespace __gnu_cxx
{

// GCC: bits/atomicity.h 里 typedef int _Atomic_word（全局名字空间）。
// 这里放到 cxx14::__gnu_cxx，并在 cxx14 顶层同样 typedef 一次。
typedef int _Atomic_word;

// GCC: bits/concurrence.h 的锁策略。
enum _Lock_policy { _S_single, _S_mutex, _S_atomic };

static const _Lock_policy __default_lock_policy = _S_atomic;

// 计数原语的 C++98 后端：atomic.hpp 的 __atomic_*/__sync_*/锁三档。
// 语义：__atomic_add_dispatch 后置加；__exchange_and_add_dispatch 返回旧值。
// T1 单序政策（task-54）：fetch_add 无 order 形参，语义固定 seq_cst。
inline void
__atomic_add_dispatch(_Atomic_word* __p, int __v)
{
  (void)detail::atomic_ops<detail::selected_backend<_Atomic_word>::value,
                   _Atomic_word>::fetch_add(__p, static_cast<_Atomic_word>(__v));
}

inline _Atomic_word
__exchange_and_add_dispatch(_Atomic_word* __p, int __v)
{
  return detail::atomic_ops<detail::selected_backend<_Atomic_word>::value,
                            _Atomic_word>::fetch_add(
      __p, static_cast<_Atomic_word>(__v));
}

// GCC: __gnu_cxx::__mutex（bits/concurrence.h）。本移植用 cxx14::spinlock 实现。
class __mutex
{
public:
  __mutex() { }
  ~__mutex() { }

  void lock() { _M_lock.lock(); }
  void unlock() { _M_lock.unlock(); }

private:
  __mutex(const __mutex&);
  __mutex& operator=(const __mutex&);

  ::cxx14::spinlock _M_lock;
};

// GCC: __gnu_cxx::__scoped_lock（bits/concurrence.h）。
class __scoped_lock
{
public:
  explicit __scoped_lock(__mutex& __m) : _M_mutex(__m) { _M_mutex.lock(); }
  ~__scoped_lock() { _M_mutex.unlock(); }

private:
  __scoped_lock(const __scoped_lock&);
  __scoped_lock& operator=(const __scoped_lock&);

  __mutex& _M_mutex;
};

// GCC: __gnu_cxx::__aligned_buffer（ext/aligned_buffer.h）。
// 用 cxx14 内部的对齐缓冲区实现，提供 GCC 原文用到的 _M_ptr()。
template<typename _Tp>
class __aligned_buffer : private _Sp_impl::_Sp_aligned_buffer<_Tp>
{
public:
  _Tp*
  _M_ptr()
  { return _Sp_impl::_Sp_aligned_buffer<_Tp>::_M_ptr(); }

  const _Tp*
  _M_ptr() const
  { return _Sp_impl::_Sp_aligned_buffer<_Tp>::_M_ptr(); }
};

} // namespace __gnu_cxx

// ---------------------------------------------------------------------------
// 5. cxx14 顶层的等价设施（GCC 原文里的无前缀名字）
// ---------------------------------------------------------------------------

typedef ::cxx14::__gnu_cxx::_Atomic_word _Atomic_word;

// GCC 原文（shared_ptr_base.h）用 using 把锁策略引入 cxx14；这里集中声明一次，
// 移植版正文无需再重复（重复的 using-declaration 是不允许的）。
using ::cxx14::__gnu_cxx::_Lock_policy;
using ::cxx14::__gnu_cxx::__default_lock_policy;
using ::cxx14::__gnu_cxx::_S_single;
using ::cxx14::__gnu_cxx::_S_mutex;
using ::cxx14::__gnu_cxx::_S_atomic;

#if __cplusplus >= 201103L
using ::std::nullptr_t;
#else
// C++98 没有 nullptr_t/std::nullptr_t。这里用「专用标记类型」而不是 void*：
// 只有空指针常量 0/NULL 能转换到 _Sp_nullptr_t*，任意对象指针（如 (void*)x）
// 都不能，避免 shared_ptr<T> p = (void*)ptr; 这类错误被当成“空指针”接受。
struct _Sp_nullptr_t;
typedef _Sp_nullptr_t* nullptr_t;
#endif

using ::std::size_t;
using ::std::ptrdiff_t;

// 同上：C++11+ 用本地等价物，避免 std::binary_function 的弃用告警。
#if __cplusplus >= 201103L
template<typename _Arg1, typename _Arg2, typename _Result>
  struct binary_function
  {
    typedef _Arg1 first_argument_type;
    typedef _Arg2 second_argument_type;
    typedef _Result result_type;
  };
#else
using ::std::binary_function;
#endif

// reference_wrapper 已移至 <cxx14/detail/function_base.hpp>（functional 模块唯一实现）。

// GCC 原文里无前缀的 conditional / is_reference / remove_reference。
using ::cxx14::conditional;
using ::cxx14::is_reference;
using ::cxx14::remove_reference;

// cxx14::less 已移至 <cxx14/detail/function_base.hpp>（functional 模块唯一实现，
// 含 C++14 透明形态 less<void>）。

// GCC 原文对 shared_ptr 的 std::hash 偏特化（这里对应 cxx14::hash）。
template<typename _Tp>
struct hash;

// GCC: <bits/functional_hash.h> 的 __hash_base。
template<typename _Result, typename _Arg>
struct __hash_base
{
  typedef _Result result_type;
  typedef _Arg    argument_type;
};

// GCC: <bits/allocator.h> 的 allocator<T>。C++98 语义：rebind/allocate/
// deallocate/转换构造（不依赖 <memory>，由自研分配器提供）。
// 若 memory 模块已先包含（cxx14::allocator 已是 detail::container::allocator
// 的 using 实体），跳过本兼容层定义，直接复用规范面。
#ifndef _CXX14_MEMORY_ALLOCATOR_HPP
template<typename _Tp>
class allocator : public _Sp_impl::_Sp_default_allocator<_Tp>
{
public:
  template<typename _Up>
  struct rebind
  {
    typedef allocator<_Up> other;
  };

  allocator() : _Sp_impl::_Sp_default_allocator<_Tp>() { }
  allocator(const allocator& __o)
  : _Sp_impl::_Sp_default_allocator<_Tp>(__o) { }

  template<typename _Up>
  allocator(const allocator<_Up>&) { }
};

template<>
class allocator<void> : public _Sp_impl::_Sp_default_allocator<void>
{
public:
  template<typename _Up>
  struct rebind
  {
    typedef allocator<_Up> other;
  };
};
#endif // _CXX14_MEMORY_ALLOCATOR_HPP

// GCC: <bits/alloc_traits.h> 的 allocator_traits，本移植只提供用到的钩子。

// C++98 分配器可以自带 construct/destroy 成员（SGI 风格，LWG2070 依赖它来访问
// 私有构造/析构）。C++98 无法做表达式 SFINAE 探测，这里用类型关系判断：
// 「派生自 std::allocator<T>、但不是 std::allocator<T> 本身」的分配器视为
// 自带钩子的传统 C++98 分配器，直接调用其 construct/destroy；其余（包括
// std::allocator 本身和本移植的 cxx14::allocator）退回 placement new / 显式
// 析构，语义与 GCC 6.4 allocator_traits 的默认路径一致。
template<typename _Alloc, typename _Tp>
struct _Sp_alloc_custom_hooks
{
  // value_type 可能是 const T（make_shared<const T>）；std::allocator<const T>
  // 在很老的 libstdc++（如 GCC 4.4）上会实例化失败，所以去掉 cv 再比较。
  typedef typename remove_cv<_Tp>::type _Tp_nc;
  enum {
    value = is_base_of< ::std::allocator<_Tp_nc>, _Alloc >::value
	    && !is_same< ::std::allocator<_Tp_nc>, _Alloc >::value
  };
};

template<bool _B> struct _Sp_bool_tag { };

template<typename _Alloc, typename _Tp>
inline void
_Sp_alloc_construct(_Alloc& __a, _Tp* __p, _Sp_bool_tag<true>)
{ __a.construct(__p); }

template<typename _Alloc, typename _Tp>
inline void
_Sp_alloc_construct(_Alloc&, _Tp* __p, _Sp_bool_tag<false>)
{ ::new ((void*)__p) _Tp(); }

template<typename _Alloc, typename _Tp, typename _A1>
inline void
_Sp_alloc_construct(_Alloc& __a, _Tp* __p, const _A1& __a1, _Sp_bool_tag<true>)
{ __a.construct(__p, __a1); }

template<typename _Alloc, typename _Tp, typename _A1>
inline void
_Sp_alloc_construct(_Alloc&, _Tp* __p, const _A1& __a1, _Sp_bool_tag<false>)
{ ::new ((void*)__p) _Tp(__a1); }

template<typename _Alloc, typename _Tp, typename _A1, typename _A2>
inline void
_Sp_alloc_construct(_Alloc& __a, _Tp* __p, const _A1& __a1, const _A2& __a2,
		    _Sp_bool_tag<true>)
{ __a.construct(__p, __a1, __a2); }

template<typename _Alloc, typename _Tp, typename _A1, typename _A2>
inline void
_Sp_alloc_construct(_Alloc&, _Tp* __p, const _A1& __a1, const _A2& __a2,
		    _Sp_bool_tag<false>)
{ ::new ((void*)__p) _Tp(__a1, __a2); }

template<typename _Alloc, typename _Tp, typename _A1, typename _A2,
	 typename _A3>
inline void
_Sp_alloc_construct(_Alloc& __a, _Tp* __p, const _A1& __a1, const _A2& __a2,
		    const _A3& __a3, _Sp_bool_tag<true>)
{ __a.construct(__p, __a1, __a2, __a3); }

template<typename _Alloc, typename _Tp, typename _A1, typename _A2,
	 typename _A3>
inline void
_Sp_alloc_construct(_Alloc&, _Tp* __p, const _A1& __a1, const _A2& __a2,
		    const _A3& __a3, _Sp_bool_tag<false>)
{ ::new ((void*)__p) _Tp(__a1, __a2, __a3); }

template<typename _Alloc, typename _Tp, typename _A1, typename _A2,
	 typename _A3, typename _A4>
inline void
_Sp_alloc_construct(_Alloc& __a, _Tp* __p, const _A1& __a1, const _A2& __a2,
		    const _A3& __a3, const _A4& __a4, _Sp_bool_tag<true>)
{ __a.construct(__p, __a1, __a2, __a3, __a4); }

template<typename _Alloc, typename _Tp, typename _A1, typename _A2,
	 typename _A3, typename _A4>
inline void
_Sp_alloc_construct(_Alloc&, _Tp* __p, const _A1& __a1, const _A2& __a2,
		    const _A3& __a3, const _A4& __a4, _Sp_bool_tag<false>)
{ ::new ((void*)__p) _Tp(__a1, __a2, __a3, __a4); }

/* 5~8 元：本库 make_shared/allocate_shared 从 4 元补到 8 元后，
   allocator_traits::construct 也要跟着扩到同元数（LWG 2070：分配器钩子路径
   不能只覆盖 0~4 元，否则 5 元以上就地构造没有匹配重载）。
   形态与上面 0~4 元逐项一致：true = 传统 C++98 分配器自带 construct，
   false = placement new 默认路径。 */
template<typename _Alloc, typename _Tp, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
inline void
_Sp_alloc_construct(_Alloc& __a, _Tp* __p, const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5,
                    _Sp_bool_tag<true>)
{ __a.construct(__p, __a1, __a2, __a3, __a4, __a5); }

template<typename _Alloc, typename _Tp, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
inline void
_Sp_alloc_construct(_Alloc&, _Tp* __p, const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5,
                    _Sp_bool_tag<false>)
{ ::new ((void*)__p) _Tp(__a1, __a2, __a3, __a4, __a5); }

template<typename _Alloc, typename _Tp, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
inline void
_Sp_alloc_construct(_Alloc& __a, _Tp* __p, const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6,
                    _Sp_bool_tag<true>)
{ __a.construct(__p, __a1, __a2, __a3, __a4, __a5, __a6); }

template<typename _Alloc, typename _Tp, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
inline void
_Sp_alloc_construct(_Alloc&, _Tp* __p, const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6,
                    _Sp_bool_tag<false>)
{ ::new ((void*)__p) _Tp(__a1, __a2, __a3, __a4, __a5, __a6); }

template<typename _Alloc, typename _Tp, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
inline void
_Sp_alloc_construct(_Alloc& __a, _Tp* __p, const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6, const _A7& __a7,
                    _Sp_bool_tag<true>)
{ __a.construct(__p, __a1, __a2, __a3, __a4, __a5, __a6, __a7); }

template<typename _Alloc, typename _Tp, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
inline void
_Sp_alloc_construct(_Alloc&, _Tp* __p, const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6, const _A7& __a7,
                    _Sp_bool_tag<false>)
{ ::new ((void*)__p) _Tp(__a1, __a2, __a3, __a4, __a5, __a6, __a7); }

template<typename _Alloc, typename _Tp, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
inline void
_Sp_alloc_construct(_Alloc& __a, _Tp* __p, const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6, const _A7& __a7, const _A8& __a8,
                    _Sp_bool_tag<true>)
{ __a.construct(__p, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8); }

template<typename _Alloc, typename _Tp, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
inline void
_Sp_alloc_construct(_Alloc&, _Tp* __p, const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6, const _A7& __a7, const _A8& __a8,
                    _Sp_bool_tag<false>)
{ ::new ((void*)__p) _Tp(__a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8); }

template<typename _Alloc, typename _Tp>
inline void
_Sp_alloc_destroy(_Alloc& __a, _Tp* __p, _Sp_bool_tag<true>)
{ __a.destroy(__p); }

template<typename _Alloc, typename _Tp>
inline void
_Sp_alloc_destroy(_Alloc&, _Tp* __p, _Sp_bool_tag<false>)
{ __p->~_Tp(); }

// GCC: <bits/allocated_ptr.h> 的 __alloc_rebind。GCC 里它是 alias template（直接
// 等于 rebind 后的分配器）；C++98 没有 alias template，改成一个派生类：它
// 「就是」rebind 后的分配器，并提供从原分配器转换的构造函数，使用处的
// `__alloc_rebind<A, T>` 写法保持不变。
//
// 若 memory 模块已先包含，cxx14 顶层的 allocator_traits / __alloc_rebind /
// __alloc_rebind_traits 已是 detail::container / detail::memory 规范面的
// using 实体，本兼容层不再重复定义（模块级包含顺序契约）。
template<typename _Alloc, typename _Up>
class _Sp_alloc_rebind : public _Alloc::template rebind<_Up>::other
{
  typedef typename _Alloc::template rebind<_Up>::other _Base;

public:
  _Sp_alloc_rebind() : _Base() { }

  template<typename _Other>
  _Sp_alloc_rebind(const _Other& __a) : _Base(__a) { }
};

// rebind 后的 allocator_traits（GCC: allocator_traits<A>::rebind_traits<U>）；
// 定义放在 allocator_traits 之后（它要派生自 allocator_traits<rebind_alloc>）。
// 若 memory 模块已先包含，allocator_traits / __alloc_rebind_traits 已是
// detail::memory 规范面的 using 实体，本兼容层整体跳过（模块级包含顺序契约）。
#ifndef _CXX14_MEMORY_ALLOCATOR_HPP
template<typename _Alloc, typename _Tp>
struct __alloc_rebind_traits;

template<typename _Alloc>
struct allocator_traits
{
  // GCC: <bits/alloc_traits.h> 的 rebind_traits（no-RTTI 的 make_shared 路径用）。
  template<typename _Tp>
  struct rebind_traits : __alloc_rebind_traits<_Alloc, _Tp>
  { };

  typedef _Alloc allocator_type;

  static typename _Alloc::value_type*
  allocate(_Alloc& __a, std::size_t __n)
  { return __a.allocate(__n); }

  static void
  deallocate(_Alloc& __a, typename _Alloc::value_type* __p, std::size_t __n)
  { __a.deallocate(__p, __n); }

  template<typename _Tp>
  static void
  destroy(_Alloc& __a, _Tp* __p)
  {
    _Sp_alloc_destroy(__a, __p,
        _Sp_bool_tag<_Sp_alloc_custom_hooks<_Alloc, _Tp>::value>());
  }

  template<typename _Tp>
  static void
  construct(_Alloc& __a, _Tp* __p)
  {
    _Sp_alloc_construct(__a, __p,
        _Sp_bool_tag<_Sp_alloc_custom_hooks<_Alloc, _Tp>::value>());
  }

  template<typename _Tp, typename _A1>
  static void
  construct(_Alloc& __a, _Tp* __p, const _A1& __a1)
  {
    _Sp_alloc_construct(__a, __p, __a1,
        _Sp_bool_tag<_Sp_alloc_custom_hooks<_Alloc, _Tp>::value>());
  }

  template<typename _Tp, typename _A1, typename _A2>
  static void
  construct(_Alloc& __a, _Tp* __p, const _A1& __a1, const _A2& __a2)
  {
    _Sp_alloc_construct(__a, __p, __a1, __a2,
        _Sp_bool_tag<_Sp_alloc_custom_hooks<_Alloc, _Tp>::value>());
  }

  template<typename _Tp, typename _A1, typename _A2, typename _A3>
  static void
  construct(_Alloc& __a, _Tp* __p, const _A1& __a1, const _A2& __a2,
            const _A3& __a3)
  {
    _Sp_alloc_construct(__a, __p, __a1, __a2, __a3,
        _Sp_bool_tag<_Sp_alloc_custom_hooks<_Alloc, _Tp>::value>());
  }

  /* 5~8 元（P1：make_shared/allocate_shared 4->8 元后同步扩构造钩子）。 */
  template<typename _Tp, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
  static void
  construct(_Alloc& __a, _Tp* __p, const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5)
  {
    _Sp_alloc_construct(__a, __p, __a1, __a2, __a3, __a4, __a5,
        _Sp_bool_tag<_Sp_alloc_custom_hooks<_Alloc, _Tp>::value>());
  }

  template<typename _Tp, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
  static void
  construct(_Alloc& __a, _Tp* __p, const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6)
  {
    _Sp_alloc_construct(__a, __p, __a1, __a2, __a3, __a4, __a5, __a6,
        _Sp_bool_tag<_Sp_alloc_custom_hooks<_Alloc, _Tp>::value>());
  }

  template<typename _Tp, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
  static void
  construct(_Alloc& __a, _Tp* __p, const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6, const _A7& __a7)
  {
    _Sp_alloc_construct(__a, __p, __a1, __a2, __a3, __a4, __a5, __a6, __a7,
        _Sp_bool_tag<_Sp_alloc_custom_hooks<_Alloc, _Tp>::value>());
  }

  template<typename _Tp, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
  static void
  construct(_Alloc& __a, _Tp* __p, const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6, const _A7& __a7, const _A8& __a8)
  {
    _Sp_alloc_construct(__a, __p, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8,
        _Sp_bool_tag<_Sp_alloc_custom_hooks<_Alloc, _Tp>::value>());
  }

  template<typename _Tp, typename _A1, typename _A2, typename _A3,
           typename _A4>
  static void
  construct(_Alloc& __a, _Tp* __p, const _A1& __a1, const _A2& __a2,
            const _A3& __a3, const _A4& __a4)
  {
    _Sp_alloc_construct(__a, __p, __a1, __a2, __a3, __a4,
        _Sp_bool_tag<_Sp_alloc_custom_hooks<_Alloc, _Tp>::value>());
  }
};
template<typename _Alloc, typename _Tp>
struct __alloc_rebind_traits : allocator_traits<_Sp_alloc_rebind<_Alloc, _Tp> >
{ };
#endif // _CXX14_MEMORY_ALLOCATOR_HPP

template<typename _Alloc>
class __allocated_ptr
{
public:
  typedef typename _Alloc::value_type value_type;

  __allocated_ptr(_Alloc& __a, value_type* __p)
  : _M_alloc(__a), _M_ptr(__p)
  { }

  ~__allocated_ptr()
  {
    if (_M_ptr != 0)
      _M_alloc.deallocate(_M_ptr, 1);
  }

  value_type*
  get()
  { return _M_ptr; }

  __allocated_ptr&
  operator=(nullptr_t)
  {
    _M_ptr = 0;
    return *this;
  }

  // C++98 没有移动构造：GCC 用 `auto __guard = std::__allocate_guarded(__a);`
  // 从临时对象初始化，语义是“转移所有权”。这里给一个接管式构造函数，
  // 把源对象置空（仅在上述初始化场景使用；对应 GCC 的 __allocated_ptr 移动构造）。
  __allocated_ptr(const __allocated_ptr& __o)
  : _M_alloc(__o._M_alloc), _M_ptr(__o._M_ptr)
  { const_cast<__allocated_ptr&>(__o)._M_ptr = 0; }

private:
  __allocated_ptr& operator=(const __allocated_ptr&);

  _Alloc&     _M_alloc;
  value_type* _M_ptr;
};

// ---------------------------------------------------------------------------
// 6. 编译器 __atomic_* 内建名的 C++98 等价包装
// ---------------------------------------------------------------------------
// GCC 6.4 源码在 _Sp_counted_base 的特化里直接写 __atomic_load_n /
// __atomic_compare_exchange_n / __atomic_thread_fence。本移植在 cxx14 里定义
// 同名 inline 函数，让那些行原样保留。
//
// task-40 协同：有编译器 __atomic_* 内建时（GCC >= 4.7，如 g++-9）不再定义这
// 4 个 cxx14 顶层同名函数，让 GCC 源码里的名字直接解析到内建（避免类模板体
// 实例化时被同名模板劫持）。无内建（el6 g++ 4.4.7）时提供这 4 个包装。
//
// T1 单序政策（task-54）：本库已删除 `memory_order` 类型与全部 order 形参；
// 但 **保留 `int __order` 形参并忽略**——smart_ptr 的 GCC 原文 token
// （`__ATOMIC_ACQ_REL` 等编译器预定义常量）无需改写，保真度优先；所有原子
// 操作语义固定 seq_cst（包装内部不再把 __order 传下去）。
//
// 强制 LOCK 后端（CXX14_FORCE_LOCK_BACKEND）必须同样启用这 4 个包装：
// 此时引用计数增减经 __gnu_cxx::__atomic_add_dispatch/__exchange_and_add_dispatch
// 走 atomic_ops<lock>（自旋锁 + 锁内普通 load/store），而 _Sp_counted_base 的
// _M_get_use_count/_M_add_ref_lock 等行里的 __atomic_* token 若解析到**真正的
// 硬件内建**，就绕过了自旋锁 → 同一 _M_use_count 字上两套同步交错 → 丢更新
// → 控制块提前销毁（heap-use-after-free）。因此 LOCK 后端下整体接管这些 token，
// 让 smart_ptr 的所有原子访问统一走 atomic_ops<selected_backend>（= 锁池）。
// 实测：修复前 shared_atomic_stress_test FORCE_LOCK 20/20 崩，修复后四后端
// （默认/ATOMIC/SYNC/LOCK）全部通过。
#if !CXX14_HAS_ATOMIC_BUILTINS || defined(CXX14_FORCE_LOCK_BACKEND)
inline void
__atomic_thread_fence(int __order)
{
  // 单一 seq_cst 下全屏障；保留 int 形参以匹配调用点 token（见上）。
  (void)__order;
#if defined(_MSC_VER)
  cxx14::detail::msvc_atomic::thread_fence();
#elif CXX14_HAS_SYNC_BUILTINS
  __sync_synchronize();
#else
  __asm__ __volatile__("" ::: "memory");
#endif
}

template<typename _Tp>
inline _Tp
__atomic_load_n(const _Tp* __p, int __order)
{
  (void)__order;
  return detail::atomic_ops<detail::selected_backend<_Tp>::value, _Tp>::load(__p);
}

template<typename _Tp>
inline void
__atomic_store_n(_Tp* __p, _Tp __v, int __order)
{
  (void)__order;
  detail::atomic_ops<detail::selected_backend<_Tp>::value, _Tp>::store(__p, __v);
}

template<typename _Tp>
inline bool
__atomic_compare_exchange_n(_Tp* __p, _Tp* __expected, _Tp __desired,
                            bool __weak, int __succ, int __fail)
{
  // __weak：GCC 的 weak 版允许伪失败，本实现不主动制造伪失败（合法）。
  (void)__weak;
  (void)__succ;
  (void)__fail;
  return detail::atomic_ops<detail::selected_backend<_Tp>::value, _Tp>::
      compare_exchange(__p, *__expected, __desired);
}

#endif // !CXX14_HAS_ATOMIC_BUILTINS || CXX14_FORCE_LOCK_BACKEND

// GCC: <bits/gthr.h> 的 __gthread_active_p。本移植的原子访问用自旋锁串行化，
// 视为“线程已启用”。
inline int
__gthread_active_p()
{ return 1; }

} // namespace cxx14


#endif // _CXX14_EXT_SHIM_HPP
