// B 边界（tuple-creation-arity）：forward_as_tuple 仅左值（返回 tuple<T&>）。
#include <cxx14/tuple/tuple.hpp>
int main()
{
    cxx14::forward_as_tuple(cxx14::move(*(new int(1))));
    return 0;
}
