/* D 类（C++11 废弃）：cxx14 不提供 set_unexpected。 */
#include <cxx14/error/error.hpp>

int main()
{
	cxx14::set_unexpected(0);  // NEG-LINE
	return 0;
}
// NEG-EXPECT: is not a member of|has not been declared|no member named
