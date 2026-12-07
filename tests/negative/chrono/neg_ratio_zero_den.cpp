// C++14 [ratio] 20.4/1：ratio<Num, Den> 要求 Den != 0（标准要求 ill-formed）。
#include <cxx14/chrono/chrono.hpp>

// NEG-EXPECT: incomplete type|invalid use of incomplete|implicit instantiation of undefined template
int main()
{
	cxx14::ratio<1, 0> r; // NEG-LINE
	(void)r;
	return 0;
}
