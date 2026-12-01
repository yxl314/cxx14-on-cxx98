// ===========================================================================
// neg_type_traits_add_lvalue_reference_t.cpp —— C 类「_t 别名模板」不提供的负向固化
//
// 规格来源：docs/cxx14模拟-01-类型萃取.md §3——C++14 的 23 个 `_t` 别名模板依赖
// alias template（C++98 无此语言特性），本库**不提供**（等价写法
// `typename X<T>::type` 存在，但不是同一接口，不能提供同名接口）。本用例证明
// `cxx14::add_lvalue_reference_t` 这个名字不存在，防止将来误加（C 类）。
// ===========================================================================
// NEG-EXPECT: not a member|no member|no template named|does not name|expected initializer

#include <cxx14/type_traits/type_traits.hpp>

typedef cxx14::add_lvalue_reference_t<int> negative_alias_use; // NEG-LINE: _t 别名模板不提供
