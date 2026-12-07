/* D 类（C++11 废弃）：cxx14 不提供 unexpected_handler（docs/cxx14兼容说明.md D 表）。 */
#include <cxx14/error/error.hpp>

int main()
{
	cxx14::unexpected_handler handler = 0;  // NEG-LINE
	return handler == 0 ? 0 : 1;
}
// NEG-EXPECT: is not a member of|has not been declared|no type named
