// C 类诚实降级（docs/test-contract/chrono.md #36、#52）：源码内把
// CXX14_CHRONO_HAS_STEADY_CLOCK 覆盖成 0，复现“无单调时钟源平台”——
// 此时 steady_clock 类型必须不存在（不拿墙钟冒充单调时钟）。
#define CXX14_CHRONO_HAS_STEADY_CLOCK 0
#include <cxx14/chrono/chrono.hpp>

// NEG-EXPECT: has not been declared|no type named|not a member|no member named
int main()
{
	cxx14::chrono::steady_clock::now(); // NEG-LINE
	return 0;
}
