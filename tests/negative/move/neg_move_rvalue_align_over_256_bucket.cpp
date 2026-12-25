#include <cxx14/move/move.hpp>

struct alignas(512) Over512
{
	long long value;
	Over512() : value(0) {}
};

int main()
{
	Over512 obj;
	cxx14::rvalue<Over512> holder(obj);
	return holder.get().value == 0 ? 0 : 1;
}
