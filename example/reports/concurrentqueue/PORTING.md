# ConcurrentQueue v1.0.5 → cxx14 全量移植报告（worktree `cxx14-port-v2`，分支 `example/port-v2`）

- 基线：`example/concurrentqueue`（pin `9afb99746f0f5fc94ac8aef737053ae0481ba8d1`，v1.0.5）
- 本库 include：`<worktree>/include`（版本 8.3.1）；**未修改** `include/`、`tests/`（本仓）、`tools/`、顶层 CMake
- 未 git commit / push
- 构建与测试产物：`/home/wpx/桌面/tmp/.comment-clean/port-concurrentqueue/`（工作区内，未用系统 `/tmp`）
- 口径：消费方仍按 CQ 原本标准（C++11/14）编译；队列内**本仓覆盖的同功能设施一律换成本仓**，同一设施不 std/cxx14 混用；本仓没有的设施整组保留宿主并逐项列明；移动语义走 `cxx14::move`/`move_traits` tag 模型，**不使用 `std::move`/`std::forward`**。

---

## 0. 结论摘要

| 项 | 结果 |
|---|---|
| 替换规模 | 7 文件改动 + 新增适配头 `internal/cxx14_compat.hpp`（262 行）；**≈478 处代码点**；diffstat `519 insertions / 534 deletions` |
| 构建 | **4/4 组合 BUILD OK**：{g++ 15.2, clang++ 22.1.2} × {c++11, c++14} |
| 测试 | **4/4 组合 unittests 45/45 全过**（每轮 45 用例） |
| 并发压力 | g++ c++11 `-O1` **8 轮全过**（45×8）；`-O2` 8 轮亦全过 |
| 基线对照 | 宿主 std 基线：45/45 全过（同 45 用例） |
| 宿主并发头 | 移植后三公开头传递闭包中 **`<atomic>/<thread>/<mutex>/<condition_variable>/<chrono>/<memory>/<shared_mutex>/<future>` = 0**（`g++ -M` 实测），cxx14 头 139 个 |
| 警告 | 严格档（-Wall -Wextra -Wpedantic -Wconversion）移植头 **0 条**；整个 unittests 仅 2 条，均为基线自带 `-Wself-move`（测试脚手架） |
| TSan | 功能测试全过；**3 条报告全部是测试脚手架 `std::vector<bool>` 并发位写**，队列/cxx14/适配层 **0 条** |
| 主要边界 | ① 移动：tag 模型要求元素类型 opt-in，CQ 泛型元素改用 `move_traits` + 语言层右值转换落地（C 类库缺口，R02）；② `wait_*_timed` 公开形参类型 `std::chrono::duration` → `cxx14::chrono::duration`（B 类 API 变化）；③ `cstdint/cstddef` 整组、`malloc/free`、`bad_alloc`、`numeric_limits`、`max_align_t` 保留宿主（B 类，库缺公开头） |

---

## 1. 移植架构

### 1.1 新增适配头 `internal/cxx14_compat.hpp`（262 行）

只做**语义适配**，不引第二套机制；所有原语最终落到 `<cxx14/cxx14.hpp>` 公开面：

| 适配项 | 内容 |
|---|---|
| 元素移动构造 | `portstd::move_construct` / `portstd::construct`：`tag<T>` 意图 → `cxx14::move_traits<T>::steal_from`（有 tag 构造则真窃取）；无 tag 构造但有 C++11 移动 → 语言层右值转换；否则拷贝 |
| 元素移动赋值 | `portstd::move_assign`：同型 tag-aware 类 → `cxx14::swap`；语言层可移动 → 右值赋值；标量/迭代器代理/异构 → 按能力分派（`back_insert_iterator` 走 `operator=(T&&)` 以保移动语义） |
| 入队构造意图 | `ctor_nothrow<T,U>` / `move_assign_nothrow<T>` 取代原 `MOODYCAMEL_NOEXCEPT_CTOR/ASSIGN` 宏调用（原宏依赖 `is_rvalue_reference`，本仓该 trait 恒 false，R05） |
| 栅栏 | `portstd::fence()` = `cxx14::atomic_contract::atomic_ref_fence_acq_rel()`（atomic 聚合头的稳定契约面；seq_cst RMW 全栅栏，比 acquire/release 更强） |
| swap | `portstd::swap`：类/联合 → `cxx14::swap`；标量/指针 → 三拷贝 |

