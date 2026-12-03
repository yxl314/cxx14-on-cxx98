/* D 类（C++17 废弃）：cxx14 不提供 uncaught_exception()（docs/cxx14兼容说明.md D 表）。
 * 负向用例：该名字必须不存在。 */
#include <cxx14/error/error.hpp>

int main()
{
	return cxx14::uncaught_exception() ? 1 : 0;  // NEG-LINE
}
// NEG-EXPECT: is not a member of|has not been declared|no member named
