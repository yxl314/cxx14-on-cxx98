// A 类（本库缺陷，**未修**）：cxx14::is_nothrow_destructible 对「非平凡但 noexcept」
// 的析构函数判 false；std 判 true。GCC 无 __is_nothrow_destructible 内建，
// cxx14 走 __has_trivial_destructor 近似。
// 实测：g++ 15.2 -std=c++14 -isystem <repo>/include -> static assertion failed
#include <type_traits>
#include <cxx14/cxx14.hpp>
struct NonTrivialNoexcept { ~NonTrivialNoexcept() {} };
int main()
{
    static_assert(std::is_nothrow_destructible<NonTrivialNoexcept>::value, "std");
    static_assert(cxx14::is_nothrow_destructible<NonTrivialNoexcept>::value,
                  "cxx14: 应同 std 为 true");
    return 0;
}
