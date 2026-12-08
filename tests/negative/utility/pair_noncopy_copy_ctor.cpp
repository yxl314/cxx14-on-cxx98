// 元素不可拷贝构造时，pair 的拷贝构造必须不参与重载（std C++14 的 _PCC 语义；
// C++98 用条件形参退化为 pair& 表达）。
// NEG-EXPECT: no matching (function|constructor)|no match for|is private|private member|calling a private constructor|private copy constructor
#include <cxx14/utility/utility.hpp>

struct NonCopy
{
	NonCopy() {}

  private:
	NonCopy(const NonCopy &);
	NonCopy &operator=(const NonCopy &);
};

void case_copy()
{
	const cxx14::pair<NonCopy, int> src;
	cxx14::pair<NonCopy, int> dst(src); // NEG-LINE
	(void)dst;
}
