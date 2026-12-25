#include <cxx14/cxx14.hpp>

struct member_only_range
{
    int data[3];
    int* begin() { return data; }
    int* end() { return data + 3; }
};

int main()
{
    member_only_range r;
    (void) cxx14::begin(r);
}
