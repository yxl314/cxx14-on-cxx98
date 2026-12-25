#ifndef CPPSORT_TESTSUITE_SPAN_H_
#define CPPSORT_TESTSUITE_SPAN_H_

#include <iterator>

template<typename Iterator>
class span
{
    public:

        template<typename Iterable>
        explicit span(Iterable& iterable):
            _begin(std::begin(iterable)),
            _end(std::end(iterable))
        {}

        auto begin() const { return _begin; }
        auto end() const { return _end; }

    private:

        Iterator _begin, _end;
};

template<typename Iterable>
auto make_span(Iterable& iterable)
    -> span<decltype(std::begin(iterable))>
{
    return span<decltype(std::begin(iterable))>(iterable);
}

#endif
