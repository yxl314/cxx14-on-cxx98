// GAP-9: cxx14::unique_ptr 的移动入口是 tag 载体；C++14 的 std::move(uptr) 不消费它。
#include <cxx14/cxx14.hpp>
#include <memory>
int main() {
    cxx14::unique_ptr<int> a(new int(3));
    cxx14::unique_ptr<int> b(std::move(a));   // error: 无匹配构造
    (void)b;
}
