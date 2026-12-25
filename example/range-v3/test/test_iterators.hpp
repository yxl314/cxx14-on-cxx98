#ifndef RANGES_TEST_ITERATORS_HPP
#define RANGES_TEST_ITERATORS_HPP

#include <iterator>
#include <range/v3/range/dangling.hpp>

template<class It, bool Sized = false>
class Sentinel;

template<class It>
class OutputIterator;

template<class It, bool Sized = false>
class InputIterator;

template<class It, bool Sized = false>
class ForwardIterator;

template<class It, bool Sized = false>
class BidirectionalIterator;

template<class It>
class RandomAccessIterator;


template<class Iter, bool Sized>
constexpr  Iter base(Sentinel<Iter, Sized> i) { return i.base(); }

template<class Iter>
constexpr  Iter base(OutputIterator<Iter> i) { return i.base(); }

template<class Iter, bool Sized>
constexpr  Iter base(InputIterator<Iter, Sized> i) { return i.base(); }

template<class Iter, bool Sized>
constexpr  Iter base(ForwardIterator<Iter, Sized> i) { return i.base(); }

template<class Iter, bool Sized>
constexpr  Iter base(BidirectionalIterator<Iter, Sized> i) { return i.base(); }

template<class Iter>
constexpr  Iter base(RandomAccessIterator<Iter> i) { return i.base(); }

template<class Iter>
constexpr  Iter base(Iter i) { return i; }


template<class It, bool Sized>
class Sentinel
{
    It it_;
public:
    constexpr  Sentinel() : it_() {}
    constexpr  explicit Sentinel(It it) : it_(it) {}
    constexpr  It base() const { return it_; }
    constexpr  friend bool operator==(const Sentinel& x, const Sentinel& y)
    {
        RANGES_ENSURE(x.it_ == y.it_);
        return true;
    }
    constexpr  friend bool operator!=(const Sentinel& x, const Sentinel& y)
    {
        RANGES_ENSURE(x.it_ == y.it_);
        return false;
    }
    template<typename I>
    constexpr  friend bool operator==(const I& x, const Sentinel& y)
    {
        using ::base;
        return base(x) == y.it_;
    }
    template<typename I>
    constexpr  friend bool operator!=(const I& x, const Sentinel& y)
    {
        return !(x == y);
    }
    template<typename I>
    constexpr  friend bool operator==(const Sentinel& x, const I& y)
    {
        using ::base;
        return x.it_ == base(y);
    }
    template<typename I>
    constexpr  friend bool operator!=(const Sentinel& x, const I& y)
    {
        return !(x == y);
    }
};

template<template<typename> class I, typename It>
constexpr
auto CPP_auto_fun(operator-)(Sentinel<It, true> last, I<It> first)
(
    return base(last) - base(first)
)
template<template<typename> class I, typename It>
constexpr
auto CPP_auto_fun(operator-)(I<It> first, Sentinel<It, true> last)
(
    return base(first) - base(last)
)

template<class It>
class OutputIterator
{
    It it_;

    template<class U> friend class OutputIterator;
public:
    typedef          std::output_iterator_tag                  iterator_category;
    typedef void                                               value_type;
    typedef typename std::iterator_traits<It>::difference_type difference_type;
    typedef It                                                 pointer;
    typedef typename std::iterator_traits<It>::reference       reference;

    constexpr  It base() const {return it_;}

    constexpr  OutputIterator () {}
    constexpr  explicit OutputIterator(It it) : it_(it) {}
    template<class U, class = typename std::enable_if<std::is_convertible<U, It>{}>::type>
    constexpr
    OutputIterator(const OutputIterator<U>& u) :it_(u.it_) {}

    constexpr  reference operator*() const {return *it_;}

    constexpr  OutputIterator& operator++() {++it_; return *this;}
    constexpr  OutputIterator operator++(int)
    {OutputIterator tmp(*this); ++(*this); return tmp;}
};

template<class It, bool Sized>
class InputIterator
{
    It it_;

    template<class, bool> friend class InputIterator;
public:
    typedef          std::input_iterator_tag                   iterator_category;
    typedef typename std::iterator_traits<It>::value_type      value_type;
    typedef typename std::iterator_traits<It>::difference_type difference_type;
    typedef It                                                 pointer;
    typedef typename std::iterator_traits<It>::reference       reference;

    constexpr  It base() const {return it_;}

