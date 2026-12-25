#include <cxx14/cxx14.hpp>

int main()
{
    auto p = cxx14::make_unique<int>(42);
    return *p;
}
