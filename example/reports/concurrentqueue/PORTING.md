# ConcurrentQueue v1.0.5 → cxx14 全量移植报告（1.1.0 预发布快照）

> **快照元数据（当前有效口径）**
> - **适用版本**：`cxx14_on_cxx98` **1.1.0 预发布**
> - **库代码基线**：**`5c2cfafe`**（当前 HEAD `2430298d` 为清理提交；`include/`、`example/` 代码树与 `5c2cfafe` 一致）
> - **快照日期**：**2026-12-17**
> - **测试证据基线**：**port-v5 `9b062289`（2026-12-11）** 全量复验 + **本快照在 `5c2cfafe` 上的本机重跑**（4 组合构建、45/45×4、压力、宿主 std 基线、TSan、`-m32`、严格档、include 闭包、自足性、6 个最小复现；见 §3–§6/§8/§10）。**性能未重测**，按 port-v5 证据标注。
> - 注意：`include/cxx14/version.hpp` 常量仍为 **1.0.8**（1.1.0 发布前未 bump），属预发布快照已知事实；代码基线以 `5c2cfafe` 为准，不要用版本常量判定基线。
> - **上游基线**：`example/concurrentqueue`（moodycamel::ConcurrentQueue v1.0.5，pin `9afb99746f0f5fc94ac8aef737053ae0481ba8d1`）
> - **移植位置**：`example/concurrentqueue/**`（就地修改）；本报告：`example/reports/concurrentqueue/PORTING.md`
> - **口径（不变）**：消费方仍按 CQ 原标准（C++11/14）编译；队列内本库覆盖的同功能设施一律换 `cxx14::`，同一设施不 std/cxx14 混用；本库没有的设施整组保留宿主并逐项列明（§9）；移动语义走 `cxx14::move`/`move_traits` tag 模型，**不使用 `std::move`/`std::forward`**。
> - **纪律**：本快照只改 `example/reports/**` Markdown；未改本库 `include/`、`example/concurrentqueue/**` 源码、顶层 CMake、共享顶层文档。构建/日志全部在桌面 tmp：`/home/wpx/桌面/tmp/cxx14-110-reports-run/`（未用系统 `/tmp`，不写系统目录）。

- 历史证据（供追溯，不再是当前口径）：初版 `eaa82dc`；一轮 `fbe61649`、二轮 `7fd6b228`、三轮 port-v5 `9b062289`（B13 迁移）+ 本轮 1.1.0 快照重跑。三轮复验原始记录保留在 `logs/revalidate-2026-12-11*.md`。
- 移植代码在 B13 迁移后**零改动**：`git diff eaa82dc4 5c2cfafe -- example/concurrentqueue` 仅包含 B13/M5 迁移（7 文件、+175/−128 行，见 §12）。

---

## 0. 结论摘要

| 项 | port-v5（`9b062289`，2026-12-11） | **本快照（`5c2cfafe`，2026-12-17 重跑）** |
|---|---|---|
| 构建（g++/clang++ × C++11/14） | 4/4 BUILD OK | **4/4 BUILD OK**（0 warning） |
| unittests | 45/45 × 4 | **45/45 × 4 全过**（`All tests passed.`） |
| 并发压力 | `-O1` 8 轮、`-O2` 8 轮、clang++ c++14 `-O2` 3 轮全过 | **同（重跑）**：`-O1` 8 轮 5.02 s、`-O2` 8 轮 4.87 s、clang++ c++14 `-O2` 3 轮 2.10 s，全 `All tests passed.` |
| 宿主 std 基线对照 | 45/45（pristine 上游树） | **45/45（重跑）**：pristine `third_party/example/concurrentqueue`，g++ c++11 `-O2`，`All tests passed.` |
| 严格档三公开头 | 0 warning | **0 warning**（{g++,clang++}×{c++11,c++14} 四组合） |
| unittests `-Wall -Wextra` | 2 条 `-Wself-move` | **同 2 条**（基线自带故意自移动用例，非移植引入） |
| TSan（clang++ c++11） | 45/45 功能过；`reported 3 warnings` | **同（重跑）**：45/45 功能过、`reported 3 warnings`；访问点 `unittests.cpp:4852/4919/4976`，全为测试脚手架 `std::vector<bool>` 位写 |
| include 闭包 | 宿主并发头 0；cxx14 头 **145** | **宿主并发头 0；cxx14 头 147**（`9b062289` 后库头 +2；见 §7） |
| `-m32` 32 位冒烟 | 45/45 | **45/45（重跑）**；`ELF 32-bit LSB pie executable, Intel i386`；构建 0 warning |
| 自足性（M5） | 三公开头单独 include 全 rc=0 | **同（重跑）** 三公开头单独 include rc=0（g++ c++11） |
| 问题清单 R01–R06 | 3 已修复 / 3 仍存在 | **同（重跑复现）**：R01/R04/R05 rc=0；R02/R03/R06 rc=1 |
| 性能 | 移植比基线 +9.6%（8 对 `-O2`） | **未重测**（沿用 port-v5 证据，§6） |
| B13 公开面与迁移 | 已完成（119 站点；7 文件 +175/−128） | **不变**（移植代码未改；§12） |

> **一句话**：1.1.0 预发布库代码（`5c2cfafe`）下，CQ 移植**本机重跑全绿**：4/4 组合、45/45×4、压力、TSan（3 条脚手架）、`-m32`、严格档 0 告警、自足性、6 复现状态与 port-v5 逐项一致；库修复让 R01/R04/R05 保持「已修复」，仅 R02/R03/R06 作为设计边界保留；`max_align_t` 2 处为 B 类例外（对齐阈值语义不可 1:1）。

