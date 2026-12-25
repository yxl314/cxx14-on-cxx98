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
