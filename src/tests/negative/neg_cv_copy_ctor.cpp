// condition_variable 契约：不可拷贝（GCC: = delete）；C++98 私有声明必须拒绝。
#include <cxx14/concurrency/concurrency.hpp>

// NEG-EXPECT: private|deleted|cannot be used
int main()
{
	cxx14::condition_variable cv;
	cxx14::condition_variable cv2(cv); // NEG-LINE: 拷贝构造
	(void)cv2;
	return 0;
}
