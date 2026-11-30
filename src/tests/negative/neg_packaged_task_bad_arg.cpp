// packaged_task<int(int)>::operator() 只接受 int；传 const char* 必须失败。
// NEG-EXPECT: no match|不匹配|无法将|conversion|转换
#include <cxx14/concurrency/concurrency.hpp>

int main()
{
	cxx14::packaged_task<int(int)> pt;
	pt("bad"); // NEG-LINE: 实参类型不匹配
	return 0;
}
