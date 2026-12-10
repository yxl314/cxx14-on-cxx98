// cxx14/detail/platform/support/ext_shim.hpp —— 让 GCC 6.4 libstdc++ 源码行
// 「原样保留」的 C++98 兼容层
//
// 本项目直接在 GCC 6.4 源码上动刀，能逐字保留的行尽量逐字保留，只替换 C++98 里
// 不存在的东西。本头集中提供 GCC bits/shared_ptr*.h 依赖的三类设施的 C++98 等价物：
// libstdc++ 扩展（__gnu_cxx::_Atomic_word / _Lock_policy / __atomic_add_dispatch /
// __mutex / __scoped_lock / __aligned_buffer）、libstdc++ 内部名（__allocated_ptr /
// __alloc_rebind / __hash_base / allocator_traits / _GLIBCXX_* / __try / __catch /
// __glibcxx_assert 等）、标准设施（std::less / allocator / swap / nothrow /
// type_info / hash / common_type）。于是改造版头文件可以写与 GCC 原文一字不差的行，
// 如 `__gnu_cxx::__atomic_add_dispatch(&_M_use_count, 1);`。
//
// 实现：cxx14::__gnu_cxx（扩展设施）、cxx14 内嵌的子命名空间 std（GCC 原文 `std::`
// 限定名在 namespace cxx14 内解析到 shim，真实 std 名字用 using 导入；C++98 允许）、
// cxx14 顶层名字与宏（_GLIBCXX_*、__try/__catch、__glibcxx_assert 等的 C++98 映射）。
//
// 宏作用域（重要）：本头只负责 push + 定义，由配套的 ext_shim_end.hpp 在公开头末尾
// pop 恢复；push/pop 覆盖 GNU/Clang/MSVC（三者均支持 #pragma push_macro/pop_macro）。
// 公开头用 CXX14_EXT_SHIM_OWNER_* 标记自己是否拥有 shim，因此本头可嵌套包含、也可
// 单独包含；用户 TU 的宏状态保持一致。
//
// nullptr_t：用专用标记类型 _Sp_nullptr_t 的指针（不用 void*，否则
// shared_ptr<T> p = (void*)ptr; 这类错误代码会被当成“空指针”接受）：只有空指针常量
// 0/NULL 能转换过去；C++14 编译器下仍使用该 C++98 类型。
//
// 只允许 include C++98 标准头；不依赖 libstdc++ 内部头（<bits/...>）。

#ifndef CXX14_EXT_SHIM_BOOTSTRAP
#define CXX14_EXT_SHIM_BOOTSTRAP 1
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
#include <cxx14/detail/platform/compiler/atomicity.hpp>

// 函数对象基座（less / reference_wrapper 的唯一实现；与 functional 模块共享）
#include <cxx14/detail/platform/support/aligned_buffer.hpp>
#include <cxx14/detail/container/allocator.hpp>
#include <cxx14/detail/container/allocated_ptr.hpp>
#include <cxx14/detail/memory/allocator_traits.hpp>
#include <cxx14/detail/platform/support/function_base.hpp>
#include <cxx14/detail/platform/compiler/compiler.hpp>
#endif // CXX14_EXT_SHIM_BOOTSTRAP

// 0. 宏 shim（每次「拥有者」包含本头时执行一次；由 ext_shim_end.hpp 恢复）

#ifndef CXX14_EXT_SHIM_ACTIVE
#define CXX14_EXT_SHIM_ACTIVE 1
/* push/pop 必须覆盖 MSVC（19.51 支持 #pragma push_macro/pop_macro）：window 内临时
 * 定义的 shim 宏若不恢复，就会泄漏给下游 TU，故恢复路径覆盖 GNU/Clang/MSVC。纯
 * C++98 口径下不再把 nullptr/final 关键字映射成宏（GCC 原文对应 token 已改写为
 * C++98 等价物），push/pop 只覆盖 shim 自身宏。平台判定经 CXX14_COMPILER_* 归一化宏。 */
