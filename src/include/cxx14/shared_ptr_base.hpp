#ifndef _CXX14_SHARED_PTR_BASE_HPP
#define _CXX14_SHARED_PTR_BASE_HPP 1

// ===========================================================================
// cxx14/shared_ptr_base.hpp —— shared_ptr / weak_ptr 实现细节（纯 C++98 版）
//
// 改造自 GCC 6.4 libstdc++ 的 bits/shared_ptr_base.h（1580 行 C++14 源码）。
// 这里逐条保留 GCC 的整体设计：
//   * _Sp_counted_base：强/弱双计数，dispose（释放被管理对象）与 destroy
//     （释放控制块自身）分离，纯虚 _M_dispose / _M_get_deleter，virtual 析构；
//   * _Sp_counted_ptr / _Sp_counted_deleter / _Sp_counted_ptr_inplace：
//     三种控制块（裸指针、带删除器/分配器、make_shared 的单次分配就地构造）；
//   * _Sp_make_shared_tag：allocate_shared 用 RTTI 从控制块取回对象地址的标记；
//   * __shared_count / __weak_count：引用计数句柄（RAII）；
//   * __shared_ptr / __weak_ptr / __enable_shared_from_this：与 GCC 同名的
//     内部实现类，供 shared_ptr.hpp 派生；
//   * aliasing 构造、owner_before / owner_less、指针转型、get_deleter 等。
//
// C++11 -> C++98 设施替换（对照表）：
//   C++14（GCC 源码）                     C++98（本文件）
//   ---------------------------------    ------------------------------------
//   __gnu_cxx::_Lock_policy 三档          _Lock_policy 枚举保留，三档折叠为原子一档，
//                                         计数统一走 cxx14::detail::refcount_ops<long>
//   __gnu_cxx::__exchange_and_add_*       refcount_ops::increment/decrement_and_test
//   __atomic_load_n / CAS/屏障             cxx14::atomic 后端（atomic.hpp）
//   T(T&&) / std::move / std::forward      const cxx14::tag<T>& 入口（move.hpp）
//   template<typename... _Args>          0~4 元固定元数重载（variadic.hpp）
//   enable_if / is_convertible 约束       去掉约束（非法转换在成员初始化处自然报错）
//   默认模板实参 / alias template          普通辅助类 / 显式写出的模板头
//   constexpr / noexcept / = default       去 constexpr/noexcept；= default 的拷贝
//                                         构造/赋值交给编译器隐式生成（C++98 语义相同）
//   = delete                              私有未定义声明
//   explicit operator bool                安全布尔惯用法（成员函数指针）
//   nullptr_t / nullptr                   删除 nullptr_t 重载，空指针用 0 / 默认构造
//   std::less<ptr>                        cxx14::less<ptr>（内部同 libstdc++ 的 < 比较）
//   std::allocator / allocator_traits     _Sp_impl::_Sp_default_allocator + 最简
//                                         rebind/allocate/deallocate（allocate/deallocate
//                                         按 C++98 分配器接口直接调用）
//   __gnu_cxx::__aligned_buffer           _Sp_impl::_Sp_aligned_buffer（union 对齐）
//   __allocated_ptr / __allocate_guarded  手动 allocate + placement new + catch 回滚
//   std::__addressof                      _Sp_impl::_S_addressof
//   _Sp_ebo_helper<..., __is_final/_M...>  _Sp_ebo_helper<..., is_empty<>>（近似 EBO）
//   __cpp_rtti                            #if defined(__GXX_RTTI)，否则走无 RTTI 分支
//   std::hash 特化                        SKIP（C++98 标准无 std::hash；见文件末尾）
//
// 已知降级（相对 GCC 原实现）：
//   1) 锁策略三档折叠为原子一档：_S_single/_S_mutex 名字保留只为保持类型签名，
//      实际计数操作一律原子化（正确性不受影响，纯单线程场景略慢）；
//   2) allocate_shared 不再调用 allocator_traits::construct/destroy，而是直接
//      placement new / 显式析构（C++98 分配器没有强制 construct 钩子）；
//   3) 要求用户分配器提供 C++98 形式的 rebind（_Alloc::template rebind<U>::other）
//      与从原分配器到 rebind 后分配器的转换构造；
//   4) 需要 RTTI（-frtti，GCC/Clang 默认开启）；-fno-rtti / -fno-exceptions 不支持；
//   5) 对齐缓冲区按 union 最大基本对齐（x86-64 为 16 字节，i386 为 4 字节），
//      不保证扩展对齐类型（__attribute__((aligned(N))) 且 N 超过基本对齐）；
//   6) make_shared/allocate_shared 的实参元数上限 4（variadic.hpp 支持到 8，
//      这里固定元数重载按 0~4 实现，更多元数需要按同样形状补重载）。
// ===========================================================================

#include <cstddef>
#include <new>
#include <typeinfo>
#include <exception>

#include <cxx14/type_traits.hpp>
#include <cxx14/move.hpp>
#include <cxx14/variadic.hpp>
#include <cxx14/atomic.hpp>

namespace cxx14
{

// ---------------------------------------------------------------------------
// 0. 锁策略
// ---------------------------------------------------------------------------
// GCC 原版按 __gnu_cxx::_Lock_policy 分成 _S_single（单线程，无原子操作）、
// _S_mutex（用 __gnu_cxx::__mutex 加锁）、_S_atomic（原子内建）三档，并分别为
// _Sp_counted_base 的 add_ref_lock / release / weak_add_ref / ... 写 4 组特化。
//
// 本改造把三档折叠为“原子一档”：所有计数一律走 cxx14::detail::refcount_ops
// （atomic.hpp：__atomic_*/__sync_*/锁 三档后端）。枚举值与模板参数保留下来，
// 是为了让 __shared_ptr<_Tp, _Lp> / __shared_count<_Lp> 等类型签名与 GCC 一一对应，
// shared_ptr_atomic.hpp 里的 atomic_*<_Tp, _Lp> 也能照原样保留模板参数。
enum _Lock_policy { _S_single, _S_mutex, _S_atomic };

// GCC 的 __default_lock_policy 在 bits/concurrence.h 中按平台选择；这里固定为原子档。
static const _Lock_policy __default_lock_policy = _S_atomic;

// ---------------------------------------------------------------------------
// 1. 私有兼容设施（替代 C++11 标准库/ libstdc++ 内部设施）
// ---------------------------------------------------------------------------
namespace _Sp_impl
{

// 交换（替代 std::swap；<utility> 不可用）。
template<typename _Tp>
inline void
_S_swap(_Tp& __a, _Tp& __b)
{
  _Tp __tmp(__a);
  __a = __b;
  __b = __tmp;
}

// 取地址（替代 std::__addressof：绕过用户重载的 operator&；
// get_deleter 需要返回删除器的真实地址）。
template<typename _Tp>
inline _Tp*
_S_addressof(_Tp& __r)
{
  return reinterpret_cast<_Tp*>(
      &const_cast<char&>(reinterpret_cast<const volatile char&>(__r)));
}

// 指针小于关系（替代 std::less）：
// 两个形参各自推导，要求两种指针能隐式转换到同一指针类型（C++98 内置的
// 指针关系比较规则），与 GCC 用 common_type<_Tp1*, _Tp2*> 再 std::less 的结果
// 一致（多继承下也按“调整后的指针”比较，而不是按裸地址比较）。
template<typename _Tp1, typename _Tp2>
inline bool
_S_less(const _Tp1* __x, const _Tp2* __y)
{
  return __x < __y;
}

// 最简 C++98 分配器（替代 std::allocator / allocator<void>）。
// 只实现 shared_ptr 用得到的部分：rebind、allocate、deallocate、转换构造。
// 说明：C++98 分配器允许省略 construct/destroy，本改造不调用它们。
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
    return static_cast<pointer>(::operator new(__n * sizeof(_Tp)));
  }

  void
  deallocate(pointer __p, size_type)
  {
    ::operator delete(__p);
  }

  size_type
  max_size() const
  {
    return size_type(-1) / sizeof(_Tp);
  }
};

// allocator<void> 只用于 rebind（GCC 的 __shared_count 默认参数是 allocator<void>）。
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

// rebind（替代 std::__alloc_rebind / allocator_traits::rebind_alloc）。
// C++98 要求用户分配器自己提供成员模板 rebind<U>::other。
template<typename _Alloc, typename _Up>
struct _Sp_alloc_rebind
{
  typedef typename _Alloc::template rebind<_Up>::other type;
};

// 对齐缓冲区（替代 __gnu_cxx::__aligned_buffer / aligned_storage）：
// 用 union 里有最大基本对齐的成员把首地址抬到 max_align_t 对齐。
// 只保证基本对齐（x86-64 <= 16，i386 <= 4）；不覆盖扩展对齐类型（见文件头降级 5）。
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
  };

  _Storage _M_storage;

  void*
  _M_addr()
  {
    return &_M_storage;
  }

  const void*
  _M_addr() const
  {
    return &_M_storage;
  }

  _Tp*
  _M_ptr()
  {
    return static_cast<_Tp*>(_M_addr());
  }

  const _Tp*
  _M_ptr() const
  {
    return static_cast<const _Tp*>(_M_addr());
  }
};

} // namespace _Sp_impl

// 本地编译期断言（CXX14_STATIC_ASSERT 的宏体在依赖条件上缺 typename，且本文件
// 只在本项目内部使用，故自带一份，避免改他人模块）。
#define _CXX14_SP_DETAIL_CAT_(a, b) a##b
#define _CXX14_SP_DETAIL_CAT(a, b) _CXX14_SP_DETAIL_CAT_(a, b)
#if defined(__GNUC__) || defined(__clang__)
#define _CXX14_SP_DETAIL_UNUSED __attribute__((unused))
#else
#define _CXX14_SP_DETAIL_UNUSED
#endif

