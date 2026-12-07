#include <cxx14/memory/memory.hpp>
#include <cxx14/smart_ptr/shared_ptr.hpp>
#include <cstdio>
#include <cstring>

struct CharBuf { CharBuf(const char* s) { std::strncpy(b, s, 7); b[7]=0; } char b[8]; };
struct FnPtr { explicit FnPtr(int (*f)(int)) : fn(f) {} int (*fn)(int); };
static int twice(int x) { return 2*x; }

int main()
{
  int fails = 0;
  char arr[8];
  std::strcpy(arr, "abc");
  cxx14::shared_ptr<CharBuf> a = cxx14::make_shared<CharBuf>(arr);
  if (std::strcmp(a->b, "abc") != 0) { printf("FAIL arr\n"); ++fails; }
  cxx14::shared_ptr<FnPtr> f = cxx14::make_shared<FnPtr>(&twice);
  if (f->fn(3) != 6) { printf("FAIL fnptr\n"); ++fails; }
  // 函数名左值（decay 场景）走 const& 旧路径（新重载被 is_function 排除）
  cxx14::shared_ptr<FnPtr> f2 = cxx14::make_shared<FnPtr>(twice);
  if (f2->fn(4) != 8) { printf("FAIL fn name\n"); ++fails; }
  printf("misc fails=%d\n", fails);
  return fails != 0;
}