### 1.2 原子：单一 seq_cst 化（机械规则）

| 原写法 | 移植后 |
|---|---|
| `x.load(std::memory_order_*)` | `x.load()` |
| `x.store(v, std::memory_order_*)` | `x.store(v)` |
| `x.fetch_add/sub/and/or/xor(v, std::memory_order_*)` | `x.fetch_*(v)` |
| `x.compare_exchange_{weak,strong}(e, d, o1, o2)` | `x.compare_exchange_{weak,strong}(e, d)` |
| `std::atomic_thread_fence(std::memory_order_acquire/release)` | `portstd::fence()` |
| `std::atomic_signal_fence(std::memory_order_acquire)` | `portstd::fence()`（纯编译屏障升级为运行时全屏障：自旋等待略慢，语义安全） |

288 处 memory_order 实参全部删除，规则单一可机械校验；移植后队列内 **0 处** `std::atomic/memory_order/fence`。

---

## 2. 按模块替换规模（本仓 18 模块 × CQ 使用面）

| 本仓模块 | CQ 使用面（基线计数） | 判定 | 替换/落地 |
|---|---|---|---|
| **atomic** | `atomic<T>` 32 处、`atomic_flag` 1、`memory_order` **288**、`thread_fence` 7、`signal_fence` 2 | **FULL（适配）** | 全量 `cxx14::atomic`；删 order 实参；9 栅栏 → `atomic_contract::atomic_ref_fence_acq_rel()` |
| **concurrency** | `mutex` 6、`lock_guard` 3；`thread::id` 6、`this_thread` 1、`hash` 1（**仅非 x86 分支**） | **FULL** | `cxx14::mutex/lock_guard`；非 x86 档 `thread_id_t` 改**数值 id**（`uintptr_t` = hash(cxx14 thread id)），使 `atomic<thread_id_t>` 可由 cxx14 承担；x86 档本就不编译该分支 |
| **chrono** | `std::chrono::` 12 处（`wait_*_timed` 公开签名） | **FULL（API 变化）** | 全量 `cxx14::chrono`；测试 4 处调用点同步改；公开 API 类型变化见 §6 |
| **type_traits** | `is_*` 29、`alignment_of` 14、`make_signed` 10、`has_trivial_destructor` 1 | **FULL（适配）** | 14 个 trait 直接换；`has_trivial_destructor`→`is_trivially_destructible`；4 处 noexcept 宏调用改 `ctor_nothrow/move_assign_nothrow`（因 R05） |
| **move** | `std::move` 23、`std::forward` 19（含 Ø 全量移动构造/赋值语义） | **FULL（改写）** | `cxx14::move`（tag 意图）+ `move_traits::steal_from` + 语言层右值落地；完美转发位置改定长 `const&` + tag 重载 |
| **smart_ptr** | `unique_ptr` 1（自定义函数指针 deleter） | **FULL** | `cxx14::unique_ptr`，deleter 契约一致 |
| **container** | `std::array` 1（`initialImplicitProducerHashEntries`） | **FULL** | `cxx14::array` |
| **utility** | `std::swap` 10 | **FULL** | `portstd::swap`（标量三拷贝 / 类走 `cxx14::swap`）；`<utility>` 已移除 |
| algorithm | 未使用（原 `std::max` 实为 `std::max_align_t`） | — | — |
| bitset | 未使用 | — | — |
| detail | 未使用（CQ 自有的 `moodycamel::details`，与本仓 detail 无关） | — | — |
| error | 未使用（`std::bad_alloc` 保留宿主 `<new>`） | — | — |
| functional | 未使用（无 function/bind/invoke） | — | — |
| iterator | 未使用（仅 8 条注释提到 `std::make_move_iterator`，无调用点） | — | — |
| memory | 未使用（`malloc/free` 属 `<cstdlib>`，非本模块；本仓无对应分配器） | — | — |
| tuple | 未使用 | — | — |
| typeindex | 未使用 | — | — |
| variadic | 未使用（CQ 的可变参数模板是语言特性，非本模块 API） | — | — |

**替换点合计 ≈478**：atomic 330（32+1+288+9）、concurrency 17、chrono 12（+测试 4）、type_traits 54、smart_ptr 1、container 1、utility 10、move/forward 42、删除宿主 include 11。

### 2.1 改动文件