namespace _Sp_impl
{
namespace detail
{
template<bool __B>
struct _S_static_assert;

template<>
struct _S_static_assert<true>
{
  typedef char type;
};
} // namespace detail
} // namespace _Sp_impl

#define _CXX14_SP_STATIC_ASSERT(cond, tag)                                   \
  typedef typename ::cxx14::_Sp_impl::detail::_S_static_assert<              \
      (bool)(cond)>::type                                                    \
      _CXX14_SP_DETAIL_CAT(tag, _CXX14_SP_DETAIL_CAT(_, __LINE__))           \
          _CXX14_SP_DETAIL_UNUSED


// 引用计数原语（atomic.hpp：load / load_relaxed / increment / decrement_and_test /
// add_ref_lock），对应 GCC 的 __gnu_cxx::__exchange_and_add_dispatch 一族。
typedef detail::refcount_ops<long> _Sp_refcount_ops;

// ---------------------------------------------------------------------------
// 2. 异常与最小值比较器
// ---------------------------------------------------------------------------

/**
 *  @brief  Exception possibly thrown by @c shared_ptr.
 *  @ingroup exceptions
 */
class bad_weak_ptr : public std::exception
{
public:
  // GCC 6.4 中 what()/析构的实现在库的 .cc 里；本移植是头文件实现，故 inline 定义。
  virtual const char* what() const throw()
  { return "bad_weak_ptr"; }

  virtual ~bad_weak_ptr() throw()
  { }
};

// Substitute for bad_weak_ptr object in the case of -fno-exceptions.
// （本移植不支持 -fno-exceptions，直接抛出。）
inline void
__throw_bad_weak_ptr()
{
  throw bad_weak_ptr();
}

// cxx14::less 主模板：替代 std::less 在本实现里的两处用途——
//   1) 控制块指针的全序比较（__shared_count::_M_less）；
//   2) 供 std::map 一类容器对 shared_ptr 做键时使用的比较器特化
//      （less<shared_ptr<T>> / less<__shared_ptr<T, _Lp>>，见下文）。
template<typename _Tp>
struct less
{
  bool
  operator()(const _Tp& __x, const _Tp& __y) const
  {
    return __x < __y;
  }
};

// ---------------------------------------------------------------------------
// 3. 控制块基类：强/弱计数、dispose/destroy 分离
// ---------------------------------------------------------------------------
// Empty helper class except when the template argument is _S_mutex.
template<_Lock_policy _Lp>
class _Mutex_base
{
protected:
  // 本移植只有原子一档，计数操作自带屏障，不需要额外 fence。
  // 保留这个枚举 + _M_release 里的判断，是为了与 GCC 原源码形状一致。
  enum { _S_need_barriers = 0 };
};

template<_Lock_policy _Lp = __default_lock_policy>
class _Sp_counted_base : public _Mutex_base<_Lp>
{
public:
  _Sp_counted_base() : _M_use_count(1), _M_weak_count(1) { }

  virtual
  ~_Sp_counted_base()
  { }

  // Called when _M_use_count drops to zero, to release the resources
  // managed by *this.
  virtual void
  _M_dispose() = 0;

  // Called when _M_weak_count drops to zero.
  virtual void
  _M_destroy()
  { delete this; }

  virtual void*
  _M_get_deleter(const std::type_info&) = 0;

  void
  _M_add_ref_copy()
  { _Sp_refcount_ops::increment(&_M_use_count); }

  void
  _M_add_ref_lock();

  bool
  _M_add_ref_lock_nothrow();

  void
  _M_release();

  void
  _M_weak_add_ref()
  { _Sp_refcount_ops::increment(&_M_weak_count); }

  void
  _M_weak_release();

  long
  _M_get_use_count() const
  {
    // No memory barrier is used here so there is no synchronization
    // with other threads.
    return _Sp_refcount_ops::load_relaxed(&_M_use_count);
  }

private:
  // GCC 用 = delete；C++98 用私有未定义声明。
  _Sp_counted_base(const _Sp_counted_base&);
  _Sp_counted_base& operator=(const _Sp_counted_base&);

  // GCC 的 _Atomic_word（int）换成 long，与 refcount_ops<long> 对齐。
  long _M_use_count;     // #shared
  long _M_weak_count;    // #weak + (#shared != 0)
};

// GCC 原文按 _S_single / _S_mutex / _S_atomic 各写一组特化；本移植折叠为原子一档，
// 因此下面这一组通用定义同时服务所有 _Lp（见文件头降级 1）。
template<_Lock_policy _Lp>
inline void
_Sp_counted_base<_Lp>::_M_add_ref_lock()
{
  // Perform lock-free add-if-not-zero operation.（weak_ptr::lock 的“非 0 才 +1”）
  if (!_Sp_refcount_ops::add_ref_lock(&_M_use_count))
    __throw_bad_weak_ptr();
}

template<_Lock_policy _Lp>
inline bool
_Sp_counted_base<_Lp>::_M_add_ref_lock_nothrow()
{
  return _Sp_refcount_ops::add_ref_lock(&_M_use_count);
}

template<_Lock_policy _Lp>
inline void
_Sp_counted_base<_Lp>::_M_release()
{
  if (_Sp_refcount_ops::decrement_and_test(&_M_use_count))
    {
      _M_dispose();
      // There must be a memory barrier between dispose() and destroy()
      // to ensure that the effects of dispose() are observed in the
      // thread that runs destroy().
      // See http://gcc.gnu.org/ml/libstdc++/2005-11/msg00136.html
      if (_Mutex_base<_Lp>::_S_need_barriers)
        {
          atomic_thread_fence(memory_order_acq_rel);
        }

      if (_Sp_refcount_ops::decrement_and_test(&_M_weak_count))
        {
          _M_destroy();
        }
    }
}

template<_Lock_policy _Lp>
inline void
_Sp_counted_base<_Lp>::_M_weak_release()
{
  if (_Sp_refcount_ops::decrement_and_test(&_M_weak_count))
    {
      if (_Mutex_base<_Lp>::_S_need_barriers)
        {
          // See _M_release(),
          // destroy() must observe results of dispose()
          atomic_thread_fence(memory_order_acq_rel);
        }
      _M_destroy();
    }
}

// ---------------------------------------------------------------------------
// 4. 前向声明
// ---------------------------------------------------------------------------
// unique_ptr 由另一条分支移植（cxx14/unique_ptr.hpp）。这里只做模板前向声明：
// 下面的 4 处互操作都是模板成员，只在实例化时要求 unique_ptr 完整，
// 因此本头可以独立编译，待 unique_ptr.hpp 落地后自动可用。
template<typename _Tp, typename _Del>
class unique_ptr;

template<typename _Tp, _Lock_policy _Lp = __default_lock_policy>
class __shared_ptr;

template<typename _Tp, _Lock_policy _Lp = __default_lock_policy>
class __weak_ptr;

template<typename _Tp, _Lock_policy _Lp = __default_lock_policy>
class __enable_shared_from_this;

template<typename _Tp>
class shared_ptr;

template<typename _Tp>
class weak_ptr;

template<typename _Tp>
struct owner_less;

template<typename _Tp>
class enable_shared_from_this;

template<_Lock_policy _Lp = __default_lock_policy>
class __weak_count;

template<_Lock_policy _Lp = __default_lock_policy>
class __shared_count;

// ---------------------------------------------------------------------------
// 5. 控制块：裸指针 / 删除器 / make_shared
// ---------------------------------------------------------------------------

// Counted ptr with no deleter or allocator support
template<typename _Ptr, _Lock_policy _Lp>
class _Sp_counted_ptr : public _Sp_counted_base<_Lp>
{
public:
  explicit
  _Sp_counted_ptr(_Ptr __p)
  : _M_ptr(__p) { }

  virtual void
  _M_dispose()
  { delete _M_ptr; }

  virtual void
  _M_destroy()
  { delete this; }

  virtual void*
  _M_get_deleter(const std::type_info&)
  { return 0; }

private:
  // GCC: _Sp_counted_ptr(const _Sp_counted_ptr&) = delete;
  _Sp_counted_ptr(const _Sp_counted_ptr&);
  _Sp_counted_ptr& operator=(const _Sp_counted_ptr&);

  _Ptr _M_ptr;
};

// GCC 原文在这里为 _Sp_counted_ptr<nullptr_t, _Lp> 特化了 _M_dispose（空操作，
// 用于 shared_ptr(nullptr_t, deleter)）。C++98 删除了 nullptr_t 重载（见降级 5），
// 该特化随之删除；用户可写 shared_ptr<T> p((T*)0, d) 得到同样效果。

// EBO 辅助（替代 __is_final + __is_empty 的编译期条件）。
// C++98 没有 is_final（语言也没有 final 类），条件退化为 is_empty<_Tp>；本项目的
// is_empty 是“类且 sizeof == 1”的近似（type_traits.hpp 已注明），对空删除器/
// 空分配器判真即使用 EBO，对非空类误判真也只是“私有继承 + 数据在基类里”，
// 功能上仍然正确。
template<int _Nm, typename _Tp, bool __use_ebo = is_empty<_Tp>::value>
struct _Sp_ebo_helper;

/// Specialization using EBO.
template<int _Nm, typename _Tp>
struct _Sp_ebo_helper<_Nm, _Tp, true> : private _Tp
{
  explicit _Sp_ebo_helper(const _Tp& __tp) : _Tp(__tp) { }

