#include <cxx14/cxx14.hpp>
#include <string>

static_assert(sizeof(std::string) > 0,
              "cpp-sort 字符串路径直接使用宿主 std::string");
int main() {}
