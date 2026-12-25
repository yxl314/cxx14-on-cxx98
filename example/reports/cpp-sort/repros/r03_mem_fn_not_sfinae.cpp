#include <cxx14/cxx14.hpp>
#include <functional>

struct X { bool f(const X&) const; };
using MFP = decltype(&X::f);

template<typename T> using call0_t = decltype(cxx14::declval<T>()());
template<typename...> using void_t = void;
template<typename T, typename = void> struct has_call0 : cxx14::false_type {};
template<typename T> struct has_call0<T, void_t<call0_t<T>>> : cxx14::true_type {};

static_assert(has_call0<decltype(cxx14::mem_fn(cxx14::declval<MFP>()))>::value,
              "cxx14::mem_fn 结果被误判为可 0 参调用");
static_assert(!has_call0<decltype(std::mem_fn(std::declval<MFP>()))>::value,
              "std::mem_fn 结果是正确的 SFINAE 失败");
int main() {}
