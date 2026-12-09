// A 类（**已修**：主仓 commit 5a3d849）：原先 is_nothrow_move_constructible
// 委托 copy 判定，对 move-only 类型（std::unique_ptr）判 false；C++11+ 起
// 应按 T&& 判定。修复后通过。
#include <memory>
#include <cxx14/cxx14.hpp>
int main()
{
    static_assert(cxx14::is_nothrow_move_constructible<std::unique_ptr<int>>::value, "");
    static_assert(cxx14::is_nothrow_move_assignable<std::unique_ptr<int>>::value, "");
    return 0;
}
