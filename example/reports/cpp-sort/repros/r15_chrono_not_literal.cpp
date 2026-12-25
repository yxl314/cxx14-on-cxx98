#include <cxx14/cxx14.hpp>
#include <chrono>

constexpr cxx14::chrono::duration<long int> d{1};
static_assert(d > std::chrono::seconds(0), "");
int main() {}
