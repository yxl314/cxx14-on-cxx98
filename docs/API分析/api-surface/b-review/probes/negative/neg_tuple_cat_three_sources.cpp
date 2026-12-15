// B 边界（tuple-cat-arity）：tuple_cat 源数 ≤2 → 3 源必须硬错。
#include <cxx14/tuple/tuple.hpp>
int main()
{
    cxx14::tuple<int> a(1);
    cxx14::tuple<int> b(2);
    cxx14::tuple<int> c(3);
    cxx14::tuple<int, int, int> r = cxx14::tuple_cat(a, b, c);
    (void)r;
    return 0;
}
