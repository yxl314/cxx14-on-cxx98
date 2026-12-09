#include <cxx14/atomic/atomic.hpp>
#include <cstdint>
int main(){ cxx14::atomic<unsigned long long> a(0); a.fetch_add(1); return (int)a.load(); }