    constexpr  InputIterator() : it_() {}
    constexpr  explicit InputIterator(It it) : it_(it) {}
    template<class U, bool USized>
    constexpr  CPP_ctor(InputIterator)(const InputIterator<U, USized>& u)(
        requires (std::is_convertible<U, It>::value)) :it_(u.it_) {}

    constexpr  reference operator*() const {return *it_;}
    constexpr  pointer operator->() const {return it_;}

    constexpr  InputIterator& operator++() {++it_; return *this;}
    constexpr  InputIterator operator++(int)
        {InputIterator tmp(*this); ++(*this); return tmp;}

    constexpr
    friend bool operator==(const InputIterator& x, const InputIterator& y)
        {return x.it_ == y.it_;}
    constexpr
    friend bool operator!=(const InputIterator& x, const InputIterator& y)
        {return !(x == y);}

    template<bool B = Sized, meta::if_c<B, int> = 42>
    constexpr
    friend difference_type operator-(const InputIterator& x, const InputIterator& y)
        {return x.it_ - y.it_;}
};

template<class T, bool TSized, class U, bool USized>
constexpr
bool
operator==(const InputIterator<T, TSized>& x, const InputIterator<U, USized>& y)
{
    return x.base() == y.base();
}

template<class T, bool TSized, class U, bool USized>
constexpr
bool
operator!=(const InputIterator<T, TSized>& x, const InputIterator<U, USized>& y)
{
    return !(x == y);
}

template<class It, bool Sized>
class ForwardIterator
{
    It it_;

    template<class, bool> friend class ForwardIterator;
public:
    typedef          std::forward_iterator_tag                 iterator_category;
    typedef typename std::iterator_traits<It>::value_type      value_type;
    typedef typename std::iterator_traits<It>::difference_type difference_type;
    typedef It                                                 pointer;
    typedef typename std::iterator_traits<It>::reference       reference;

    constexpr  It base() const {return it_;}

    constexpr  ForwardIterator() : it_() {}
    constexpr  explicit ForwardIterator(It it) : it_(it) {}
    template<class U, bool USized>
    constexpr  CPP_ctor(ForwardIterator)(const ForwardIterator<U, USized>& u)(
        requires (std::is_convertible<U, It>::value)) :it_(u.it_) {}

    constexpr  reference operator*() const {return *it_;}
    constexpr  pointer operator->() const {return it_;}

    constexpr  ForwardIterator& operator++() {++it_; return *this;}
    constexpr  ForwardIterator operator++(int)
    {ForwardIterator tmp(*this); ++(*this); return tmp;}

    constexpr
    friend bool operator==(const ForwardIterator& x, const ForwardIterator& y)
    {return x.it_ == y.it_;}
    constexpr
    friend bool operator!=(const ForwardIterator& x, const ForwardIterator& y)
    {return !(x == y);}
};

template<class T, bool TSized, class U, bool USized>
constexpr
bool
operator==(const ForwardIterator<T, TSized>& x, const ForwardIterator<U, USized>& y)
{
    return x.base() == y.base();
}

template<class T, bool TSized, class U, bool USized>
constexpr
bool
operator!=(const ForwardIterator<T, TSized>& x, const ForwardIterator<U, USized>& y)
{
    return !(x == y);
}

template<class It, bool Sized>
class BidirectionalIterator
{
    It it_;

    template<class, bool> friend class BidirectionalIterator;
public:
    typedef          std::bidirectional_iterator_tag           iterator_category;
    typedef typename std::iterator_traits<It>::value_type      value_type;
    typedef typename std::iterator_traits<It>::difference_type difference_type;
    typedef It                                                 pointer;
    typedef typename std::iterator_traits<It>::reference       reference;

    constexpr  It base() const {return it_;}

    constexpr  BidirectionalIterator() : it_() {}
    constexpr  explicit BidirectionalIterator(It it) : it_(it) {}
    template<class U, bool USized>
    constexpr  CPP_ctor(BidirectionalIterator)(const BidirectionalIterator<U, USized>& u)(
        requires (std::is_convertible<U, It>::value)) :it_(u.it_) {}

    constexpr  reference operator*() const {return *it_;}
    constexpr  pointer operator->() const {return it_;}

    constexpr  BidirectionalIterator& operator++() {++it_; return *this;}
    constexpr  BidirectionalIterator operator++(int)
    {BidirectionalIterator tmp(*this); ++(*this); return tmp;}

    constexpr  BidirectionalIterator& operator--() {--it_; return *this;}
    constexpr  BidirectionalIterator operator--(int)
    {BidirectionalIterator tmp(*this); --(*this); return tmp;}
};

