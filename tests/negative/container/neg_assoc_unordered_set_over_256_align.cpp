#include <cxx14/container/container.hpp>

#include <cstddef>

struct alignas(512) OverAligned512
{
  int value;

  OverAligned512() : value(0) {}
  explicit OverAligned512(int __v) : value(__v) {}

  bool operator==(const OverAligned512& __other) const { return value == __other.value; }
  bool operator<(const OverAligned512& __other) const { return value < __other.value; }
};

struct OverAligned512Hash
{
  std::size_t operator()(const OverAligned512& __x) const
  { return static_cast<std::size_t>(__x.value); }
};

int main()
{
  cxx14::unordered_set<OverAligned512, OverAligned512Hash> __us;
  __us.insert(OverAligned512(1));
  return 0;
}
