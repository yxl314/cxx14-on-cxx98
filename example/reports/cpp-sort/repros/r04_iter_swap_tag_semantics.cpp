#include <cxx14/cxx14.hpp>

struct handle
{
    int* p;
    handle(int* p): p(p) {}
    handle(handle&&) = delete;
    handle(const handle&) = delete;
    handle& operator=(handle&&) = delete;
    handle& operator=(const handle&) = delete;
};

int main()
{
    int a = 1, b = 2;
    handle ha(&a), hb(&b);
    cxx14::iter_swap(&ha, &hb);
}
