// A 类（**已修**：主仓 commit 5a3d849）：C++11+ 下 char16_t/char32_t 是整型，
// 原先 cxx14::is_integral 判 false、is_unsigned 判 false。修复后通过。
#include <cxx14/cxx14.hpp>
int main()
{
    static_assert(std::is_integral<char16_t>::value, "std");
    static_assert(cxx14::is_integral<char16_t>::value, "cxx14（5a3d849 后）");
    static_assert(cxx14::is_integral<char32_t>::value, "cxx14（5a3d849 后）");
    static_assert(cxx14::is_unsigned<char16_t>::value, "cxx14（5a3d849 后）");
    return 0;
}
