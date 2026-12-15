/* 公开面收缩（1.0.3，extra-audit L5）：queue/stack 适配器的比较助手只在
 * detail::container::adaptor 内可见，不再以 cxx14 顶层命名空间公开。 */
// NEG-EXPECT: not a namespace-name|no namespace named|no member named|is not a member|has not been declared
#include <cxx14/container/container.hpp>

using namespace cxx14::container_adaptor_detail; // NEG-LINE
