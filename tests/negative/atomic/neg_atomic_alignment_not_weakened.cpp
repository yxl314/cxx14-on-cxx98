#include <cxx14/atomic/atomic.hpp>

static_assert(alignof(cxx14::atomic<long long>) < (sizeof(long long) > alignof(long long) ? sizeof(long long) : alignof(long long)),
              "atomic<long long> alignment must satisfy GCC 6.4 _S_alignment = max(sizeof, alignof)");
