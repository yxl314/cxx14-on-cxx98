// B 类（类型身份边界）：range-v3 把 trait 的**实例**当 tag 传给只接受
// std::true_type/std::false_type 的私有重载（或 typedef 成 tag）；cxx14 的 trait
// 派生自 cxx14::integral_constant，与宿主 std tag 不是同一类型 → 分派失配。
// 实测：g++ 15.2 -std=c++14 -> no matching function for call to f(cxx14::is_lvalue_reference<int>{})
#include <type_traits>
#include <cxx14/cxx14.hpp>
namespace demo {
template <typename T>
void f(std::true_type) {}
template <typename T>
void f(std::false_type) {}
template <typename T>
void g()
{
    f<T>(cxx14::is_lvalue_reference<T>{}); // 替换后：无匹配
}
} // namespace demo
int main()
{
    demo::g<int &>();
    return 0;
}
