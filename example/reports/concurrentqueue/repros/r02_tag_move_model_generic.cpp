#include <cxx14/cxx14.hpp>
struct User { User() {} User(User&&) {} };
int main() {
	User x;
	User y(cxx14::move(x));
	(void)y;
}
