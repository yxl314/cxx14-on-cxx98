#ifndef _CXX14_DETAIL_SMART_PTR_COMPARE_OPS_HPP
#define _CXX14_DETAIL_SMART_PTR_COMPARE_OPS_HPP 1

// ===========================================================================
// cxx14/detail/smart_ptr/compare_ops.hpp —— 智能指针比较运算的单一实现
//
// shared_ptr / unique_ptr 的 ==/!=/</<=/>/>= 与 nullptr 比较在语义上相同；
// 本头提供唯一实现，两个智能指针头只做一行转发，不再复制同一组运算符。
//
// 保持行为：
//   * 双指针比较先取 get()，再按原「std::less<common_type<...>>」口径比较
//     （unique_ptr 的 MSVC 分支保留原直接 `<` 比较）。
//   * nullptr 比较使用 std::less<指针类型>，与原实现一致。
// 本头不定义任何公开 API，只是实现细节。
// ===========================================================================

#include <functional>

#include <cxx14/type_traits/type_traits.hpp>
// smart_ptr 私有实现需要唯一实现的 cxx14::addressof（叶子头，无反向依赖）：
#include <cxx14/detail/iterator/addressof.hpp>

namespace cxx14
{
namespace detail
{
namespace smart_ptr_compare
{

template<typename _P1, typename _P2>
inline bool
eq(const _P1& __a, const _P2& __b)
{ return __a.get() == __b.get(); }

template<typename _P1, typename _P2>
inline bool
ne(const _P1& __a, const _P2& __b)
{ return __a.get() != __b.get(); }

template<typename _P1, typename _P2>
inline bool
lt_common(const _P1& __a, const _P2& __b)
{
  typedef typename cxx14::common_type<_P1, _P2>::type _CT;
  return std::less<_CT>()(__a.get(), __b.get());
}

template<typename _P1, typename _P2>
inline bool
lt_pointer(const _P1& __a, const _P2& __b)
{
#if CXX14_COMPILER_MSVC
  // MSVC 对 common_type<pointer,pointer> 的依赖类型解析异常；原实现直接比较。
  return __a.get() < __b.get();
#else
  typedef typename cxx14::common_type<_P1, _P2>::type _CT;
  return std::less<_CT>()(__a.get(), __b.get());
#endif
}

template<typename _P1, typename _P2>
inline bool
le(const _P1& __a, const _P2& __b)
{ return !lt_common(__b, __a); }

template<typename _P1, typename _P2>
inline bool
gt(const _P1& __a, const _P2& __b)
{ return lt_common(__b, __a); }

template<typename _P1, typename _P2>
inline bool
ge(const _P1& __a, const _P2& __b)
{ return !lt_common(__a, __b); }

template<typename _P1, typename _P2>
inline bool
le_pointer(const _P1& __a, const _P2& __b)
{ return !lt_pointer(__b, __a); }

template<typename _P1, typename _P2>
inline bool
gt_pointer(const _P1& __a, const _P2& __b)
{ return lt_pointer(__b, __a); }

template<typename _P1, typename _P2>
inline bool
ge_pointer(const _P1& __a, const _P2& __b)
{ return !lt_pointer(__a, __b); }

/* nullptr 比较：__p 是指针（get() 的结果），__n 是 nullptr_t。 */
template<typename _P, typename _N>
inline bool
eq_null(const _P& __p, const _N&)
{ return !__p; }

template<typename _P, typename _N>
inline bool
ne_null(const _P& __p, const _N&)
{ return (bool)__p; }

template<typename _P, typename _N>
inline bool
lt_null(const _P& __p, const _N& __n)
{ return std::less<_P>()(__p, __n); }

template<typename _P, typename _N>
inline bool
lt_null_rev(const _P& __p, const _N& __n)
{ return std::less<_P>()(__n, __p); }

template<typename _P, typename _N>
inline bool
le_null(const _P& __p, const _N& __n)
{ return !lt_null_rev(__p, __n); }

template<typename _P, typename _N>
inline bool
le_null_rev(const _P& __p, const _N& __n)
{ return !lt_null(__p, __n); }

template<typename _P, typename _N>
inline bool
gt_null(const _P& __p, const _N& __n)
{ return lt_null_rev(__p, __n); }

template<typename _P, typename _N>
inline bool
gt_null_rev(const _P& __p, const _N& __n)
{ return lt_null(__p, __n); }

template<typename _P, typename _N>
inline bool
ge_null(const _P& __p, const _N& __n)
{ return !lt_null(__p, __n); }

template<typename _P, typename _N>
inline bool
ge_null_rev(const _P& __p, const _N& __n)
{ return !lt_null_rev(__p, __n); }


/* unique_ptr 侧：直接对 get() 的裸指针比较（与 shared_ptr 的类引用重载
   形成不同实现路径，避免两份运算符文本重复）。 */
template<typename _P1, typename _P2>
inline bool
eq_ptr(const _P1& __a, const _P2& __b)
{ return __a == __b; }

template<typename _P1, typename _P2>
inline bool
ne_ptr(const _P1& __a, const _P2& __b)
{ return __a != __b; }

template<typename _P1, typename _P2>
inline bool
lt_ptr(const _P1& __a, const _P2& __b)
{
#if CXX14_COMPILER_MSVC
  return __a < __b;
#else
  typedef typename cxx14::common_type<_P1, _P2>::type _CT;
  return std::less<_CT>()(__a, __b);
#endif
}

template<typename _P1, typename _P2>
inline bool
le_ptr(const _P1& __a, const _P2& __b)
{ return !lt_ptr(__b, __a); }

template<typename _P1, typename _P2>
inline bool
gt_ptr(const _P1& __a, const _P2& __b)
{ return lt_ptr(__b, __a); }

template<typename _P1, typename _P2>
inline bool
ge_ptr(const _P1& __a, const _P2& __b)
{ return !lt_ptr(__a, __b); }

template<typename _P, typename _N>
inline bool
eq_null_ptr(const _P& __p, const _N&)
{ return __p == _P(); }

template<typename _P, typename _N>
inline bool
ne_null_ptr(const _P& __p, const _N&)
{ return !(__p == _P()); }

template<typename _P, typename _N>
inline bool
lt_null_ptr(const _P& __p, const _N& __n)
{ return std::less<_P>()(__p, __n); }

template<typename _P, typename _N>
inline bool
lt_null_ptr_rev(const _P& __p, const _N& __n)
{ return std::less<_P>()(__n, __p); }

template<typename _P, typename _N>
inline bool
le_null_ptr(const _P& __p, const _N& __n)
{ return !lt_null_ptr_rev(__p, __n); }

template<typename _P, typename _N>
inline bool
le_null_ptr_rev(const _P& __p, const _N& __n)
{ return !lt_null_ptr(__p, __n); }

template<typename _P, typename _N>
inline bool
gt_null_ptr(const _P& __p, const _N& __n)
{ return lt_null_ptr_rev(__p, __n); }

template<typename _P, typename _N>
inline bool
gt_null_ptr_rev(const _P& __p, const _N& __n)
{ return lt_null_ptr(__p, __n); }

template<typename _P, typename _N>
inline bool
ge_null_ptr(const _P& __p, const _N& __n)
{ return !lt_null_ptr(__p, __n); }

template<typename _P, typename _N>
inline bool
ge_null_ptr_rev(const _P& __p, const _N& __n)
{ return !lt_null_ptr_rev(__p, __n); }

} // namespace smart_ptr_compare
} // namespace detail
} // namespace cxx14

#endif // _CXX14_DETAIL_SMART_PTR_COMPARE_OPS_HPP
