// condition_variable_any 契约：不可拷贝（GCC: = delete）。
#include <cxx14/concurrency/concurrency.hpp>

// NEG-EXPECT: private|deleted|cannot be used
int main()
{
	cxx14::condition_variable_any cv;
	cxx14::condition_variable_any cv2(cv); // NEG-LINE: 拷贝构造
	(void)cv2;
	return 0;
}
