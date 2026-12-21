// B 边界（utility-intseq-carrier）：make_integer_sequence 越界 N 必须硬错。
#include <cxx14/utility/utility.hpp>
typedef cxx14::make_integer_sequence<signed char, 200>::type seq;
int main()
{
    (void)sizeof(seq);
    return 0;
}
