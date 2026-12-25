#ifndef CPPSORT_TESTSUITE_CXX14_INIT_H_
#define CPPSORT_TESTSUITE_CXX14_INIT_H_

#include <initializer_list>

namespace cppsort_test
{
    template<typename Container>
    Container make(std::initializer_list<typename Container::value_type> init)
    {
        return Container(init.begin(), init.end());
    }

    template<typename Container>
    struct init: Container
    {
        using Container::Container;

        init() {}
        init(std::initializer_list<typename Container::value_type> values):
            Container(values.begin(), values.end())
        {}
    };
}

#endif
