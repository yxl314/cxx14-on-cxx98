// tag 转发构造要求目标元素可由 tag<U> 就地构造；普通类型没有 tag 移动入口，
// 二参构造也必须相应不可行（SFINAE），不得静默接受。
// NEG-EXPECT: no matching (function|constructor)|no match for|is private|private member|calling a private constructor|private copy constructor
#include <cxx14/utility/utility.hpp>

struct NonCopy
{
	NonCopy() {}

  private:
	NonCopy(const NonCopy &);
	NonCopy &operator=(const NonCopy &);
};

void case_tag_ctor()
{
	NonCopy x;
	cxx14::pair<NonCopy, int> p(x, 1); // NEG-LINE
	(void)p;
}
