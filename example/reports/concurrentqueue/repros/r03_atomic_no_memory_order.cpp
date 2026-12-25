#include <cxx14/cxx14.hpp>
int main() {
	cxx14::atomic<int> a;
	a.store(1, cxx14::memory_order_relaxed);
	int v = a.load(cxx14::memory_order_acquire);
	cxx14::atomic_thread_fence(cxx14::memory_order_seq_cst);
	return v;
}
