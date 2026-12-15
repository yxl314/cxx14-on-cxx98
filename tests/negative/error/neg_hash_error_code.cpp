/* C 类（未提供）：C++11 的 hash<error_code> 特化不在 error 模块承诺内
 * （docs/cxx14兼容说明.md / system_error.hpp 头注释「hash<error_code> 特化跳过」）。 */
#include <cxx14/cxx14.hpp>

int main()
{
	cxx14::error_code ec(1, cxx14::generic_category());
	cxx14::hash<cxx14::error_code> hasher;  // NEG-LINE
	return (int)hasher(ec);
}
// NEG-EXPECT: no match for call|invalid .*static_cast|static_cast.*size_t|no matching
