#include <gtest/gtest.h>

#include <cxx14/tuple/tuple.hpp>
#include <cxx14/type_traits/type_traits.hpp>
#include <cxx14/utility/utility.hpp>

#include "unit/tuple/support_tuple_types.hpp"

namespace
{

struct copy_counted
{
  int value;
  copy_counted() : value(0) { }
  copy_counted(const copy_counted &other) : value(other.value)
  {
    ++copies();
  }
  copy_counted &operator=(const copy_counted &other)
  {
    value = other.value;
    return *this;
  }
  static int &copies()
  {
    static int count = 0;
    return count;
  }
};

typedef cxx14::tuple<int> t1;
typedef cxx14::tuple<int, long, double> t3;
typedef cxx14::tuple<int, int, int, int, int, int, int, int> t8;

}

TEST(TupleConst, ConstObjectTraitMatrix)
{
  EXPECT_TRUE((cxx14::is_copy_constructible<const t1>::value));
  EXPECT_TRUE((cxx14::is_default_constructible<const t1>::value));
  EXPECT_FALSE((cxx14::is_assignable<const t1 &, const t1 &>::value));
  EXPECT_FALSE((cxx14::is_assignable<const t1 &, t1>::value));
  EXPECT_TRUE((cxx14::is_assignable<t1 &, const t1 &>::value));
  EXPECT_TRUE((cxx14::is_assignable<t1 &, t1>::value));

  EXPECT_TRUE((cxx14::is_assignable<cxx14::tuple<int &> &,
                                    const cxx14::tuple<int &> &>::value));

  EXPECT_TRUE((cxx14::is_copy_constructible<cxx14::tuple<const int> >::value));
  EXPECT_TRUE((cxx14::is_copy_constructible<
     cxx14::tuple<const int &> >::value));

  EXPECT_TRUE((cxx14::is_copy_constructible<const cxx14::pair<int, int> >::value));
  EXPECT_FALSE((cxx14::is_assignable<const cxx14::pair<int, int> &,
                                     const cxx14::pair<int, int> &>::value));
}