---

## 1. 当前快照事实与证据口径

| 项 | 值 |
|---|---|
| 库代码基线 | **`5c2cfafe`**（HEAD `2430298d` 清理提交，代码树一致；1.1.0 预发布，`version.hpp` 常量仍 1.0.8 未 bump） |
| 上游基线 | CQ v1.0.5，pin `9afb99746f0f5fc94ac8aef737053ae0481ba8d1` |
| 工具链 | `g++ (Ubuntu 15.2.0-16ubuntu1) 15.2.0`、`Ubuntu clang version 22.1.2 (1ubuntu1)`、CMake 4.2.3 |
| 构建/日志目录（仓库外） | `/home/wpx/桌面/tmp/cxx14-110-reports-run/`（`bin/`、`logs/`；`TMPDIR` 同目录） |
| 本快照重跑范围 | 4 组合构建+unittests、压力 3 组、宿主 std 基线、严格档四组合、unittests 告警、TSan、`-m32`、include 闭包、6 复现、三公开头自足性 |
| port-v5 证据范围（未重测项） | 性能 8 对 `-O2`（§6）、B13 迁移过程数据（§12）、`9b062289` 历史构建耗时 |
| 历史证据 | `logs/revalidate-2026-12-11.md`（一轮 `fbe61649`）、`...-main7fd6b228.md`（二轮）、`...-main9b062289-b13-migration.md`（三轮 port-v5） |

**判定规则**：标「重跑」的数字来自本快照 `5c2cfafe` 本机实测；未标的重跑项（性能）保留 port-v5（`9b062289`）证据，不冒充 1.1.0 当前重跑。

---

## 2. 移植架构（代码零改动，沿用生效）

### 2.1 新增适配头 `internal/cxx14_compat.hpp`（262 行）

只做**语义适配**，不引第二套机制；所有原语最终落到 `<cxx14/cxx14.hpp>` 公开面：

| 适配项 | 内容 |
|---|---|
| 元素移动构造 | `portstd::move_construct` / `portstd::construct`：`tag<T>` 意图 → `cxx14::move_traits<T>::steal_from`（有 tag 构造则真窃取）；无 tag 构造但有 C++11 移动 → 语言层右值转换；否则拷贝 |
| 元素移动赋值 | `portstd::move_assign`：同型 tag-aware 类 → `cxx14::swap`；语言层可移动 → 右值赋值；标量/迭代器代理/异构 → 按能力分派（`back_insert_iterator` 走 `operator=(T&&)` 以保移动语义） |
| 入队构造意图 | `ctor_nothrow<T,U>` / `move_assign_nothrow<T>` 取代原 `MOODYCAMEL_NOEXCEPT_CTOR/ASSIGN` 宏调用（原宏依赖 `is_rvalue_reference`） |
| 栅栏 | `portstd::fence()` = `cxx14::atomic_contract::atomic_ref_fence_acq_rel()`（atomic 聚合头的稳定契约面；seq_cst RMW 全栅栏，比 acquire/release 更强） |
| swap | `portstd::swap`：类/联合 → `cxx14::swap`；标量/指针 → 三拷贝 |

### 2.2 原子：单一 seq_cst 化（机械规则，不变）

| 原写法 | 移植后 |
|---|---|
| `x.load(std::memory_order_*)` | `x.load()` |
| `x.store(v, std::memory_order_*)` | `x.store(v)` |
| `x.fetch_add/sub/and/or/xor(v, std::memory_order_*)` | `x.fetch_*(v)` |
| `x.compare_exchange_{weak,strong}(e, d, o1, o2)` | `x.compare_exchange_{weak,strong}(e, d)` |
| `std::atomic_thread_fence(std::memory_order_acquire/release)` | `portstd::fence()` |
| `std::atomic_signal_fence(std::memory_order_acquire)` | `portstd::fence()`（纯编译屏障升级为运行时全屏障：自旋等待略慢，语义安全） |

原基线计数（对 pristine 树 grep，与历史报告一致）：`atomic<T>` 32、`atomic_flag` 1、`memory_order` 实参 **288**、`thread_fence` 7、`signal_fence` 2；移植后队列代码内 **0 处** `std::atomic`/`memory_order`/`fence`（剩余同名字符串均在注释或 `portstd::` 前缀中）。

### 2.3 替换规模与改动文件

| 文件 | +/− | 说明 |
|---|---|---|
| `concurrentqueue.h` | +404/−411 | 主体：atomic/traits/mutex/thread/swap/move/array |
| `blockingconcurrentqueue.h` | +20/−25 | chrono/unique_ptr/move/bad_alloc 保留 |
| `lightweightsemaphore.h` | +20/−22 | atomic/make_signed/2 signal fence |
| `internal/concurrentqueue_internal_debug.h` | +3/−3 | `std::mutex`→`cxx14::mutex`、`std::swap`→`portstd::swap` |
| `internal/cxx14_compat.hpp` | **+262/−0（新增）** | 适配层 |
| `tests/unittests/unittests.cpp` | +65/−64 | 消费方侧：atomic/chrono/array + 4 处 chrono 调用点 |
| `tests/common/simplethread.cpp` / `systemtime.cpp` | +5/−7、+2/−2 | 测试脚手架：`std::thread`→`cxx14::thread`、fence→cxx14 契约栅栏 |

