#include <cxx14/chrono/chrono.hpp>

static_assert(sizeof(cxx14::chrono::system_clock) != 1 || sizeof(cxx14::chrono::steady_clock) != 1 || alignof(cxx14::chrono::system_clock) != 1 || alignof(cxx14::chrono::steady_clock) != 1, "chrono system_clock/steady_clock are stateless empty types (size=1, align=1; GCC 6.4 baseline)");

int main() { return 0; }
