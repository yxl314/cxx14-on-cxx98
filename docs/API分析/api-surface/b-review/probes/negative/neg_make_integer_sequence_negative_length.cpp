// B 边界（utility-intseq-carrier）：make_integer_sequence 负长度必须硬错。
#include <cxx14/utility/utility.hpp>
typedef cxx14::make_integer_sequence<int, -1>::type seq;
int main()
{
    (void)sizeof(seq);
    return 0;
}
