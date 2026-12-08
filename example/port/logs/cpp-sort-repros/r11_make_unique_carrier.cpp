// GAP-11: cxx14::make_unique 存在但返回工厂载体 rvalue<unique_ptr<T>>，
// 不是 C++14 的 unique_ptr<T>；消费方 `auto p = std::make_unique<T>(...)`
// 的形态不能等价替换（需按载体协议 get()/move 消费）。
#include <cxx14/cxx14.hpp>
#include <type_traits>
int main() {
    auto carrier = cxx14::make_unique<int>(1);
    typedef typename cxx14::remove_reference<decltype(carrier)>::type carrier_t;
    static_assert(!cxx14::is_same<carrier_t, cxx14::unique_ptr<int>>::value,
                  "make_unique returns rvalue carrier, not unique_ptr<T>");
    static_assert(cxx14::is_same<carrier_t,
                  cxx14::rvalue<cxx14::unique_ptr<int>>>::value, "carrier type");
}
