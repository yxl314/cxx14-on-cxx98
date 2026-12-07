// -fno-rtti 定向探针：非 RTTI 工厂路径（make_shared/allocate_shared/make_unique）
// 与 v8.1 reference_wrapper 解包、unique_ptr 数组/删除器，均不得依赖 RTTI。
#include <cxx14/smart_ptr/smart_ptr.hpp>
#include <cxx14/functional/functional.hpp>
#include <cstdio>
#include <new>

static int fails = 0;
static void ck(bool ok, int line) { if (!ok) { ++fails; std::printf("FAIL %d\n", line); } }
#define CK(x) ck((x), __LINE__)

struct TakesMutableRef { explicit TakesMutableRef(int& v) : p(&v) { v += 1; } int* p; };
struct Obj { int v; explicit Obj(int x) : v(x) { } };
struct Del { void operator()(int* p) const { delete p; } };
struct EmptyDel { void operator()(int*) const { } };

int main()
{
  int x = 5;
  cxx14::shared_ptr<TakesMutableRef> p = cxx14::make_shared<TakesMutableRef>(cxx14::ref(x));
  CK(p.get() != 0 && p->p == &x && x == 6);

  cxx14::shared_ptr<Obj> q = cxx14::make_shared<Obj>(7);
  CK(q && q->v == 7 && q.use_count() == 1);

  cxx14::unique_ptr<TakesMutableRef> u(cxx14::make_unique<TakesMutableRef>(cxx14::ref(x)));
  CK(u.get() != 0 && u->p == &x && x == 7);

  cxx14::unique_ptr<int[]> arr(cxx14::make_unique<int[]>(3));
  CK(arr.get() != 0);
  arr[1] = 4; CK(arr[1] == 4);

  cxx14::shared_ptr<int> d(new int(2), Del());
  CK(d && *d == 2);

  CK(sizeof(cxx14::unique_ptr<int, EmptyDel>) == sizeof(int*));
  std::printf("SUMMARY nortti_probe failures=%d\n", fails);
  return fails ? 1 : 0;
}
