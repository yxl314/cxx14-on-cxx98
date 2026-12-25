#include <cxx14/container/container.hpp>

struct alignas(512) OverAligned512
{
  int value;

  OverAligned512() : value(0) {}
  explicit OverAligned512(int __v) : value(__v) {}

  bool operator==(const OverAligned512& __other) const { return value == __other.value; }
  bool operator<(const OverAligned512& __other) const { return value < __other.value; }
};

int main()
{
  cxx14::vector<OverAligned512> __v;
  __v.reserve(4);
  OverAligned512 __x(1);
  __v.insert(__v.begin(), cxx14::move(__x));
  return 0;
}
