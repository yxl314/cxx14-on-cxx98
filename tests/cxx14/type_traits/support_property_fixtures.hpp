// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// tests/cxx14/type_traits/support_property_fixtures.hpp
// 1.1.10 类型/成员/模板属性复核：C++14 标准模式共享夹具。
// 仅 tests/cxx14/type_traits/ 的 C++14 标准模式 TU 使用（-std=c++14）。
// 命名空间 tt110_fixtures 中的类型在多个 C++14 TU 中同名同定义（ODR），
// 供 trivially_default_parity 与 instantiation 两组测试共享。
#ifndef CXX14_TESTS_CXX14_TYPE_TRAITS_SUPPORT_PROPERTY_FIXTURES_HPP
#define CXX14_TESTS_CXX14_TYPE_TRAITS_SUPPORT_PROPERTY_FIXTURES_HPP 1

namespace tt110_fixtures
{

/* 平凡默认构造基线：空类 / 显式 defaulted / 聚合体。 */
struct ImplicitTriv
{
};

struct DefaultedDefault
{
    DefaultedDefault() = default;
};

struct Aggregate2
{
    int a;
    double b;
};

/* BUG-TT-018 回归核心：默认构造平凡（显式 defaulted 或隐式），
 * 但用户自定义拷贝构造 / 拷贝赋值使 __is_trivial 为 false，
 * 从而在修复前被 GCC 标准模式 0 元内建回退路径误判。 */
struct DefaultedDefaultWithUserCopy
{
    DefaultedDefaultWithUserCopy() = default;
    DefaultedDefaultWithUserCopy(const DefaultedDefaultWithUserCopy&) {}
};

struct DefaultedDefaultWithUserCopyAssign
{
    DefaultedDefaultWithUserCopyAssign() = default;
    DefaultedDefaultWithUserCopyAssign&
    operator=(const DefaultedDefaultWithUserCopyAssign&)
    {
        return *this;
    }
};

struct ImplicitDefaultWithUserCopyAssign
{
    ImplicitDefaultWithUserCopyAssign&
    operator=(const ImplicitDefaultWithUserCopyAssign&)
    {
        return *this;
    }
};

/* 无默认构造（用户声明拷贝构造抑制隐式默认构造）与 deleted 默认构造。 */
struct UserCopyCtorOnly
{
    UserCopyCtorOnly(const UserCopyCtorOnly&) {}
};

struct DeletedDefault
{
    DeletedDefault() = delete;
};

/* 析构相关的平凡性边界：用户析构 / defaulted 默认构造 + 用户析构。
 * 注意：GCC/Clang 的 0 元平凡构造内建对含非平凡析构的类返回 false，
 * 本组夹具只做 cxx14 与宿主 std 对拍，不做绝对值断言。 */
struct UserDtorOnly
{
    ~UserDtorOnly() {}
};

struct DefaultedDefaultAndUserDtor
{
    DefaultedDefaultAndUserDtor() = default;
    ~DefaultedDefaultAndUserDtor() {}
};

/* 类级 final 的用户类型（1.1.10 C 轴：final 类型作属性实参仍可用，
 * 公开 type_traits 类本身不得为 final）。 */
struct FinalTriv final
{
    int x;
};

struct PolyBase
{
    virtual ~PolyBase() {}
};

struct FinalPoly final : PolyBase
{
};

}  // namespace tt110_fixtures

#endif  // CXX14_TESTS_CXX14_TYPE_TRAITS_SUPPORT_PROPERTY_FIXTURES_HPP
