// C 类（缺 API/互操作）：std::tuple_size / std::tuple_element / std::get 对
// cxx14::pair / cxx14::tuple 没有互操作偏特化；range-v3 在 `namespace std` 里
// 为自己的类型特化 tuple_size/tuple_element，且测试数据用 std::pair/tuple，
// 因此 pair/tuple/get 整体保留宿主 std（成对替换也无法与 std 类型互通）。
// 实测：g++ 15.2 -std=c++14 -> 'struct std::tuple_size<cxx14::pair<int, int>...>' 无 value
#include <tuple>
#include <cxx14/cxx14.hpp>
using P = cxx14::pair<int, int>;
static_assert(std::tuple_size<P>::value == 2, "FAIL：std::tuple_size 无 cxx14::pair 偏特化");
int main() { return 0; }
