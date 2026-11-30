// tuple/get 越界：tuple<int,int> 只有 0/1 两个元素，get<2> 必须编译失败。
// tuple_element 的 CXX14_STATIC_ASSERT_DEPENDENT 在越界时触发 static_assertion
// 不完整类型；不同编译器诊断文本不同，这里匹配共同的可识别片段。
#include <cxx14/tuple/tuple.hpp>

int main()
{
	cxx14::tuple<int, int> t(1, 2);
	// NEG-EXPECT: static_assertion|tuple_element_index_out_of_bounds|no type named
	return cxx14::get<2>(t); // NEG-LINE: 越界索引必须失败
}
