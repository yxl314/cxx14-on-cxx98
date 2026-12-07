/* A 类约束：error_category 不可拷贝（标准 = delete；C++98 用私有声明模拟）。
 * 显式写出的派生类拷贝构造必须调用基类拷贝构造 → 在此处被拒绝。 */
#include <cxx14/error/error.hpp>

struct my_category : public cxx14::error_category
{
	my_category() { }
	my_category(const my_category &other)  // NEG-LINE
		: cxx14::error_category(other) { }
	virtual const char *name() const throw() { return "my"; }
	virtual cxx14::string message(int) const { return "my"; }
};

int main()
{
	my_category first;
	my_category second(first);
	return second.name() == 0 ? 1 : 0;
}
// NEG-EXPECT: is private|within this context|cannot be copied|has private copy constructor
