#include <cxx14/chrono/chrono.hpp>

static_assert(alignof(cxx14::chrono::duration<long long>) > alignof(long long) || alignof(cxx14::chrono::time_point<cxx14::chrono::system_clock, cxx14::chrono::duration<long long> >) > alignof(long long), "duration<long long>/time_point<system_clock, duration<long long>> keep natural member alignment (not over-aligned)");

int main() { return 0; }