| 文件 | +/− | 说明 |
|---|---|---|
| `concurrentqueue.h` | 815 行变动 | 主体：atomic/traits/mutex/thread/swap/move/array |
| `blockingconcurrentqueue.h` | 45 | chrono/unique_ptr/move/bad_alloc 保留 |
| `lightweightsemaphore.h` | 42 | atomic/make_signed/2 signal fence |
| `internal/concurrentqueue_internal_debug.h` | 6 | `std::mutex`→`cxx14::mutex` |
| `internal/cxx14_compat.hpp` | **新增 262 行** | 适配层 |
| `tests/unittests/unittests.cpp` | 129 | 消费方侧：atomic/chrono/array + 4 处 chrono 调用点 |
| `tests/common/simplethread.cpp` / `systemtime.cpp` | 12 / 4 | 测试脚手架：`std::thread`→`cxx14::thread`、fence→cxx14 契约栅栏 |

> 注：`tests/common/simplethread.h` 的 `std::move/forward`（ArgWrapper 转发）为**测试脚手架自身**的 C++11 代码，未改（不属于队列内部设施）。

---

## 3. 构建 / 测试 / 压力

工具链：`g++ 15.2.0`、`clang++ 22.1.2`。命令（串行、单核）：

```bash
cd <worktree>/example/concurrentqueue
g++ -std=<c++11|c++14> -O1 -pthread -I. -I../../include \
  tests/unittests/unittests.cpp tests/common/simplethread.cpp tests/common/systemtime.cpp \
  c_api/concurrentqueue.cpp c_api/blockingconcurrentqueue.cpp -o <bin>
./<bin> --disable-prompt --iterations <N>
```

| # | 编译器 | 标准 | 构建 | unittests |
|---|---|---|---|---|
| 1 | g++ 15.2 | c++11 | OK | **45/45 PASS** |
| 2 | g++ 15.2 | c++14 | OK | **45/45 PASS** |
| 3 | clang++ 22.1.2 | c++11 | OK | **45/45 PASS** |
| 4 | clang++ 22.1.2 | c++14 | OK | **45/45 PASS** |
| — | 基线（宿主 std，g++ c++11 `-O2`） | c++11 | OK | **45/45 PASS**（对照） |
| — | 并发压力 g++ c++11 `-O1` | c++11 | OK | **45 用例 × 8 轮全过**（最终树 6.22 s） |
| — | 并发压力 g++ c++11 `-O2` | c++11 | OK | **45 用例 × 8 轮全过** |

实测输出（原文）：

```
Running 8 iterations of all unit tests for moodycamel::ConcurrentQueue.
...
All tests passed.
```

## 4. 性能（seq_cst 化的量化代价）

同机、同测试、`-O2`、8 轮（配对运行）：

| 版本 | 8 轮总耗时 |
|---|---|
| 基线（宿主 std::atomic，relaxed/acquire/release） | 26.92 s |
| 移植（cxx14::atomic，全 seq_cst） | **26.57 s** |

差异 ±2% 内。**说明**：构建机与其它 agent 共享，计时噪声较大（同一 O1 移植二进制 8 轮另测得 6.22 s / 14.62 s 两档），故只作“本矩阵下未见可测退化”的定性结论，不宣称提速。理论上热点路径（block 索引扫描、free list、自旋等待）会因全屏障变慢；欲量化需独占机器做微基准。

## 5. 警告与 include 闭包

- 严格档（`-Wall -Wextra -Wpedantic -Wconversion -O2 -fsyntax-only`，三头 TU）：**0 warning**；
- 完整 unittests（`-Wall -Wextra -O2`）：**2 warning**，均为 `tests/unittests/unittests.cpp` 的 `-Wself-move`（基线自带的故意自移动用例，`t1 = std::move(t1)` / `a = std::move(a)`），非移植引入、非队列代码；
- include 闭包（`g++ -std=c++11 -M`，三公开头 TU）：`/usr/include/c++/*/{atomic,thread,mutex,condition_variable,chrono,memory,shared_mutex,future}` **0 命中**；`include/cxx14/…` 139 个头。

## 6. TSan

`clang++ -std=c++11 -O1 -g -fsanitize=thread`，`--iterations 1`：**功能测试 45/45 全过**，`ThreadSanitizer: reported 3 warnings`（进程 rc=66，按报告计）。

