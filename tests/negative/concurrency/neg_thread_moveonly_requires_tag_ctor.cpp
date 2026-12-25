#include <cxx14/concurrency/concurrency.hpp>
#include <cxx14/move/move.hpp>

struct MoveOnlyNoTagCtor
{
  int v;
  explicit MoveOnlyNoTagCtor(int x) : v(x) {}
private:
  MoveOnlyNoTagCtor(const MoveOnlyNoTagCtor &);
  MoveOnlyNoTagCtor &operator=(const MoveOnlyNoTagCtor &);
public:
  typedef int result_type;
  int operator()() { return v; }
};

int main()
{
  MoveOnlyNoTagCtor m(7);
  cxx14::thread t(cxx14::move(m));
  t.join();
  return 0;
}
