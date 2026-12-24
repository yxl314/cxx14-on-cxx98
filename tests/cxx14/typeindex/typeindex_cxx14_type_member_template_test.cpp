// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
//
// typeindex · 1.1.10 类型/成员/模板属性审查 · C++14 标准模式测试
//
// 审计结论（证据见 docs/验证/1.1.10/typeindex.md）：
//   1. 类型属性（A1/A12/A16）：type_index 为单指针薄封装 + 用户提供构造，
//      非平凡但平凡拷贝/移动/赋值/析构、trivially copyable、standard-layout、
//      非 POD、非字面类型、非聚合、无默认构造；hash<type_index> 为空类仿函数
//      （平凡/空/standard-layout/literal/POD）。本 TU 逐项锁定 GCC 6.4 口径
//      并与宿主 std::type_index / std::hash<type_index> 对拍。
//   2. 成员/访问/布局（A10/A11/B6）：唯一数据成员 _M_target 为 private；无
//      静态成员/变量模板；type_index 大小/对齐 == 指针（本机 8/8）且非
//      over-aligned；hash 空类 1/1；const 成员函数可在 const 左值与右值对象
//      上调用，成员指针类型与宿主同形。
//   3. 模板/特化/SFINAE（A12/A16/B8）：hash 仅对 cv 非限定 type_index 全特化
//      （hash<const type_index> 落主模板，默认构造 deleted，负向 #11）；type_info
//      隐式转 type_index 可参与比较、赋值与 hash 调用（宿主同）；type_index
//      非聚合、无指针/两参构造（负向 #9/#10）；volatile 对象不可调用非
//      volatile 的 const 成员（负向 #12）；显式实例化/extern template 对全特化
//      不适用（仅报告探针记录，不作正/负向断言）。
//   4. 标准属性/TLS：沿用 1.1.8 B4/B5（标准属性 0 消费点、无公开 TLS API，
//      不伪造可选设施）；本 TU 不引入任何标准属性/TLS 新设施。
//
// 只 include 公开聚合头与标准库/gtest；不引用 CXX14_DETAIL_* 宏或
// cxx14::detail:: 命名空间（测试纯度 R14）。
// CONTRACT: typeindex:A1
// CONTRACT: typeindex:A2
// CONTRACT: typeindex:A3
// CONTRACT: typeindex:A4
// CONTRACT: typeindex:A5
// CONTRACT: typeindex:A6
// CONTRACT: typeindex:A7
// CONTRACT: typeindex:A8
// CONTRACT: typeindex:A9
// CONTRACT: typeindex:A10
// CONTRACT: typeindex:A11
// CONTRACT: typeindex:A12
// CONTRACT: typeindex:A16
// CONTRACT: typeindex:B6
// CONTRACT: typeindex:B8

#include <cxx14/typeindex/typeindex.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include <gtest/gtest.h>

#include <cstddef>
#include <functional>
#include <type_traits>
#include <typeindex>
#include <typeinfo>
#include <utility>

