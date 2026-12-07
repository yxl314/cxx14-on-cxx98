#include <cstdio>
#include <exception>
#include <utility>
int main()
{
	std::exception_ptr a, b;
	try { throw 1; } catch (...) { a = std::current_exception(); b = std::current_exception(); }
	std::printf("same-catch equal=%d a=%p b=%p\n", (int)(a == b), (void*)0, (void*)0);
	std::exception_ptr c;
	try { std::rethrow_exception(a); } catch (...) { c = std::current_exception(); }
	std::printf("recatch equal=%d\n", (int)(a == c));
	std::exception_ptr d = std::make_exception_ptr(2);
	std::exception_ptr e = std::move(d);
	std::printf("move target=%d source=%d\n", (int)(bool)e, (int)(bool)d);
	std::printf("two make equal=%d\n", (int)(std::make_exception_ptr(3) == std::make_exception_ptr(3)));
	return 0;
}
