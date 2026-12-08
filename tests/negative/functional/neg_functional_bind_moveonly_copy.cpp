// 负向测试（A-R4-COMPOSITE-001 语义面：move-only 可调用体的 binder 不可拷贝，
// 与 std::bind(std::move(f), ...) 一致——std 的 _Bind 也是 move-only）。
#include <cxx14/functional/functional.hpp>

namespace
{

struct move_only_functor
{
  typedef int result_type;
  int *p;

  explicit move_only_functor(int __v) : p(new int(__v)) {}
  ~move_only_functor() { delete p; }

  move_only_functor(const cxx14::tag<move_only_functor> &__o) : p(__o.get().p)
  {
    __o.get().p = 0;
  }
  int operator()(int __x) const { return *p + __x; }

private:
  move_only_functor(const move_only_functor &);
  move_only_functor &operator=(const move_only_functor &);
};

typedef cxx14::_Bind<move_only_functor(cxx14::_Placeholder<1>)> binder_type;

} // namespace

int main()
{
  move_only_functor __f(1);
  binder_type __b(cxx14::bind(cxx14::move(__f), cxx14::placeholders::_1));
  // NEG-EXPECT: (is private|private within this context|private copy constructor|no matching function|no match for|deleted|implicitly deleted)
  // NEG-LINE: move-only binder 的拷贝构造必须编译失败（std::bind(std::move(f)) 的 binder 不可拷贝）
  // NEG-ALLOW-LINE: 23
  binder_type __b2(__b);
  (void)__b2;
  return 0;
}
