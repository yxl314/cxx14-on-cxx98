// C++14 <chrono> 的 chrono_literals（operator""s / ""ms / ""ns 等）是用户定义
// 字面量：C++98 语法层无法表达（docs/cxx14模拟-05-时间.md 判定 C 类）。
// 本库**不提供**任何 approximations（不加 chrono_literals 命名空间，也不提供
// 宏形式的伪字面量）；请用 chrono::seconds(3) 之类的显式构造。
//
// 本用例钉住"命名空间不存在"这一事实，防止将来误加一个语法上无法成立的假入口。
#include <cxx14/chrono/chrono.hpp>

// NEG-EXPECT: is not a namespace-name|no namespace named 'chrono_literals'|expected namespace name
int main()
{
	using namespace cxx14::chrono_literals; // NEG-LINE
	return 0;
}
