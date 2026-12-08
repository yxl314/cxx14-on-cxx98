// GAP-12: cxx14::exchange(T&, const T&) 的返回值按值构造需要 T 可拷贝
// （C++14 std::exchange 只要求可移动）；C++11 的 move-only 类型不可用该入口。
#include <cxx14/cxx14.hpp>
#include <utility>
struct MoveOnly {
    MoveOnly() {}
    MoveOnly(MoveOnly&&) {}
    MoveOnly(const MoveOnly&) = delete;
    MoveOnly& operator=(MoveOnly&&) { return *this; }
    MoveOnly& operator=(const MoveOnly&) = delete;
};
int main() {
    MoveOnly a, b;
    auto old = cxx14::exchange(a, b);   // error: 返回值要求可拷贝
    (void)old;
}
