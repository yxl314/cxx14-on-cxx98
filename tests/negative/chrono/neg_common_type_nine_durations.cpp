// C 类不提供（docs/test-contract/chrono.md #54）：C++98 无变参模板，
// common_type 特化上限 8 元；9 元必须被拒绝（而不是静默取前 8 个）。
#include <cxx14/chrono/chrono.hpp>

// NEG-EXPECT: wrong number of template arguments|no matching|too many template arguments
int main()
{
	typedef cxx14::common_type<
	    cxx14::chrono::seconds, cxx14::chrono::milliseconds,
	    cxx14::chrono::microseconds, cxx14::chrono::nanoseconds,
	    // NEG-LINE（诊断行随编译器不同，取 ±3 公共窗口）
	    cxx14::chrono::minutes, cxx14::chrono::hours,
	    cxx14::chrono::seconds, cxx14::chrono::milliseconds,
	    cxx14::chrono::microseconds> bad_t;
	bad_t b;
	(void)b;
	return 0;
}
