// 正向证据（**已替换**）：cxx14::allocator 可作为宿主 std 容器/别名的分配器
// （range-v3 meta 的 std_* 容器别名用默认分配器实参），编译通过。
#include <vector>
#include <list>
#include <cxx14/cxx14.hpp>
template <typename T, typename A = cxx14::allocator<T>>
using std_list = std::list<T, A>;
int main()
{
    std_list<int> l;
    l.push_back(1);
    std::vector<int, cxx14::allocator<int>> v;
    v.push_back(2);
    return (int)l.size() + (int)v.size() == 2 ? 0 : 1;
}