合计（不含新增头）：**519 insertions / 534 deletions**；替换点合计 ≈478（历史估算，代码未变故不重算）。B13 迁移另见 §12。

> 注：`tests/common/simplethread.h` 的 `ArgWrapper` 转发为测试脚手架自身 C++11 代码，未改（不属于队列内部设施）。

---

## 3. 构建 / 测试 / 压力（本快照 `5c2cfafe` 本机重跑）

工具链：`g++ 15.2.0`、`clang++ 22.1.2`。命令（严格串行；构建目录仅桌面 tmp）：

```bash
REPO=/home/wpx/桌面/tmp/main-project/cxx14-on-cxx98
RUN=/home/wpx/桌面/tmp/cxx14-110-reports-run        # 构建/日志目录（仓库外）
cd "$REPO/example/concurrentqueue"
SRC="tests/unittests/unittests.cpp tests/common/simplethread.cpp tests/common/systemtime.cpp \
     c_api/concurrentqueue.cpp c_api/blockingconcurrentqueue.cpp"
for cxx in g++ clang++; do for std in c++11 c++14; do
  tag=$(echo "$cxx-$std" | tr -d '+')
  $cxx -std=$std -O1 -pthread -I. -I"$REPO/include" $SRC -o "$RUN/bin/unittests-$tag"
  "$RUN/bin/unittests-$tag" --disable-prompt --iterations 1   # 45/45
done; done
```

### 3.1 构建矩阵（4/4，重跑）

| # | 编译器 | 标准 | 构建 | unittests |
|---|---|---|---|---|
| 1 | g++ 15.2.0 | c++11 | **OK（0 warning）** | **45/45 PASS** |
| 2 | g++ 15.2.0 | c++14 | **OK（0 warning）** | **45/45 PASS** |
| 3 | clang++ 22.1.2 | c++11 | **OK（0 warning）** | **45/45 PASS** |
| 4 | clang++ 22.1.2 | c++14 | **OK（0 warning）** | **45/45 PASS** |

实测输出原文（4 组合一致）：

```
Running 1 iteration of all unit tests for moodycamel::ConcurrentQueue.
...
All tests passed.
```

> 本快照 4 组合构建均在全新二进制输出下完成，未复用 port-v5 构建产物。

### 3.2 并发压力（重跑）

| 运行 | 编译器/标准/优化 | 轮数 | 结果 | 耗时 |
|---|---|---|---|---|
| 压力 1 | g++ c++11 `-O1` | 8 | **45 用例 × 8 轮全过** | 5.02 s |
| 压力 2 | g++ c++11 `-O2` | 8 | **45 × 8 全过** | 4.87 s |
| 压力 3 | clang++ c++14 `-O2` | 3 | **45 × 3 全过** | 2.10 s |

三组均输出 `All tests passed.`。历史 port-v5（`9b062289`）同矩阵为 5 s / 4 s / 2 s，一致。

### 3.3 基线对照与 32 位冒烟（重跑）

- **宿主 std 基线**（pristine `third_party/example/concurrentqueue`，g++ c++11 `-O2`）：构建 rc=0，**45/45 PASS**，`All tests passed.`。
- **ILP32 冒烟**：`g++ -m32 -std=c++11 -O2` 构建 **0 warning**，`ELF 32-bit LSB pie executable, Intel i386`，运行 **45/45 通过**。说明移植代码（含 `cxx14::atomic<size_t/uint32_t>` 面）在 32 位 x86 上可用；CQ 在 ILP32 上未实例化 8 字节原子，故该冒烟不直接触发 R3 的 `atomic<uint64_t>` 对齐修复，仅作 32 位可移植性附加证据。

---

## 4. 性能（port-v5 `9b062289` 证据，本快照未重测）

同机、同测试、`-O2`、8 轮；**交替配对**（基线/移植相邻运行，含两种先后顺序，共 8 对），构建机当时有其它 agent 负载（load average 3–6），采用中位数/均值对照：

| 版本 | 8 轮耗时（8 对） | 均值 | 中位数 |
|---|---|---|---|
| 基线（宿主 std::atomic，relaxed/acquire/release） | 4122 / 4145 / 4183 / 4206 / 4208 / 4219 / 4277 / 4323 ms | **4210 ms** | 4207 ms |
| 移植（cxx14::atomic，全 seq_cst） | 4435 / 4476 / 4510 / 4540 / 4676 / 4714 / 4718 / 4851 ms | **4615 ms** | 4608 ms |

**结论：移植版比基线慢约 +9.6%（均值；中位 +9.5%；逐对 +4%~+15%，两种配对顺序方向一致）。** seq_cst 全序化对 CQ 热点路径（block 索引扫描、free list、自旋等待）有**可测代价**；旧报告 26.57 s vs 26.92 s「噪声内」的结论不成立——那批数字采集时构建机被多 agent 共享，噪声远大于真实差异。本机仍非独占，绝对值仅供参考，但「不低于基线、有约一成代价」的方向性结论稳定。

> **证据基线**：本节数字为 **port-v5（`9b062289`，2026-12-11）** 测量；1.1.0 预发布快照（`5c2cfafe`）**未重测性能**。B13 迁移仅为类型别名拼写替换（类型同一性 static_assert 保证），不改变生成代码，故性能结论沿用。

---

## 5. 警告与 include 闭包（本快照重跑）

