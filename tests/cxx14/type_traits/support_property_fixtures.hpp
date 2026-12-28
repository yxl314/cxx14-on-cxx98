// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#ifndef CXX14_TESTS_CXX14_TYPE_TRAITS_SUPPORT_PROPERTY_FIXTURES_HPP
#define CXX14_TESTS_CXX14_TYPE_TRAITS_SUPPORT_PROPERTY_FIXTURES_HPP 1

namespace tt110_fixtures
{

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

struct UserCopyCtorOnly
{
    UserCopyCtorOnly(const UserCopyCtorOnly&) {}
};

struct DeletedDefault
{
    DeletedDefault() = delete;
};

struct UserDtorOnly
{
    ~UserDtorOnly() {}
};

struct DefaultedDefaultAndUserDtor
{
    DefaultedDefaultAndUserDtor() = default;
    ~DefaultedDefaultAndUserDtor() {}
};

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

}

#endif
