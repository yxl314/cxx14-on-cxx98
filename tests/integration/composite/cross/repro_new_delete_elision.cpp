// ===========================================================================
// 最小复现（不依赖本库）：GCC 15.2 在 -O1/-Os 下会把一对可替换
// operator new/delete 优化消除（-O0/-O2/-O3、clang++、GCC 4.4.7 不消除），
// 使「替换全局 new/delete 计数」的测试在 -O1/-Os 误报失败。
//
//   g++ -std=c++98 -O0 repro_new_delete_elision.cpp && ./a.out   # delta=1
//   g++ -std=c++98 -O1 repro_new_delete_elision.cpp && ./a.out   # delta=0（被消除）
//
// 影响：本库 move_optim_test/move_exception_test 用替换 new/delete 计数，
// 在 g++15 -O1/-Os 下 move_optim_test 出现 1 个误报（与库语义无关）。
//
// 门禁口径：本文件是「复现/证据」，只做**编译成功**门禁（CTest
// cxx14_cross_compile_repro_new_delete_elision）；delta 取值依赖优化器行为
// （-O0=1、g++15 -O1=0），不做运行断言。
// ===========================================================================
#include <cstdio>
#include <cstdlib>
#include <new>

static long g_allocs = 0;

void *operator new(std::size_t n) throw(std::bad_alloc)
{
	++g_allocs;
	return std::malloc(n);
}

void operator delete(void *p) throw()
{
	std::free(p);
}

struct Widget
{
	explicit Widget(int v) : value(v) { }
	~Widget() { }
	int value;
};

static Widget *copy_to_heap(Widget &w)
{
	return new Widget(w);
}

int main()
{
	Widget w(10);
	long before = g_allocs;
	Widget *p = copy_to_heap(w);
	long delta = g_allocs - before;
	int value_ok = (p != 0 && p->value == 10);
	delete p;
	std::printf("new_delete_elision: delta=%ld value_ok=%d (期望 delta=1；0 表示分配被优化器消除)\n",
	            delta, value_ok);
	return 0;
}
