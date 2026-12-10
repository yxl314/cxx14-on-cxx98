// unique_ptr<T[]> 的裸指针构造是 explicit：copy-initialization 必须编译失败。
// NEG-EXPECT: conversion from .*int\*|no viable conversion|cannot convert
#include <cxx14/smart_ptr/smart_ptr.hpp>
int main()
{
	cxx14::unique_ptr<int[]> p = new int[3]; // NEG-LINE: explicit 构造拒绝 copy-init
	return 0;
}
