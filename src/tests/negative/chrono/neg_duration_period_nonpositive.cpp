// C++14 [time.duration] 20.11.5/1：Period 必须是正的 ratio（num > 0）。
#include <cxx14/chrono/chrono.hpp>

// NEG-EXPECT: incomplete type|invalid use of incomplete|implicit instantiation of undefined template
int main()
{
	cxx14::chrono::duration<int, cxx14::ratio<-1, 2> > d; // NEG-LINE
	(void)d;
	return 0;
}
