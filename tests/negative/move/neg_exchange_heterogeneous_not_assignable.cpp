#include <cxx14/move/move.hpp>

struct copy_only_target
{
	int value;
	copy_only_target() : value(0) { }
	copy_only_target(const copy_only_target& other) : value(other.value) { }
	copy_only_target& operator=(const copy_only_target& other)
	{ value = other.value; return *this; }
};

int main()
{
	copy_only_target target;
	cxx14::exchange(target, 5);
	return target.value;
}
