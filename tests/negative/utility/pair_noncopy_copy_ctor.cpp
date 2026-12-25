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
	cxx14::pair<NonCopy, int> dst(src);
	(void)dst;
}
