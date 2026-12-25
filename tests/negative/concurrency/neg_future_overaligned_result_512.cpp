#include <cxx14/concurrency/concurrency.hpp>

struct alignas(512) Over512
{
	long long value;
	Over512() : value(0) {}
};

int main()
{
	cxx14::promise<Over512> p;
	return 0;
}
