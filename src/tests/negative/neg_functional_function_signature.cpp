// function<R(A...)> 的签名一旦确定，赋值/构造来源必须能以该签名调用：
// 双参数函数指针不能赋给 function<int(int)>，必须编译失败。
#include <cxx14/functional/functional.hpp>

// NEG-EXPECT: no match for .operator=. |no matching function|cannot convert|too few arguments|too many arguments
int main()
{
	int (*fp)(int, int) = 0;
	cxx14::function<int(int)> f;
	f = fp; // NEG-LINE: 双参数函数指针与 function<int(int)> 签名不符
	return 0;
}
