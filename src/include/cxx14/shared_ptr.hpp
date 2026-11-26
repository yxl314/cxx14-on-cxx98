#ifndef _CXX14_SHARED_PTR_HPP
#define _CXX14_SHARED_PTR_HPP 1

// ===========================================================================
// cxx14/shared_ptr.hpp —— shared_ptr / weak_ptr 公开接口（纯 C++98 版）
//
// 改造自 GCC 6.4 libstdc++ 的 bits/shared_ptr.h（645 行 C++14 源码）。
// 实现细节全部在 shared_ptr_base.hpp（对应 GCC 的 bits/shared_ptr_base.h），
// 本文件保留 GCC 的公开类与自由函数：
//   shared_ptr<T>（含 aliasing 构造、转换构造、unique_ptr 互操作、比较、
//                  指针转型、swap、get_deleter）
//   weak_ptr<T>（lock/expired/use_count/owner_before/重置/交换）
//   enable_shared_from_this<T>（shared_from_this）
//   owner_less<shared_ptr<T>> / owner_less<weak_ptr<T>>
//   allocate_shared / make_shared（0~4 元固定元数重载）
//
// C++11 -> C++98 替换方式与 shared_ptr_base.hpp 文件头相同，本文件特有：
//   * 默认模板实参 `typename = _Convertible<_Tp1*>` 的约束去掉（C++98 不允许
//     函数模板默认模板实参；非法转换在基类成员初始化处自然报错）；
//   * `shared_ptr(shared_ptr&&)` / `operator=(shared_ptr&&)` 改为
//     `const cxx14::tag<shared_ptr>&` 入口（move.hpp）；
//   * 变参 make_shared/allocate_shared 展开为 0~4 元重载（variadic.hpp）；
//   * std::hash<shared_ptr<T>> 偏特化 SKIP（C++98 无 std::hash）；
//   * operator<<(basic_ostream&, shared_ptr) SKIP（本移植不引入 <ostream>，
//     见文件末尾说明；需要打印请输出 p.get()）；
//   * nullptr_t 重载删除（见 shared_ptr_base.hpp 文件头降级 5）。
// ===========================================================================

#include "shared_ptr_base.hpp"

namespace cxx14
{

/**
 * @addtogroup pointer_abstractions
 * @{
 */

// 20.7.2.2.11 shared_ptr I/O
// GCC: template<typename _Ch, typename _Tr, typename _Tp, _Lock_policy _Lp>
//        inline std::basic_ostream<_Ch, _Tr>&
//        operator<<(std::basic_ostream<_Ch, _Tr>& __os,
//                   const __shared_ptr<_Tp, _Lp>& __p)
// SKIP（本移植不 include <ostream>，避免把流库拖进纯 C++98 头集合；
// 需要打印时写 __os << __p.get()）。

/**
 * 20.7.2.2.10 shared_ptr get_deleter
 * @brief 取回 shared_ptr 用的删除器（需要 RTTI）。
 */
template<typename _Del, typename _Tp, _Lock_policy _Lp>
inline _Del*
get_deleter(const __shared_ptr<_Tp, _Lp>& __p)
{
#if defined(__GXX_RTTI)
  return static_cast<_Del*>(__p._M_get_deleter(typeid(_Del)));
#else
  return 0;
#endif
}

/**
 *  @brief  A smart pointer with reference-counted copy semantics.
 *
 *  The object pointed to is deleted when the last shared_ptr pointing to
 *  it is destroyed or reset.
 */
template<typename _Tp>
class shared_ptr : public __shared_ptr<_Tp>
{
public:
  /**
   *  @brief  Construct an empty %shared_ptr.
   *  @post   use_count()==0 && get()==0
   */
  shared_ptr()
  : __shared_ptr<_Tp>() { }

  // GCC: shared_ptr(const shared_ptr&) noexcept = default;
  // C++98：隐式拷贝构造调用基类拷贝构造，语义相同。

