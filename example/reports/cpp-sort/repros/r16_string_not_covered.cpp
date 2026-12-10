// C 类：本库不提供 std::string/basic_string 的实现，仅在 error/system_error.hpp
// 有一条 `using ::std::string;` 转发（供 system_error 使用）。因此
// cpp-sort 的字符串路径（string_spread_sorter、long_string 测试）保留宿主 std::string。
// 期望：编译通过；断言揭示 cxx14::string 就是宿主 std::string 的别名。
#include <cxx14/cxx14.hpp>
#include <string>

static_assert(cxx14::is_same<cxx14::string, std::string>::value,
              "cxx14::string 是宿主 std::string 的别名，不是本库实现");
int main() {}