#if CXX14_COMPILER_GNU || CXX14_COMPILER_CLANG || CXX14_COMPILER_MSVC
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
#endif
// 1. libstdc++ / GCC 宏的 C++98 等价物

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
// 唯一定义见 detail/debug_pedassert.hpp（无 include guard 的宏负载头，
// 每次 shim 窗口重新给出 release 空定义；窗口结束由 ext_shim_end 的 pop_macro 恢复）。
#include <cxx14/detail/platform/support/debug_pedassert.hpp>
#undef __glibcxx_assert
#define __glibcxx_assert(COND) ((void)0)

// GCC 的「概念检查」在标准库里是空宏；调用处实参含逗号，必须用可变参数宏。
// 定义隔离在 <cxx14/detail/platform/support/ext_shim_variadic.hpp>（system_header）里：
// -std=c++98 -pedantic 会对变参宏**定义**告警，而 GCC 4.4 不支持
// #pragma GCC diagnostic，无法就地屏蔽。
#include <cxx14/detail/platform/support/ext_shim_variadic.hpp>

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

// RTTI 能力：平台层由 <cxx14/detail/platform/compiler/traits.hpp> 统一
// 探测（CXX14_HAS_RTTI / 业务头消费名 CXX14_COMPILER_HAS_RTTI），本文件不再
// 自行覆盖或兜底；-fno-rtti 时平台层给出 0，走无 RTTI 分支。

// GCC 的线程能力探测宏；本移植的锁后端总是可用（atomic.hpp 自旋锁）。
#ifndef CXX14_GTHREADS
# define CXX14_GTHREADS 1
#endif

// 纯 C++98 口径：GCC 原文里的 nullptr token 在移植阶段已改写为 C++98 空指针
// 常量 0 / cxx14::null_ptr 替身，本窗口不再映射 nullptr。
// C++98 没有 final：在窗口内无条件定义成空宏，GCC 原文
// `class X final : public Y` 行可逐字保留（窗口结束由 ext_shim_end pop 恢复，
// 不泄漏给下游 TU）。这是纯 C++98 词汇替身，C++14 编译器下窗口内同样按
// C++98 语义处理（与 nullptr token 改写一致）。
// clang 在 C++11+ 模式会对「宏隐藏关键字」发 -Wkeyword-macro（默认开启），
// 这里定点屏蔽定义行的告警（仅本窗口、仅 clang；C++98 模式不产生该告警）。
# if !CXX14_COMPILER_MSVC
#  if CXX14_COMPILER_CLANG
#   pragma clang diagnostic push
#   pragma clang diagnostic ignored "-Wkeyword-macro"
#  endif
#  ifndef final
#   define final
#  endif
#  if CXX14_COMPILER_CLANG
#   pragma clang diagnostic pop
#  endif
# endif
#endif // CXX14_EXT_SHIM_ACTIVE

// 1. shim 正文（同一 TU 内只定义一次）
#ifndef CXX14_EXT_SHIM_HPP
#define CXX14_EXT_SHIM_HPP 1

