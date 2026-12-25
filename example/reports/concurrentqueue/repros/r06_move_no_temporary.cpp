#include <cxx14/cxx14.hpp>
struct T { T() {} T(T&&) {} };
int main() {
	T y(cxx14::move(T()));
	(void)y;
}
