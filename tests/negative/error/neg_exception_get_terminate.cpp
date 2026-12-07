/* C 类（C++98 无法诚实模拟）：get_terminate 是 C++11 新增；cxx14 只提供
 * terminate/set_terminate/terminate_handler（与 GCC 6.4 的 C++14 分支一致，
 * 见 error/exception.hpp 的 using 列表），不提供 get_terminate。 */
#include <cxx14/error/error.hpp>

int main()
{
	cxx14::get_terminate();  // NEG-LINE
	return 0;
}
// NEG-EXPECT: is not a member of|has not been declared|no member named
