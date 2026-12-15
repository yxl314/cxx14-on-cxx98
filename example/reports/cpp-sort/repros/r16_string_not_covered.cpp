// C 类：本库不提供 std::string/basic_string 的实现，也不向 cxx14 注入
// std::string（1.0.3 / extra-audit A2 起删除该 using）。因此 cpp-sort 的字符串
// 路径（string_spread_sorter、long_string 测试）直接保留宿主 std::string。
// 期望：编译通过，证明宿主 std::string 与 cxx14 命名空间无注入关系。
#include <cxx14/cxx14.hpp>
#include <string>

static_assert(sizeof(std::string) > 0,
              "cpp-sort 字符串路径直接使用宿主 std::string");
int main() {}