  /**
   *  @brief  Construct a %shared_ptr that owns the pointer @a __p.
   *  @param  __p  A pointer that is convertible to element_type*.
   *  @post   use_count() == 1 && get() == __p
   *  @throw  std::bad_alloc, in which case @c delete @a __p is called.
   */
  template<typename _Tp1>
  explicit shared_ptr(_Tp1* __p)
  : __shared_ptr<_Tp>(__p) { }

  /**
   *  @brief  Construct a %shared_ptr that owns the pointer @a __p
   *          and the deleter @a __d.
   *  @param  __p  A pointer.
   *  @param  __d  A deleter.
   *  @post   use_count() == 1 && get() == __p
   *  @throw  std::bad_alloc, in which case @a __d(__p) is called.
   *
   *  Requirements: _Deleter's copy constructor and destructor must
   *  not throw
   *
   *  __shared_ptr will release __p by calling __d(__p)
   */
  template<typename _Tp1, typename _Deleter>
  shared_ptr(_Tp1* __p, _Deleter __d)
  : __shared_ptr<_Tp>(__p, __d) { }

  /**
   *  @brief  Construct a %shared_ptr that owns a null pointer
   *          and the deleter @a __d.
   *  @param  __p  A null pointer constant.
   *  @param  __d  A deleter.
   *  @post   use_count() == 1 && get() == __p
   *  @throw  std::bad_alloc, in which case @a __d(__p) is called.
   *
   *  Requirements: _Deleter's copy constructor and destructor must
   *  not throw
   *
   *  The last owner will call __d(__p)
   */
  // GCC 另有 shared_ptr(nullptr_t, _Deleter) 重载；C++98 无 nullptr_t，
  // 删除该重载（需要空指针 + 删除器时写 shared_ptr<T> p((T*)0, d)）。

  /**
   *  @brief  Construct a %shared_ptr that owns the pointer @a __p
   *          and the deleter @a __d.
   *  @param  __p  A pointer.
   *  @param  __d  A deleter.
   *  @param  __a  An allocator.
   *  @post   use_count() == 1 && get() == __p
   *  @throw  std::bad_alloc, in which case @a __d(__p) is called.
   *
   *  Requirements: _Deleter's copy constructor and destructor must
   *  not throw _Alloc's copy constructor and destructor must not
   *  throw.
   *
   *  __shared_ptr will release __p by calling __d(__p)
   */
  template<typename _Tp1, typename _Deleter, typename _Alloc>
  shared_ptr(_Tp1* __p, _Deleter __d, _Alloc __a)
  : __shared_ptr<_Tp>(__p, __d, __a) { }

  // GCC 另有 shared_ptr(nullptr_t, _Deleter, _Alloc) 重载；C++98 删除。

  // Aliasing constructor

  /**
   *  @brief  Constructs a %shared_ptr instance that stores @a __p
   *          and shares ownership with @a __r.
   *  @param  __r  A %shared_ptr.
   *  @param  __p  A pointer that will remain valid while @a *__r is valid.
   *  @post   get() == __p && use_count() == __r.use_count()
   *
   *  This can be used to construct a @c shared_ptr to a sub-object
   *  of an object managed by an existing @c shared_ptr.
   *
   * @code
   * shared_ptr< pair<int,int> > pii(new pair<int,int>());
   * shared_ptr<int> pi(pii, &pii->first);
   * assert(pii.use_count() == 2);
   * @endcode
   */
  template<typename _Tp1>
  shared_ptr(const shared_ptr<_Tp1>& __r, _Tp* __p)
  : __shared_ptr<_Tp>(__r, __p) { }

  /**
   *  @brief  If @a __r is empty, constructs an empty %shared_ptr;
   *          otherwise construct a %shared_ptr that shares ownership
   *          with @a __r.
   *  @param  __r  A %shared_ptr.
   *  @post   get() == __r.get() && use_count() == __r.use_count()
   */
  // GCC: template<typename _Tp1, typename = _Convertible<_Tp1*>>
  //        shared_ptr(const shared_ptr<_Tp1>& __r) noexcept
  template<typename _Tp1>
  shared_ptr(const shared_ptr<_Tp1>& __r)
  : __shared_ptr<_Tp>(__r) { }

