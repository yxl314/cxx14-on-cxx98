// GAP-14（证据文件，编译通过）：cxx14::reverse_iterator / move_iterator 与宿主
// std 同名类型是两套类型；cpp-sort 的 iter_swap/iter_move 定制点按 std::reverse_iterator
// 特化，故 make_reverse_iterator 也不能替换（实测 detail/swap_ranges.h iter_swap 歧义）。
#include <cxx14/cxx14.hpp>
#include <iterator>
#include <type_traits>
int main() {
    int arr[2] = {0, 1};
    static_assert(!cxx14::is_same<decltype(cxx14::make_reverse_iterator(arr)),
                                  std::reverse_iterator<int*>>::value, "distinct types");
    return 0;
}