- **严格档三公开头**（`-Wall -Wextra -Wpedantic -Wconversion -O2 -fsyntax-only`，`concurrentqueue.h` + `blockingconcurrentqueue.h` + `lightweightsemaphore.h` 同一 TU）：**{g++, clang++} × {c++11, c++14} 四组合全部 0 warning**。
- **完整 unittests**（`-Wall -Wextra -O2`，g++ c++11）：**恰 2 条**，均为 `tests/unittests/unittests.cpp` 基线自带的故意自移动用例：
  - `moving 't1' of type 'moodycamel::ProducerToken' to itself [-Wself-move]`
  - `moving 'a' of type 'Q' {aka 'moodycamel::BlockingConcurrentQueue<int, moodycamel::MallocTrackingTraits>'} to itself [-Wself-move]`
  非移植引入、非队列内部代码。
- **include 闭包**（`g++ -std=c++11 -M`，三公开头 TU）：宿主 `<c++/*>/{atomic,thread,mutex,condition_variable,chrono,memory,shared_mutex,future}` **0 命中**；`include/cxx14/…` **147 个头**。
  - 与 port-v5 的 145 差 2：`9b062289` 之后库头新增（1.0.8 收口/1.1.0 预发布的头文件演进），**不是** CQ 侧改动；闭包口径仍为「不再直接 include 宿主并发/定宽整型头」。
- **自足性（M5，重跑）**：`concurrentqueue.h` / `blockingconcurrentqueue.h` / `lightweightsemaphore.h` 分别单独 include（g++ c++11）**全部 rc=0**。

---

## 6. TSan（本快照重跑）

`clang++ -std=c++11 -O1 -g -fsanitize=thread`，`TSAN_OPTIONS=halt_on_error=0`，`--iterations 1`：构建 **0 warning**；**功能 45/45 全过**；`ThreadSanitizer: reported 3 warnings`（进程 rc=66，按报告计）。

| # | 栈首（摘要） | 归因 |
|---|---|---|
| 1 | `std::_Bit_reference::operator=`（`stl_bvector.h:115`）← `core_thread_local`（`unittests.cpp:4852`） | **测试脚手架** `std::vector<bool>` 位压缩并发写（同 8 字节字） |
| 2 | 同上 ← `core_free_list`（`unittests.cpp:4919`） | 同上 |
| 3 | 同上 ← `core_spmc_hash`（`unittests.cpp:4976`） | 同上 |

3 条报告的访问点/堆块均落在 `std::vector<bool>`/`std::_Bit_reference`（测试脚手架，v1.0.5 既有问题），**队列、`cxx14::`、`portstd` 适配层数据竞争报告 0 条**（`cxx14::thread` 帧仅出现在报告块的「线程启动 ancestry / 堆块分配栈」里，不是访问点）。与 port-v5 结论逐条一致。

---

## 7. 剩余宿主 std 清单（逐项理由）

| 宿主设施 | 用处（基线计数） | 保留理由 |
|---|---|---|
| ~~`<cstdint>` / `<cstddef>` 定宽整型与尺寸类型~~ | — | **已迁移（B13，`9b062289`）**：由 `<cxx14/cstdint.hpp>`/`<cxx14/cstddef.hpp>` 取代宿主整组；119 个站点改 `cxx14::`、4 个 include 替换（详见 §12）。R04 关闭 |
| `<cstddef>` `std::max_align_t`（1 处，**M3 B 类例外**） | 对齐阈值 | **保留宿主**：CQ 以它参与 `aligned_malloc` 的「平台保证对齐阈值」判定；`cxx14::max_align_t` 契约是「对齐不更小」，替换会抬高阈值、放大对 `Traits::malloc` 的对齐假设（§11.5），故不做 1:1 替换 |
| `<limits>` `std::numeric_limits` 5 | 整型极值/`is_signed` 静态断言 | 本仓无公开 limits 模块 → B 类，保留 |
| `<cstdlib>` `std::malloc` 2 / `std::free` 1 | 块分配 | 本仓不提供 malloc/free → 保留（B 类） |
| `<new>` `std::bad_alloc` 2 | 分配失败抛错 | 本仓无 bad_alloc → B 类，保留 |
| `<cassert>` / `<climits>` / `<cerrno>` / `<ctime>` / `<semaphore.h>` | assert / CHAR_BIT / EINTR / clock_gettime / 平台信号量 | C 标准库/平台头，非本仓模块面 |
| 平台分支头 `<windows.h>` `<mach/mach.h>` `<zos-semaphore.h>` | 非 x86/非 POSIX 档 | 平台适配，未在本次矩阵内编译 |
| `MOODYCAMEL_NOEXCEPT_CTOR/ASSIGN` 宏定义内 `::cxx14::is_rvalue_reference` | 仅 MSVC < 1800/1900 死分支 | GCC/Clang 走 `#else noexcept(expr)` 分支；所有**调用点**已改为 `ctor_nothrow/move_assign_nothrow`，与 R05 无关 |

> 明确**未**保留：`<atomic>`、`<thread>`、`<mutex>`、`<chrono>`、`<memory>`、`<type_traits>`、`<algorithm>`、`<array>`、`<utility>`（均由 cxx14 对应模块替代）。

---

## 8. 库缺陷 / 缺口状态表（R01–R06：**3 已修复 / 3 仍存在**）

### 8.1 分类口径说明（重要）

