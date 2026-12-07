// C++14 [time.duration.cast] 20.11.5.7：duration_cast 的 ToDur 必须是 duration
// （本库用 enable_if<is_duration> 使非 duration 目标无重载）。
#include <cxx14/chrono/chrono.hpp>

// NEG-EXPECT: no matching function|no match for
int main()
{
	int x = cxx14::chrono::duration_cast<int>(cxx14::chrono::seconds(1)); // NEG-LINE
	(void)x;
	return 0;
}
