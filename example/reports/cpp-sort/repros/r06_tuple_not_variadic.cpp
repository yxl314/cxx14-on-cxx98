// B 类：cxx14::tuple 是「8 个默认模板形参 + null_type 填充」的定长模型，
// 不是变参模板。std 风格的 `template<typename... Ts> struct X<std::tuple<Ts...>>`
// 会匹配出 **8 个** 形参（含 null_type 填充），而不是真实元素个数；
// `tuple<T&&...>`/`forward_as_tuple(rvalue)` 也不可用。
// 项目侧按定长 8 参 + tuple_size/tuple_element 适配（见 detail/ska_sort.h）。
// 期望：编译失败（sizeof...(Ts) == 1 被破坏）。
#include <cxx14/cxx14.hpp>

template<typename... Ts>
struct arity : cxx14::integral_constant<int, sizeof...(Ts)> {};
template<typename... Ts>
struct arity<cxx14::tuple<Ts...>> : cxx14::integral_constant<int, sizeof...(Ts)> {};

static_assert(arity<cxx14::tuple<int>>::value == 1, "变参匹配得到 8（含 null_type 填充）");
int main() {}