  static _Tp&
  _S_get(_Sp_ebo_helper& __eboh)
  { return static_cast<_Tp&>(__eboh); }
};

/// Specialization not using EBO.
template<int _Nm, typename _Tp>
struct _Sp_ebo_helper<_Nm, _Tp, false>
{
  explicit _Sp_ebo_helper(const _Tp& __tp) : _M_tp(__tp) { }

  static _Tp&
  _S_get(_Sp_ebo_helper& __eboh)
  { return __eboh._M_tp; }

private:
  _Tp _M_tp;
};

// Support for custom deleter and/or allocator
template<typename _Ptr, typename _Deleter, typename _Alloc, _Lock_policy _Lp>
class _Sp_counted_deleter : public _Sp_counted_base<_Lp>
{
  class _Impl : _Sp_ebo_helper<0, _Deleter>, _Sp_ebo_helper<1, _Alloc>
  {
    typedef _Sp_ebo_helper<0, _Deleter> _Del_base;
    typedef _Sp_ebo_helper<1, _Alloc>   _Alloc_base;

  public:
    // 初始化顺序必须与“基类先于成员”的声明顺序一致，否则 -Wreorder 告警。
    _Impl(_Ptr __p, _Deleter __d, const _Alloc& __a)
    : _Del_base(__d), _Alloc_base(__a), _M_ptr(__p)
    { }

    _Deleter& _M_del() { return _Del_base::_S_get(*this); }
    _Alloc&   _M_alloc() { return _Alloc_base::_S_get(*this); }

    _Ptr _M_ptr;
  };

public:
  typedef typename _Sp_impl::_Sp_alloc_rebind<
      _Alloc, _Sp_counted_deleter>::type __allocator_type;

  // __d(__p) must not throw.
  _Sp_counted_deleter(_Ptr __p, _Deleter __d)
  : _M_impl(__p, __d, _Alloc()) { }

  // __d(__p) must not throw.
  _Sp_counted_deleter(_Ptr __p, _Deleter __d, const _Alloc& __a)
  : _M_impl(__p, __d, __a) { }

  virtual void
  _M_dispose()
  { _M_impl._M_del()(_M_impl._M_ptr); }

  virtual void
  _M_destroy()
  {
    // GCC: __allocated_ptr<__allocator_type> __guard_ptr{__a, this}; 在这里展开为
    // “记下（rebind 后的）分配器 -> 显式析构控制块 -> 归还内存”。
    __allocator_type __a(_M_impl._M_alloc());
    this->~_Sp_counted_deleter();
    __a.deallocate(this, 1);
  }

  virtual void*
  _M_get_deleter(const std::type_info& __ti)
  {
#if defined(__GXX_RTTI)
    // _GLIBCXX_RESOLVE_LIB_DEFECTS
    // 2400. shared_ptr's get_deleter() should use addressof()
    return __ti == typeid(_Deleter)
      ? _Sp_impl::_S_addressof(_M_impl._M_del())
      : 0;
#else
    // -fno-rtti：GCC 原版在无 RTTI 时不提供 get_deleter 支持。
    (void)__ti;
    return 0;
#endif
  }

private:
  _Sp_counted_deleter(const _Sp_counted_deleter&);
  _Sp_counted_deleter& operator=(const _Sp_counted_deleter&);

  _Impl _M_impl;
};

// helpers for make_shared / allocate_shared
struct _Sp_make_shared_tag { };

template<typename _Tp, typename _Alloc, _Lock_policy _Lp>
class _Sp_counted_ptr_inplace : public _Sp_counted_base<_Lp>
{
  // _Tp 可能是 const（allocate_shared<const T>）：构造/析构都按去 cv 的类型做，
  // 再把地址 reinterpret_cast 回 _Tp*。GCC 用 allocator_traits 的 construct 处理
  // 这一层，本移植直接 placement new（见文件头降级 2）。
  typedef typename remove_cv<_Tp>::type _Tp_nc;

  class _Impl : _Sp_ebo_helper<0, _Alloc>
  {
    typedef _Sp_ebo_helper<0, _Alloc> _A_base;

  public:
    explicit _Impl(_Alloc __a) : _A_base(__a) { }

    _Alloc& _M_alloc() { return _A_base::_S_get(*this); }

    _Sp_impl::_Sp_aligned_buffer<_Tp> _M_storage;
  };

public:
  typedef typename _Sp_impl::_Sp_alloc_rebind<
      _Alloc, _Sp_counted_ptr_inplace>::type __allocator_type;

  // 0 元：make_shared<T>()。
  explicit
  _Sp_counted_ptr_inplace(_Alloc __a)
  : _M_impl(__a)
  {
    // _GLIBCXX_RESOLVE_LIB_DEFECTS
    // 2070.  allocate_shared should use allocator_traits<A>::construct
    // （本移植：variadic::construct<T, null_type>::in_place 代替 allocator construct）
    typedef cxx14::variadic::construct<_Tp_nc, null_type> _Ctor;
    _Ctor::in_place(_M_impl._M_storage._M_addr());
  }

  // 1 元。
  template<typename _A1>
  _Sp_counted_ptr_inplace(_Alloc __a, const _A1& __a1)
  : _M_impl(__a)
  {
    typedef CXX14_TYPELIST_1(_A1) _TL;
    cxx14::variadic::construct<_Tp_nc, _TL>::in_place(
        _M_impl._M_storage._M_addr(), __a1);
  }

  // 2 元。
  template<typename _A1, typename _A2>
  _Sp_counted_ptr_inplace(_Alloc __a, const _A1& __a1, const _A2& __a2)
  : _M_impl(__a)
  {
    typedef CXX14_TYPELIST_2(_A1, _A2) _TL;
    cxx14::variadic::construct<_Tp_nc, _TL>::in_place(
        _M_impl._M_storage._M_addr(), __a1, __a2);
  }

  // 3 元。
  template<typename _A1, typename _A2, typename _A3>
  _Sp_counted_ptr_inplace(_Alloc __a, const _A1& __a1, const _A2& __a2,
                          const _A3& __a3)
  : _M_impl(__a)
  {
    typedef CXX14_TYPELIST_3(_A1, _A2, _A3) _TL;
    cxx14::variadic::construct<_Tp_nc, _TL>::in_place(
        _M_impl._M_storage._M_addr(), __a1, __a2, __a3);
  }

  // 4 元。
  template<typename _A1, typename _A2, typename _A3, typename _A4>
  _Sp_counted_ptr_inplace(_Alloc __a, const _A1& __a1, const _A2& __a2,
                          const _A3& __a3, const _A4& __a4)
  : _M_impl(__a)
  {
    typedef CXX14_TYPELIST_4(_A1, _A2, _A3, _A4) _TL;
    cxx14::variadic::construct<_Tp_nc, _TL>::in_place(
        _M_impl._M_storage._M_addr(), __a1, __a2, __a3, __a4);
  }

  virtual void
  _M_dispose()
  {
    _M_ptr_nc()->~_Tp_nc();
  }

  // Override because the allocator needs to know the dynamic type
  virtual void
  _M_destroy()
  {
    __allocator_type __a(_M_impl._M_alloc());
    this->~_Sp_counted_ptr_inplace();
    __a.deallocate(this, 1);
  }

  // Sneaky trick so __shared_ptr can get the managed pointer
  virtual void*
  _M_get_deleter(const std::type_info& __ti)
  {
#if defined(__GXX_RTTI)
    if (__ti == typeid(_Sp_make_shared_tag))
      return _M_ptr_nc();
#else
    (void)__ti;
#endif
    return 0;
  }

private:
  _Sp_counted_ptr_inplace(const _Sp_counted_ptr_inplace&);
  _Sp_counted_ptr_inplace& operator=(const _Sp_counted_ptr_inplace&);

  _Tp* _M_ptr()
  { return _M_impl._M_storage._M_ptr(); }

  _Tp_nc* _M_ptr_nc()
  { return reinterpret_cast<_Tp_nc*>(_M_impl._M_storage._M_addr()); }

  _Impl _M_impl;
};

// ---------------------------------------------------------------------------
// 6. __shared_count / __weak_count：引用计数句柄
// ---------------------------------------------------------------------------
template<_Lock_policy _Lp>
class __shared_count
{
public:
  __shared_count() : _M_pi(0)
  { }

  template<typename _Ptr>
  explicit
  __shared_count(_Ptr __p) : _M_pi(0)
  {
    try
      {
        _M_pi = new _Sp_counted_ptr<_Ptr, _Lp>(__p);
      }
    catch (...)
      {
        delete __p;
        throw;
      }
  }

  template<typename _Ptr, typename _Deleter>
  __shared_count(_Ptr __p, _Deleter __d)
  : _M_pi(0)
  {
    // GCC 用 delegating constructor：__shared_count(__p, std::move(__d),
    // allocator<void>())。C++98 没有委托构造，改为调用同一个私有初始化函数。
    _M_init_deleter(__p, __d, _Sp_impl::_Sp_default_allocator<void>());
  }

  template<typename _Ptr, typename _Deleter, typename _Alloc>
  __shared_count(_Ptr __p, _Deleter __d, _Alloc __a)
  : _M_pi(0)
  {
    _M_init_deleter(__p, __d, __a);
  }

  // make_shared / allocate_shared 的 0~4 元入口。
  // GCC: template<typename _Tp, typename _Alloc, typename... _Args>
  //         __shared_count(_Sp_make_shared_tag, _Tp*, const _Alloc&, _Args&&...)
  template<typename _Tp, typename _Alloc>
  __shared_count(_Sp_make_shared_tag, _Tp*, const _Alloc& __a)
  : _M_pi(0)
  {
    _M_init_inplace0<_Tp>(__a);
  }