  /**
   *  @brief  Move-constructs a %shared_ptr instance from @a __r.
   *  @param  __r  A %shared_ptr rvalue.
   *  @post   *this contains the old value of @a __r, @a __r is empty.
   */
  shared_ptr(const cxx14::tag<shared_ptr>& __r)
  : __shared_ptr<_Tp>()
  { this->swap(__r.get()); }

  /**
   *  @brief  Move-constructs a %shared_ptr instance from @a __r.
   *  @param  __r  A %shared_ptr rvalue.
   *  @post   *this contains the old value of @a __r, @a __r is empty.
   */
  template<typename _Tp1>
  shared_ptr(const cxx14::tag<shared_ptr<_Tp1> >& __r)
  : __shared_ptr<_Tp>(cxx14::move(static_cast<__shared_ptr<_Tp1>&>(__r.get())))
  { }

  /**
   *  @brief  Constructs a %shared_ptr that shares ownership with @a __r
   *          and stores a copy of the pointer stored in @a __r.
   *  @param  __r  A weak_ptr.
   *  @post   use_count() == __r.use_count()
   *  @throw  bad_weak_ptr when __r.expired(),
   *          in which case the constructor has no effect.
   */
  template<typename _Tp1>
  explicit shared_ptr(const weak_ptr<_Tp1>& __r)
  : __shared_ptr<_Tp>(__r) { }

  // _GLIBCXX_RESOLVE_LIB_DEFECTS
  // 2399. shared_ptr's constructor from unique_ptr should be constrained
  // GCC: template<typename _Tp1, typename _Del,
  //                typename = _Convertible<typename unique_ptr<_Tp1,_Del>::pointer>>
  //        shared_ptr(unique_ptr<_Tp1, _Del>&& __r)
  template<typename _Tp1, typename _Del>
  shared_ptr(const cxx14::tag<unique_ptr<_Tp1, _Del> >& __r)
  : __shared_ptr<_Tp>(cxx14::move(__r)) { }

  /**
   *  @brief  Construct an empty %shared_ptr.
   *  @post   use_count() == 0 && get() == nullptr
   */
  // GCC: constexpr shared_ptr(nullptr_t) noexcept : shared_ptr() { }
  // C++98 无 nullptr_t，删除；空 shared_ptr 用默认构造。

  // GCC: shared_ptr& operator=(const shared_ptr&) noexcept = default;
  // C++98：隐式拷贝赋值调用基类拷贝赋值，语义相同。

  template<typename _Tp1>
  shared_ptr&
  operator=(const shared_ptr<_Tp1>& __r)
  {
    this->__shared_ptr<_Tp>::operator=(__r);
    return *this;
  }

  // 说明：tag 里装的是 shared_ptr（派生类型），基类 operator= 要的是
  // tag<__shared_ptr<...>>；这里先构造临时 shared_ptr（其 tag 构造内部会把
  // 派生 tag 显式转成基类 tag），再 swap 进 *this。
  shared_ptr&
  operator=(const cxx14::tag<shared_ptr>& __r)
  {
    shared_ptr(cxx14::move(__r)).swap(*this);
    return *this;
  }

  template<typename _Tp1>
  shared_ptr&
  operator=(const cxx14::tag<shared_ptr<_Tp1> >& __r)
  {
    shared_ptr(cxx14::move(__r)).swap(*this);
    return *this;
  }

  template<typename _Tp1, typename _Del>
  shared_ptr&
  operator=(const cxx14::tag<unique_ptr<_Tp1, _Del> >& __r)
  {
    this->__shared_ptr<_Tp>::operator=(cxx14::move(__r));
    return *this;
  }

private:
  // This constructor is non-standard, it is used by allocate_shared.
  // GCC: template<typename _Alloc, typename... _Args>
  //        shared_ptr(_Sp_make_shared_tag __tag, const _Alloc& __a,
  //                   _Args&&... __args)
  template<typename _Alloc>
  shared_ptr(_Sp_make_shared_tag __tag, const _Alloc& __a)
  : __shared_ptr<_Tp>(__tag, __a)
  { }

