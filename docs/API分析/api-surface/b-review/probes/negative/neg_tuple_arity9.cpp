// B 边界（tuple-arity）：tuple 0~8 元 → 9 元必须硬错。
#include <cxx14/tuple/tuple.hpp>
int main()
{
    cxx14::tuple<int, int, int, int, int, int, int, int, int> t;
    (void)t;
    return 0;
}
