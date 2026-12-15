/* C 类（C++98 不可诚实模拟）：type_info::hash_code() 是 C++11 [type.info] 新增
 * 成员；C++98 宿主 std::type_info 没有该成员。cxx14::type_info 是宿主实体的
 * using 别名（见 include/cxx14/error/exception.hpp），因此同样没有 hash_code。 */
#include <cxx14/error/error.hpp>

#include <typeinfo>

int main()
{
	const cxx14::type_info &info = typeid(int);
	return static_cast<int>(info.hash_code());  // NEG-LINE
}
// NEG-EXPECT: no member named|has no member|is not a member of
