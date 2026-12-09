// B 类（C++98 语义边界）：cxx14::is_move_constructible/is_move_assignable 是
// "移动即拷贝"近似，对 move-only 类型（删除拷贝、仅移动）判 false；std 判 true。
// 实测：g++ 15.2 -std=c++14 -> static assertion failed
#include <cxx14/cxx14.hpp>
struct MoveOnly
{
    MoveOnly() = default;
    MoveOnly(MoveOnly &&) = default;
    MoveOnly(MoveOnly const &) = delete;
    MoveOnly & operator=(MoveOnly &&) = default;
    MoveOnly & operator=(MoveOnly const &) = delete;
};
int main()
{
    static_assert(std::is_move_constructible<MoveOnly>::value, "std");
    static_assert(cxx14::is_move_constructible<MoveOnly>::value, "cxx14: FAIL");
    return 0;
}
