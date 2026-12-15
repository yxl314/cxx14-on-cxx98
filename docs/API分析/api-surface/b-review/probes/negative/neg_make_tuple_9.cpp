// B 边界（tuple-creation-arity）：make_tuple 0~8 元 → 9 元必须硬错。
#include <cxx14/tuple/tuple.hpp>
int main()
{
    cxx14::make_tuple(1, 2, 3, 4, 5, 6, 7, 8, 9);
    return 0;
}
