#include <vector>
#include <range/v3/view/any_view.hpp>
#include <range/v3/algorithm/for_each.hpp>

struct Foo {
    Foo() = default;
    Foo(Foo const&) = default;
    virtual ~Foo() = default;
    virtual void foo() = 0;
};

struct Bar : public Foo {
    virtual void foo() override {}
};

int main()
{
    std::vector<Bar> bars { Bar() };
    ranges::any_view<Foo &> foos = bars;
    ranges::for_each(foos, [] (Foo & foo) {
        foo.foo();
    });
}
