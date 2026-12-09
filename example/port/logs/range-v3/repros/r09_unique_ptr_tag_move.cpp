// B 类（移动语义 tag 边界）：cxx14::unique_ptr 的移动构造形参是
// `const cxx14::tag<...>&` 载体；C++14 的 `std::move(u)`（T&&）不消费它，
// 因此 range-v3 里 unique_ptr 的移动/工厂返回（any_view、stable_partition 等）
// 无法整体替换。
// 实测：g++ 15.2 -std=c++14 -> no matching constructor
#include <utility>
#include <cxx14/cxx14.hpp>
int main()
{
    cxx14::unique_ptr<int> a(new int(1));
    cxx14::unique_ptr<int> b(std::move(a)); // FAIL：入口是 cxx14::move(a)
    (void)b;
    return 0;
}
