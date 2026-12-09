// B/C 类（类型身份 + 缺互操作）：cxx14::pair/tuple 与宿主 std::pair/tuple 是
// 两套类型；cxx14::get 不接受 std::pair，也没有 std::tuple_size/std::tuple_element
// 对 cxx14 类型的互操作偏特化；无 *_t 别名。range-v3 测试以 std::pair/tuple 作
// 元素类型、并在 `namespace std` 里对 ranges 类型特化 tuple_size/tuple_element，
// 因此 pair/tuple/get 整体保留宿主 std。
// 实测：static assertion failed（two types）
#include <tuple>
#include <utility>
#include <cxx14/cxx14.hpp>
int main()
{
    static_assert(!std::is_same<cxx14::pair<int, int>, std::pair<int, int>>::value, "两套类型");
    std::pair<int, int> sp{1, 2};
    static_assert(std::is_same<decltype(cxx14::get<0>(sp)), std::pair<int,int>::first_type &>::value,
                  "cxx14::get 不接受 std::pair（此断言会失败）");
    return 0;
}
