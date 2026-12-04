/* A 类约束（A-012）：move-only 可调用体必须提供 cxx14 移动协议构造
 * `T(const cxx14::tag<T>&)` 才能移入 thread 存储；仅私有拷贝（无 tag 构造）
 * 应被干净拒绝（std::thread 的 MoveConstructible 要求）。 */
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
  cxx14::thread t(cxx14::move(m)); // NEG-LINE
  t.join();
  return 0;
}
// g++ 5.4 等把主 error 报在私有拷贝构造声明行（第 12 行）而非 NEG-LINE：
// NEG-ALLOW-LINE: 12
// NEG-EXPECT: private|cannot be copied|deleted|no matching|no type