本报告旧版用**本地分类**：**A**=本仓按设计不提供（语义替代存在、代价已量化）、**B**=本仓缺公开面（可补）、**C**=本仓实现缺口/与 C++11 语义不等价。它与历史共享文档 `example/移植问题发现.md` 的分类（**A**=真实缺陷、**B**=设计边界、**C**=缺口）**字母相同、定义不同**（该文档已于 1.1.0 快照清理移除；现行跨项目状态见 `example/移植报告.md` §5.1）。映射：

| 本报告 | 共享文档 | 说明 |
|---|---|---|
| R01（C） | **A4**（A 类） | 同一现象：`is_move_constructible` 近似；共享文档按 std 语义定为 A 类缺陷，本地分类按「C++98 实现缺口」计 C |
| R02（C） | **B2**（B 类） | tag 移动要求元素 opt-in |
| R03（A） | **B12**（B 类） | atomic 单一 seq_cst 是设计边界（本仓按设计不提供弱序） |
| R04（B） | **B13**（B 类） | 定宽整型无公开路径 |
| R05（C） | **A1**（A 类，`T&&` 形态 trait） | `is_rvalue_reference` 恒 false；契约 `type_traits.md` A07¹ 按 C++98 语言范围登记 |
| R06（B） | **B14**（B 类） | `move` 不接受临时量 |

### 8.2 状态表（本快照 `5c2cfafe` 实测，与 port-v5 一致）

| 编号 | 类别（本地/共享） | 当前状态 | 实测证据 | 依据/登记 |
|---|---|---|---|---|
| R01 | C / A4 | **已修复**（C++11+ 档） | 实测 `is_move_constructible<MoveOnly>=1`（std=1）、`is_move_constructible<std::unique_ptr<int>>=1`（std=1）；`repros/r01` rc=0。C++98 档仍为「移动即拷贝」（合同 B10 边界） | `type_traits.hpp`；`docs/test-contract/type_traits.md` B10 |
| R02 | C / B2 | **仍存在** | `repros/r02` 编译 rc=1：`no matching function for call to 'User::User(cxx14::detail::minimal::enable_if<true, cxx14::tag<User> >::type)'` | `docs/test-contract/move.md` §6-1 |
| R03 | A / B12 | **仍存在（设计边界）** | `repros/r03` rc=1：`'memory_order_relaxed' is not a member of 'cxx14'`；`atomic_ref_fence_acq_rel` 仍公开可用 | `atomic.hpp` 头注释；`docs/test-contract/atomic.md` A23/C1 |
| R04 | B / B13 | **已修复 + 已迁移** | `repros/r04` rc=0；`cxx14::uint32_t/int32_t/uint8_t/max_align_t` 均可编译；CQ 119 站点改 `cxx14::`、宿主 `<cstdint>/<cstddef>` 不再直接包含（`max_align_t` M3 例外） | `<cxx14/cstdint.hpp>`/`<cxx14/cstddef.hpp>`；§12 |
| R05 | C / A1 | **已修复**（C++11+ 档） | `repros/r05` rc=0；实测 `is_rvalue_reference<int&&>=1`、`is_reference<int&&>=1`、`remove_reference<int&&>::type==int` | `type_traits.hpp`；`docs/test-contract/type_traits.md` A07¹ |
| R06 | B / B14 | **仍存在** | `repros/r06` rc=1：`no matching function for call to 'move(T)'` | `docs/test-contract/move.md` §3 #1–2 |

**「已修复」项：3（R01/A4、R05/A1 —— `9b062289` type-traits builtins；R04/B13 —— 公开头 + 本报告迁移）。** 仍存在：R02/B2、R03/B12、R06/B14（设计边界，已契约登记）。1.1.0 预发布快照重跑**无回归**（45×4/压力/TSan/`-m32`/严格档全部一致）。

---

## 9. 公开 API / 行为边界（须告知消费方）

1. **`wait_dequeue_timed` / `wait_dequeue_bulk_timed` 形参类型变化**：`std::chrono::duration<...>` → `cxx14::chrono::duration<...>`；超时实参类型由 `std::int64_t` → `cxx14::int64_t`（B13 迁移，与 `std::int64_t` **同一类型**、ABI/重载不变；消费方若显式写 `std::int64_t` 仍可直接传参）。消费方需用 `cxx14::chrono` 或经 duration 转换（unittests 4 处已改）。
2. **移动语义契约**：入队/出队的「移动」按元素能力分派——元素若实现 cxx14 tag 移动构造则真窃取；否则按 C++11 语言层移动；再否则拷贝。`std::make_move_iterator` 批量入队建议改为 cxx14 tag 意图（注释保留原说明，未强改）。
3. **原子语义收紧**：全部操作 seq_cst（正确性一致，性能代价见 §4 的约 +10%）。
4. **非 x86 档**：线程标识改为数值 id（`hash(cxx14::thread::id)`），`atomic<std::thread::id>` 不再出现；该档本机未编译验证（x86 档不触发）。
5. **定时等待路径**：CQ 用平台 `sem_timedwait` + `clock_gettime` 实现超时（`lightweightsemaphore.h`），**不走** `cxx14::condition_variable`/`this_thread` 等待原语；因此 R2 极值等待修复不改变 CQ 行为。极值 `timeout` 的 `duration_cast` 算术属 CQ 自身语义，未额外覆盖。

---

## 10. 契约登记与未验证面

