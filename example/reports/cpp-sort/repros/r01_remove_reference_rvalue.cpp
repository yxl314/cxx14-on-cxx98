// A 类：cxx14 的引用剥离/判定不识别 C++11 右值引用。
// 期望：编译失败（说明缺陷）；被测点包括 remove_reference / is_reference /
// is_rvalue_reference / decay / add_rvalue_reference。
#include <cxx14/cxx14.hpp>

static_assert(cxx14::is_same<cxx14::remove_reference<int&&>::type, int>::value,
              "cxx14::remove_reference<int&&> 应为 int");
static_assert(cxx14::is_reference<int&&>::value,
              "cxx14::is_reference<int&&> 应为 true");
static_assert(cxx14::is_rvalue_reference<int&&>::value,
              "cxx14::is_rvalue_reference<int&&> 应为 true");
static_assert(cxx14::is_same<cxx14::decay<int&&>::type, int>::value,
              "cxx14::decay<int&&> 应为 int");
static_assert(cxx14::is_same<cxx14::add_rvalue_reference<int>::type, int&&>::value,
              "cxx14::add_rvalue_reference<int> 应为 int&&");
int main() {}
