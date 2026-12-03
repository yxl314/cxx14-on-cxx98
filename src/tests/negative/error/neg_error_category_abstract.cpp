/* A 类约束：error_category 是抽象类（name/message 纯虚），不可实例化。 */
#include <cxx14/error/error.hpp>

int main()
{
	cxx14::error_category category;  // NEG-LINE
	return category.name() == 0 ? 1 : 0;
}
// NEG-EXPECT: abstract type|cannot declare variable|is an abstract class
