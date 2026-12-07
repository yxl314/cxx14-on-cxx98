#ifndef CXX14_DETAIL_PLATFORM_SUPPORT_PAIR_TRAITS_HPP
#define CXX14_DETAIL_PLATFORM_SUPPORT_PAIR_TRAITS_HPP 1

// ===========================================================================
// cxx14/detail/platform/support/pair_traits.hpp —— pair 元素引用折叠 traits
//
// v8.1（T5 门禁收口）：`__pair_param` / `__pair_lref` 原定义在
// `detail/container/pair.hpp`（owner = container），但 utility 模块的**公开**
// get(pair&)/get(const pair&) 返回类型直接引用它们（GCC 6.4 <utility> 的
// C++98 等价：`const _T1&` / `_T1&` 的引用折叠），构成
// module_api_guard foreign_module_detail_ref（public signature 泄漏）。
//
// pair 是 container 支撑层实现、同时是 utility 的公开 <utility> 面，这两个
// 纯引用折叠 trait 属于「跨 container/utility 共享、无单模块 owner 的基础
// 设施」，按平台层 support 统一收口（与 traits_minimal / callable_store 同层）。
// 定义仍在 `cxx14::detail` 根命名空间，故 pair.hpp / utility.hpp 的既有
// `detail::__pair_param` 引用**无需改动**（只改归属文件）；pair.hpp 直接
// include 本头（detail 层允许 include 平台 support 头），utility.hpp 经
// container 聚合头的 detail 链获得同一实体（单一实体，无重复定义）。
//
// C++98 语义：对 `_Tp` 为引用类型时 `const _Tp&` 会形成“引用的引用”硬错，
// 必须显式折叠为 `_Tp&`；非引用类型用 `const _Tp&`。
// ===========================================================================

namespace cxx14
{
namespace detail
{

/* pair 二参构造的形参类型（GCC `const _T1&` 的 C++98 等价）：
   普通元素 -> const A&；引用元素 -> A&。 */
template <typename _Tp>
struct __pair_param
{
    typedef const _Tp &type;
};

template <typename _Tp>
struct __pair_param<_Tp &>
{
    typedef _Tp &type;
};

/* pair 元素的可写引用类型：对应 C++11 的 `_Tp1&`（引用元素折叠为自身）。 */
template <typename _Tp>
struct __pair_lref
{
    typedef _Tp &type;
};

template <typename _Tp>
struct __pair_lref<_Tp &>
{
    typedef _Tp &type;
};

} // namespace detail
} // namespace cxx14

#endif // CXX14_DETAIL_PLATFORM_SUPPORT_PAIR_TRAITS_HPP
