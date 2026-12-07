/* C 类：operator<<(basic_ostream&, thread::id) 不提供（头注释文档化：
 * 需要 <ostream>，C++98 交付面不引入流依赖；用 to_string 类扩展替代）。 */
#include <cxx14/concurrency/concurrency.hpp>

#include <sstream>

int main()
{
  std::ostringstream os;
  cxx14::thread::id id;
  os << id; // NEG-LINE
  return os.str().empty() ? 0 : 1;
}
// NEG-EXPECT: no match|no operator|invalid operands|cannot be used