  template<typename _Tp, typename _Alloc, typename _A1>
  __shared_count(_Sp_make_shared_tag, _Tp*, const _Alloc& __a,
                 const _A1& __a1)
  : _M_pi(0)
  {
    _M_init_inplace1<_Tp>(__a, __a1);
  }

  template<typename _Tp, typename _Alloc, typename _A1, typename _A2>
  __shared_count(_Sp_make_shared_tag, _Tp*, const _Alloc& __a,
                 const _A1& __a1, const _A2& __a2)
  : _M_pi(0)
  {
    _M_init_inplace2<_Tp>(__a, __a1, __a2);
  }

  template<typename _Tp, typename _Alloc, typename _A1, typename _A2,
           typename _A3>
  __shared_count(_Sp_make_shared_tag, _Tp*, const _Alloc& __a,
                 const _A1& __a1, const _A2& __a2, const _A3& __a3)
  : _M_pi(0)
  {
    _M_init_inplace3<_Tp>(__a, __a1, __a2, __a3);
  }

  template<typename _Tp, typename _Alloc, typename _A1, typename _A2,
           typename _A3, typename _A4>
  __shared_count(_Sp_make_shared_tag, _Tp*, const _Alloc& __a,
                 const _A1& __a1, const _A2& __a2, const _A3& __a3,
                 const _A4& __a4)
  : _M_pi(0)
  {
    _M_init_inplace4<_Tp>(__a, __a1, __a2, __a3, __a4);
  }

  // Special case for unique_ptr<_Tp,_Del> to provide the strong guarantee.
  // GCC: template<typename _Tp, typename _Del>
  //         explicit __shared_count(unique_ptr<_Tp, _Del>&& __r)
  template<typename _Tp, typename _Del>
  explicit
  __shared_count(const cxx14::tag<unique_ptr<_Tp, _Del> >& __r) : _M_pi(0)
  {
    // _GLIBCXX_RESOLVE_LIB_DEFECTS
    // 2415. Inconsistency between unique_ptr and shared_ptr
    if (__r.get().get() == 0)
      return;

    typedef typename unique_ptr<_Tp, _Del>::pointer _Ptr;
    // 说明：GCC 用 conditional<is_reference<_Del>, reference_wrapper<...>, _Del>
    // 把引用型删除器归一化。C++98 里引用成员本身就能工作（这类删除器不需要
    // 拷贝赋值），故直接使用 _Del。
    typedef _Sp_counted_deleter<_Ptr, _Del,
        _Sp_impl::_Sp_default_allocator<void>, _Lp> _Sp_cd_type;
    typedef typename _Sp_cd_type::__allocator_type _Sp_a_type;
    // GCC: _Alloc_traits::allocate(__a, 1) + construct(__a, __mem, release,
    // get_deleter)，注释“non-throwing”；这里同样按不抛异常处理。
    _Sp_a_type __a;
    _Sp_cd_type* __mem = __a.allocate(1);
    ::new ((void*)__mem) _Sp_cd_type(__r.get().release(),
                                     __r.get().get_deleter());
    _M_pi = __mem;
  }

  // Throw bad_weak_ptr when __r._M_get_use_count() == 0.
  explicit __shared_count(const __weak_count<_Lp>& __r);

  // Does not throw if __r._M_get_use_count() == 0, caller must check.
  explicit __shared_count(const __weak_count<_Lp>& __r, std::nothrow_t);

  ~__shared_count()
  {
    if (_M_pi != 0)
      _M_pi->_M_release();
  }

  __shared_count(const __shared_count& __r)
  : _M_pi(__r._M_pi)
  {
    if (_M_pi != 0)
      _M_pi->_M_add_ref_copy();
  }

  __shared_count&
  operator=(const __shared_count& __r)
  {
    _Sp_counted_base<_Lp>* __tmp = __r._M_pi;
    if (__tmp != _M_pi)
      {
        if (__tmp != 0)
          __tmp->_M_add_ref_copy();
        if (_M_pi != 0)
          _M_pi->_M_release();
        _M_pi = __tmp;
      }
    return *this;
  }

  void
  _M_swap(__shared_count& __r)
  {
    _Sp_counted_base<_Lp>* __tmp = __r._M_pi;
    __r._M_pi = _M_pi;
    _M_pi = __tmp;
  }

  long
  _M_get_use_count() const
  { return _M_pi != 0 ? _M_pi->_M_get_use_count() : 0; }

  bool
  _M_unique() const
  { return this->_M_get_use_count() == 1; }

  void*
  _M_get_deleter(const std::type_info& __ti) const
  { return _M_pi ? _M_pi->_M_get_deleter(__ti) : 0; }

  bool
  _M_less(const __shared_count& __rhs) const
  { return less<_Sp_counted_base<_Lp>*>()(this->_M_pi, __rhs._M_pi); }

  bool
  _M_less(const __weak_count<_Lp>& __rhs) const
  { return less<_Sp_counted_base<_Lp>*>()(this->_M_pi, __rhs._M_pi); }

  // Friend function injected into enclosing namespace and found by ADL
  friend inline bool
  operator==(const __shared_count& __a, const __shared_count& __b)
  { return __a._M_pi == __b._M_pi; }

private:
  friend class __weak_count<_Lp>;

  // 三种控制块共用的“分配 + 就地构造 + 失败回滚”模板。
  template<typename _Ptr, typename _Deleter, typename _Alloc>
  void
  _M_init_deleter(_Ptr __p, _Deleter __d, const _Alloc& __a)
  {
    typedef _Sp_counted_deleter<_Ptr, _Deleter, _Alloc, _Lp> _Sp_cd_type;
    typedef typename _Sp_cd_type::__allocator_type _Sp_a_type;
    _Sp_cd_type* __mem = 0;
    _Sp_a_type __a2(__a);
    try
      {
        __mem = __a2.allocate(1);
        ::new ((void*)__mem) _Sp_cd_type(__p, __d, __a);
      }
    catch (...)
      {
        if (__mem != 0)
          __a2.deallocate(__mem, 1);
        __d(__p); // Call _Deleter on __p.
        throw;
      }
    _M_pi = __mem;
  }

  // make_shared / allocate_shared：单次分配里既有控制块又有 T，T 就地构造。
  template<typename _Tp, typename _Alloc>
  void
  _M_init_inplace0(const _Alloc& __a)
  {
    typedef _Sp_counted_ptr_inplace<_Tp, _Alloc, _Lp> _Sp_cp_type;
    typedef typename _Sp_cp_type::__allocator_type _Sp_a_type;
    _Sp_cp_type* __mem = 0;
    _Sp_a_type __a2(__a);
    try
      {
        __mem = __a2.allocate(1);
        ::new ((void*)__mem) _Sp_cp_type(__a);
      }
    catch (...)
      {
        if (__mem != 0)
          __a2.deallocate(__mem, 1);
        throw;
      }
    _M_pi = __mem;
  }

  template<typename _Tp, typename _Alloc, typename _A1>
  void
  _M_init_inplace1(const _Alloc& __a, const _A1& __a1)
  {
    typedef _Sp_counted_ptr_inplace<_Tp, _Alloc, _Lp> _Sp_cp_type;
    typedef typename _Sp_cp_type::__allocator_type _Sp_a_type;
    _Sp_cp_type* __mem = 0;
    _Sp_a_type __a2(__a);
    try
      {
        __mem = __a2.allocate(1);
        ::new ((void*)__mem) _Sp_cp_type(__a, __a1);
      }
    catch (...)
      {
        if (__mem != 0)
          __a2.deallocate(__mem, 1);
        throw;
      }
    _M_pi = __mem;
  }

  template<typename _Tp, typename _Alloc, typename _A1, typename _A2>
  void
  _M_init_inplace2(const _Alloc& __a, const _A1& __a1, const _A2& __a2)
  {
    typedef _Sp_counted_ptr_inplace<_Tp, _Alloc, _Lp> _Sp_cp_type;
    typedef typename _Sp_cp_type::__allocator_type _Sp_a_type;
    _Sp_cp_type* __mem = 0;
    _Sp_a_type __a2_alloc(__a);
    try
      {
        __mem = __a2_alloc.allocate(1);
        ::new ((void*)__mem) _Sp_cp_type(__a, __a1, __a2);
      }
    catch (...)
      {
        if (__mem != 0)
          __a2_alloc.deallocate(__mem, 1);
        throw;
      }
    _M_pi = __mem;
  }

  template<typename _Tp, typename _Alloc, typename _A1, typename _A2,
           typename _A3>
  void
  _M_init_inplace3(const _Alloc& __a, const _A1& __a1, const _A2& __a2,
                   const _A3& __a3)
  {
    typedef _Sp_counted_ptr_inplace<_Tp, _Alloc, _Lp> _Sp_cp_type;
    typedef typename _Sp_cp_type::__allocator_type _Sp_a_type;
    _Sp_cp_type* __mem = 0;
    _Sp_a_type __a2_alloc(__a);
    try
      {
        __mem = __a2_alloc.allocate(1);
        ::new ((void*)__mem) _Sp_cp_type(__a, __a1, __a2, __a3);
      }
    catch (...)
      {
        if (__mem != 0)
          __a2_alloc.deallocate(__mem, 1);
        throw;
      }
    _M_pi = __mem;
  }

