#include <cxx14/chrono/chrono.hpp>

namespace
{
const cxx14::chrono::system_clock::time_point g_probe_time_point;
}

static_assert(!(noexcept(cxx14::chrono::system_clock::now()) && noexcept(cxx14::chrono::steady_clock::now()) && noexcept(cxx14::chrono::system_clock::to_time_t(g_probe_time_point)) && noexcept(cxx14::chrono::system_clock::from_time_t(0))), "chrono clock entry points (now/to_time_t/from_time_t) are unconditionally noexcept");

int main() { return 0; }
