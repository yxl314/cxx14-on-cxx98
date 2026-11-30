// tuple/get<T> 类型不存在：tuple<int> 中没有 double，按类型取必须编译失败。
#include <cxx14/tuple/tuple.hpp>

int main()
{
	cxx14::tuple<int> t(1);
	// NEG-EXPECT: static_assertion|tuple_element_index_out_of_bounds|no type named
	return cxx14::get<double>(t); // NEG-LINE: 类型不在 tuple 中必须失败
}
