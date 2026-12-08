// GAP-1: cxx14::move 返回 tag<T> 载体，不是 C++11 的 T&&。
// C++14 消费方代码 `T y(std::move(x))` 形态不能等价替换为 cxx14::move。
#include <cxx14/cxx14.hpp>
#include <utility>
struct Cmp { bool operator()(int a, int b) const { return a < b; } };
int main() {
    Cmp c;
    Cmp c2(cxx14::move(c));   // error: tag<Cmp> 无法转换为 Cmp
    (void)c2;
}