- **无硬阻塞**：4 组合构建/测试、压力、TSan、`-m32`、严格档、自足性、6 最小复现在本快照重跑全部通过/稳定复现。
- 未验证（与 port-v5 相同）：非 x86 平台分支（ARM/Apple/`MOODYCAMEL_NO_THREAD_LOCAL`）、MSVC 分支、fuzztests/CDSChecker/relacy；32 位仅做 g++ 冒烟（§3.3）。
- R2/R3 与本移植面的交叉影响（port-v5 审查，技术结论仍有效）：CQ 定时等待走 POSIX `sem_timedwait`，不经 cxx14 等待原语 → R2 极值修复无行为影响；R3 的 ILP32 原子对齐修复对 CQ 当前类型面无直接触发点（未实例化 8 字节原子）→ `-m32` 冒烟 45/45 佐证。
- 契约登记：R01/R03/R05/R06 等已作为文档化边界登记在 `docs/test-contract/*`，`include/` 语义未改；R02/R03/R06 仍存在（§8）。

---

## 11. B13 迁移（已执行的历史技术记录：M1/M2/M5 完成，M3 例外保留）

> 迁移在 port-v5（`9b062289`，2026-12-11）执行；1.1.0 预发布快照未再改动移植代码。本节保留完整技术结论供复核。

### 11.1 迁移目标与范围

| 项 | 内容 |
|---|---|
| 库公开面 | `<cxx14/cstdint.hpp>`（exact/least/fast/ptr/max 全族 + MIN/MAX/`*_C` 宏）、`<cxx14/cstddef.hpp>`（`cxx14::size_t/ptrdiff_t` 与宿主**同型** using 转发、`cxx14::max_align_t`「对齐不更小」、`offsetof`） |
| 迁移口径 | 「同一设施整组替换、不 std/cxx14 混用」：CQ 内部 cstdint/cstddef 整组换本仓公开头；`max_align_t` 因语义差异保留宿主单点例外（M3） |
| 迁移范围 | CQ 构建矩阵用到的移植侧文件（3 公开头 + internal + tests + c_api）；`benchmarks/`、`fuzztests/`、`relacy/`、`tests/corealgos.h` 未移植且不参与构建，不在迁移面 |

### 11.2 M1/M2 执行结果

| 分组 | 执行内容 | 数量 |
|---|---|---|
| **M1 include** | 宿主 include 替换：`concurrentqueue.h` `<cstdint>`、`lightweightsemaphore.h` `<cstddef>`+`<cstdint>`、`tests/common/systemtime.h` `<cstdint>` → 本仓公开头（4 行）；新增显式 `<cxx14/cstdint.hpp>`/`<cxx14/cstddef.hpp>` include（10 行，含 M5） | 4 替换 |
| **M1 站点** | 显式 `std::` → `cxx14::`：concurrentqueue.h 38、blockingconcurrentqueue.h 5、lightweightsemaphore.h 12、unittests.cpp 48、systemtime.h 1、systemtime.cpp 2 | **106** |
| **M2 测试脚手架** | unittests.cpp 裸定宽用点：`uint16_t` 3、`uint8_t` 2、`uintptr_t` 3、`uint64_t` 1、`uint32_t` 4 | **13** |
| **M3 例外（保留）** | `concurrentqueue.h` 的 `std_max_align_t` 平台二选一 typedef、`unittests.cpp` 对齐 shim；两处均加 B 类例外注释；宿主 `<cstddef>` 显式保留 | **2** |
| **合计迁移** | `std::`→`cxx14::` | **119 处** |

类型同一性证据（unittests.cpp 新增 12 条 static_assert，四组合编译通过）：`cxx14::{uint8,uint16,uint32,uint64,int8,int16,int32,int64}_t`、`cxx14::{uintptr,intptr}_t`、`cxx14::{size_t,ptrdiff_t}` 与 `::std::` 对应类型**逐一同型** ⇒ 迁移仅改拼写，不改 ABI/重载/语义。该断言块按设计保留 `std::` 拼写（不属迁移面）。

### 11.3 M5：`lightweightsemaphore.h` 单头自足修复

- 迁移前实测：单独 `#include "lightweightsemaphore.h"` → **13 error**（`::cxx14::make_signed/atomic` 无对应头；`portstd::fence` 未声明），只能依赖 `concurrentqueue.h` 先包含伞头。
- 修复：补 `<cxx14/atomic/atomic.hpp>`、`<cxx14/type_traits/type_traits.hpp>`、`<cxx14/cstddef.hpp>`、`<cxx14/cstdint.hpp>` 与 `"internal/cxx14_compat.hpp"`（`portstd::fence` 适配层）。
- 复验：三公开头分别单独 include（g++/clang++ c++11）**全部 rc=0**；1.1.0 快照重跑同（§5）。

### 11.4 迁移面 grep 证据

| 文件 | `std::` 定宽/尺寸命中 | 说明 |
|---|---|---|
| `concurrentqueue.h` | **1** | 仅 M3 `std::max_align_t`（B 类例外，多处注释说明） |
| `blockingconcurrentqueue.h` / `lightweightsemaphore.h` | **0** | — |
| `internal/cxx14_compat.hpp` / `internal/concurrentqueue_internal_debug.h` | **0** | compat 仅注释更新 |
| `tests/common/systemtime.h` / `.cpp` / `simplethread.*` | **0** | — |
| `tests/unittests/unittests.cpp` | **14** | 12 条同型 static_assert（刻意保留 `std::`）+ 1 条 M3 注释 + 1 处 M3 `std::max_align_t` 代码 |
| `c_api/concurrentqueue.h` / `c_api/*.cpp` | **0** | 保留 C ABI `<stddef.h>`/`size_t`（C 兼容，非 C++ 迁移面） |

