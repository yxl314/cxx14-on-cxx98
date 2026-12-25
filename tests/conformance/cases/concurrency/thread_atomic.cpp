#include "conformance_shim.hpp"
struct Setter { cf::atomic<int>* p; void operator()() const { p->store(42); } };
int main() {
    cf::atomic<int> a(0);
    Setter s; s.p = &a;
    cf::thread t(s);
    t.join();
    std::cout << a.load() << "\n";
    return 0;
}
