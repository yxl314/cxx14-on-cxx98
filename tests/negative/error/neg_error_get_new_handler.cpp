/* C 类（C++98 不可诚实模拟）：get_new_handler 是 C++11 新增的 <new> 查询接口；
 * C++98 宿主标准库没有对应入口。cxx14 只提供 set_new_handler（见
 * include/cxx14/error/exception.hpp 的 using 列表），不提供 get_new_handler。 */
#include <cxx14/error/error.hpp>

int main()
{
	cxx14::new_handler handler = cxx14::get_new_handler();  // NEG-LINE
	return handler == 0 ? 0 : 1;
}
// NEG-EXPECT: is not a member of|has not been declared|no member named