  template<typename _Tp, typename _Alloc, typename _A1, typename _A2,
           typename _A3, typename _A4>
  void
  _M_init_inplace4(const _Alloc& __a, const _A1& __a1, const _A2& __a2,
                   const _A3& __a3, const _A4& __a4)
  {
    typedef _Sp_counted_ptr_inplace<_Tp, _Alloc, _Lp> _Sp_cp_type;
    typedef typename _Sp_cp_type::__allocator_type _Sp_a_type;
    _Sp_cp_type* __mem = 0;
    _Sp_a_type __a2_alloc(__a);
    try
      {
        __mem = __a2_alloc.allocate(1);
        ::new ((void*)__mem) _Sp_cp_type(__a, __a1, __a2, __a3, __a4);
      }
    catch (...)
      {
        if (__mem != 0)
          __a2_alloc.deallocate(__mem, 1);
        throw;
      }
    _M_pi = __mem;
  }

  _Sp_counted_base<_Lp>*  _M_pi;
};

template<_Lock_policy _Lp>
class __weak_count
{
public:
  __weak_count() : _M_pi(0)
  { }

  __weak_count(const __shared_count<_Lp>& __r)
  : _M_pi(__r._M_pi)
  {
    if (_M_pi != 0)
      _M_pi->_M_weak_add_ref();
  }

  __weak_count(const __weak_count& __r)
  : _M_pi(__r._M_pi)
  {
    if (_M_pi != 0)
      _M_pi->_M_weak_add_ref();
  }

  // GCC: __weak_count(__weak_count&& __r) noexcept
  __weak_count(const cxx14::tag<__weak_count>& __r)
  : _M_pi(__r.get()._M_pi)
  { __r.get()._M_pi = 0; }

  ~__weak_count()
  {
    if (_M_pi != 0)
      _M_pi->_M_weak_release();
  }

  __weak_count&
  operator=(const __shared_count<_Lp>& __r)
  {
    _Sp_counted_base<_Lp>* __tmp = __r._M_pi;
    if (__tmp != 0)
      __tmp->_M_weak_add_ref();
    if (_M_pi != 0)
      _M_pi->_M_weak_release();
    _M_pi = __tmp;
    return *this;
  }

  __weak_count&
  operator=(const __weak_count& __r)
  {
    _Sp_counted_base<_Lp>* __tmp = __r._M_pi;
    if (__tmp != 0)
      __tmp->_M_weak_add_ref();
    if (_M_pi != 0)
      _M_pi->_M_weak_release();
    _M_pi = __tmp;
    return *this;
  }

  // GCC: __weak_count& operator=(__weak_count&& __r) noexcept
  __weak_count&
  operator=(const cxx14::tag<__weak_count>& __r)
  {
    if (_M_pi != 0)
      _M_pi->_M_weak_release();
    _M_pi = __r.get()._M_pi;
    __r.get()._M_pi = 0;
    return *this;
  }

  void
  _M_swap(__weak_count& __r)
  {
    _Sp_counted_base<_Lp>* __tmp = __r._M_pi;
    __r._M_pi = _M_pi;
    _M_pi = __tmp;
  }

  long
  _M_get_use_count() const
  { return _M_pi != 0 ? _M_pi->_M_get_use_count() : 0; }

  bool
  _M_less(const __weak_count& __rhs) const
  { return less<_Sp_counted_base<_Lp>*>()(this->_M_pi, __rhs._M_pi); }

  bool
  _M_less(const __shared_count<_Lp>& __rhs) const
  { return less<_Sp_counted_base<_Lp>*>()(this->_M_pi, __rhs._M_pi); }

  // Friend function injected into enclosing namespace and found by ADL
  friend inline bool
  operator==(const __weak_count& __a, const __weak_count& __b)
  { return __a._M_pi == __b._M_pi; }

private:
  friend class __shared_count<_Lp>;

  _Sp_counted_base<_Lp>*  _M_pi;
};

// Now that __weak_count is defined we can define this constructor:
template<_Lock_policy _Lp>
inline
__shared_count<_Lp>::__shared_count(const __weak_count<_Lp>& __r)
: _M_pi(__r._M_pi)
{
  if (_M_pi != 0)
    _M_pi->_M_add_ref_lock();
  else
    __throw_bad_weak_ptr();
}

// Now that __weak_count is defined we can define this constructor:
template<_Lock_policy _Lp>
inline
__shared_count<_Lp>::__shared_count(const __weak_count<_Lp>& __r,
                                    std::nothrow_t)
: _M_pi(__r._M_pi)
{
  if (_M_pi != 0)
    if (!_M_pi->_M_add_ref_lock_nothrow())
      _M_pi = 0;
}

// ---------------------------------------------------------------------------
// 7. enable_shared_from_this 的辅助函数声明
// ---------------------------------------------------------------------------
// Friend of __enable_shared_from_this.
template<_Lock_policy _Lp, typename _Tp1, typename _Tp2>
void
__enable_shared_from_this_helper(const __shared_count<_Lp>&,
                                 const __enable_shared_from_this<_Tp1,
                                 _Lp>*,
                                 const _Tp2*);

// Friend of enable_shared_from_this.
template<typename _Tp1, typename _Tp2>
void
__enable_shared_from_this_helper(const __shared_count<>&,
                                 const enable_shared_from_this<_Tp1>*,
                                 const _Tp2*);

template<_Lock_policy _Lp>
inline void
__enable_shared_from_this_helper(const __shared_count<_Lp>&, ...)
{ }

// ---------------------------------------------------------------------------
// 8. __shared_ptr：shared_ptr 的内部实现（不含 refcount 语义以外的公开接口）
// ---------------------------------------------------------------------------
template<typename _Tp, _Lock_policy _Lp>
class __shared_ptr
{
public:
  typedef _Tp element_type;

  __shared_ptr() : _M_ptr(0), _M_refcount()
  { }

  template<typename _Tp1>
  explicit __shared_ptr(_Tp1* __p)
  : _M_ptr(__p), _M_refcount(__p)
  {
    // GCC: static_assert(!is_void<_Tp1>::value, ...); static_assert(sizeof(_Tp1) > 0, ...)
    _CXX14_SP_STATIC_ASSERT((!is_void<_Tp1>::value), _Sp_not_void);
    _CXX14_SP_STATIC_ASSERT((sizeof(_Tp1) > 0), _Sp_complete_type);
    __enable_shared_from_this_helper(_M_refcount, __p, __p);
  }

  template<typename _Tp1, typename _Deleter>
  __shared_ptr(_Tp1* __p, _Deleter __d)
  : _M_ptr(__p), _M_refcount(__p, __d)
  {
    // TODO requires _Deleter CopyConstructible and __d(__p) well-formed
    __enable_shared_from_this_helper(_M_refcount, __p, __p);
  }

  template<typename _Tp1, typename _Deleter, typename _Alloc>
  __shared_ptr(_Tp1* __p, _Deleter __d, _Alloc __a)
  : _M_ptr(__p), _M_refcount(__p, __d, __a)
  {
    // TODO requires _Deleter CopyConstructible and __d(__p) well-formed
    __enable_shared_from_this_helper(_M_refcount, __p, __p);
  }

  // Aliasing constructor
  template<typename _Tp1>
  __shared_ptr(const __shared_ptr<_Tp1, _Lp>& __r, _Tp* __p)
  : _M_ptr(__p), _M_refcount(__r._M_refcount) // never throws
  { }

  // GCC: __shared_ptr(const __shared_ptr&) noexcept = default;
  //      __shared_ptr& operator=(const __shared_ptr&) noexcept = default;
  //      ~__shared_ptr() = default;
  // C++98 等价：删掉这三条声明，让编译器隐式生成的拷贝构造/赋值/析构完成
  // “成员逐个拷贝/析构”——与 GCC 的 defaulted 语义完全一致。

  // GCC: template<typename _Tp1, typename = _Convertible<_Tp1*>>
  //        __shared_ptr(const __shared_ptr<_Tp1, _Lp>& __r) noexcept
  // C++98 不能在函数模板上用默认模板实参，也不便写 enable_if 约束；
  // 去掉约束后，非法转换会在 _M_ptr(__r._M_ptr) 成员初始化处自然报错。
  template<typename _Tp1>
  __shared_ptr(const __shared_ptr<_Tp1, _Lp>& __r)
  : _M_ptr(__r._M_ptr), _M_refcount(__r._M_refcount)
  { }

  // GCC: __shared_ptr(__shared_ptr&& __r) noexcept
  __shared_ptr(const cxx14::tag<__shared_ptr>& __r)
  : _M_ptr(__r.get()._M_ptr), _M_refcount()
  {
    _M_refcount._M_swap(__r.get()._M_refcount);
    __r.get()._M_ptr = 0;
  }

  // GCC: template<typename _Tp1, typename = _Convertible<_Tp1*>>
  //        __shared_ptr(__shared_ptr<_Tp1, _Lp>&& __r) noexcept
  template<typename _Tp1>
  __shared_ptr(const cxx14::tag<__shared_ptr<_Tp1, _Lp> >& __r)
  : _M_ptr(__r.get()._M_ptr), _M_refcount()
  {
    _M_refcount._M_swap(__r.get()._M_refcount);
    __r.get()._M_ptr = 0;
  }

  template<typename _Tp1>
  explicit __shared_ptr(const __weak_ptr<_Tp1, _Lp>& __r)
  : _M_refcount(__r._M_refcount) // may throw
  {
    // It is now safe to copy __r._M_ptr, as
    // _M_refcount(__r._M_refcount) did not throw.
    _M_ptr = __r._M_ptr;
  }

