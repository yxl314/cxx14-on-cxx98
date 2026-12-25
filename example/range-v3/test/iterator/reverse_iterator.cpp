#include <range/v3/range/access.hpp>
#include <range/v3/view/iota.hpp>
#include "../simple_test.hpp"
#include "../test_iterators.hpp"

template<class It> void test() { ranges::reverse_iterator<It>{}; }

template<class It> void test2(It i) {
  ranges::reverse_iterator<It> r(i);
  CHECK(r.base() == i);
}

template<class It, class U> void test3(U u) {
  const ranges::reverse_iterator<U> r2(u);
  ranges::reverse_iterator<It> r1 = ranges::reverse_iterator<It>(r2);
  CHECK(r1.base() == u);
}

struct Base {};
struct Derived : Base {};

template<class It> void test4(It i) {
  const ranges::reverse_iterator<It> r = ranges::make_reverse_iterator(i);
  CHECK(r.base() == i);
}

template<class It> void test5(It l, It r, bool x) {
  const ranges::reverse_iterator<It> r1(l);
  const ranges::reverse_iterator<It> r2(r);
  CHECK((r1 != r2) == x);
}

template<class It> void test6(It i, It x) {
  ranges::reverse_iterator<It> r(i);
  ranges::reverse_iterator<It> rr = r++;
  CHECK(r.base() == x);
  CHECK(rr.base() == i);
}

template<class It> void test7(It i, It x) {
  ranges::reverse_iterator<It> r(i);
  ranges::reverse_iterator<It> &rr = ++r;
  CHECK(r.base() == x);
  CHECK(&rr == &r);
}

template<class It>
void test8(It i, ranges::iter_difference_t<It> n, It x) {
  const ranges::reverse_iterator<It> r(i);
  ranges::reverse_iterator<It> rr = r + n;
  CHECK(rr.base() == x);
}

template<class It>
void test9(It i, ranges::iter_difference_t<It> n, It x) {
  ranges::reverse_iterator<It> r(i);
  ranges::reverse_iterator<It> &rr = r += n;
  CHECK(r.base() == x);
  CHECK(&rr == &r);
}

template<class It> void test10(It i, It x) {
  ranges::reverse_iterator<It> r(i);
  ranges::reverse_iterator<It> rr = r--;
  CHECK(r.base() == x);
  CHECK(rr.base() == i);
}
template<class It> void test11(It i, It x) {
  ranges::reverse_iterator<It> r(i);
  ranges::reverse_iterator<It> &rr = --r;
  CHECK(r.base() == x);
  CHECK(&rr == &r);
}
template<class It>
void test12(It i, ranges::iter_difference_t<It> n, It x) {
  const ranges::reverse_iterator<It> r(i);
  ranges::reverse_iterator<It> rr = r - n;
  CHECK(rr.base() == x);
}

template<class It>
void test13(It i, ranges::iter_difference_t<It> n, It x) {
  ranges::reverse_iterator<It> r(i);
  ranges::reverse_iterator<It> &rr = r -= n;
  CHECK(r.base() == x);
  CHECK(&rr == &r);
}

class A {
  int data_ = 1;

public:
  A() = default;

  friend bool operator==(const A &x, const A &y) { return x.data_ == y.data_; }
};

template<class It> void test14(It i, ranges::iter_value_t<It> x) {
  ranges::reverse_iterator<It> r(i);
  CHECK(*r == x);
}

template<class It, class U> void test15(U u) {
  const ranges::reverse_iterator<U> r2(u);
  ranges::reverse_iterator<It> r1;
  ranges::reverse_iterator<It> &rr = r1 = r2;
  CHECK(r1.base() == u);
  CHECK(&rr == &r1);
}
template<class It> void test16(It l, It r, bool x) {
  const ranges::reverse_iterator<It> r1(l);
  const ranges::reverse_iterator<It> r2(r);
  CHECK((r1 == r2) == x);
}

template<class It1, class It2> void test17(It1 l, It2 r, std::ptrdiff_t x) {
   const ranges::reverse_iterator<It1> r1(l);
   const ranges::reverse_iterator<It2> r2(r);
   CHECK((r1 - r2) == x);
}

template<class It> void test18(It l, It r, bool x) {
  const ranges::reverse_iterator<It> r1(l);
  const ranges::reverse_iterator<It> r2(r);
  CHECK((r1 > r2) == x);
}

template<class It> void test19(It l, It r, bool x) {
  const ranges::reverse_iterator<It> r1(l);
  const ranges::reverse_iterator<It> r2(r);
  CHECK((r1 >= r2) == x);
}

template<class It>
void test20(It i, ranges::iter_difference_t<It> n,
            ranges::iter_value_t<It> x) {
  const ranges::reverse_iterator<It> r(i);
  ranges::iter_value_t<It> rr = r[n];
  CHECK(rr == x);
}

template<class It> void test21(It l, It r, bool x) {
  const ranges::reverse_iterator<It> r1(l);
  const ranges::reverse_iterator<It> r2(r);
  CHECK((r1 < r2) == x);
}

template<class It>
void
test22(It l, It r, bool x)
{
    const ranges::reverse_iterator<It> r1(l);
    const ranges::reverse_iterator<It> r2(r);
    CHECK((r1 < r2) == x);
}

template<class It>
void
test23(It l, It r, bool x)
{
    const ranges::reverse_iterator<It> r1(l);
    const ranges::reverse_iterator<It> r2(r);
    CHECK((r1 <= r2) == x);
}


class B
{
    int data_ = 1;
  public:
    B() = default;

    int get() const {return data_;}

    friend bool operator==(const B& x, const B& y)
    {return x.data_ == y.data_;}
};

template<class It>
void
test24(It i, ranges::iter_value_t<It> x)
{
    ranges::reverse_iterator<It> r(i);
    CHECK((*r).get() == x.get());
}


class C
{
    int data_ = 1;
  public:
    C(int d) : data_(d) {}
    C() = default;

    int get() const {return data_;}

    friend bool operator==(const C& x, const C& y)
    {return x.data_ == y.data_;}
    const C *operator&() const { return nullptr; }
    C       *operator&()       { return nullptr; }
};

template<class It>
void
test25(It i, ranges::iter_difference_t<It> n, It x)
{
    const ranges::reverse_iterator<It> r(i);
    ranges::reverse_iterator<It> rr = n + r;
    CHECK(rr.base() == x);
}

int main()
{
  {
    static_assert(
        ranges::detail::bidirectional_cursor<
        ranges::detail::reverse_cursor<BidirectionalIterator<const char *>>>,
        "");
    static_assert(
        ranges::detail::bidirectional_cursor<
        ranges::detail::reverse_cursor<RandomAccessIterator<const char *>>>,
        "");
    static_assert(
        ranges::detail::random_access_cursor<
        ranges::detail::reverse_cursor<RandomAccessIterator<const char *>>>,
        "");
    static_assert(
        ranges::bidirectional_iterator<
            ranges::reverse_iterator<BidirectionalIterator<const char *>>>,
        "");
    static_assert(
        ranges::random_access_iterator<
            ranges::reverse_iterator<RandomAccessIterator<const char *>>>,
        "");
  }
  {
    test<BidirectionalIterator<const char *>>();
    test<RandomAccessIterator<char *>>();
    test<char *>();
    test<const char *>();
  }
  {
    const char s[] = "123";
    test2(BidirectionalIterator<const char *>(s));
    test2(RandomAccessIterator<const char *>(s));
  }
  {
    Derived d;
    test3<BidirectionalIterator<Base *>>(
        BidirectionalIterator<Derived *>(&d));
  }

  return test_result();
}
