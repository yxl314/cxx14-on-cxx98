// 正向探针（§6「本仓智能指针移动是 tag 形态」证据）：cxx14::unique_ptr +
// cxx14::move 自洽（源置空、目标持有、值不变），rc=0。
// 复验（fbe61649，g++ 15.2 / clang++ 22.1）：PASS(OK)。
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
