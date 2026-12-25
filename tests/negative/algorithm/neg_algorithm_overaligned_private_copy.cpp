#include <cxx14/algorithm/algorithm.hpp>

struct alignas(64) neg_overaligned_private_copy
{
  int key;
  neg_overaligned_private_copy() : key(0) {}
  bool operator<(const neg_overaligned_private_copy& other) const
  {
    return key < other.key;
  }

 private:
  neg_overaligned_private_copy(const neg_overaligned_private_copy&) = default;
  neg_overaligned_private_copy& operator=(
      const neg_overaligned_private_copy&) = default;
};

int main()
{
  alignas(64) neg_overaligned_private_copy values[4];
  for (int i = 0; i < 4; ++i)
    values[i].key = 3 - i;
  cxx14::stable_sort(values, values + 4);
  return 0;
}
