#include <gtest/gtest.h>

#include <cxx14/cxx14.hpp>

TEST(ContainerAllocatorCopyAssign, PublicAllocatorSameTypeCopyAssignment)
{
  cxx14::allocator<int> source;
  cxx14::allocator<int> target;
  target = source;
  EXPECT_TRUE(target == source);
  EXPECT_FALSE(target != source);

  cxx14::allocator<int>::pointer p = target.allocate(4);
  ASSERT_TRUE(p != 0);
  for (int i = 0; i < 4; ++i)
    p[i] = i;
  EXPECT_EQ(3, p[3]);
  target.deallocate(p, 4);

  cxx14::allocator<int>& target_alias = target;
  target = target_alias;
  EXPECT_TRUE(target == source);
}

TEST(ContainerAllocatorCopyAssign, AllocatorCopyAssignFeedsTagMovePath)
{
  typedef cxx14::vector<int, cxx14::allocator<int> > IntVector;
  IntVector source;
  source.push_back(1);
  source.push_back(2);

  IntVector target;
  target = cxx14::move(source);
  EXPECT_EQ(static_cast<std::size_t>(2), target.size());
  EXPECT_EQ(2, target[1]);
  EXPECT_TRUE(source.empty());
  EXPECT_TRUE(target.get_allocator() == cxx14::allocator<int>());
}
