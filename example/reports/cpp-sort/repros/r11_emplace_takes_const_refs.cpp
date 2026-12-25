#include <cxx14/cxx14.hpp>

struct pool {};
struct element
{
    explicit element(pool&) {}
};

int main()
{
    pool p;
    cxx14::vector<element> v;
    v.emplace_back(p);
}
