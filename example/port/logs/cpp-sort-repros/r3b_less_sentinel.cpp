// GAP-3b: cxx14 透明比较器是“不同类型”，不能替代 cpp-sort/sorter_facade 以
// std::less<> 为类型哨兵的默认比较器契约（同一函数用 std::less<> 识别“默认比较”）。
#include <cxx14/cxx14.hpp>
#include <type_traits>
struct S {
    int f(int)   { return 1; }
    int f(cxx14::less<void>) { return 2; }
};
int main() {
    S s;
    // 宿主 std::less<> 命中专用重载；cxx14::less<void> 是另一个类型，落回通用重载/失配。
    (void)s.f(std::less<>{});
    (void)s.f(cxx14::less<void>{});
}
