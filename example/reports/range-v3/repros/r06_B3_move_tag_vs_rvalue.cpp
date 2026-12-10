// B3（语言级边界）：cxx14 tag 模型无法绑定 C++11 右值引用参数；对 native
// `T(T&&)` 类型 `cxx14::move(x)` 不能当 std::move 用（期望编译失败）。
#include <cxx14/cxx14.hpp>
struct M { M() {} M(M&&) {} M(const M&) = delete; };
int main() { M a; M b(cxx14::move(a)); return 0; }
