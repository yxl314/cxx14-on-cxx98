// B 边界（algorithm-shuffle）：引擎须非 const 左值（C++98 无转发引用）。
#include <cxx14/algorithm/algorithm.hpp>
struct Engine
{
    unsigned operator()(unsigned n) { return n / 2; }
};
int main()
{
    int v[4] = {1, 2, 3, 4};
    cxx14::shuffle(v, v + 4, Engine());
    return 0;
}
