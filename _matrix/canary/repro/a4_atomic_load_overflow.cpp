// ===========================================================================
// A4 最小复现：GCC 14/15 -O2/-O3 下 cxx14 atomic load 包装的
//              -Wstringop-overflow 误报（canary 回归锚点）
//
// 现象：
//   /.../include/cxx14/atomic/atomic.hpp:600:24: warning:
//   '__atomic_load_8' writing 8 bytes into a region of size 0 overflows the
//   destination [-Wstringop-overflow=]
//
// 复现条件（_matrix/canary/README.md §A4 有完整证据）：
//   * 编译器：g++ 14.3.0 与 15.2.0（g++ 11.5.0、clang 22 不复现）
//   * 优化：  -O2 / -O3（-O0 / -O1 不复现）
//   * 标准：  -std=c++11 或 -std=c++14
//   * 输入：  本库 include + 移植后的 ConcurrentQueue 头（example/port 补丁）
//   * 调用点：ConcurrentQueue 显式 producer 的 enqueue_bulk（BLOCK_SIZE=4 的
//             custom traits 即可触发；单条 enqueue 不触发）
//
// 性质：GCC 中端误报。同一调用形态在宿主 libstdc++ 的 std::atomic load
//       （bits/atomic_base.h:501）上同样告警；改写 wrapper 形态（__atomic_load /
//       volatile 指针 / 临时变量）只会把告警迁移到新行，不消失。
//
// 处置：atomic.hpp 对该 load 包装做「一行范围」的局部 pragma 抑制
//       （GCC 版本守卫 __GNUC__ >= 12；不改热路径/语义）。修复后本 TU 应 0 warning。
//
// 手工运行（需要先 apply-port.sh 出移植树；canary 的 a4 步骤自动执行）：
//   g++ -std=c++11 -O2 -Wall -Wextra -I<cxx14-include> -I<ported-cq>
//       a4_atomic_load_overflow.cpp -pthread -o a4 && echo OK
// ===========================================================================

#include "concurrentqueue.h"

#include <vector>

struct Traits : public moodycamel::ConcurrentQueueDefaultTraits {
    static const size_t BLOCK_SIZE = 4;
};

int main() {
    moodycamel::ConcurrentQueue<int, Traits> q;
    moodycamel::ProducerToken tok(q);
    std::vector<int> v(3, 1);
    q.enqueue_bulk(tok, v.begin(), 3);
    return 0;
}