| # | 栈首 | 归因 |
|---|---|---|
| 1 | `std::_Bit_reference::operator=` ← `core_thread_local` lambda | **测试脚手架** `std::vector<bool>` 位压缩并发写（同 8 字节字） |
| 2 | 同上 ← `core_free_list` | 同上 |
| 3 | 同上 ← `core_spmc_hash` | 同上 |

3 条栈帧均未落在 `cxx14::`/`moodycamel::details::portstd`/CQ 库代码；属 v1.0.5 测试脚手架既有问题（历史轮同样 3 条）。**队列/本库/适配层数据竞争报告 0 条**。

## 7. 剩余宿主 std 清单（逐项理由）

| 宿主设施 | 用处（基线计数） | 保留理由 |
|---|---|---|
| `<cstdint>` `std::uint32_t` 30 / `std::uint64_t` 10 / `std::int64_t` 8 / `std::uintptr_t` 2 | 定宽整型 | 本仓把定宽整型放在 `cxx14::detail/platform/compiler/stdint.hpp`（头注释明示「内部 detail，不新增公开头」），公开面只有少数被 atomic/chrono 顺手 `using` 的别名（size_t/int64_t/uint64_t/uintptr_t 可用，`uint32_t/int32_t/uint8_t/…` 无公开路径）→ **B 类「需库补公开 cstdint 头」**；整组保留宿主，不混用（R04） |
| `<cstddef>` `size_t`（大量 + `std::size_t` 12）、`max_align_t` 1 | 大小/对齐 | 同上，`max_align_t` 无公开路径 → **B 类** |
| `<limits>` `std::numeric_limits` 5 | 整型极值/`is_signed` 静态断言 | 本仓无公开 limits 模块 → B 类，保留 |
| `<cstdlib>` `std::malloc` 2 / `std::free` 1 | 块分配 | 本仓不提供 malloc/free → 保留（B 类） |
| `<new>` `std::bad_alloc` 2 | 分配失败抛错 | 本仓无 bad_alloc → B 类，保留 |
| `<cassert>` / `<climits>` / `<cerrno>` / `<ctime>` / `<semaphore.h>` | assert / CHAR_BIT / EINTR / clock_gettime / 平台信号量 | C 标准库/平台头，非本仓模块面 |
| 平台分支头 `<windows.h>` `<mach/mach.h>` `<zos-semaphore.h>` | 非 x86/非 POSIX 档 | 平台适配，未在本次矩阵内编译 |
| `MOODYCAMEL_NOEXCEPT_CTOR/ASSIGN` 宏定义内 `::cxx14::is_rvalue_reference` | 仅 MSVC < 1800/1900 死分支 | GCC/Clang 走 `#else noexcept(expr)` 分支；所有**调用点**已改为 `ctor_nothrow/move_assign_nothrow`，与 R05 无关 |

> 明确**未**保留：`<atomic>`、`<thread>`、`<mutex>`、`<chrono>`、`<memory>`、`<type_traits>`、`<algorithm>`、`<array>`、`<utility>`（均由 cxx14 对应模块替代）。

## 8. 库缺陷 / 缺口（最小复现见 `repros/`）

| 编号 | 类别 | 结论 | 移植侧处理 |
|---|---|---|---|
| R01 | **C** | `cxx14::is_move_constructible<T>` 与 `is_copy_constructible<T>` 同值（C++98「移动即拷贝」约定），C++11 move-only 类型判 **false** | 改用 `cxx14::is_constructible<T, T&&>` |
| R02 | **C** | tag 移动模型要求 `T(const cxx14::tag<T>&)`，泛型容器元素类型无法满足 | `move_traits::steal_from`（tag 优先）+ 语言层右值转换兜底；否则测试 `moved` 断言失败 |
| R03 | **A** | atomic 单一 seq_cst：无 memory_order/弱序族/fence | 删 288 order 实参；栅栏走 `atomic_contract::atomic_ref_fence_acq_rel()` |
| R04 | **B** | 定宽整型在 `cxx14::detail`（非公开）；`uint32_t/int32_t/max_align_t` 无公开路径 | `cstdint/cstddef` 整组保留宿主 |
| R05 | **C** | `cxx14::is_rvalue_reference<T>` 恒 false（C++98 语言边界） | 4 处 noexcept 宏调用改按元素能力分派 |
| R06 | **B** | `cxx14::move` 不接受临时量/字面量（无完美转发） | 转发位置改定长 `const&` + tag 重载 |