  template<typename _Alloc, typename _A1>
  shared_ptr(_Sp_make_shared_tag __tag, const _Alloc& __a, const _A1& __a1)
  : __shared_ptr<_Tp>(__tag, __a, __a1)
  { }

  template<typename _Alloc, typename _A1, typename _A2>
  shared_ptr(_Sp_make_shared_tag __tag, const _Alloc& __a, const _A1& __a1,
             const _A2& __a2)
  : __shared_ptr<_Tp>(__tag, __a, __a1, __a2)
  { }

  template<typename _Alloc, typename _A1, typename _A2, typename _A3>
  shared_ptr(_Sp_make_shared_tag __tag, const _Alloc& __a, const _A1& __a1,
             const _A2& __a2, const _A3& __a3)
  : __shared_ptr<_Tp>(__tag, __a, __a1, __a2, __a3)
  { }

  template<typename _Alloc, typename _A1, typename _A2, typename _A3,
           typename _A4>
  shared_ptr(_Sp_make_shared_tag __tag, const _Alloc& __a, const _A1& __a1,
             const _A2& __a2, const _A3& __a3, const _A4& __a4)
  : __shared_ptr<_Tp>(__tag, __a, __a1, __a2, __a3, __a4)
  { }

  // GCC: template<typename _Tp1, typename _Alloc, typename... _Args>
  //        friend shared_ptr<_Tp1>
  //        allocate_shared(const _Alloc& __a, _Args&&... __args);
  // 的 0~4 元展开。
  template<typename _Tp1, typename _Alloc>
  friend shared_ptr<_Tp1>
  allocate_shared(const _Alloc&);

  template<typename _Tp1, typename _Alloc, typename _A1>
  friend shared_ptr<_Tp1>
  allocate_shared(const _Alloc&, const _A1&);

  template<typename _Tp1, typename _Alloc, typename _A1, typename _A2>
  friend shared_ptr<_Tp1>
  allocate_shared(const _Alloc&, const _A1&, const _A2&);

  template<typename _Tp1, typename _Alloc, typename _A1, typename _A2,
           typename _A3>
  friend shared_ptr<_Tp1>
  allocate_shared(const _Alloc&, const _A1&, const _A2&, const _A3&);

  template<typename _Tp1, typename _Alloc, typename _A1, typename _A2,
           typename _A3, typename _A4>
  friend shared_ptr<_Tp1>
  allocate_shared(const _Alloc&, const _A1&, const _A2&, const _A3&,
                  const _A4&);

  // This constructor is non-standard, it is used by weak_ptr::lock().
  shared_ptr(const weak_ptr<_Tp>& __r, std::nothrow_t)
  : __shared_ptr<_Tp>(__r, std::nothrow) { }

