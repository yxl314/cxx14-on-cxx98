// B 边界（tuple-get-rvalue）：get<T>(tuple&&) 不提供（用 get<I>+move）。
#include <cxx14/tuple/tuple.hpp>
int main()
{
    cxx14::tuple<int, long> t(1, 2L);
    (void)cxx14::get<int>(cxx14::move(t));
    return 0;
}