正则：`std::(u?)int(8|16|32|64)_t|std::size_t|std::max_align_t`（另含 `uintptr_t/intptr_t/ptrdiff_t`）；**生产头/测试脚手架除 M3 例外与同型断言外归零**。宿主 include 残留仅：`concurrentqueue.h:<cstddef>`（M3）、`unittests.cpp:<cstddef>/<cstdint>`（M3 + 同型断言）、`c_api:<stddef.h>`（C ABI）。

### 11.5 M3 例外原因（B 类，不可 1:1）

CQ 的 `details::max_align_t = union { std_max_align_t x; long long y; void* z; }` 被 `aligned_malloc<TAlign>` 用作「平台保证对齐阈值」（`alignment_of<TAlign> <= alignment_of<details::max_align_t>` 时走普通 `Traits::malloc`）。`cxx14::max_align_t` 契约是「对齐不更小」（GNU i386 实测 16，宿主 std 在 i386 为 8 级），直接替换会抬高阈值、让对齐 9..16 的类型走普通 malloc；若平台 malloc 只保证 `std::max_align_t` 对齐，会破坏过对齐分配（与 CQ issue #64 同源）。故**两处保留宿主 `std::max_align_t`** 并加注释；等库方给出「与宿主 malloc 对齐保证等价」的说明后再评估。

### 11.6 迁移后最终验证（本快照重跑，基线 `5c2cfafe`）

| 项 | 结果 |
|---|---|
| 四组合构建（g++/clang++ × C++11/14） | **4/4 BUILD OK**（0 warning） |
| unittests | **45/45 × 4**（`All tests passed.`） |
| 并发压力 | g++ c++11 `-O1` 8 轮 5.02 s、`-O2` 8 轮 4.87 s；clang++ c++14 `-O2` 3 轮 2.10 s，全过 |
| 严格档 | 三公开头 × 4 组合 `-Wall -Wextra -Wpedantic -Wconversion` **0 warning**；unittests 仍仅 2 条基线 `-Wself-move` |
| TSan | 45/45 功能过，`reported 3 warnings`（全为脚手架 `std::vector<bool>` 位写；访问点 4852/4919/4976） |
| include 闭包 | 宿主并发头 **0**；cxx14 头 **147** |
| `-m32` | 构建 0 warning，unittests **45/45** |
| 自足性（M5） | concurrentqueue.h / blockingconcurrentqueue.h / lightweightsemaphore.h 单独 include 全 rc=0 |
| 最小复现 | **R01/R04/R05 rc=0（已修复）**；R02/R03/R06 rc=1（仍存在） |

### 11.7 剩余风险与后续

1. **M3 `max_align_t` 例外**：唯一保留的 cstddef 宿主点；语义风险见 §11.5（B 类，已代码注释登记）。
2. **公开 API 拼写**：`wait_*_timed` 超时形参现为 `cxx14::int64_t`（与 `std::int64_t` 同型、ABI 不变）；MSVC / 非 x86 分支未在本机验证（H 头/POSIX 路径已在四组合覆盖）。
3. **迁移后「零宿主 cstddef」口径**：`cxx14/cstddef.hpp` 自身 `#include <cstddef>` 并同型转发，TU 闭包仍间接含宿主 `<cstddef>`；验证口径为「不再**直接** include 宿主 cstdint/cstddef」。
4. **A4/A1 修复后的 compat 可简化项（未做，保守）**：库 `is_move_constructible`/`is_rvalue_reference` 在 C++11+ 档已精确，`internal/cxx14_compat.hpp` 中显式 `is_constructible<T,T&&>`/`ctor_nothrow` 绕行属等价实现、无回归；若后续要收窄 compat，可另立任务（本轮不动，避免扩大迁移面）。
5. 未迁移：`benchmarks/`、`fuzztests/`、`relacy/`（未移植、不参与构建/门禁）。

---

## 12. 与共享顶层文档的关系（1.1.0 快照已统一）

共享顶层文档（`example/README.md`、`example/移植报告.md`）已随 1.1.0 预发布快照统一修订，本报告是其 CQ 部分的**证据来源**；历史共享文档 `example/移植问题发现.md` 已于 1.1.0 快照清理移除，其 A/B/C 口径并入 `example/移植报告.md` §5.1。当前一致口径：

| 共享文档声明 | 位置 | 当前结论（1.1.0 快照） |
|---|---|---|
| CQ 4/4 组合、45/45×4、压力、7 文件 + 262 行 compat / ≈478 处、闭包 0、TSan 库侧 0 | `example/README.md` / `移植报告.md` | **全部成立并经本快照重跑复核**；cxx14 头计数以本报告 **147** 为准（历史 139/140/145 为旧基线） |
| A4 `is_move_constructible` 近似、CQ 用 `is_constructible<T,T&&>` | `移植报告.md` §5.1（历史 `移植问题发现.md` §1 A4） | **已修复**（C++11+ 档；C++98 档为已文档化边界）→ R01 关闭；compat 绕行保留但行为等价 |
| B12 atomic 单一 seq_cst、删 288 order | 同上（历史 §2 B12） | **仍存在**（R03，设计边界；本地「A」≠ 共享 A 类） |
| B13 定宽整型无公开头 | 同上（历史 §2 B13） | **已修复 + 已迁移**（§11）；`max_align_t` 2 处 B 类例外 |
| B14 move 不接受临时量 | 同上（历史 §2 B14） | **仍存在**（R06） |
| B2 tag 移动要求 opt-in | 同上（历史 §2 B2） | **仍存在**（R02） |
| A1 `T&&` trait 失真（含 `is_rvalue_reference`） | 同上（历史 §1 A1） | **已修复**（C++11+ 档）→ R05 关闭 |
| CQ 三公开头严格档 0 告警 | 同上（历史 §4.3） | **复核通过**（扩至 4 组合仍 0） |
| CQ seq_cst 化性能「噪声内」 | 同上（历史 §4.4） | **按本报告 §4 更正**：+9.6%（port-v5 证据） |