  friend class weak_ptr<_Tp>;
};

// ---------------------------------------------------------------------------
// 20.7.2.2.7 shared_ptr comparisons
// nullptr_t 重载按任务要求删除；空指针比较写 p.get() == 0。
// ---------------------------------------------------------------------------
template<typename _Tp1, typename _Tp2>
inline bool
operator==(const shared_ptr<_Tp1>& __a,
           const shared_ptr<_Tp2>& __b)
{ return __a.get() == __b.get(); }

template<typename _Tp1, typename _Tp2>
inline bool
operator!=(const shared_ptr<_Tp1>& __a,
           const shared_ptr<_Tp2>& __b)
{ return __a.get() != __b.get(); }

template<typename _Tp1, typename _Tp2>
inline bool
operator<(const shared_ptr<_Tp1>& __a,
          const shared_ptr<_Tp2>& __b)
{
  return _Sp_impl::_S_less(__a.get(), __b.get());
}

template<typename _Tp1, typename _Tp2>
inline bool
operator<=(const shared_ptr<_Tp1>& __a,
           const shared_ptr<_Tp2>& __b)
{ return !(__b < __a); }

template<typename _Tp1, typename _Tp2>
inline bool
operator>(const shared_ptr<_Tp1>& __a,
          const shared_ptr<_Tp2>& __b)
{ return (__b < __a); }

template<typename _Tp1, typename _Tp2>
inline bool
operator>=(const shared_ptr<_Tp1>& __a,
           const shared_ptr<_Tp2>& __b)
{ return !(__a < __b); }

template<typename _Tp>
struct less<shared_ptr<_Tp> > : public _Sp_less<shared_ptr<_Tp> >
{ };

// 20.7.2.2.8 shared_ptr specialized algorithms.
template<typename _Tp>
inline void
swap(shared_ptr<_Tp>& __a, shared_ptr<_Tp>& __b)
{ __a.swap(__b); }

// 20.7.2.2.9 shared_ptr casts.
template<typename _Tp, typename _Tp1>
inline shared_ptr<_Tp>
static_pointer_cast(const shared_ptr<_Tp1>& __r)
{ return shared_ptr<_Tp>(__r, static_cast<_Tp*>(__r.get())); }

template<typename _Tp, typename _Tp1>
inline shared_ptr<_Tp>
const_pointer_cast(const shared_ptr<_Tp1>& __r)
{ return shared_ptr<_Tp>(__r, const_cast<_Tp*>(__r.get())); }

template<typename _Tp, typename _Tp1>
inline shared_ptr<_Tp>
dynamic_pointer_cast(const shared_ptr<_Tp1>& __r)
{
  if (_Tp* __p = dynamic_cast<_Tp*>(__r.get()))
    return shared_ptr<_Tp>(__r, __p);
  return shared_ptr<_Tp>();
}

/**
 *  @brief  A smart pointer with weak semantics.
 *
 *  With forwarding constructors and assignment operators.
 */
template<typename _Tp>
class weak_ptr : public __weak_ptr<_Tp>
{
public:
  // GCC: constexpr weak_ptr() noexcept = default;
  // C++98：基类默认构造即可；这里显式写出来（类中已有其它构造函数，
  // 编译器不会再隐式生成默认构造）。
  weak_ptr()
  : __weak_ptr<_Tp>() { }

  template<typename _Tp1>
  weak_ptr(const shared_ptr<_Tp1>& __r)
  : __weak_ptr<_Tp>(__r) { }

  // GCC: weak_ptr(const weak_ptr&) noexcept = default;
  // C++98：隐式拷贝构造调用基类拷贝构造，语义相同。

  template<typename _Tp1>
  weak_ptr(const weak_ptr<_Tp1>& __r)
  : __weak_ptr<_Tp>(__r) { }

  // GCC: weak_ptr(weak_ptr&&) noexcept = default;
  weak_ptr(const cxx14::tag<weak_ptr>& __r)
  : __weak_ptr<_Tp>(cxx14::move(
        static_cast<__weak_ptr<_Tp>&>(__r.get()))) { }

  template<typename _Tp1>
  weak_ptr(const cxx14::tag<weak_ptr<_Tp1> >& __r)
  : __weak_ptr<_Tp>(cxx14::move(
        static_cast<__weak_ptr<_Tp1>&>(__r.get()))) { }

  // GCC: weak_ptr& operator=(const weak_ptr& __r) noexcept = default;
  // C++98：隐式拷贝赋值调用基类拷贝赋值，语义相同。

  template<typename _Tp1>
  weak_ptr&
  operator=(const weak_ptr<_Tp1>& __r)
  {
    this->__weak_ptr<_Tp>::operator=(__r);
    return *this;
  }

  template<typename _Tp1>
  weak_ptr&
  operator=(const shared_ptr<_Tp1>& __r)
  {
    this->__weak_ptr<_Tp>::operator=(__r);
    return *this;
  }

  // GCC: weak_ptr& operator=(weak_ptr&& __r) noexcept = default;
  weak_ptr&
  operator=(const cxx14::tag<weak_ptr>& __r)
  {
    this->__weak_ptr<_Tp>::operator=(cxx14::move(
        static_cast<__weak_ptr<_Tp>&>(__r.get())));
    return *this;
  }

