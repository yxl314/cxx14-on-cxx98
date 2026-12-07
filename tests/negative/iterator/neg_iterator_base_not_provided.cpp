/* D 类（[iterator] 24.4 / C++17 废弃、C++20 移除）：`cxx14::iterator` 基类
 * 显式不提供（P6 红线：C++17 废弃 API 不实现不转发）。本用例证明该入口不存在。 */
#include <cxx14/iterator/iterator.hpp>
// NEG-EXPECT: expected template-name|no template named|is not a member of|no member named|has not been declared

struct MyIter : cxx14::iterator<cxx14::input_iterator_tag, int> // NEG-LINE: iterator 基类未提供
{
};

int main()
{
	return 0;
}
