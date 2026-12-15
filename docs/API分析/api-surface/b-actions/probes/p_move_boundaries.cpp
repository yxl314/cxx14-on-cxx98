// move B 边界独立复核（C++98 档）：返回载体形态、数组/const/volatile/函数/
// move_if_noexcept 申报制、exchange 两入口、forward 单跳。C++98 无 decltype，
// 用载体绑定（可转换性）取代 is_same 类型判定。
#include <cxx14/move/move.hpp>
#include <cstdio>

struct Res {
  int v;
  Res() : v(7) {}
  Res(const Res& o) : v(o.v) {}
  Res(const cxx14::tag<Res>& o) : v(o.get().v) {}
  Res& operator=(const Res& o) { v = o.v; return *this; }
  Res& operator=(const cxx14::tag<Res>& o) { v = o.get().v; return *this; }
};
struct CopyOnly {
  int v;
  CopyOnly() : v(1) {}
  CopyOnly(const CopyOnly& o) : v(o.v) {}
  CopyOnly& operator=(const CopyOnly& o) { v = o.v; return *this; }
};
struct MoveOnly {
  int v;
  MoveOnly() : v(2) {}
  MoveOnly(const cxx14::tag<MoveOnly>& o) : v(o.get().v) {}
  MoveOnly& operator=(const cxx14::tag<MoveOnly>& o) { v = o.get().v; return *this; }
  private: MoveOnly(const MoveOnly&); MoveOnly& operator=(const MoveOnly&);
};
static int fn_lvalue() { return 5; }

#define C(x) std::printf("%-62s = %d\n", #x, (int)(x))

int main()
{
  // #11: 非平凡资源左值 -> tag<T>（打标记不窃取）
  Res r;
  cxx14::tag<Res> t = cxx14::move(r);
  C((r.v == 7));                       // 仅打标记，源未被搬
  C((t.get().v == 7));
  // #14: 数组 no-op 引用（四 cv 形态）
  int arr[3] = {1,2,3};
  int (&ra)[3] = cxx14::move(arr);
  C((&ra[0] == &arr[0]));
  // #15/#16: const/volatile 左值降级
  const Res cr;
  volatile Res vr;
  const Res& cr_ref = cxx14::move(cr);
  volatile Res& vr_ref = cxx14::move(vr);
  C((cr_ref.v == 7));
  C((vr_ref.v == 7));
  // #17: 函数左值 -> 函数引用（no-op）
  C((fn_lvalue() == 5));
  // #18: move_if_noexcept 申报制（默认按 tag 可用性）
  cxx14::tag<Res> t2 = cxx14::move_if_noexcept(r);
  const Res& cr2 = cxx14::move_if_noexcept(cr);
  C((t2.get().v == 7));
  C((cr2.v == 7));
  // #22/#23: exchange copy/tag 两入口；tag 入口无 tag 赋值时拷贝回退且源保持原值
  Res e1;
  C((cxx14::exchange(e1, Res()).v == 7));
  Res e2;
  Res nv;
  nv.v = 9;
  C((cxx14::exchange(e2, cxx14::move(nv)).get().v == 7));
  C((e2.v == 9));
  CopyOnly co1;
  CopyOnly co2;
  co2.v = 4;
  C((cxx14::exchange(co1, co2).v == 1));   // 纯拷贝类型走 #22 拷贝入口
  C((co2.v == 4));                          // #23 回退边界：源保持原值
  MoveOnly mo;
  cxx14::rvalue<MoveOnly> got = cxx14::exchange(mo, cxx14::move(mo)); // 自交换只搬旧值
  C((got.get().v == 2));
  // #19: forward 单跳
  Res f1;
  const Res& fr = cxx14::forward<Res>(f1);
  cxx14::tag<Res> ft = cxx14::forward<Res>(cxx14::move(f1));
  C((fr.v == 7));
  C((ft.get().v == 7));
  return 0;
}