  template<typename _Tp1>
  weak_ptr&
  operator=(const cxx14::tag<weak_ptr<_Tp1> >& __r)
  {
    this->__weak_ptr<_Tp>::operator=(cxx14::move(
        static_cast<__weak_ptr<_Tp1>&>(__r.get())));
    return *this;
  }

  shared_ptr<_Tp>
  lock() const
  { return shared_ptr<_Tp>(*this, std::nothrow); }
};

// 20.7.2.3.6 weak_ptr specialized algorithms.
template<typename _Tp>
inline void
swap(weak_ptr<_Tp>& __a, weak_ptr<_Tp>& __b)
{ __a.swap(__b); }

/// Primary template owner_less（已在 shared_ptr_base.hpp 前置声明）
// template<typename _Tp> struct owner_less;

/// Partial specialization of owner_less for shared_ptr.
template<typename _Tp>
struct owner_less<shared_ptr<_Tp> >
: public _Sp_owner_less<shared_ptr<_Tp>, weak_ptr<_Tp> >
{ };

/// Partial specialization of owner_less for weak_ptr.
template<typename _Tp>
struct owner_less<weak_ptr<_Tp> >
: public _Sp_owner_less<weak_ptr<_Tp>, shared_ptr<_Tp> >
{ };

/**
 *  @brief Base class allowing use of member function shared_from_this.
 */
template<typename _Tp>
class enable_shared_from_this
{
protected:
  enable_shared_from_this() { }

  enable_shared_from_this(const enable_shared_from_this&) { }

  enable_shared_from_this&
  operator=(const enable_shared_from_this&)
  { return *this; }

  ~enable_shared_from_this() { }

public:
  shared_ptr<_Tp>
  shared_from_this()
  { return shared_ptr<_Tp>(this->_M_weak_this); }

  shared_ptr<const _Tp>
  shared_from_this() const
  { return shared_ptr<const _Tp>(this->_M_weak_this); }

private:
  template<typename _Tp1>
  void
  _M_weak_assign(_Tp1* __p, const __shared_count<>& __n) const
  { _M_weak_this._M_assign(__p, __n); }

  template<typename _Tp1, typename _Tp2>
  friend void
  __enable_shared_from_this_helper(const __shared_count<>&,
                                   const enable_shared_from_this<_Tp1>*,
                                   const _Tp2*);

