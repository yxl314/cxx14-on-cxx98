#include <cxx14/algorithm/algorithm.hpp>

struct alignas(64) neg_overaligned_tls_deleted_copy
{
  int key;
  neg_overaligned_tls_deleted_copy() : key(0) {}
  neg_overaligned_tls_deleted_copy(const neg_overaligned_tls_deleted_copy&) = delete;
  neg_overaligned_tls_deleted_copy& operator=(
      const neg_overaligned_tls_deleted_copy&) = delete;
  bool operator<(const neg_overaligned_tls_deleted_copy& other) const
  {
    return key < other.key;
  }
};

thread_local neg_overaligned_tls_deleted_copy g_neg_tls_values[4];

int main()
{
  for (int i = 0; i < 4; ++i)
    g_neg_tls_values[i].key = 3 - i;
  cxx14::stable_sort(g_neg_tls_values, g_neg_tls_values + 4);
  return 0;
}