---

## 13. 复现命令清单（1.1.0 快照可直接重跑）

```bash
REPO=/home/wpx/桌面/tmp/main-project/cxx14-on-cxx98
CQ=$REPO/example/concurrentqueue
RUN=/home/wpx/桌面/tmp/cxx14-110-reports-run    # 仓库外；TMPDIR 也指这里
SRC="tests/unittests/unittests.cpp tests/common/simplethread.cpp tests/common/systemtime.cpp \
     c_api/concurrentqueue.cpp c_api/blockingconcurrentqueue.cpp"

# 1) 四组合构建 + 45/45
cd "$CQ"
for cxx in g++ clang++; do for std in c++11 c++14; do
  tag=$(echo "$cxx-$std" | tr -d '+')          # 例：g++-c++11 -> g-c11
  $cxx -std=$std -O1 -pthread -I. -I"$REPO/include" $SRC -o "$RUN/bin/unittests-$tag"
  "$RUN/bin/unittests-$tag" --disable-prompt --iterations 1   # 45/45
done; done

# 2) 压力（g++ c++11 O1/O2 8 轮；clang c++14 O2 3 轮）
g++ -std=c++11 -O2 -pthread -I. -I"$REPO/include" $SRC -o "$RUN/bin/unittests-gcc-c++11-O2"
"$RUN/bin/unittests-gcc-c++11-O2" --disable-prompt --iterations 8    # All tests passed.
"$RUN/bin/unittests-g-c11" --disable-prompt --iterations 8           # All tests passed.

# 3) include 闭包（宿主并发头 0 / cxx14 头 147）
printf '#include "concurrentqueue.h"\n#include "blockingconcurrentqueue.h"\n#include "lightweightsemaphore.h"\n' > "$RUN/closure.cpp"
g++ -std=c++11 -I. -I"$REPO/include" -M "$RUN/closure.cpp" \
  | grep -cE '/c\+\+/(atomic|thread|mutex|condition_variable|chrono|memory|shared_mutex|future)$'  # 0
g++ -std=c++11 -I. -I"$REPO/include" -M "$RUN/closure.cpp" \
  | grep -oE '/include/cxx14/[^ ]*' | sort -u | wc -l                                            # 147

# 4) 严格档告警（4 组合，0 warning）
printf '#include "concurrentqueue.h"\n#include "blockingconcurrentqueue.h"\n#include "lightweightsemaphore.h"\n' > "$RUN/hdr.cpp"
for cxx in g++ clang++; do for std in c++11 c++14; do
  $cxx -std=$std -O2 -fsyntax-only -Wall -Wextra -Wpedantic -Wconversion -I. -I"$REPO/include" "$RUN/hdr.cpp"
done; done

# 5) TSan（clang++ c++11）
clang++ -std=c++11 -O1 -g -fsanitize=thread -pthread -I. -I"$REPO/include" $SRC -o "$RUN/bin/unittests-tsan"
TSAN_OPTIONS=halt_on_error=0 "$RUN/bin/unittests-tsan" --disable-prompt --iterations 1  # 45/45 + 3 scaffold warnings, rc=66

# 6) 最小复现（当前状态：R01/R04/R05 已修复 → rc=0；R02/R03/R06 仍存在 → rc=1）
for f in "$REPO"/example/reports/concurrentqueue/repros/r0*.cpp; do
  g++ -std=c++11 -I"$REPO/include" -fsyntax-only "$f"; echo "rc=$?  # R01/R04/R05 期望 0；R02/R03/R06 期望 1"
done

# 7) 32 位冒烟（附加）
g++ -m32 -std=c++11 -O2 -pthread -I. -I"$REPO/include" $SRC -o "$RUN/bin/unittests-g-c11-m32"
"$RUN/bin/unittests-g-c11-m32" --disable-prompt --iterations 1   # 45/45
```

---

## 14. 交付状态（1.1.0 预发布快照）

- **移植代码**：`example/concurrentqueue/**` 维持 port-v5 终态（含 B13/M5 迁移 7 文件 +175/−128；本轮**未改**源码）。
- **本快照改动**：仅 `example/reports/concurrentqueue/PORTING.md` 与 `repros/README.md` 快照化；未新增/删除库日志（`logs/` 保留 port-v5 历史证据）。
- **复跑证据**：本快照 `5c2cfafe` 本机重跑日志在仓库外 `/home/wpx/桌面/tmp/cxx14-110-reports-run/logs/`（`cq-build-*.err`、`cq-run-*.log`、`cq-stress-*.log`、`cq-tsan-*.log`、`cq-m32-build.log`、`cq-closure.txt`、`cq-unittests-warnings.log` 等）；未入库（任务约束只改 Markdown）。
- **未修改**：本库 `include/`、`tests/`、`tools/`、顶层 CMake、其它 example 项目、共享顶层文档。
- 未 push（本地快照）。
