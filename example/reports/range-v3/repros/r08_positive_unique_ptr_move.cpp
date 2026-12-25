#include <cxx14/cxx14.hpp>
#include <cstdio>
int main() {
  cxx14::unique_ptr<int> p(new int(7));
  cxx14::unique_ptr<int> q(cxx14::move(p));
  int ok = (q.get() != 0) && (*q == 7) && (p.get() == 0);
  std::printf("unique_ptr move: q=%d *q=%d p=%p %s\n", (int)(q.get() != 0), *q, (void *)p.get(),
              ok ? "OK" : "FAIL");
  return ok ? 0 : 1;
}
