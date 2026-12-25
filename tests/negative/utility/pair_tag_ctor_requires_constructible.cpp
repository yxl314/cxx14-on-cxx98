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
	cxx14::pair<NonCopy, int> p(x, 1);
	(void)p;
}
