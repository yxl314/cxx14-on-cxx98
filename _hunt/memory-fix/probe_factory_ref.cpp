#include <cxx14/memory/memory.hpp>
#include <cxx14/smart_ptr/shared_ptr.hpp>
#include <cxx14/functional/functional.hpp>
#include <cstdio>
#include <string>

struct TakesRef { explicit TakesRef(int& v) : r(v) {} int& r; };
struct TakesVolRef { explicit TakesVolRef(volatile int& v) : r(v) {} volatile int& r; };
struct Plain { Plain(int a) : x(a) {} int x; };

int main()
{
  int fails = 0;
  int x = 7;
  {
    cxx14::shared_ptr<TakesRef> sp = cxx14::make_shared<TakesRef>(x);
    if (&sp->r != &x) { printf("FAIL make_shared int&\n"); ++fails; }
  }
  {
    volatile int vx = 9;
    cxx14::shared_ptr<TakesVolRef> sp = cxx14::make_shared<TakesVolRef>(vx);
    if (&sp->r != &vx) { printf("FAIL make_shared volatile int&\n"); ++fails; }
  }
  {
    cxx14::allocator<TakesRef> a;
    cxx14::shared_ptr<TakesRef> sp = cxx14::allocate_shared<TakesRef>(a, x);
    if (&sp->r != &x) { printf("FAIL allocate_shared int&\n"); ++fails; }
  }
  {
    // ref()/cref() 既有路径回归
    cxx14::shared_ptr<TakesRef> sp = cxx14::make_shared<TakesRef>(cxx14::ref(x));
    if (&sp->r != &x) { printf("FAIL ref() path\n"); ++fails; }
  }
  {
    // 常规类型/右值/const 左值回归
    std::string s("hello");
    cxx14::shared_ptr<std::string> a = cxx14::make_shared<std::string>(s);
    cxx14::shared_ptr<std::string> b = cxx14::make_shared<std::string>("literal");
    cxx14::shared_ptr<std::string> c = cxx14::make_shared<std::string>(std::string("tmp"));
    const std::string cs("cstr");
    cxx14::shared_ptr<std::string> d = cxx14::make_shared<std::string>(cs);
    if (*a != "hello" || *b != "literal" || *c != "tmp" || *d != "cstr") { printf("FAIL string paths\n"); ++fails; }
    cxx14::shared_ptr<int> pi = cxx14::make_shared<int>(42);
    if (*pi != 42) { printf("FAIL int value\n"); ++fails; }
  }
  printf("factory fails=%d\n", fails);
  return fails != 0;
}