  // If an exception is thrown this constructor has no effect.
  // GCC: template<typename _Tp1, typename _Del,
  //                typename = _Convertible<typename unique_ptr<_Tp1,_Del>::pointer>>
  //        __shared_ptr(unique_ptr<_Tp1, _Del>&& __r)
  template<typename _Tp1, typename _Del>
  __shared_ptr(const cxx14::tag<unique_ptr<_Tp1, _Del> >& __r)
  : _M_ptr(__r.get().get()), _M_refcount()
  {
    _Tp1* __raw = __r.get().get();
    _M_refcount = __shared_count<_Lp>(cxx14::move(__r));
    __enable_shared_from_this_helper(_M_refcount, __raw, __raw);
  }

  // GCC: constexpr __shared_ptr(nullptr_t) noexcept : __shared_ptr() { }
  // C++98：nullptr_t 重载删除；空 shared_ptr 用默认构造表达（见文件头降级 5）。

  template<typename _Tp1>
  __shared_ptr&
  operator=(const __shared_ptr<_Tp1, _Lp>& __r)
  {
    _M_ptr = __r._M_ptr;
    _M_refcount = __r._M_refcount; // __shared_count::op= doesn't throw
    return *this;
  }

  // GCC: __shared_ptr& operator=(__shared_ptr&& __r) noexcept
  __shared_ptr&
  operator=(const cxx14::tag<__shared_ptr>& __r)
  {
    __shared_ptr(cxx14::move(__r)).swap(*this);
    return *this;
  }

  // GCC: template<class _Tp1>
  //        __shared_ptr& operator=(__shared_ptr<_Tp1, _Lp>&& __r) noexcept
  template<typename _Tp1>
  __shared_ptr&
  operator=(const cxx14::tag<__shared_ptr<_Tp1, _Lp> >& __r)
  {
    __shared_ptr(cxx14::move(__r)).swap(*this);
    return *this;
  }

  // GCC: template<typename _Tp1, typename _Del>
  //        __shared_ptr& operator=(unique_ptr<_Tp1, _Del>&& __r)
  template<typename _Tp1, typename _Del>
  __shared_ptr&
  operator=(const cxx14::tag<unique_ptr<_Tp1, _Del> >& __r)
  {
    __shared_ptr(cxx14::move(__r)).swap(*this);
    return *this;
  }

  void
  reset()
  { __shared_ptr().swap(*this); }

  template<typename _Tp1>
  void
  reset(_Tp1* __p) // _Tp1 must be complete.
  {
    // Catch self-reset errors.（GCC 的 __glibcxx_assert 在 release 构建里是空操作）
    __shared_ptr(__p).swap(*this);
  }

  template<typename _Tp1, typename _Deleter>
  void
  reset(_Tp1* __p, _Deleter __d)
  { __shared_ptr(__p, __d).swap(*this); }

  template<typename _Tp1, typename _Deleter, typename _Alloc>
  void
  reset(_Tp1* __p, _Deleter __d, _Alloc __a)
  { __shared_ptr(__p, __d, __a).swap(*this); }

  // Allow class instantiation when _Tp is [cv-qual] void.
  typename add_lvalue_reference<_Tp>::type
  operator*() const
  { return *_M_ptr; }

  _Tp*
  operator->() const
  { return _M_ptr; }

  _Tp*
  get() const
  { return _M_ptr; }

  // GCC: explicit operator bool() const
  // C++98 安全布尔惯用法：转成“成员函数指针”，if/while/!/&&/||/?: 里能当 bool 用，
  // 但不会隐式变成 int（避免 p + 1 之类的误用）。
  // 注意：转换类型名必须在转换函数声明之前可见，故 typedef 放在这里（public）。
  typedef void (__shared_ptr::*_UnspecifiedBoolType_)() const;

  operator _UnspecifiedBoolType_() const
  { return _M_ptr == 0 ? 0 : &__shared_ptr::_M_bool_dummy; }

  bool
  unique() const
  { return _M_refcount._M_unique(); }

  long
  use_count() const
  { return _M_refcount._M_get_use_count(); }

  void
  swap(__shared_ptr<_Tp, _Lp>& __other)
  {
    _Sp_impl::_S_swap(_M_ptr, __other._M_ptr);
    _M_refcount._M_swap(__other._M_refcount);
  }

  template<typename _Tp1>
  bool
  owner_before(__shared_ptr<_Tp1, _Lp> const& __rhs) const
  { return _M_refcount._M_less(__rhs._M_refcount); }

  template<typename _Tp1>
  bool
  owner_before(__weak_ptr<_Tp1, _Lp> const& __rhs) const
  { return _M_refcount._M_less(__rhs._M_refcount); }

protected:
  // This constructor is non-standard, it is used by allocate_shared.
  // GCC: template<typename _Alloc, typename... _Args>
  //        __shared_ptr(_Sp_make_shared_tag __tag, const _Alloc& __a,
  //                     _Args&&... __args)
  template<typename _Alloc>
  __shared_ptr(_Sp_make_shared_tag __tag, const _Alloc& __a)
  : _M_ptr(0), _M_refcount(__tag, (_Tp*)0, __a)
  {
    // _M_ptr needs to point to the newly constructed object.
    // This relies on _Sp_counted_ptr_inplace::_M_get_deleter.
    void* __p = _M_refcount._M_get_deleter(typeid(__tag));
    _M_ptr = static_cast<_Tp*>(__p);
    __enable_shared_from_this_helper(_M_refcount, _M_ptr, _M_ptr);
  }

  template<typename _Alloc, typename _A1>
  __shared_ptr(_Sp_make_shared_tag __tag, const _Alloc& __a, const _A1& __a1)
  : _M_ptr(0), _M_refcount(__tag, (_Tp*)0, __a, __a1)
  {
    void* __p = _M_refcount._M_get_deleter(typeid(__tag));
    _M_ptr = static_cast<_Tp*>(__p);
    __enable_shared_from_this_helper(_M_refcount, _M_ptr, _M_ptr);
  }

  template<typename _Alloc, typename _A1, typename _A2>
  __shared_ptr(_Sp_make_shared_tag __tag, const _Alloc& __a,
               const _A1& __a1, const _A2& __a2)
  : _M_ptr(0), _M_refcount(__tag, (_Tp*)0, __a, __a1, __a2)
  {
    void* __p = _M_refcount._M_get_deleter(typeid(__tag));
    _M_ptr = static_cast<_Tp*>(__p);
    __enable_shared_from_this_helper(_M_refcount, _M_ptr, _M_ptr);
  }

  template<typename _Alloc, typename _A1, typename _A2, typename _A3>
  __shared_ptr(_Sp_make_shared_tag __tag, const _Alloc& __a,
               const _A1& __a1, const _A2& __a2, const _A3& __a3)
  : _M_ptr(0), _M_refcount(__tag, (_Tp*)0, __a, __a1, __a2, __a3)
  {
    void* __p = _M_refcount._M_get_deleter(typeid(__tag));
    _M_ptr = static_cast<_Tp*>(__p);
    __enable_shared_from_this_helper(_M_refcount, _M_ptr, _M_ptr);
  }

  template<typename _Alloc, typename _A1, typename _A2, typename _A3,
           typename _A4>
  __shared_ptr(_Sp_make_shared_tag __tag, const _Alloc& __a,
               const _A1& __a1, const _A2& __a2, const _A3& __a3,
               const _A4& __a4)
  : _M_ptr(0), _M_refcount(__tag, (_Tp*)0, __a, __a1, __a2, __a3, __a4)
  {
    void* __p = _M_refcount._M_get_deleter(typeid(__tag));
    _M_ptr = static_cast<_Tp*>(__p);
    __enable_shared_from_this_helper(_M_refcount, _M_ptr, _M_ptr);
  }

  // 以下 friend 对应 GCC 的
  //   template<typename _Tp1, _Lock_policy _Lp1, typename _Alloc,
  //            typename... _Args> friend __shared_ptr<_Tp1, _Lp1>
  //   __allocate_shared(const _Alloc& __a, _Args&&... __args);
  // 的 0~4 元展开。
  template<typename _Tp1, _Lock_policy _Lp1, typename _Alloc>
  friend __shared_ptr<_Tp1, _Lp1>
  __allocate_shared(const _Alloc&);

  template<typename _Tp1, _Lock_policy _Lp1, typename _Alloc, typename _A1>
  friend __shared_ptr<_Tp1, _Lp1>
  __allocate_shared(const _Alloc&, const _A1&);

  template<typename _Tp1, _Lock_policy _Lp1, typename _Alloc, typename _A1,
           typename _A2>
  friend __shared_ptr<_Tp1, _Lp1>
  __allocate_shared(const _Alloc&, const _A1&, const _A2&);

  template<typename _Tp1, _Lock_policy _Lp1, typename _Alloc, typename _A1,
           typename _A2, typename _A3>
  friend __shared_ptr<_Tp1, _Lp1>
  __allocate_shared(const _Alloc&, const _A1&, const _A2&, const _A3&);

  template<typename _Tp1, _Lock_policy _Lp1, typename _Alloc, typename _A1,
           typename _A2, typename _A3, typename _A4>
  friend __shared_ptr<_Tp1, _Lp1>
  __allocate_shared(const _Alloc&, const _A1&, const _A2&, const _A3&,
                    const _A4&);

  // This constructor is used by __weak_ptr::lock() and
  // shared_ptr::shared_ptr(const weak_ptr&, std::nothrow_t).
  __shared_ptr(const __weak_ptr<_Tp, _Lp>& __r, std::nothrow_t)
  : _M_refcount(__r._M_refcount, std::nothrow)
  {
    _M_ptr = _M_refcount._M_get_use_count() ? __r._M_ptr : 0;
  }

