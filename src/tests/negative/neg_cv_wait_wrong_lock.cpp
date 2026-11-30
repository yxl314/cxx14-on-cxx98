// condition_variable::wait 只接受 unique_lock<mutex>&；lock_guard 必须拒绝
// （GCC 源 wait 的参数是 unique_lock<mutex>&）。
#include <cxx14/concurrency/concurrency.hpp>

// NEG-EXPECT: no matching|no match|cannot convert|invalid
int main()
{
	cxx14::mutex m;
	cxx14::condition_variable cv;
	cxx14::lock_guard<cxx14::mutex> lk(m);
	cv.wait(lk); // NEG-LINE: wait 需要 unique_lock<mutex>&
	return 0;
}
