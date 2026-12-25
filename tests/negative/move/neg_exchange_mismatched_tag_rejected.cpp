#include <cxx14/move/move.hpp>

struct movable_marker
{
	int value;
	movable_marker(int v = 0) : value(v) { }
	movable_marker(const movable_marker& other) : value(other.value) { }
	movable_marker& operator=(const movable_marker& other)
	{ value = other.value; return *this; }
};

int main()
{
	movable_marker target(1);
	int other = 2;
	cxx14::tag<int> mismatched_tag(other);
	cxx14::exchange(target, mismatched_tag);
	return target.value;
}