namespace cxx14
{

// allocator / allocator_traits / __allocated_ptr 的唯一实体在
// detail/container 与 detail/memory（容器/公开 memory 支撑层）。本文件只做
// 顶层 using（GCC 原文内部名的薄转发）；两种 include 顺序下
// cxx14::allocator / cxx14::allocator_traits 始终是同一类型。
using detail::container::allocator;
using detail::container::__alloc_rebind;
using detail::container::__alloc_rebind_traits;
using detail::container::__allocated_ptr;
using detail::container::__allocate_guarded;
using detail::memory::allocator_traits;

template<typename _Tp> struct less;
template<typename _Tp> struct hash;

// 2. 自研基础件（供上面的 shim 使用；不暴露给智能指针源码）
namespace _Sp_impl
{

// 对齐缓冲区（替代 __gnu_cxx::__aligned_buffer 的存储部分）。
// 统一复用 <detail/aligned_buffer.hpp>（底层规范 aligned_storage 的 1..256 对齐桶）；
// 只保留 _Sp_impl 命名空间的薄封装。
// over-aligned 类型仍按 CXX14_ALIGNOF(_Tp) 精确对齐；控制块由唯一 allocator
// 实体的扩展对齐分支分配。
template<typename _Tp>
struct _Sp_aligned_buffer : ::cxx14::detail::aligned_buffer<_Tp>
{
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

// 3. cxx14::std —— GCC 原文 `std::` 限定名的 C++98 等价物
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

// GCC 6.4 原文的 _Sp_less/_Sp_owner_less 继承 binary_function。纯 C++98 口径
// 统一使用本地定义（成员 typedef 与 std::binary_function 完全一致）：不依赖
// 宿主 std::binary_function（C++11 起弃用、C++17 起移除），C++98 与 C++14
// 编译器下都不产生弃用告警。
template<typename _Arg1, typename _Arg2, typename _Result>
  struct binary_function
  {
    typedef _Arg1 first_argument_type;
    typedef _Arg2 second_argument_type;
    typedef _Result result_type;
  };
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

} // namespace std

// 4. cxx14::__gnu_cxx —— libstdc++ 扩展设施的 C++98 等价物
namespace __gnu_cxx
{

// _Atomic_word 与 dispatch 的唯一实现在
// detail/platform/compiler/atomicity.hpp（dispatch 内部走 atomic_ops 单一后端）；
// 这里只把 libstdc++ 兼容名 using 到 cxx14::__gnu_cxx。
using ::cxx14::detail::platform::compiler::_Atomic_word;
using ::cxx14::detail::platform::compiler::__atomic_add_dispatch;
using ::cxx14::detail::platform::compiler::__exchange_and_add_dispatch;

// GCC: bits/concurrence.h 的锁策略。
enum _Lock_policy { _S_single, _S_mutex, _S_atomic };

static const _Lock_policy __default_lock_policy = _S_atomic;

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

// 5. cxx14 顶层的等价设施（GCC 原文里的无前缀名字）

// 顶层 cxx14::_Atomic_word 也是 atomicity.hpp 唯一实体的 using。
using ::cxx14::detail::platform::compiler::_Atomic_word;

// GCC 原文（shared_ptr_base.h）用 using 把锁策略引入 cxx14；这里集中声明一次，
// 移植版正文无需再重复（重复的 using-declaration 是不允许的）。
using ::cxx14::__gnu_cxx::_Lock_policy;
using ::cxx14::__gnu_cxx::__default_lock_policy;
using ::cxx14::__gnu_cxx::_S_single;
using ::cxx14::__gnu_cxx::_S_mutex;
using ::cxx14::__gnu_cxx::_S_atomic;

// 纯 C++98 的 nullptr_t 替身：用「专用标记类型」而不是 void*，只有空指针
// 常量 0/NULL 能转换到 _Sp_nullptr_t*，任意对象指针（如 (void*)x）都不能，
// 避免 shared_ptr<T> p = (void*)ptr; 这类错误被当成“空指针”接受。
// C++14 编译器下同样使用本 C++98 类型（语义保持 C++98：nullptr 关键字会
// 隐式转换成 _Sp_nullptr_t* 空指针，不改变类型身份）。
struct _Sp_nullptr_t;
typedef _Sp_nullptr_t* nullptr_t;

using ::std::size_t;
using ::std::ptrdiff_t;

// 同上：cxx14 顶层同样使用本地等价物（与 cxx14::std::binary_function
// 各自独立定义，避免依赖 std::binary_function 的弃用差异）。
template<typename _Arg1, typename _Arg2, typename _Result>
  struct binary_function
  {
    typedef _Arg1 first_argument_type;
    typedef _Arg2 second_argument_type;
    typedef _Result result_type;
  };

// reference_wrapper 已移至 <cxx14/detail/platform/support/function_base.hpp>（functional 模块唯一实现）。

// GCC 原文里无前缀的 conditional / is_reference / remove_reference。
using ::cxx14::conditional;
using ::cxx14::is_reference;
using ::cxx14::remove_reference;

// cxx14::less 已移至 <cxx14/detail/platform/support/function_base.hpp>（functional 模块唯一实现，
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

// GCC 原文内部名适配：allocator / allocator_traits / __alloc_rebind 的唯一实体在
// detail/container 与 detail/memory（上方已 using 到 cxx14 顶层）；本文件只保留
// 控制块分配需要的 rebind 适配器（不是第二套 allocator 实体）。
template<typename _Alloc, typename _Up>
class _Sp_alloc_rebind : public __alloc_rebind<_Alloc, _Up>::type
{
  typedef typename __alloc_rebind<_Alloc, _Up>::type _Base;

public:
  _Sp_alloc_rebind() : _Base() { }