  friend class __weak_ptr<_Tp, _Lp>;

private:
  void*
  _M_get_deleter(const std::type_info& __ti) const
  { return _M_refcount._M_get_deleter(__ti); }

  template<typename _Tp1, _Lock_policy _Lp1> friend class __shared_ptr;
  template<typename _Tp1, _Lock_policy _Lp1> friend class __weak_ptr;

  template<typename _Del, typename _Tp1, _Lock_policy _Lp1>
  friend _Del* get_deleter(const __shared_ptr<_Tp1, _Lp1>&);

  // 安全布尔惯用法的占位成员函数（转换函数在其后声明，函数体延迟到类完整后解析）。
  void _M_bool_dummy() const { }

  _Tp*                 _M_ptr;         // Contained pointer.
  __shared_count<_Lp>  _M_refcount;    // Reference counter.
};

// ---------------------------------------------------------------------------
// 9. __shared_ptr 的非成员接口：比较 / 比较器 / swap / 指针转型
// ---------------------------------------------------------------------------

// 20.7.2.2.7 shared_ptr comparisons
// 说明：GCC 的 nullptr_t 重载（operator==(p, nullptr_t) 等）在 C++98 下没有对应
// 关键字/类型，按任务要求删除；空指针比较请写 p.get() == 0，或用默认构造的
// shared_ptr 作比较对象。
template<typename _Tp1, typename _Tp2, _Lock_policy _Lp>
inline bool
operator==(const __shared_ptr<_Tp1, _Lp>& __a,
           const __shared_ptr<_Tp2, _Lp>& __b)
{ return __a.get() == __b.get(); }

template<typename _Tp1, typename _Tp2, _Lock_policy _Lp>
inline bool
operator!=(const __shared_ptr<_Tp1, _Lp>& __a,
           const __shared_ptr<_Tp2, _Lp>& __b)
{ return __a.get() != __b.get(); }

template<typename _Tp1, typename _Tp2, _Lock_policy _Lp>
inline bool
operator<(const __shared_ptr<_Tp1, _Lp>& __a,
          const __shared_ptr<_Tp2, _Lp>& __b)
{
  return _Sp_impl::_S_less(__a.get(), __b.get());
}

template<typename _Tp1, typename _Tp2, _Lock_policy _Lp>
inline bool
operator<=(const __shared_ptr<_Tp1, _Lp>& __a,
           const __shared_ptr<_Tp2, _Lp>& __b)
{ return !(__b < __a); }

template<typename _Tp1, typename _Tp2, _Lock_policy _Lp>
inline bool
operator>(const __shared_ptr<_Tp1, _Lp>& __a,
          const __shared_ptr<_Tp2, _Lp>& __b)
{ return (__b < __a); }

template<typename _Tp1, typename _Tp2, _Lock_policy _Lp>
inline bool
operator>=(const __shared_ptr<_Tp1, _Lp>& __a,
           const __shared_ptr<_Tp2, _Lp>& __b)
{ return !(__a < __b); }

template<typename _Sp>
struct _Sp_less
{
  bool
  operator()(const _Sp& __lhs, const _Sp& __rhs) const
  {
    return _Sp_impl::_S_less(__lhs.get(), __rhs.get());
  }
};

template<typename _Tp, _Lock_policy _Lp>
struct less<__shared_ptr<_Tp, _Lp> >
: public _Sp_less<__shared_ptr<_Tp, _Lp> >
{ };

// 20.7.2.2.8 shared_ptr specialized algorithms.
template<typename _Tp, _Lock_policy _Lp>
inline void
swap(__shared_ptr<_Tp, _Lp>& __a, __shared_ptr<_Tp, _Lp>& __b)
{ __a.swap(__b); }

// 20.7.2.2.9 shared_ptr casts

// The seemingly equivalent code:
// shared_ptr<_Tp, _Lp>(static_cast<_Tp*>(__r.get()))
// will eventually result in undefined behaviour, attempting to
// delete the same object twice.
/// static_pointer_cast
template<typename _Tp, typename _Tp1, _Lock_policy _Lp>
inline __shared_ptr<_Tp, _Lp>
static_pointer_cast(const __shared_ptr<_Tp1, _Lp>& __r)
{ return __shared_ptr<_Tp, _Lp>(__r, static_cast<_Tp*>(__r.get())); }

// The seemingly equivalent code:
// shared_ptr<_Tp, _Lp>(const_cast<_Tp*>(__r.get()))
// will eventually result in undefined behaviour, attempting to
// delete the same object twice.
/// const_pointer_cast
template<typename _Tp, typename _Tp1, _Lock_policy _Lp>
inline __shared_ptr<_Tp, _Lp>
const_pointer_cast(const __shared_ptr<_Tp1, _Lp>& __r)
{ return __shared_ptr<_Tp, _Lp>(__r, const_cast<_Tp*>(__r.get())); }

// The seemingly equivalent code:
// shared_ptr<_Tp, _Lp>(dynamic_cast<_Tp*>(__r.get()))
// will eventually result in undefined behaviour, attempting to
// delete the same object twice.
/// dynamic_pointer_cast
template<typename _Tp, typename _Tp1, _Lock_policy _Lp>
inline __shared_ptr<_Tp, _Lp>
dynamic_pointer_cast(const __shared_ptr<_Tp1, _Lp>& __r)
{
  if (_Tp* __p = dynamic_cast<_Tp*>(__r.get()))
    return __shared_ptr<_Tp, _Lp>(__r, __p);
  return __shared_ptr<_Tp, _Lp>();
}

// ---------------------------------------------------------------------------
// 10. __weak_ptr
// ---------------------------------------------------------------------------
template<typename _Tp, _Lock_policy _Lp>
class __weak_ptr
{
public:
  typedef _Tp element_type;

  __weak_ptr()
  : _M_ptr(0), _M_refcount()
  { }

  // GCC: __weak_ptr(const __weak_ptr&) noexcept = default;
  //      ~__weak_ptr() = default;
  // C++98：删掉声明，交给隐式生成的拷贝构造/析构（成员的拷贝/析构语义与
  // defaulted 完全一致：__weak_count 拷贝构造会加弱引用）。

  // The "obvious" converting constructor implementation:
  //
  //  template<typename _Tp1>
  //    __weak_ptr(const __weak_ptr<_Tp1, _Lp>& __r)
  //    : _M_ptr(__r._M_ptr), _M_refcount(__r._M_refcount) // never throws
  //    { }
  //
  // has a serious problem.
  //
  //  __r._M_ptr may already have been invalidated. The _M_ptr(__r._M_ptr)
  //  conversion may require access to *__r._M_ptr (virtual inheritance).
  //
  // It is not possible to avoid spurious access violations since
  // in multithreaded programs __r._M_ptr may be invalidated at any point.
  template<typename _Tp1>
  __weak_ptr(const __weak_ptr<_Tp1, _Lp>& __r)
  : _M_refcount(__r._M_refcount)
  { _M_ptr = __r.lock().get(); }

  template<typename _Tp1>
  __weak_ptr(const __shared_ptr<_Tp1, _Lp>& __r)
  : _M_ptr(__r._M_ptr), _M_refcount(__r._M_refcount)
  { }

  // GCC: __weak_ptr(__weak_ptr&& __r) noexcept
  __weak_ptr(const cxx14::tag<__weak_ptr>& __r)
  : _M_ptr(__r.get()._M_ptr), _M_refcount(cxx14::move(__r.get()._M_refcount))
  { __r.get()._M_ptr = 0; }

  // GCC: template<typename _Tp1, typename = _Convertible<_Tp1*>>
  //        __weak_ptr(__weak_ptr<_Tp1, _Lp>&& __r) noexcept
  template<typename _Tp1>
  __weak_ptr(const cxx14::tag<__weak_ptr<_Tp1, _Lp> >& __r)
  : _M_ptr(__r.get().lock().get()),
    _M_refcount(cxx14::move(__r.get()._M_refcount))
  { __r.get()._M_ptr = 0; }

  // GCC: __weak_ptr& operator=(const __weak_ptr& __r) noexcept = default;
  // C++98：删掉声明，交给隐式生成的拷贝赋值。

  template<typename _Tp1>
  __weak_ptr&
  operator=(const __weak_ptr<_Tp1, _Lp>& __r)
  {
    _M_ptr = __r.lock().get();
    _M_refcount = __r._M_refcount;
    return *this;
  }

  template<typename _Tp1>
  __weak_ptr&
  operator=(const __shared_ptr<_Tp1, _Lp>& __r)
  {
    _M_ptr = __r._M_ptr;
    _M_refcount = __r._M_refcount;
    return *this;
  }

  // GCC: __weak_ptr& operator=(__weak_ptr&& __r) noexcept
  __weak_ptr&
  operator=(const cxx14::tag<__weak_ptr>& __r)
  {
    _M_ptr = __r.get()._M_ptr;
    _M_refcount = cxx14::move(__r.get()._M_refcount);
    __r.get()._M_ptr = 0;
    return *this;
  }

  // GCC: template<typename _Tp1>
  //        __weak_ptr& operator=(__weak_ptr<_Tp1, _Lp>&& __r) noexcept
  template<typename _Tp1>
  __weak_ptr&
  operator=(const cxx14::tag<__weak_ptr<_Tp1, _Lp> >& __r)
  {
    _M_ptr = __r.get().lock().get();
    _M_refcount = cxx14::move(__r.get()._M_refcount);
    __r.get()._M_ptr = 0;
    return *this;
  }

  __shared_ptr<_Tp, _Lp>
  lock() const
  { return __shared_ptr<element_type, _Lp>(*this, std::nothrow); }

