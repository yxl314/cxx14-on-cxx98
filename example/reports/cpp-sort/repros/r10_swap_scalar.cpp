// C 类：cxx14::swap 的泛型重载只对类类型启用，标量/指针请用宿主 std::swap。
// 期望：编译失败。
#include <cxx14/cxx14.hpp>

int main()
{
    int a = 1, b = 2;
    cxx14::swap(a, b);
}