  template<typename _Other>
  _Sp_alloc_rebind(const _Other& __a) : _Base(__a) { }
};


// __allocated_ptr / __allocate_guarded：见 <detail/container/allocated_ptr.hpp>
// （上方已用 using 暴露到 cxx14 顶层，为唯一实体）。

// 6. 编译器 __atomic_* 内建名的 C++98 等价包装
// GCC 6.4 源码在 _Sp_counted_base 的特化里直接写 __atomic_load_n /
// __atomic_compare_exchange_n / __atomic_thread_fence；本移植在 cxx14 里定义同名
// inline 函数，让那些行原样保留。
//
// 条件接管 token（两种场景都必须接管，否则同一 _M_use_count 字上会混用两套同步）：
//   * 有 __atomic_* 内建时（GCC >= 4.7）默认不定义这 4 个同名函数，让 GCC 源码里的
//     名字直接解析到内建（避免类模板体实例化时被同名模板劫持）；
//   * !CXX14_ATOMIC_USE_BUILTINS（如 el6 g++ 4.4.7）或 forced LOCK 后端时必须提供
//     包装：dispatch 走 atomic_ops<lock>，而 __atomic_* token 若解析到硬件内建会绕过
//     同一把自旋锁（丢更新 → 控制块提前销毁），故整体接管、统一走
//     atomic_ops<selected_backend>。唯一实现在 detail/platform/compiler/atomicity.hpp
//     （内部走 atomic_ops<selected_backend<T>>），这里只把 token 名 using 到 cxx14 顶层。
//
// 单序政策：本库已删除 `memory_order` 类型与全部 order 形参，但**保留 `int __order`
// 形参并忽略**——GCC 原文 token（`__ATOMIC_ACQ_REL` 等编译器预定义常量）无需改写；
// 所有原子操作语义固定 seq_cst（包装内部不再把 __order 传下去）。
#if !CXX14_ATOMIC_USE_BUILTINS || defined(CXX14_FORCE_LOCK_BACKEND)
using ::cxx14::detail::platform::compiler::__atomic_thread_fence;
using ::cxx14::detail::platform::compiler::__atomic_load_n;
using ::cxx14::detail::platform::compiler::__atomic_store_n;
using ::cxx14::detail::platform::compiler::__atomic_compare_exchange_n;
#endif // !CXX14_ATOMIC_USE_BUILTINS || CXX14_FORCE_LOCK_BACKEND

// GCC: <bits/gthr.h> 的 CXX14_PLATFORM_THREAD_ACTIVE_P。本移植的原子访问用自旋锁串行化，
// 视为“线程已启用”。
// 兼容函数：本定义在 `namespace cxx14` 内，
// 与 detail/platform/os/{posix,win32,single}/gthread.hpp 的 `detail::concurrency`
// 同名静态函数是两套符号。**本定义有调用点、不可删除**：
// smart_ptr/shared_ptr_atomic.hpp 的 `atomic_is_lock_free`（`#ifdef CXX14_GTHREADS`
// 分支）以非限定名调用它 → 返回 1 表示「本实现用自旋锁串行化、非 lock-free」。
// 注意：真正供 gthread 原语使用的是 detail::concurrency 版；本函数仅服务上述公开 API。
inline int
CXX14_PLATFORM_THREAD_ACTIVE_P()
{ return 1; }

} // namespace cxx14


#endif // CXX14_EXT_SHIM_HPP
