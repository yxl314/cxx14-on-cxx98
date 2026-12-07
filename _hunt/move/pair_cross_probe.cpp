// pair 交叉验证（FIND-UTILITY-001/002）：move 侧三档 swap / exchange 混合路径
// 必须能被 utility 的 pair 复用（pair 无 tag 赋值，仅有 tag 构造 + 拷贝赋值）。
#include <cxx14/move/move.hpp>
#include <cxx14/utility/utility.hpp>
#include <cstdio>

struct ET {
  int v; explicit ET(int x):v(x){} ET(const ET&o):v(o.v){} ET& operator=(const ET&o){v=o.v;return *this;}
  explicit ET(const cxx14::tag<ET>&o):v(o.get().v){o.get().v=-1;}
};
struct MO { int v; explicit MO(int x):v(x){} MO(const cxx14::tag<MO>&o):v(o.get().v){o.get().v=-1;} MO& operator=(const cxx14::tag<MO>&o){v=o.get().v;o.get().v=-1;return *this;} private: MO(const MO&); MO& operator=(const MO&); };

int main(){
  int ok = 1;
  { // pair::swap 走元素分派（显式 tag 构造 + 拷贝赋值）
    cxx14::pair<ET,int> a(ET(1), 10), b(ET(2), 20);
    a.swap(b);
    ok &= (a.first.v==2 && a.second==20 && b.first.v==1 && b.second==10);
  }
  { // 自由 swap(pair&,pair&)
    cxx14::pair<ET,int> a(ET(1), 10), b(ET(2), 20);
    cxx14::swap(a,b);
    ok &= (a.first.v==2 && b.first.v==1);
  }
  { // pair 数组 swap
    cxx14::pair<ET,int> a[2] = {cxx14::pair<ET,int>(ET(1),1), cxx14::pair<ET,int>(ET(2),2)};
    cxx14::pair<ET,int> b[2] = {cxx14::pair<ET,int>(ET(3),3), cxx14::pair<ET,int>(ET(4),4)};
    cxx14::swap(a,b);
    ok &= (a[0].first.v==3 && a[1].first.v==4 && b[0].first.v==1);
  }
  /* exchange(pair, move(pair)) 说明：tag 入口要求 T 提供 tag 构造/赋值；
     utility pair 当前仅有 3 参 tag 构造（无 tag<pair> 构造、无 tag 赋值），
     故 tag 入口不可用（负向 neg_exchange_purecopy_tag_entry 同口径）。
     pair 的 exchange 支持由 utility 修复任务（task-45）补 tag 赋值后启用；
     move 侧分派已就绪：has_tag_assign<pair> 为 true 时直接走 tag 赋值。 */
  { // move-only 元素 pair：元素 tag 构造 + tag 赋值 → 交换可用
    MO m1(1), m2(2);
    cxx14::pair<MO,int> a(cxx14::move(m1), 10), b(cxx14::move(m2), 20);
    a.swap(b);
    ok &= (a.first.v==2 && b.first.v==1);
  }
  std::printf("pair_cross_ok=%d\n", ok);
  return ok ? 0 : 1;
}
