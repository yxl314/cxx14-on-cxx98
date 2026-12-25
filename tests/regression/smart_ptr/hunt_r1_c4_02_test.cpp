#include <gtest/gtest.h>

#include <cxx14/smart_ptr/smart_ptr.hpp>


namespace
{

template <cxx14::_Lock_policy _Lp>
void check_internal_shared_null_ordered()
{
  cxx14::__shared_ptr<int, _Lp> nonnull(new int(10));
  cxx14::__shared_ptr<int, _Lp> empty;

  EXPECT_FALSE(empty < 0);
  EXPECT_FALSE(0 < empty);
  EXPECT_TRUE(empty <= 0);
  EXPECT_TRUE(0 <= empty);
  EXPECT_FALSE(empty > 0);
  EXPECT_FALSE(0 > empty);
  EXPECT_TRUE(empty >= 0);
  EXPECT_TRUE(0 >= empty);
  EXPECT_TRUE(empty == 0);
  EXPECT_FALSE(empty != 0);

  EXPECT_TRUE((nonnull < 0) != (0 < nonnull));
  EXPECT_FALSE(nonnull == 0);
  EXPECT_TRUE(nonnull != 0);

  EXPECT_EQ(!(0 < nonnull), nonnull <= 0);
  EXPECT_EQ(!(nonnull < 0), 0 <= nonnull);
  EXPECT_EQ(0 < nonnull, nonnull > 0);
  EXPECT_EQ(nonnull < 0, 0 > nonnull);
  EXPECT_EQ(!(nonnull < 0), nonnull >= 0);
  EXPECT_EQ(!(0 < nonnull), 0 >= nonnull);

}

}

TEST(SmartPtrRegression, HuntR1C402InternalSharedNullptrOrderedComparison)
{
  check_internal_shared_null_ordered<cxx14::_S_single>();
  check_internal_shared_null_ordered<cxx14::_S_mutex>();
  check_internal_shared_null_ordered<cxx14::_S_atomic>();
}