namespace {

namespace cxx14_std_mode_selfcheck {
constexpr int sum_to_six() { return 1 + 2 + 3; }
static_assert(sum_to_six() == 6, "必须以 C++14 标准模式编译");
} // namespace cxx14_std_mode_selfcheck

typedef ::cxx14::type_index cxx14_ti;
typedef ::cxx14::hash<cxx14_ti> cxx14_ti_hash;
typedef ::std::type_index std_ti;
typedef ::std::hash<std_ti> std_ti_hash;

// 运行期对拍用用户类型（外部链接；plain/final/多态/模板实例各一）。
struct ti_plain {
  int value;
};
struct ti_final final {
  int value;
};
struct ti_poly {
  virtual ~ti_poly() { }
};
template <int N>
struct ti_template {
  int value;
};

// ---- SFINAE 检测通道（C++14 无 std::void_t，测试内自建） ----
template <typename...>
struct ti_void {
  typedef void type;
};
template <typename... Ts>
using ti_void_t = typename ti_void<Ts...>::type;

// 构造表达式：T(std::declval<Args>()...) 是否良构（直接初始化）。
template <typename T, typename = void>
struct ti_has_two_arg_ctor_expr : std::false_type { };
template <typename T>
struct ti_has_two_arg_ctor_expr<
    T, ti_void_t<decltype(T(std::declval<const ::std::type_info&>(),
                            std::declval<int>()))>> : std::true_type { };

// 隐式转换 + 比较表达式是否良构（type_info 作为右操作数须经隐式转换）。
template <typename L, typename R, typename = void>
struct ti_eq_expr : std::false_type { };
template <typename L, typename R>
struct ti_eq_expr<L, R,
                  ti_void_t<decltype(std::declval<L>() == std::declval<R>())>>
    : std::true_type { };

template <typename L, typename R, typename = void>
struct ti_lt_expr : std::false_type { };
template <typename L, typename R>
struct ti_lt_expr<L, R,
                  ti_void_t<decltype(std::declval<L>() < std::declval<R>())>>
    : std::true_type { };

// 赋值表达式是否良构（const type_info& 作为右操作数须经隐式转换构造）。
template <typename L, typename R, typename = void>
struct ti_assign_expr : std::false_type { };
template <typename L, typename R>
struct ti_assign_expr<L, R,
                      ti_void_t<decltype(std::declval<L>() =
                                         std::declval<R>())>> : std::true_type { };

// hash 仿函数对实参 Arg 是否可调用（表达式级；覆盖隐式转换与拒绝分支）。
template <typename H, typename Arg, typename = void>
struct ti_hash_callable : std::false_type { };
template <typename H, typename Arg>
struct ti_hash_callable<H, Arg,
                        ti_void_t<decltype(std::declval<const H&>()(
                            std::declval<Arg>()))>> : std::true_type { };

// ===========================================================================
// 1. 类型属性矩阵（GCC 6.4 基线；与宿主 std 对拍）
// ===========================================================================

// ---- cxx14::type_index ----
// GCC 6.4 `<typeindex>`：用户提供 type_index(const type_info&) noexcept +
// 单 private 成员 const type_info* _M_target，其余特殊成员隐式。
static_assert(std::is_class<cxx14_ti>::value, "type_index 为类类型");
static_assert(!std::is_empty<cxx14_ti>::value, "type_index 非空（含唯一指针成员）");
static_assert(!std::is_trivial<cxx14_ti>::value,
              "type_index 非平凡：用户提供 ctor");
static_assert(!std::is_trivially_default_constructible<cxx14_ti>::value,
              "type_index 无默认构造");
static_assert(std::is_trivially_copy_constructible<cxx14_ti>::value,
              "type_index 隐式拷贝构造平凡");
static_assert(std::is_trivially_move_constructible<cxx14_ti>::value,
              "type_index 隐式移动构造平凡");
static_assert(std::is_trivially_copy_assignable<cxx14_ti>::value,
              "type_index 隐式拷贝赋值平凡");
static_assert(std::is_trivially_move_assignable<cxx14_ti>::value,
              "type_index 隐式移动赋值平凡");
static_assert(std::is_trivially_destructible<cxx14_ti>::value,
              "type_index 隐式析构平凡");
static_assert(std::is_trivially_copyable<cxx14_ti>::value,
              "type_index trivially copyable");
static_assert(!std::is_pod<cxx14_ti>::value,
              "type_index 非 POD（非平凡）");
static_assert(std::is_standard_layout<cxx14_ti>::value,
              "type_index standard-layout（单 private 成员、无基类/无虚）");
static_assert(!std::is_literal_type<cxx14_ti>::value,
              "type_index 非字面类型（构造/析构非 constexpr）");
static_assert(!std::is_final<cxx14_ti>::value, "type_index 非 final");
static_assert(!std::is_polymorphic<cxx14_ti>::value, "type_index 非多态");
static_assert(!std::is_abstract<cxx14_ti>::value, "type_index 非抽象");
static_assert(!std::has_virtual_destructor<cxx14_ti>::value,
              "type_index 无虚析构");
static_assert(!std::is_default_constructible<cxx14_ti>::value,
              "type_index 不可默认构造（D2）");
static_assert(!std::is_nothrow_default_constructible<cxx14_ti>::value,
              "type_index 无默认构造（nothrow 同 false）");
static_assert(std::is_copy_constructible<cxx14_ti>::value, "type_index 可拷贝构造");
static_assert(std::is_move_constructible<cxx14_ti>::value, "type_index 可移动构造");
static_assert(std::is_nothrow_copy_constructible<cxx14_ti>::value,
              "type_index 拷贝构造 noexcept");
static_assert(std::is_nothrow_move_constructible<cxx14_ti>::value,
              "type_index 移动构造 noexcept");
static_assert(std::is_copy_assignable<cxx14_ti>::value, "type_index 可拷贝赋值");
static_assert(std::is_move_assignable<cxx14_ti>::value, "type_index 可移动赋值");
static_assert(std::is_nothrow_copy_assignable<cxx14_ti>::value,
              "type_index 拷贝赋值 noexcept");
static_assert(std::is_nothrow_move_assignable<cxx14_ti>::value,
              "type_index 移动赋值 noexcept");
static_assert(std::is_destructible<cxx14_ti>::value, "type_index 可析构");
static_assert(std::is_nothrow_destructible<cxx14_ti>::value,
              "type_index 析构 noexcept");

static_assert(std::is_constructible<cxx14_ti, const ::std::type_info&>::value,
              "type_index 可由 const type_info& 构造");
static_assert(std::is_constructible<cxx14_ti, ::std::type_info&>::value,
              "type_index 可由 type_info& 构造");
static_assert(std::is_constructible<cxx14_ti, ::std::type_info>::value,
              "type_index 可由 type_info 右值绑定 const 引用构造");
static_assert(!std::is_constructible<cxx14_ti, const ::std::type_info*>::value,
              "type_index 无指针构造（非聚合/无转换）");
static_assert(!std::is_constructible<cxx14_ti, int>::value,
              "type_index 无 int 构造");
static_assert(!std::is_constructible<cxx14_ti, void>::value,
              "type_index 无 void 构造");
static_assert(!std::is_constructible<cxx14_ti, const ::std::type_info&, int>::value,
              "type_index 无两参构造");
static_assert(std::is_nothrow_constructible<cxx14_ti, const ::std::type_info&>::value,
              "type_index(const type_info&) noexcept");
static_assert(!std::is_trivially_constructible<cxx14_ti>::value,
              "type_index 无平凡默认构造");
static_assert(std::is_trivially_constructible<cxx14_ti, const cxx14_ti&>::value,
              "type_index 平凡拷贝构造");
static_assert(!std::is_trivially_constructible<cxx14_ti, const ::std::type_info&>::value,
              "type_index 由 type_info 构造非平凡（用户提供 ctor）");
static_assert(std::is_trivially_assignable<cxx14_ti&, const cxx14_ti&>::value,
              "type_index 平凡拷贝赋值");
static_assert(!std::is_trivially_assignable<cxx14_ti&, const ::std::type_info&>::value,
              "type_index 由 type_info 赋值非平凡（需隐式转换构造）");
static_assert(std::is_assignable<cxx14_ti&, const cxx14_ti&>::value,
              "type_index 可由 type_index 赋值");
static_assert(std::is_assignable<cxx14_ti&, cxx14_ti>::value,
              "type_index 可由 type_index 右值赋值");
static_assert(std::is_assignable<cxx14_ti&, const ::std::type_info&>::value,
              "type_index 可由 type_info 右操作数赋值（隐式转换 + 隐式拷贝赋值）");
static_assert(!std::is_assignable<cxx14_ti&, const ::std::type_info*>::value,
              "type_index 不可由指针赋值");
static_assert(!std::is_assignable<cxx14_ti&, int>::value,
              "type_index 不可由 int 赋值");

static_assert(std::is_convertible<const ::std::type_info&, cxx14_ti>::value,
              "const type_info& 可隐式转 type_index");
static_assert(std::is_convertible<::std::type_info&, cxx14_ti>::value,
              "type_info& 可隐式转 type_index");
static_assert(std::is_convertible<::std::type_info, cxx14_ti>::value,
              "type_info 右值可隐式转 type_index");
static_assert(!std::is_convertible<const ::std::type_info*, cxx14_ti>::value,
              "type_info* 不可转 type_index");
static_assert(!std::is_convertible<cxx14_ti, const ::std::type_info&>::value,
              "type_index 不可回转 type_info&");
static_assert(!std::is_convertible<cxx14_ti, bool>::value,
              "type_index 无 bool 隐式转换");
static_assert(!std::is_convertible<cxx14_ti, int>::value,
              "type_index 无 int 隐式转换");

// 与宿主 std::type_index 逐项对拍（GCC 6.4 同形；宿主 15 同）。
static_assert(std::is_empty<cxx14_ti>::value == std::is_empty<std_ti>::value, "std 对拍");
static_assert(std::is_trivial<cxx14_ti>::value == std::is_trivial<std_ti>::value, "std 对拍");
static_assert(std::is_trivially_copyable<cxx14_ti>::value
                  == std::is_trivially_copyable<std_ti>::value, "std 对拍");
static_assert(std::is_pod<cxx14_ti>::value == std::is_pod<std_ti>::value, "std 对拍");
static_assert(std::is_standard_layout<cxx14_ti>::value
                  == std::is_standard_layout<std_ti>::value, "std 对拍");
static_assert(std::is_literal_type<cxx14_ti>::value
                  == std::is_literal_type<std_ti>::value, "std 对拍");
static_assert(std::is_final<cxx14_ti>::value == std::is_final<std_ti>::value, "std 对拍");
static_assert(std::is_polymorphic<cxx14_ti>::value
                  == std::is_polymorphic<std_ti>::value, "std 对拍");
static_assert(std::is_default_constructible<cxx14_ti>::value
                  == std::is_default_constructible<std_ti>::value, "std 对拍");
static_assert(std::is_copy_constructible<cxx14_ti>::value
                  == std::is_copy_constructible<std_ti>::value, "std 对拍");
static_assert(std::is_move_constructible<cxx14_ti>::value
                  == std::is_move_constructible<std_ti>::value, "std 对拍");
static_assert(std::is_copy_assignable<cxx14_ti>::value
                  == std::is_copy_assignable<std_ti>::value, "std 对拍");
static_assert(std::is_move_assignable<cxx14_ti>::value
                  == std::is_move_assignable<std_ti>::value, "std 对拍");
static_assert(std::is_destructible<cxx14_ti>::value
                  == std::is_destructible<std_ti>::value, "std 对拍");
static_assert(std::is_constructible<cxx14_ti, const ::std::type_info&>::value
                  == std::is_constructible<std_ti, const ::std::type_info&>::value,
              "std 对拍");
static_assert(std::is_convertible<const ::std::type_info&, cxx14_ti>::value
                  == std::is_convertible<const ::std::type_info&, std_ti>::value,
              "std 对拍");
static_assert(std::is_assignable<cxx14_ti&, const ::std::type_info&>::value
                  == std::is_assignable<std_ti&, const ::std::type_info&>::value,
              "std 对拍");

// cxx14::type_traits 层（C++14 模式）对这些类型属性与 std 同值。
static_assert(cxx14::is_trivial<cxx14_ti>::value == 0, "cxx14 类型特征层对拍");
static_assert(cxx14::is_trivially_copyable<cxx14_ti>::value == 1, "cxx14 类型特征层对拍");
static_assert(cxx14::is_standard_layout<cxx14_ti>::value == 1, "cxx14 类型特征层对拍");
static_assert(cxx14::is_polymorphic<cxx14_ti>::value == 0, "cxx14 类型特征层对拍");
static_assert(cxx14::is_default_constructible<cxx14_ti>::value == 0, "cxx14 类型特征层对拍");
static_assert(cxx14::is_constructible<cxx14_ti, const ::std::type_info&>::value == 1,
              "cxx14 类型特征层对拍");
static_assert(cxx14::is_constructible<cxx14_ti, int>::value == 0, "cxx14 类型特征层对拍");
static_assert(cxx14::is_convertible<const ::std::type_info&, cxx14_ti>::value == 1,
              "cxx14 类型特征层对拍");
static_assert(cxx14::is_assignable<cxx14_ti&, const ::std::type_info&>::value == 1,
              "cxx14 类型特征层对拍");
static_assert(cxx14::is_nothrow_constructible<cxx14_ti, const ::std::type_info&>::value == 1,
              "cxx14 类型特征层对拍");
static_assert(cxx14::is_destructible<cxx14_ti>::value == 1, "cxx14 类型特征层对拍");

// ---- cxx14::hash<type_index> ----
// GCC 6.4 `<typeindex>`：空类 struct hash<type_index> 全特化，2 个嵌套 typedef
// + const noexcept operator()，无数据成员/基类/用户构造。
static_assert(std::is_class<cxx14_ti_hash>::value, "hash 为类类型");
static_assert(std::is_empty<cxx14_ti_hash>::value, "hash 为空类（无数据成员/基类）");
static_assert(std::is_trivial<cxx14_ti_hash>::value, "hash 平凡");
static_assert(std::is_trivially_default_constructible<cxx14_ti_hash>::value,
              "hash 平凡默认构造");
static_assert(std::is_trivially_copy_constructible<cxx14_ti_hash>::value,
              "hash 平凡拷贝构造");
static_assert(std::is_trivially_move_constructible<cxx14_ti_hash>::value,
              "hash 平凡移动构造");
static_assert(std::is_trivially_copy_assignable<cxx14_ti_hash>::value,
              "hash 平凡拷贝赋值");
static_assert(std::is_trivially_move_assignable<cxx14_ti_hash>::value,
              "hash 平凡移动赋值");
static_assert(std::is_trivially_destructible<cxx14_ti_hash>::value,
              "hash 平凡析构");
static_assert(std::is_trivially_copyable<cxx14_ti_hash>::value,
              "hash trivially copyable");
static_assert(std::is_pod<cxx14_ti_hash>::value, "hash 为空 POD（平凡 + standard-layout）");
static_assert(std::is_standard_layout<cxx14_ti_hash>::value, "hash standard-layout");
static_assert(std::is_literal_type<cxx14_ti_hash>::value, "hash 为字面类型");
static_assert(!std::is_final<cxx14_ti_hash>::value, "hash 非 final");
static_assert(!std::is_polymorphic<cxx14_ti_hash>::value, "hash 非多态");
static_assert(!std::is_abstract<cxx14_ti_hash>::value, "hash 非抽象");
static_assert(!std::has_virtual_destructor<cxx14_ti_hash>::value, "hash 无虚析构");
static_assert(std::is_default_constructible<cxx14_ti_hash>::value, "hash 可默认构造");
static_assert(std::is_nothrow_default_constructible<cxx14_ti_hash>::value,
              "hash 默认构造 noexcept");
static_assert(std::is_copy_constructible<cxx14_ti_hash>::value, "hash 可拷贝构造");
static_assert(std::is_move_constructible<cxx14_ti_hash>::value, "hash 可移动构造");
static_assert(std::is_copy_assignable<cxx14_ti_hash>::value, "hash 可拷贝赋值");
static_assert(std::is_move_assignable<cxx14_ti_hash>::value, "hash 可移动赋值");
static_assert(std::is_destructible<cxx14_ti_hash>::value, "hash 可析构");
static_assert(std::is_nothrow_destructible<cxx14_ti_hash>::value, "hash 析构 noexcept");
static_assert(std::is_constructible<cxx14_ti_hash>::value, "hash 可默认构造（is_constructible）");
static_assert(!std::is_constructible<cxx14_ti_hash, const ::std::type_info&>::value,
              "hash 不可由 type_info 构造");
static_assert(!std::is_constructible<cxx14_ti_hash, const cxx14_ti&>::value,
              "hash 不可由 type_index 构造");
static_assert(std::is_assignable<cxx14_ti_hash&, const cxx14_ti_hash&>::value,
              "hash 可拷贝赋值（is_assignable）");
static_assert(!std::is_convertible<cxx14_ti_hash, std::size_t>::value,
              "hash 本身不可隐式转 size_t（须调用 operator()）");

// A12 嵌套 typedef 与调用返回类型。
static_assert(std::is_same<cxx14_ti_hash::result_type, std::size_t>::value,
              "hash::result_type == std::size_t");
static_assert(std::is_same<cxx14_ti_hash::argument_type, cxx14_ti>::value,
              "hash::argument_type == type_index");
static_assert(std::is_same<std_ti_hash::result_type, std::size_t>::value,
              "宿主 hash::result_type == std::size_t");
static_assert(std::is_same<std_ti_hash::argument_type, std_ti>::value,
              "宿主 hash::argument_type == std::type_index");
static_assert(
    std::is_same<decltype(std::declval<const cxx14_ti_hash&>()(
                     std::declval<const cxx14_ti&>())),
                 std::size_t>::value,
    "hash<type_index>::operator() 返回 std::size_t");
static_assert(
    std::is_same<decltype(std::declval<const std_ti_hash&>()(
                     std::declval<const std_ti&>())),
                 std::size_t>::value,
    "宿主 hash<type_index>::operator() 返回 std::size_t");

// 与宿主 std::hash<std::type_index> 逐项对拍。
static_assert(std::is_empty<cxx14_ti_hash>::value == std::is_empty<std_ti_hash>::value,
              "std 对拍");
static_assert(std::is_trivial<cxx14_ti_hash>::value == std::is_trivial<std_ti_hash>::value,
              "std 对拍");
static_assert(std::is_pod<cxx14_ti_hash>::value == std::is_pod<std_ti_hash>::value,
              "std 对拍");
static_assert(std::is_standard_layout<cxx14_ti_hash>::value
                  == std::is_standard_layout<std_ti_hash>::value, "std 对拍");
static_assert(std::is_literal_type<cxx14_ti_hash>::value
                  == std::is_literal_type<std_ti_hash>::value, "std 对拍");
static_assert(std::is_final<cxx14_ti_hash>::value == std::is_final<std_ti_hash>::value,
              "std 对拍");
static_assert(std::is_default_constructible<cxx14_ti_hash>::value
                  == std::is_default_constructible<std_ti_hash>::value, "std 对拍");
static_assert(std::is_trivially_copyable<cxx14_ti_hash>::value
                  == std::is_trivially_copyable<std_ti_hash>::value, "std 对拍");

static_assert(cxx14::is_empty<cxx14_ti_hash>::value == 1, "cxx14 类型特征层对拍");
static_assert(cxx14::is_trivial<cxx14_ti_hash>::value == 1, "cxx14 类型特征层对拍");
static_assert(cxx14::is_standard_layout<cxx14_ti_hash>::value == 1,
              "cxx14 类型特征层对拍");
static_assert(cxx14::is_default_constructible<cxx14_ti_hash>::value == 1,
              "cxx14 类型特征层对拍");
static_assert(cxx14::is_polymorphic<cxx14_ti_hash>::value == 0, "cxx14 类型特征层对拍");

// ===========================================================================
// 2. 成员/访问/布局（A10/A11/B6）与成员指针类型
// ===========================================================================
typedef const char* (cxx14_ti::*cxx14_name_pmf)() const;
typedef std::size_t (cxx14_ti::*cxx14_hashcode_pmf)() const;
typedef bool (cxx14_ti::*cxx14_eq_pmf)(const cxx14_ti&) const;
typedef const char* (std_ti::*std_name_pmf)() const;
typedef std::size_t (std_ti::*std_hashcode_pmf)() const;
typedef std::size_t (cxx14_ti_hash::*cxx14_call_pmf)(const cxx14_ti&) const;
typedef std::size_t (std_ti_hash::*std_call_pmf)(const std_ti&) const;

static_assert(std::is_same<decltype(&cxx14_ti::name), cxx14_name_pmf>::value,
              "name() 成员指针类型 const char* (type_index::*)() const");
static_assert(std::is_same<decltype(&cxx14_ti::hash_code), cxx14_hashcode_pmf>::value,
              "hash_code() 成员指针类型 size_t (type_index::*)() const");
static_assert(std::is_same<decltype(&cxx14_ti::operator==), cxx14_eq_pmf>::value,
              "operator== 成员指针类型 bool (type_index::*)(const type_index&) const");
static_assert(std::is_same<decltype(&cxx14_ti_hash::operator()), cxx14_call_pmf>::value,
              "hash::operator() 成员指针类型 size_t (hash::*)(const type_index&) const");
// 宿主对应成员指针同形（C++14：noexcept 不入函数类型；跨类成员指针类型
// 因类不同必然不同，故各自与自身类的指针 typedef 比较）。
static_assert(std::is_same<decltype(&std_ti::name), std_name_pmf>::value,
              "宿主 name() 成员指针类型 const char* (std::type_index::*)() const");
static_assert(std::is_same<decltype(&std_ti::hash_code), std_hashcode_pmf>::value,
              "宿主 hash_code() 成员指针类型 size_t (std::type_index::*)() const");
static_assert(std::is_same<decltype(&std_ti_hash::operator()), std_call_pmf>::value,
              "宿主 hash::operator() 成员指针类型 size_t (hash::*)(const type_index&) const");

// 布局（B6）：单指针薄封装 + 空类仿函数。
static_assert(sizeof(cxx14_ti) == sizeof(const ::std::type_info*),
              "type_index sizeof == 指针大小");
static_assert(alignof(cxx14_ti) == alignof(const ::std::type_info*),
              "type_index alignof == 指针对齐");
static_assert(sizeof(cxx14_ti) == sizeof(std_ti), "type_index sizeof == 宿主");
static_assert(alignof(cxx14_ti) == alignof(std_ti), "type_index alignof == 宿主");
static_assert(sizeof(cxx14_ti_hash) == 1, "hash 空类 sizeof == 1");
static_assert(alignof(cxx14_ti_hash) == 1, "hash 空类 alignof == 1");
static_assert(sizeof(cxx14_ti) + sizeof(cxx14_ti_hash) > sizeof(cxx14_ti),
              "type_index 与 hash 非空壳重叠（hash 独立 1 字节）");

// ===========================================================================
// 3. 模板/特化/SFINAE 边界（A12/A16/B8）
// ===========================================================================
// 构造表达式：两参表达式不可用（B8：非聚合 + 无两参构造）。
static_assert(!ti_has_two_arg_ctor_expr<cxx14_ti>::value,
              "type_index(const type_info&, int) 表达式必须 SFINAE 掉");
static_assert(!ti_has_two_arg_ctor_expr<std_ti>::value,
              "宿主 std::type_index 两参构造表达式同样不可用");
static_assert(std::is_same<decltype(cxx14_ti(std::declval<const ::std::type_info&>())),
                           cxx14_ti>::value,
              "type_index(const type_info&) 返回 type_index");
static_assert(std::is_same<decltype(std_ti(std::declval<const ::std::type_info&>())),
                           std_ti>::value,
              "宿主 std::type_index(const type_info&) 返回 std::type_index");

// 比较表达式：type_index + type_info& 经隐式转换可用（与宿主同）；反向不可用。
static_assert(ti_eq_expr<const cxx14_ti&, const cxx14_ti&>::value, "eq 可用");
static_assert(ti_eq_expr<const cxx14_ti&, const ::std::type_info&>::value,
              "type_index == type_info& 经隐式转换可用（A4/A16）");
static_assert(ti_eq_expr<const cxx14_ti&, ::std::type_info&>::value,
              "type_index == 非 const type_info& 可用");
static_assert(!ti_eq_expr<const cxx14_ti&, const ::std::type_info*>::value,
              "type_index == type_info* 不可用");
static_assert(!ti_eq_expr<const cxx14_ti&, int>::value, "type_index == int 不可用");
static_assert(!ti_eq_expr<const ::std::type_info&, const cxx14_ti&>::value,
              "type_info == type_index 反向不可用（type_info 无此重载）");
static_assert(!ti_eq_expr<const ::std::type_info&, const std_ti&>::value,
              "宿主 type_info == std::type_index 反向同样不可用");
static_assert(ti_eq_expr<const std_ti&, const ::std::type_info&>::value,
              "宿主 std::type_index == type_info& 经隐式转换可用");
static_assert(ti_lt_expr<const cxx14_ti&, const cxx14_ti&>::value, "lt 可用");
static_assert(ti_lt_expr<const cxx14_ti&, const ::std::type_info&>::value,
              "type_index < type_info& 经隐式转换可用（A8/A16）");
static_assert(!ti_lt_expr<const ::std::type_info&, const cxx14_ti&>::value,
              "type_info < type_index 反向不可用");
static_assert(!ti_lt_expr<const ::std::type_info&, const std_ti&>::value,
              "宿主 type_info < std::type_index 反向同样不可用");
static_assert(
    std::is_same<decltype(std::declval<const cxx14_ti&>() ==
                          std::declval<const ::std::type_info&>()),
                 bool>::value,
    "type_index == type_info& 返回 bool");
static_assert(
    std::is_same<decltype(std::declval<const cxx14_ti&>() <
                          std::declval<const ::std::type_info&>()),
                 bool>::value,
    "type_index < type_info& 返回 bool");
static_assert(
    std::is_same<decltype(std::declval<const cxx14_ti&>() <=
                          std::declval<const ::std::type_info&>()),
                 bool>::value,
    "type_index <= type_info& 返回 bool");
static_assert(
    std::is_same<decltype(std::declval<const cxx14_ti&>() >
                          std::declval<const ::std::type_info&>()),
                 bool>::value,
    "type_index > type_info& 返回 bool");
static_assert(
    std::is_same<decltype(std::declval<const cxx14_ti&>() >=
                          std::declval<const ::std::type_info&>()),
                 bool>::value,
    "type_index >= type_info& 返回 bool");
static_assert(
    std::is_same<decltype(std::declval<const cxx14_ti&>() !=
                          std::declval<const ::std::type_info&>()),
                 bool>::value,
    "type_index != type_info& 返回 bool");

// 赋值表达式：type_index = type_info& 经隐式转换 + 隐式拷贝赋值可用（与宿主同）。
static_assert(ti_assign_expr<cxx14_ti&, const cxx14_ti&>::value,
              "type_index = type_index 可用");
static_assert(ti_assign_expr<cxx14_ti&, const ::std::type_info&>::value,
              "type_index = type_info& 经隐式转换可用（A3/A16）");
static_assert(ti_assign_expr<std_ti&, const ::std::type_info&>::value,
              "宿主 std::type_index = type_info& 经隐式转换可用");
static_assert(!ti_assign_expr<cxx14_ti&, const ::std::type_info*>::value,
              "type_index = type_info* 不可用");
static_assert(!ti_assign_expr<cxx14_ti&, int>::value, "type_index = int 不可用");
static_assert(
    std::is_same<decltype(std::declval<cxx14_ti&>() =
                          std::declval<const ::std::type_info&>()),
                 cxx14_ti&>::value,
    "type_index = type_info& 返回 type_index&");

// hash 可调用表达式矩阵：实参类型与隐式转换（A12/A16/B8）。
static_assert(ti_hash_callable<cxx14_ti_hash, const cxx14_ti&>::value,
              "hash 可接受 const type_index&");
static_assert(ti_hash_callable<cxx14_ti_hash, cxx14_ti&>::value,
              "hash 可接受非 const type_index&");
static_assert(ti_hash_callable<cxx14_ti_hash, cxx14_ti>::value,
              "hash 可接受 type_index 右值");
static_assert(ti_hash_callable<cxx14_ti_hash, const ::std::type_info&>::value,
              "hash 可接受 const type_info&（隐式转 type_index；A16）");
static_assert(ti_hash_callable<cxx14_ti_hash, ::std::type_info&>::value,
              "hash 可接受 type_info&（隐式转 type_index）");
static_assert(ti_hash_callable<cxx14_ti_hash, ::std::type_info>::value,
              "hash 可接受 type_info 右值（隐式转 type_index）");
static_assert(!ti_hash_callable<cxx14_ti_hash, const ::std::type_info*>::value,
              "hash 不接受 type_info*");
static_assert(!ti_hash_callable<cxx14_ti_hash, int>::value,
              "hash 不接受 int");
static_assert(!ti_hash_callable<cxx14_ti_hash, void*>::value,
              "hash 不接受 void*");
static_assert(!ti_hash_callable<cxx14_ti_hash, const cxx14_ti*>::value,
              "hash 不接受 type_index*");
// 宿主对拍（对应实参角色）。
static_assert(ti_hash_callable<std_ti_hash, const std_ti&>::value, "std 对拍");
static_assert(ti_hash_callable<std_ti_hash, const ::std::type_info&>::value,
              "std 对拍");
static_assert(!ti_hash_callable<std_ti_hash, const ::std::type_info*>::value,
              "std 对拍");
static_assert(!ti_hash_callable<std_ti_hash, int>::value, "std 对拍");
static_assert(
    std::is_same<decltype(std::declval<const cxx14_ti_hash&>()(
                     std::declval<const ::std::type_info&>())),
                 std::size_t>::value,
    "hash 经隐式转换调用返回 size_t");

// ===========================================================================
// 运行期对拍夹具
// ===========================================================================
struct rtti_case {
  const ::std::type_info* info;
  cxx14_ti ours;
  std_ti host;
};

rtti_case make_case(const ::std::type_info& info) {
  return rtti_case{&info, cxx14_ti(info), std_ti(info)};
}

// ===========================================================================
// 测试体
// ===========================================================================
TEST(TypeIndexCxx14TypeMemberTemplate, TypeIndexTraitsAndLayoutMatchGcc64Baseline) {
  // 类型属性矩阵在上方以 static_assert 编译期锁定；此处补充运行期可观察的
  // 大小/对齐/握手（B6）与构造后的基本不变量。
  EXPECT_EQ(sizeof(cxx14_ti), sizeof(const ::std::type_info*));
  EXPECT_EQ(alignof(cxx14_ti), alignof(const ::std::type_info*));
  EXPECT_EQ(sizeof(cxx14_ti), sizeof(std_ti));
  EXPECT_EQ(alignof(cxx14_ti), alignof(std_ti));
  EXPECT_GE(alignof(cxx14_ti), alignof(char));

  const cxx14_ti value(typeid(int));
  EXPECT_STREQ(value.name(), typeid(int).name());
  EXPECT_EQ(value, cxx14_ti(typeid(int)));
  EXPECT_EQ(value.hash_code(), cxx14_ti(typeid(int)).hash_code());
}

TEST(TypeIndexCxx14TypeMemberTemplate, HashFunctorTraitsAndLayoutMatchGcc64Baseline) {
  EXPECT_EQ(sizeof(cxx14_ti_hash), 1u);
  EXPECT_EQ(alignof(cxx14_ti_hash), 1u);
  EXPECT_EQ(sizeof(cxx14_ti_hash), sizeof(std_ti_hash));

  cxx14_ti_hash hasher;
  const cxx14_ti index(typeid(long));
  EXPECT_EQ(hasher(index), index.hash_code());
  EXPECT_EQ(hasher(index), cxx14_ti_hash()(index));
  EXPECT_EQ(cxx14_ti_hash(hasher)(index), hasher(index));
}

TEST(TypeIndexCxx14TypeMemberTemplate, MemberAccessLayoutAndCvBinding) {
  const cxx14_ti cvalue(typeid(int));
  cxx14_ti mvalue(typeid(long));

  // const 成员函数：const 左值 / 非 const 左值 / 右值对象均可调用。
  EXPECT_STREQ(cvalue.name(), typeid(int).name());
  EXPECT_STREQ(mvalue.name(), typeid(long).name());
  EXPECT_STREQ(cxx14_ti(typeid(int)).name(), typeid(int).name());
  EXPECT_EQ(cvalue.hash_code(), cxx14_ti(typeid(int)).hash_code());
  EXPECT_EQ(mvalue.hash_code(), cxx14_ti(typeid(long)).hash_code());
  EXPECT_NE(cvalue.hash_code(), mvalue.hash_code());

  // 六比较均为 const 成员：右值/const 左值可作左操作数。
  EXPECT_FALSE(cvalue == mvalue);
  EXPECT_TRUE(cvalue != mvalue);
  EXPECT_EQ(cvalue < mvalue, cxx14_ti(typeid(int)) < cxx14_ti(typeid(long)));
  EXPECT_EQ(cvalue <= mvalue, !(mvalue < cvalue));
  EXPECT_EQ(cvalue > mvalue, mvalue < cvalue);
  EXPECT_EQ(cvalue >= mvalue, !(cvalue < mvalue));

  // 成员指针：与上方静态断言的显式类型一致，可绑定并在 const/临时对象上调用。
  cxx14_name_pmf pm_name = &cxx14_ti::name;
  cxx14_hashcode_pmf pm_hash = &cxx14_ti::hash_code;
  cxx14_eq_pmf pm_eq = &cxx14_ti::operator==;
  cxx14_call_pmf pm_call = &cxx14_ti_hash::operator();

  EXPECT_STREQ((cvalue.*pm_name)(), cvalue.name());
  EXPECT_STREQ((cxx14_ti(typeid(int)).*pm_name)(), typeid(int).name());
  EXPECT_EQ((cvalue.*pm_hash)(), cvalue.hash_code());
  EXPECT_EQ((cxx14_ti(typeid(long)).*pm_hash)(), mvalue.hash_code());
  EXPECT_TRUE((cvalue.*pm_eq)(cxx14_ti(typeid(int))));
  EXPECT_FALSE((cvalue.*pm_eq)(mvalue));

  const cxx14_ti_hash hasher;
  EXPECT_EQ((hasher.*pm_call)(cvalue), cvalue.hash_code());
  EXPECT_EQ((cxx14_ti_hash().*pm_call)(cxx14_ti(typeid(int))), cvalue.hash_code());

  // 成员指针地址稳定（同一成员仅一个实体）；与宿主对应成员指针的“可空/大小”
  // 不比较（类不同，仅确认可正常绑定与调用，见 A10/A11/B6）。
  EXPECT_EQ(pm_name, &cxx14_ti::name);
  EXPECT_EQ(pm_hash, &cxx14_ti::hash_code);
  EXPECT_EQ(pm_eq, &cxx14_ti::operator==);
  EXPECT_EQ(pm_call, &cxx14_ti_hash::operator());
}

TEST(TypeIndexCxx14TypeMemberTemplate, TemplateSpecializationAndSfinaeBoundaries) {
  // 隐式转换构造（非 explicit）：拷贝初始化与直接初始化同值、与宿主对拍。
  cxx14_ti implicit = typeid(int);
  cxx14_ti direct(typeid(int));
  std_ti host(typeid(int));
  EXPECT_EQ(implicit, direct);
  EXPECT_STREQ(implicit.name(), host.name());

  // 隐式转换参与比较 / 赋值 / hash 调用（A16）。
  const cxx14_ti int_ti(typeid(int));
  const cxx14_ti long_ti(typeid(long));
  EXPECT_TRUE(int_ti == typeid(int));
  EXPECT_FALSE(int_ti != typeid(int));
  EXPECT_FALSE(int_ti < typeid(int));
  EXPECT_EQ(int_ti < typeid(long), std_ti(typeid(int)) < typeid(long));
  EXPECT_EQ(int_ti <= typeid(long), std_ti(typeid(int)) <= typeid(long));
  EXPECT_EQ(int_ti > typeid(long), std_ti(typeid(int)) > typeid(long));
  EXPECT_EQ(int_ti >= typeid(long), std_ti(typeid(int)) >= typeid(long));

  cxx14_ti assigned(typeid(int));
  assigned = typeid(long);
  EXPECT_EQ(assigned, long_ti);

  cxx14_ti_hash hasher;
  EXPECT_EQ(hasher(typeid(int)), int_ti.hash_code());
  EXPECT_EQ(hasher(typeid(int)), hasher(int_ti));
  EXPECT_EQ(hasher(typeid(int)), cxx14_ti_hash()(typeid(int)));

  // 拷贝/移动保持值（平凡拷贝语义，不改变 type_info 身份）。
  cxx14_ti copied(assigned);
  cxx14_ti moved(std::move(copied));
  EXPECT_EQ(copied, long_ti);
  EXPECT_EQ(moved, long_ti);
  EXPECT_STREQ(moved.name(), long_ti.name());
  EXPECT_EQ(moved.hash_code(), long_ti.hash_code());

  // 值初始化/零初始化路径：无默认构造但拷贝列表初始化可用。
  const cxx14_ti from_brace = {typeid(int)};
  EXPECT_EQ(from_brace, int_ti);
  (void)sizeof(cxx14_ti);
}

TEST(TypeIndexCxx14TypeMemberTemplate, RuntimeComparisonAndHashParity) {
  const rtti_case cases[] = {
      make_case(typeid(int)),
      make_case(typeid(long)),
      make_case(typeid(double)),
      make_case(typeid(const char*)),
      make_case(typeid(void*)),
      make_case(typeid(ti_plain)),
      make_case(typeid(ti_final)),
      make_case(typeid(ti_poly)),
      make_case(typeid(ti_template<1>)),
      make_case(typeid(ti_template<2>)),
  };
  const std::size_t count = sizeof(cases) / sizeof(cases[0]);
  ASSERT_GE(count, 8u);

  cxx14_ti_hash hasher;
  for (std::size_t i = 0; i < count; ++i) {
    EXPECT_STREQ(cases[i].ours.name(), cases[i].info->name()) << "i=" << i;
    EXPECT_STREQ(cases[i].ours.name(), cases[i].host.name()) << "i=" << i;
    EXPECT_EQ(cases[i].ours.hash_code(), cxx14_ti(*cases[i].info).hash_code())
        << "i=" << i;
    EXPECT_EQ(cases[i].ours.hash_code(), hasher(cases[i].ours)) << "i=" << i;
    EXPECT_EQ(cases[i].ours.hash_code(), hasher(*cases[i].info)) << "i=" << i;
    EXPECT_EQ(hasher(cases[i].ours), hasher(cxx14_ti(*cases[i].info)))
        << "i=" << i;
  }

  for (std::size_t i = 0; i < count; ++i) {
    for (std::size_t j = 0; j < count; ++j) {
      const cxx14_ti& a = cases[i].ours;
      const cxx14_ti& b = cases[j].ours;
      const std_ti& ha = cases[i].host;
      const std_ti& hb = cases[j].host;

      EXPECT_EQ(a == b, ha == hb) << i << "," << j;
      EXPECT_EQ(a != b, ha != hb) << i << "," << j;
      EXPECT_EQ(a < b, ha < hb) << i << "," << j;
      EXPECT_EQ(a <= b, ha <= hb) << i << "," << j;
      EXPECT_EQ(a > b, ha > hb) << i << "," << j;
      EXPECT_EQ(a >= b, ha >= hb) << i << "," << j;

      // 标准不变量：相等 type_index 的 hash_code() / hash 值必须相同；
      // 不比较 cxx14 与宿主的数值（B2）。
      if (ha == hb) {
        EXPECT_EQ(a.hash_code(), b.hash_code()) << i << "," << j;
        EXPECT_EQ(hasher(a), hasher(b)) << i << "," << j;
      }
      // hash 与 type_info 右操作数（隐式转换）对同一类型结果一致。
      EXPECT_EQ(hasher(a), hasher(*cases[i].info)) << i;
    }
  }

  // 排序自反/严格弱序基本性质（与宿主对照，不假设具体顺序）。
  EXPECT_FALSE(cases[0].ours < cases[0].ours);
  // 两个不同类型名不等，严格弱序的反对称性：恰有一个方向成立。
  EXPECT_NE(cases[0].ours < cases[1].ours, cases[1].ours < cases[0].ours);
  EXPECT_EQ(cases[0].ours < cases[1].ours, cases[0].host < cases[1].host);
  EXPECT_EQ(cases[1].ours < cases[0].ours, cases[1].host < cases[0].host);

  // 容器键可用性（A13–A15 既有覆盖；此处仅验证模板边界不破坏键语义）：
  // 相等键哈希相同、可比较，确保 1.1.10 模板/成员调整未破坏容器契约。
  const cxx14_ti key(typeid(ti_plain));
  const cxx14_ti same_key(typeid(ti_plain));
  EXPECT_EQ(key, same_key);
  EXPECT_EQ(hasher(key), hasher(same_key));
  EXPECT_FALSE(key < same_key);
  EXPECT_FALSE(same_key < key);
}

} // namespace