  long
  use_count() const
  { return _M_refcount._M_get_use_count(); }

  bool
  expired() const
  { return _M_refcount._M_get_use_count() == 0; }

  template<typename _Tp1>
  bool
  owner_before(const __shared_ptr<_Tp1, _Lp>& __rhs) const
  { return _M_refcount._M_less(__rhs._M_refcount); }

  template<typename _Tp1>
  bool
  owner_before(const __weak_ptr<_Tp1, _Lp>& __rhs) const
  { return _M_refcount._M_less(__rhs._M_refcount); }

  void
  reset()
  { __weak_ptr().swap(*this); }

  void
  swap(__weak_ptr& __s)
  {
    _Sp_impl::_S_swap(_M_ptr, __s._M_ptr);
    _M_refcount._M_swap(__s._M_refcount);
  }

private:
  // Used by __enable_shared_from_this.
  void
  _M_assign(_Tp* __ptr, const __shared_count<_Lp>& __refcount)
  {
    if (use_count() == 0)
      {
        _M_ptr = __ptr;
        _M_refcount = __refcount;
      }
  }

  template<typename _Tp1, _Lock_policy _Lp1> friend class __shared_ptr;
  template<typename _Tp1, _Lock_policy _Lp1> friend class __weak_ptr;
  friend class __enable_shared_from_this<_Tp, _Lp>;
  friend class enable_shared_from_this<_Tp>;

  _Tp*                _M_ptr;         // Contained pointer.
  __weak_count<_Lp>   _M_refcount;    // Reference counter.
};

// 20.7.2.3.6 weak_ptr specialized algorithms.
template<typename _Tp, _Lock_policy _Lp>
inline void
swap(__weak_ptr<_Tp, _Lp>& __a, __weak_ptr<_Tp, _Lp>& __b)
{ __a.swap(__b); }

// ---------------------------------------------------------------------------
// 11. owner_less / enable_shared_from_this（内部实现）
// ---------------------------------------------------------------------------
template<typename _Tp, typename _Tp1>
struct _Sp_owner_less
{
  bool
  operator()(const _Tp& __lhs, const _Tp& __rhs) const
  { return __lhs.owner_before(__rhs); }

  bool
  operator()(const _Tp& __lhs, const _Tp1& __rhs) const
  { return __lhs.owner_before(__rhs); }

  bool
  operator()(const _Tp1& __lhs, const _Tp& __rhs) const
  { return __lhs.owner_before(__rhs); }
};

template<typename _Tp, _Lock_policy _Lp>
struct owner_less<__shared_ptr<_Tp, _Lp> >
: public _Sp_owner_less<__shared_ptr<_Tp, _Lp>, __weak_ptr<_Tp, _Lp> >
{ };

template<typename _Tp, _Lock_policy _Lp>
struct owner_less<__weak_ptr<_Tp, _Lp> >
: public _Sp_owner_less<__weak_ptr<_Tp, _Lp>, __shared_ptr<_Tp, _Lp> >
{ };

template<typename _Tp, _Lock_policy _Lp>
class __enable_shared_from_this
{
protected:
  __enable_shared_from_this() { }

  __enable_shared_from_this(const __enable_shared_from_this&) { }

  __enable_shared_from_this&
  operator=(const __enable_shared_from_this&)
  { return *this; }

  ~__enable_shared_from_this() { }

public:
  __shared_ptr<_Tp, _Lp>
  shared_from_this()
  { return __shared_ptr<_Tp, _Lp>(this->_M_weak_this); }

  __shared_ptr<const _Tp, _Lp>
  shared_from_this() const
  { return __shared_ptr<const _Tp, _Lp>(this->_M_weak_this); }

private:
  template<typename _Tp1>
  void
  _M_weak_assign(_Tp1* __p, const __shared_count<_Lp>& __n) const
  { _M_weak_this._M_assign(__p, __n); }

  template<_Lock_policy _Lp1, typename _Tp1, typename _Tp2>
  friend void
  __enable_shared_from_this_helper(const __shared_count<_Lp1>&,
                                   const __enable_shared_from_this<_Tp1,
                                   _Lp1>*,
                                   const _Tp2*);

  mutable __weak_ptr<_Tp, _Lp>  _M_weak_this;
};

template<_Lock_policy _Lp1, typename _Tp1, typename _Tp2>
inline void
__enable_shared_from_this_helper(const __shared_count<_Lp1>& __pn,
                                 const __enable_shared_from_this<_Tp1,
                                 _Lp1>* __pe,
                                 const _Tp2* __px)
{
  if (__pe != 0)
    __pe->_M_weak_assign(const_cast<_Tp2*>(__px), __pn);
}

// ---------------------------------------------------------------------------
// 12. __allocate_shared / __make_shared（0~4 元固定元数展开）
// ---------------------------------------------------------------------------
template<typename _Tp, _Lock_policy _Lp, typename _Alloc>
inline __shared_ptr<_Tp, _Lp>
__allocate_shared(const _Alloc& __a)
{
  return __shared_ptr<_Tp, _Lp>(_Sp_make_shared_tag(), __a);
}

template<typename _Tp, _Lock_policy _Lp, typename _Alloc, typename _A1>
inline __shared_ptr<_Tp, _Lp>
__allocate_shared(const _Alloc& __a, const _A1& __a1)
{
  return __shared_ptr<_Tp, _Lp>(_Sp_make_shared_tag(), __a, __a1);
}

template<typename _Tp, _Lock_policy _Lp, typename _Alloc, typename _A1,
         typename _A2>
inline __shared_ptr<_Tp, _Lp>
__allocate_shared(const _Alloc& __a, const _A1& __a1, const _A2& __a2)
{
  return __shared_ptr<_Tp, _Lp>(_Sp_make_shared_tag(), __a, __a1, __a2);
}

template<typename _Tp, _Lock_policy _Lp, typename _Alloc, typename _A1,
         typename _A2, typename _A3>
inline __shared_ptr<_Tp, _Lp>
__allocate_shared(const _Alloc& __a, const _A1& __a1, const _A2& __a2,
                  const _A3& __a3)
{
  return __shared_ptr<_Tp, _Lp>(_Sp_make_shared_tag(), __a, __a1, __a2, __a3);
}

template<typename _Tp, _Lock_policy _Lp, typename _Alloc, typename _A1,
         typename _A2, typename _A3, typename _A4>
inline __shared_ptr<_Tp, _Lp>
__allocate_shared(const _Alloc& __a, const _A1& __a1, const _A2& __a2,
                  const _A3& __a3, const _A4& __a4)
{
  return __shared_ptr<_Tp, _Lp>(_Sp_make_shared_tag(), __a, __a1, __a2, __a3,
                                __a4);
}

template<typename _Tp, _Lock_policy _Lp>
inline __shared_ptr<_Tp, _Lp>
__make_shared()
{
  typedef typename remove_const<_Tp>::type _Tp_nc;
  return __allocate_shared<_Tp, _Lp>(
      _Sp_impl::_Sp_default_allocator<_Tp_nc>());
}

template<typename _Tp, _Lock_policy _Lp, typename _A1>
inline __shared_ptr<_Tp, _Lp>
__make_shared(const _A1& __a1)
{
  typedef typename remove_const<_Tp>::type _Tp_nc;
  return __allocate_shared<_Tp, _Lp>(
      _Sp_impl::_Sp_default_allocator<_Tp_nc>(), __a1);
}

template<typename _Tp, _Lock_policy _Lp, typename _A1, typename _A2>
inline __shared_ptr<_Tp, _Lp>
__make_shared(const _A1& __a1, const _A2& __a2)
{
  typedef typename remove_const<_Tp>::type _Tp_nc;
  return __allocate_shared<_Tp, _Lp>(
      _Sp_impl::_Sp_default_allocator<_Tp_nc>(), __a1, __a2);
}

template<typename _Tp, _Lock_policy _Lp, typename _A1, typename _A2,
         typename _A3>
inline __shared_ptr<_Tp, _Lp>
__make_shared(const _A1& __a1, const _A2& __a2, const _A3& __a3)
{
  typedef typename remove_const<_Tp>::type _Tp_nc;
  return __allocate_shared<_Tp, _Lp>(
      _Sp_impl::_Sp_default_allocator<_Tp_nc>(), __a1, __a2, __a3);
}

template<typename _Tp, _Lock_policy _Lp, typename _A1, typename _A2,
         typename _A3, typename _A4>
inline __shared_ptr<_Tp, _Lp>
__make_shared(const _A1& __a1, const _A2& __a2, const _A3& __a3,
              const _A4& __a4)
{
  typedef typename remove_const<_Tp>::type _Tp_nc;
  return __allocate_shared<_Tp, _Lp>(
      _Sp_impl::_Sp_default_allocator<_Tp_nc>(), __a1, __a2, __a3, __a4);
}

// ---------------------------------------------------------------------------
// 13. SKIP：std::hash 特化
// ---------------------------------------------------------------------------
// GCC 6.4 在文件末尾为 __shared_ptr<_Tp, _Lp> 提供了
//   template<typename _Tp, _Lock_policy _Lp>
//     struct hash<__shared_ptr<_Tp, _Lp>> : public __hash_base<size_t, ...>
// 的 std::hash 偏特化。C++98 标准库没有 std::hash（<functional> 里只有
// unary_function/binary_function 等），也不允许对 std 模板做偏特化，故 SKIP。
// 需要哈希 shared_ptr 的容器请自定义 hash 仿函数（例如对 get() 指针取值哈希）。

} // namespace cxx14

#endif // _CXX14_SHARED_PTR_BASE_HPP
