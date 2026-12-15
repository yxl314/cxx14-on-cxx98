/* 公开面收缩（1.0.3，extra-audit L4）：线程启动例程是 thread 的内部实现，
 * 收进 detail::concurrency，不在 cxx14 顶层可见。 */
// NEG-EXPECT: no member named|is not a member|has not been declared|does not name a type
#include <cxx14/concurrency/concurrency.hpp>

void case_execute_routine_not_at_cxx14_scope()
{
	void *(*__routine)(void *) = &cxx14::execute_native_thread_routine; // NEG-LINE
	(void)__routine;
}