复现命令（串行）：`g++ -std=c++11 -I<worktree>/include -fsyntax-only repros/rNN_*.cpp`，错误原文见 `repros/README.md`。

## 9. 公开 API / 行为边界（须告知消费方）

1. **`wait_dequeue_timed` / `wait_dequeue_bulk_timed` 形参类型变化**：`std::chrono::duration<...>` → `cxx14::chrono::duration<...>`；消费方需用 `cxx14::chrono` 或经 duration 转换（unittests 4 处已改）。
2. **移动语义契约**：入队/出队的“移动”按元素能力分派——元素若实现 cxx14 tag 移动构造则真窃取；否则按 C++11 语言层移动；再否则拷贝。`std::make_move_iterator` 批量入队建议改为 cxx14 tag 意图（注释已保留原说明，未强行改注释）。
3. **原子语义收紧**：全部操作 seq_cst（正确性一致，性能影响见 §4）。
4. **非 x86 档**：线程标识改为数值 id（hash），`atomic<std::thread::id>` 不再出现；该档本机未编译验证（x86 档不触发）。

## 10. 阻塞项

- **无硬阻塞**（4 组合构建/测试全过、8 轮压力全过）。
- 待库方处理（只报告不修）：R01/R02/R05（C 类，影响泛型容器/移动语义表达）、R04/R06（B 类，公开面补齐后可把 `cstdint/cstddef`、完美转发彻底收进本仓）。
- 未验证：非 x86 平台分支（ARM/Apple/MVS/`MOODYCAMEL_NO_THREAD_LOCAL`）、MSVC 分支、fuzztests/CDSChecker/relacy（未构建）。

## 11. 交付物位置与 git 状态

- 报告与复现：`<worktree>/example/reports/concurrentqueue/PORTING.md` + `repros/`（`reports/` 在 `.gitignore` 中，**不入 git 索引**，作为磁盘交付物）；
- 代码改动：7 个已跟踪文件 modified + 1 个新增 `example/concurrentqueue/internal/cxx14_compat.hpp`（untracked，需 `git add` 才入库）；
- 未 commit / push；`include/`、`tests/`（本仓）、`tools/`、顶层 CMake 均未触碰（`git status` 已核对）。

## 12. 复现命令清单

```bash
# 构建矩阵（4 组合，串行）
for std in c++11 c++14; do
  g++    -std=$std -O1 -pthread -I. -I../../include tests/unittests/unittests.cpp \
         tests/common/simplethread.cpp tests/common/systemtime.cpp \
         c_api/concurrentqueue.cpp c_api/blockingconcurrentqueue.cpp -o /…/unittests-gcc-$std
  clang++ -std=$std -O1 -pthread -I. -I../../include tests/unittests/unittests.cpp \
         tests/common/simplethread.cpp tests/common/systemtime.cpp \
         c_api/concurrentqueue.cpp c_api/blockingconcurrentqueue.cpp -o /…/unittests-clang-$std
done
./…/unittests-gcc-c++11 --disable-prompt --iterations 1   # 45/45
./…/unittests-gcc-c++14 --disable-prompt --iterations 1   # 45/45
./…/unittests-clang-c++11 --disable-prompt --iterations 1 # 45/45
./…/unittests-clang-c++14 --disable-prompt --iterations 1 # 45/45
./…/unittests-gcc-c++11 --disable-prompt --iterations 8   # 压力 45×8 全过

# 闭包
echo '#include "concurrentqueue.h"
#include "blockingconcurrentqueue.h"
#include "lightweightsemaphore.h"' > closure.cpp
g++ -std=c++11 -I. -I../../include -M closure.cpp | grep -E '/c\+\+/(atomic|thread|mutex|condition_variable|chrono|memory|shared_mutex|future)$'  # 0 命中

# TSan
clang++ -std=c++11 -O1 -g -fsanitize=thread -pthread -I. -I../../include \
  tests/unittests/unittests.cpp tests/common/simplethread.cpp tests/common/systemtime.cpp \
  c_api/concurrentqueue.cpp c_api/blockingconcurrentqueue.cpp -o /…/unittests-tsan
TSAN_OPTIONS=halt_on_error=0 ./…/unittests-tsan --disable-prompt --iterations 1  # 45/45；3 warnings（脚手架）
```
