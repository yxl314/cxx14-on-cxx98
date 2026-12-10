// B 类：cxx14::chrono::duration 非字面类型（无 constexpr 构造），且与
// std::chrono 的 duration 不互通；cpp-sort 的度量测试用 std::chrono 字面量
// （0s）比较，因此 chrono 整组保留宿主 std。
// 期望：编译失败。
#include <cxx14/cxx14.hpp>
#include <chrono>

constexpr cxx14::chrono::duration<long int> d{1};   // 非字面类型
static_assert(d > std::chrono::seconds(0), "");      // 且不与 std chrono 互通
int main() {}
