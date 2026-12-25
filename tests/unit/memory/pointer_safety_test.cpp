#include <gtest/gtest.h>

#include <cxx14/memory/memory.hpp>

#include <cstddef>

TEST(PointerSafety, EnumConstantsAndComparison)
{
  EXPECT_EQ(0, static_cast<int>(cxx14::pointer_safety::relaxed));
  EXPECT_EQ(1, static_cast<int>(cxx14::pointer_safety::preferred));
  EXPECT_EQ(2, static_cast<int>(cxx14::pointer_safety::strict));

  EXPECT_TRUE(cxx14::pointer_safety::relaxed < cxx14::pointer_safety::preferred);
  EXPECT_TRUE(cxx14::pointer_safety::preferred < cxx14::pointer_safety::strict);
  EXPECT_TRUE(cxx14::pointer_safety::relaxed < cxx14::pointer_safety::strict);
  EXPECT_FALSE(cxx14::pointer_safety::strict < cxx14::pointer_safety::relaxed);
  EXPECT_TRUE(cxx14::pointer_safety::preferred ==
              cxx14::pointer_safety::preferred);

  cxx14::pointer_safety defaulted;
  EXPECT_TRUE(defaulted == cxx14::pointer_safety::relaxed);
  EXPECT_TRUE(cxx14::pointer_safety() == cxx14::pointer_safety::relaxed);
  EXPECT_FALSE(defaulted == cxx14::pointer_safety::preferred);

  cxx14::pointer_safety preferred = cxx14::pointer_safety::preferred;
  EXPECT_TRUE(preferred == cxx14::pointer_safety::preferred);
}

TEST(PointerSafety, GetPointerSafetyIsRelaxed)
{
  EXPECT_TRUE(cxx14::pointer_safety::relaxed == cxx14::get_pointer_safety());
  EXPECT_FALSE(cxx14::pointer_safety::preferred == cxx14::get_pointer_safety());
  EXPECT_FALSE(cxx14::pointer_safety::strict == cxx14::get_pointer_safety());

  EXPECT_TRUE(cxx14::get_pointer_safety() == cxx14::get_pointer_safety());
  EXPECT_TRUE(cxx14::get_pointer_safety() == cxx14::pointer_safety());
}

TEST(PointerSafety, UndeclareReachableReturnsOriginalPointer)
{
  int value = 7;
  cxx14::declare_reachable(&value);
  int *returned = cxx14::undeclare_reachable(&value);
  EXPECT_EQ(&value, returned);
  EXPECT_EQ(7, *returned);

  cxx14::declare_reachable(&value);
  cxx14::declare_reachable(&value);
  EXPECT_EQ(&value, cxx14::undeclare_reachable(&value));
  EXPECT_EQ(&value, cxx14::undeclare_reachable(&value));
}

TEST(PointerSafety, DeclareReachableIsNoOp)
{
  int value = 3;
  cxx14::pointer_safety before = cxx14::get_pointer_safety();
  cxx14::declare_reachable(&value);
  cxx14::declare_reachable(&value);

  EXPECT_TRUE(before == cxx14::get_pointer_safety());
  EXPECT_EQ(3, value);
  value = 4;
  EXPECT_EQ(4, value);
}

TEST(PointerSafety, NoPointersHooksAreNoOps)
{
  char buffer[8];
  for (int i = 0; i < 8; ++i)
    buffer[i] = static_cast<char>(i + 1);

  cxx14::pointer_safety before = cxx14::get_pointer_safety();
  cxx14::declare_no_pointers(buffer, sizeof(buffer));
  cxx14::declare_no_pointers(buffer + 2, 3);
  cxx14::undeclare_no_pointers(buffer, sizeof(buffer));
  cxx14::undeclare_no_pointers(buffer + 2, 3);
  cxx14::declare_no_pointers(buffer, 0);
  cxx14::undeclare_no_pointers(buffer, 0);

  EXPECT_TRUE(before == cxx14::get_pointer_safety());
  EXPECT_EQ(1, static_cast<int>(buffer[0]));
  EXPECT_EQ(8, static_cast<int>(buffer[7]));
  buffer[0] = 42;
  EXPECT_EQ(42, static_cast<int>(buffer[0]));
}
