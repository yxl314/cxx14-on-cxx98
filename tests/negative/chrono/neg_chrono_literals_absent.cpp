// C 类不提供（docs/test-contract/chrono.md #53）：C++14 <chrono> 的
// chrono_literals（operator""s/""ms/""ns…）依赖用户定义字面量语法，C++98
// 无法表达 → 本库不提供该命名空间/伪字面量。
#include <cxx14/chrono/chrono.hpp>

// NEG-EXPECT: is not a namespace-name|no namespace named|expected namespace name|not a member
int main()
{
	using namespace cxx14::chrono_literals; // NEG-LINE
	return 0;
}
