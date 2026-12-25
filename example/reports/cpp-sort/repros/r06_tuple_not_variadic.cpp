#include <cxx14/cxx14.hpp>

template<typename... Ts>
struct arity : cxx14::integral_constant<int, sizeof...(Ts)> {};
template<typename... Ts>
struct arity<cxx14::tuple<Ts...>> : cxx14::integral_constant<int, sizeof...(Ts)> {};

static_assert(arity<cxx14::tuple<int>>::value == 1, "变参匹配得到 8（含 null_type 填充）");
int main() {}