  mutable weak_ptr<_Tp>  _M_weak_this;
};

template<typename _Tp1, typename _Tp2>
inline void
__enable_shared_from_this_helper(const __shared_count<>& __pn,
                                 const enable_shared_from_this<_Tp1>*
                                 __pe, const _Tp2* __px)
{
  if (__pe != 0)
    __pe->_M_weak_assign(const_cast<_Tp2*>(__px), __pn);
}

/**
 *  @brief  Create an object that is owned by a shared_ptr.
 *  @param  __a     An allocator.
 *  @param  __args  Arguments for the @a _Tp object's constructor.
 *  @return A shared_ptr that owns the newly created object.
 *  @throw  An exception thrown from @a _Alloc::allocate or from the
 *          constructor of @a _Tp.
 *
 *  A copy of @a __a will be used to allocate memory for the shared_ptr
 *  and the new object.
 */
// GCC: template<typename _Tp, typename _Alloc, typename... _Args>
//        inline shared_ptr<_Tp> allocate_shared(const _Alloc& __a,
//                                               _Args&&... __args)
template<typename _Tp, typename _Alloc>
inline shared_ptr<_Tp>
allocate_shared(const _Alloc& __a)
{
  return shared_ptr<_Tp>(_Sp_make_shared_tag(), __a);
}

template<typename _Tp, typename _Alloc, typename _A1>
inline shared_ptr<_Tp>
allocate_shared(const _Alloc& __a, const _A1& __a1)
{
  return shared_ptr<_Tp>(_Sp_make_shared_tag(), __a, __a1);
}

template<typename _Tp, typename _Alloc, typename _A1, typename _A2>
inline shared_ptr<_Tp>
allocate_shared(const _Alloc& __a, const _A1& __a1, const _A2& __a2)
{
  return shared_ptr<_Tp>(_Sp_make_shared_tag(), __a, __a1, __a2);
}

template<typename _Tp, typename _Alloc, typename _A1, typename _A2,
         typename _A3>
inline shared_ptr<_Tp>
allocate_shared(const _Alloc& __a, const _A1& __a1, const _A2& __a2,
                const _A3& __a3)
{
  return shared_ptr<_Tp>(_Sp_make_shared_tag(), __a, __a1, __a2, __a3);
}

template<typename _Tp, typename _Alloc, typename _A1, typename _A2,
         typename _A3, typename _A4>
inline shared_ptr<_Tp>
allocate_shared(const _Alloc& __a, const _A1& __a1, const _A2& __a2,
                const _A3& __a3, const _A4& __a4)
{
  return shared_ptr<_Tp>(_Sp_make_shared_tag(), __a, __a1, __a2, __a3, __a4);
}

/**
 *  @brief  Create an object that is owned by a shared_ptr.
 *  @param  __args  Arguments for the @a _Tp object's constructor.
 *  @return A shared_ptr that owns the newly created object.
 *  @throw  std::bad_alloc, or an exception thrown from the
 *          constructor of @a _Tp.
 */
// GCC: template<typename _Tp, typename... _Args>
//        inline shared_ptr<_Tp> make_shared(_Args&&... __args)
template<typename _Tp>
inline shared_ptr<_Tp>
make_shared()
{
  typedef typename remove_const<_Tp>::type _Tp_nc;
  return allocate_shared<_Tp>(_Sp_impl::_Sp_default_allocator<_Tp_nc>());
}

template<typename _Tp, typename _A1>
inline shared_ptr<_Tp>
make_shared(const _A1& __a1)
{
  typedef typename remove_const<_Tp>::type _Tp_nc;
  return allocate_shared<_Tp>(_Sp_impl::_Sp_default_allocator<_Tp_nc>(), __a1);
}

template<typename _Tp, typename _A1, typename _A2>
inline shared_ptr<_Tp>
make_shared(const _A1& __a1, const _A2& __a2)
{
  typedef typename remove_const<_Tp>::type _Tp_nc;
  return allocate_shared<_Tp>(_Sp_impl::_Sp_default_allocator<_Tp_nc>(),
                              __a1, __a2);
}

template<typename _Tp, typename _A1, typename _A2, typename _A3>
inline shared_ptr<_Tp>
make_shared(const _A1& __a1, const _A2& __a2, const _A3& __a3)
{
  typedef typename remove_const<_Tp>::type _Tp_nc;
  return allocate_shared<_Tp>(_Sp_impl::_Sp_default_allocator<_Tp_nc>(),
                              __a1, __a2, __a3);
}

template<typename _Tp, typename _A1, typename _A2, typename _A3,
         typename _A4>
inline shared_ptr<_Tp>
make_shared(const _A1& __a1, const _A2& __a2, const _A3& __a3,
            const _A4& __a4)
{
  typedef typename remove_const<_Tp>::type _Tp_nc;
  return allocate_shared<_Tp>(_Sp_impl::_Sp_default_allocator<_Tp_nc>(),
                              __a1, __a2, __a3, __a4);
}

// ---------------------------------------------------------------------------
// SKIP：std::hash<shared_ptr<_Tp>> 偏特化
// ---------------------------------------------------------------------------
// GCC 6.4 在文件末尾为 shared_ptr<_Tp> 提供了 std::hash 偏特化（基于
// std::hash<_Tp*>）。C++98 标准库没有 std::hash，也不允许对 std 模板做偏特化，
// 故 SKIP；需要哈希容器时请自定义仿函数。

// @} group pointer_abstractions

} // namespace cxx14

#endif // _CXX14_SHARED_PTR_HPP