template<class T, bool TSized, class U, bool USized>
constexpr
bool
operator==(const BidirectionalIterator<T, TSized>& x, const BidirectionalIterator<U, USized>& y)
{
    return x.base() == y.base();
}

template<class T, bool TSized, class U, bool USized>
constexpr
bool
operator!=(const BidirectionalIterator<T, TSized>& x, const BidirectionalIterator<U, USized>& y)
{
    return !(x == y);
}

template<class It>
class RandomAccessIterator
{
    It it_;

    template<class U> friend class RandomAccessIterator;
public:
    typedef          std::random_access_iterator_tag           iterator_category;
    typedef typename std::iterator_traits<It>::value_type      value_type;
    typedef typename std::iterator_traits<It>::difference_type difference_type;
    typedef It                                                 pointer;
    typedef typename std::iterator_traits<It>::reference       reference;

    constexpr  It base() const {return it_;}

    constexpr  RandomAccessIterator() : it_() {}
    constexpr  explicit RandomAccessIterator(It it) : it_(it) {}
    template<class U>
    constexpr  CPP_ctor(RandomAccessIterator)(const RandomAccessIterator<U>& u)(
        requires (std::is_convertible<U, It>::value)) :it_(u.it_) {}

    constexpr  reference operator*() const {return *it_;}
    constexpr  pointer operator->() const {return it_;}

    constexpr  RandomAccessIterator& operator++() {++it_; return *this;}
    constexpr  RandomAccessIterator operator++(int)
    {RandomAccessIterator tmp(*this); ++(*this); return tmp;}

    constexpr  RandomAccessIterator& operator--() {--it_; return *this;}
    constexpr  RandomAccessIterator operator--(int)
    {RandomAccessIterator tmp(*this); --(*this); return tmp;}

    constexpr
    RandomAccessIterator& operator+=(difference_type n) {it_ += n; return *this;}
    constexpr
    RandomAccessIterator operator+(difference_type n) const
    {RandomAccessIterator tmp(*this); tmp += n; return tmp;}
    constexpr
    friend RandomAccessIterator operator+(difference_type n, RandomAccessIterator x)
    {x += n; return x;}
    constexpr
    RandomAccessIterator& operator-=(difference_type n) {return *this += -n;}
    constexpr
    RandomAccessIterator operator-(difference_type n) const
    {RandomAccessIterator tmp(*this); tmp -= n; return tmp;}

    constexpr
    reference operator[](difference_type n) const {return it_[n];}
};

template<class T, class U>
constexpr
bool
operator==(const RandomAccessIterator<T>& x, const RandomAccessIterator<U>& y)
{
    return x.base() == y.base();
}

template<class T, class U>
constexpr
bool
operator!=(const RandomAccessIterator<T>& x, const RandomAccessIterator<U>& y)
{
    return !(x == y);
}

template<class T, class U>
constexpr
bool
operator<(const RandomAccessIterator<T>& x, const RandomAccessIterator<U>& y)
{
    return x.base() < y.base();
}

template<class T, class U>
constexpr
bool
operator<=(const RandomAccessIterator<T>& x, const RandomAccessIterator<U>& y)
{
    return !(y < x);
}

template<class T, class U>
constexpr
bool
operator>(const RandomAccessIterator<T>& x, const RandomAccessIterator<U>& y)
{
    return y < x;
}

template<class T, class U>
constexpr
bool
operator>=(const RandomAccessIterator<T>& x, const RandomAccessIterator<U>& y)
{
    return !(x < y);
}

template<class T, class U>
constexpr
auto CPP_auto_fun(operator-)(const RandomAccessIterator<T>& x, const RandomAccessIterator<U>& y)
(
    return x.base() - y.base()
)

template<typename It, bool Sized = false>
struct sentinel_type
{
    using type = It;
};

template<typename T, bool Sized>
struct sentinel_type<T*, Sized>
{
    using type = Sentinel<T*, Sized>;
};

template<template<typename> class I, typename It, bool Sized>
struct sentinel_type<I<It>, Sized>
{
    using type = Sentinel<It, Sized>;
};

template<class I, class S>
struct TestRange
{
    I first;
    S second;
    constexpr I begin() const { return first; }
    constexpr S end() const { return second; }
};

template<class I, class S>
TestRange<I, S> MakeTestRange(I i, S s)
{
    return {i, s};
}

template<typename T>
constexpr bool is_dangling(T)
{
    return false;
}
constexpr bool is_dangling(::ranges::dangling)
{
    return true;
}

#endif
