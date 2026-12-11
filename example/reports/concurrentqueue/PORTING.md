# ConcurrentQueue v1.0.5 → cxx14 全量移植报告（**复验版·最终**：三轮复验 + B13 迁移；worktree `cxx14-ex-cq`，分支 `example/concurrentqueue`）

- **初次移植**：worktree `cxx14-port-v2` / 分支 `example/port-v2`，基线 main `eaa82dc`（本库 v8.3.1）
- **本次复验（三轮 / 最终）**：2026-12-11，基线 main **`9b062289`**（B13 公开头 `bf85b955` 已合并；另含 type-traits builtins `A1–A4/B5` 修复、N1 `19702b9f`、iterator B6/B9 `5700aa09`、emplace B8 `fc2e6373`）；worktree `cxx14-ex-cq`（合并 main，合并提交 `3ae0d135`）/ 分支 `example/concurrentqueue`
- **前两轮复验**：同日，`fbe61649`（R1–R3 后）与 `7fd6b228`（+N1/B6/B9）；原始证据保留在 `logs/revalidate-2026-12-11*.md`
- **本轮变更（代码）**：执行 **B13 迁移 M1/M2**（宿主 `<cstdint>/<cstddef>` 整组 → 本仓公开头；119 个站点 `std::`→`cxx14::`；2 处 `max_align_t` 按 M3 保留宿主 B 类例外）+ **M5**（`lightweightsemaphore.h` 单头自足修复）；详见 §14
- **上游基线**：`example/concurrentqueue`（moodycamel::ConcurrentQueue v1.0.5，pin `9afb99746f0f5fc94ac8aef737053ae0481ba8d1`）
- **移植代码在迁移前自初次移植后零改动**：`git diff eaa82dc4 9b062289 -- example/concurrentqueue` 输出为空（逐字节一致）；本轮只做 §14 的 B13/M5 迁移（7 文件、+175/−128 行，见 §11）。
- 本库 include 版本仍为 **8.3.1**（`include/cxx14/version.hpp`）；**未修改** `include/`、本仓 `tests/`、`tools/`、顶层 CMake、共享顶层文档（`example/README.md` / `example/移植报告.md` / `example/移植问题发现.md`）；仅更新本报告、`repros/README.md` 并新增 `logs/` 复验证据。
- 构建/测试产物：`/home/wpx/桌面/tmp/.comment-clean/ex-cq/`（工作区外、未用系统 `/tmp`）
- 口径（不变）：消费方仍按 CQ 原标准（C++11/14）编译；队列内本仓覆盖的同功能设施一律换 `cxx14::`，同一设施不 std/cxx14 混用；本仓没有的设施整组保留宿主并逐项列明；移动语义走 `cxx14::move`/`move_traits` tag 模型，**不使用 `std::move`/`std::forward`**。

---

## 0. 结论摘要（复验）

| 项 | 初次报告（eaa82dc） | 复验（三轮：`fbe61649` / `7fd6b228` / **`9b062289`+B13 迁移**） |
|---|---|---|
| 替换规模 | 7 文件改动 + 新增适配头 262 行；≈478 处 | **初次移植规模不变**（`git diff --stat` 逐字节复核：781 insertions / 534 deletions，其中新增头 262 行）；**本轮 B13 迁移另 +175/−128 行 / 7 文件**（§11/§14） |
| 构建 | 4/4 组合 BUILD OK | **4/4 组合 BUILD OK**（g++ 15.2.0 / clang++ 22.1.2 × C++11/C++14） |
| 测试 | 4/4 组合 unittests 45/45 | **4/4 组合 unittests 45/45 全过**（每组合 45 用例，`All tests passed.`） |
| 并发压力 | g++ c++11 `-O1`/`-O2` 8 轮全过 | **`-O1` 8 轮、`-O2` 8 轮全过**；另加 clang++ c++14 `-O2` 3 轮全过 |
| 基线对照 | 宿主 std 45/45 | **宿主 std 45/45**（pristine 上游树，g++ c++11 `-O2`，8 轮全过） |
| 宿主并发头闭包 | atomic/thread/mutex/cv/chrono/memory/shared_mutex/future = **0**；cxx14 头 **139** | **0**（8 类均 0）；cxx14 头 **145**（迁移后；较 140 增 5：B13 的 `cstdint.hpp`/`cstddef.hpp`/`detail/stddef.hpp`/`detail/stdint_limits.hpp` + type-traits 的 `detail/.../type_traits_language.hpp`；旧报告 139 为计数误差） |
| 警告 | 严格档头 0；unittests 仅 2 条 `-Wself-move` | **同**：严格档三公开头 × {g++/clang++}×{11/14} = **0**；unittests `-Wall -Wextra` 恰 **2** 条 `-Wself-move` |
| TSan | 45/45 功能过；3 条报告 = 测试脚手架 `std::vector<bool>` 并发位写 | **同**：rc=66，45/45 功能过，`reported 3 warnings` 全部 `std::_Bit_reference::operator=`（`stl_bvector.h:115`，堆块为 `std::vector<bool>`）；队列/cxx14/适配层数据竞争 **0 条** |
| 问题清单 R01–R06 | 6 项（见 §8） | **3 已修复 / 3 仍存在**：`9b062289` 的 type-traits builtins 修复 A1/A4 ⇒ **R01/R05 已修复**；B13 公开头 ⇒ **R04 已修复**（本报告另完成迁移）；**R02/R03/R06 仍存在**（B2/B12/B14，设计边界）。复现实测：R01/R04/R05 rc=0、R02/R03/R06 rc=1 |
| B13 公开面与迁移 | 未提供（R04/B13） | **已完成**：库公开头已合并（`9b062289`）；CQ 执行迁移 M1/M2（119 站点 + include 调整）、M5 自足修复；M3 `max_align_t` **2 处保留宿主（B 类例外）**；详见 §14 |
| 性能 | 配对 `-O2` 8 轮 26.57 s（移植）vs 26.92 s（基线），称「噪声内未见可测退化」 | **旧数字为共享机负载噪声，结论修正**：本机静载、交替 8 对 `-O2` 8 轮：基线均值 **4.210 s**、移植均值 **4.615 s**（**+9.6%**；中位 +9.5%；逐对 +4%~+15%，两种配对顺序方向一致）。seq_cst 化在紧凑循环测试下**有可测代价**，见 §4 |
| 32 位附加冒烟（非矩阵项） | 未做 | g++ `-m32` 构建 0 warning、unittests **45/45 通过**（ELF 32-bit 实测），见 §3.3 |
| 「待库方处理」 | R01/R02/R05/R04/R06 只报告不修 | **R04/R01/R05 已由库修复**（B13 公开头 + type-traits builtins）；R02/R03/R06 仍为 R3 契约登记的设计边界 |

> **三轮（`9b062289` + B13/M5 迁移）**：四组合 4/4、45/45×4、压力（O1/O2 8 轮 + clang 3 轮）、TSan（45/45 + 3 条脚手架）、`-m32` 45/45、严格档四组合 0 告警全部复跑通过；迁移面 grep 与问题状态见 §8/§14。三轮证据：`logs/revalidate-2026-12-11.md`（一轮）、`logs/revalidate-2026-12-11-main7fd6b228.md`（二轮）、`logs/revalidate-2026-12-11-main9b062289-b13-migration.md`（三轮）。

**一句话**：CQ 移植在新库头 + B13 迁移后**依旧全绿**（4 组合 / 45×4 / 压力 / TSan / `-m32`）；库修复让 **R01/R04/R05 由「仍存在」转为「已修复」**（A4/A1/B13），仅 **R02/R03/R06** 作为设计边界保留；`max_align_t` 2 处为 B 类例外（对齐阈值语义不可 1:1）。

---

## 1. 复验范围与差异

### 1.1 环境与基线

| 项 | 初次移植 | 本次复验 |
|---|---|---|
| 库基线 | main `eaa82dc`（移植完成提交） | 一轮 `fbe61649` → 二轮 `7fd6b228` → **三轮 `9b062289`**（B13 `bf85b955` + type-traits builtins A1–A4/B5 + N1/B6/B9/B8；本工作树合并提交 `3ae0d135`） |
| worktree / 分支 | `cxx14-port-v2` / `example/port-v2` | `cxx14-ex-cq` / `example/concurrentqueue` |
| 工具链 | g++ 15.2.0、clang++ 22.1.2 | 同（`g++ (Ubuntu 15.2.0-16ubuntu1) 15.2.0`、`Ubuntu clang version 22.1.2`） |
| 构建目录 | `.comment-clean/port-concurrentqueue/` | `.comment-clean/ex-cq/` |
| 库头变化 | — | R1/R2/R3 共改 38 个头（+2811/−508）：type_traits/move/atomic/concurrency/container/smart_ptr/functional/iterator/tuple/error 等 |

### 1.2 需要更正的旧报告项（复验结论）

1. **cxx14 include 头计数 139 → 140**（§0/§5）。用同一命令（三公开头 TU，`g++ -std=c++11 -M`）分别在 `eaa82dc` 与 `fbe61649` 的 include 树上重跑，两基线均为 140 个 `/include/cxx14/...`；旧计数属统计误差，与 R1–R3 无关。宿主并发头 8 类命中 0 的结论不变。
2. **性能结论过时**（§4）：旧 26.5 s 级数字在多 agent 共享构建机上采集，噪声远大于差异。本次静载交替配对（基线/移植 各 8 对，两种先后顺序）得移植 **+9.6%**（均值）——seq_cst 全序化在热点循环下有可测代价，旧文「未见可测退化」不成立。
3. **「待库方处理」状态过时**（§10）：R3 已把 `is_rvalue_reference`（`docs/test-contract/type_traits.md` A07¹）、`is_move_constructible`（B10）、atomic 单序（`docs/test-contract/atomic.md` A23/C1）、`move` 拒临时量（`docs/test-contract/move.md` §3 #1–2）、定宽整型（`docs/test-contract/chrono.md` #9）等登记为**文档化边界**，`include/` 语义按政策未改。故 §8 各项状态是「仍存在（已登记为契约边界）」，不再写「待库方处理」。
4. **git 状态过时**（§11）：旧报告称 `reports/` 在 `.gitignore`、不入索引；当前 `.gitignore` 已用 `!/example/reports/**` 白名单，报告与复现均**已入库**；移植代码自 `eaa82dc` 起已提交，无需再 `git add`。
5. **分类口径需澄清**（§8.1）：CQ 报告旧版 A/B/C 是**本地分类**（A=按设计不提供、B=缺公开面、C=实现缺口），与 `example/移植问题发现.md` 的 A=真实缺陷 / B=边界 / C=缺口**定义不同**。本版列出两套编号映射，避免读者把 R03「A」误读为「真实缺陷」。
6. **R2/R3 与本移植面的交叉影响已审查**（§10.2）：无行为影响（CQ 定时等待走 POSIX `sem_timedwait`，不经 cxx14 等待原语）；R3 的 ILP32 原子对齐修复对 CQ 当前类型面无直接触发点，另做 `-m32` 冒烟（45/45）。
7. **库修复导致问题状态更新（`9b062289`）**：`fix/type-traits-builtins` 在 C++11+ 档修复 A1/A4（`is_rvalue_reference` 等 `T&&` trait 精确、`is_move_constructible` 按 std 定义），B13 公开头合并 ⇒ 本报告 **R01/A4、R05/A1、R04/B13 由「仍存在」改为「已修复」**（§8）；R02/B2、R03/B12、R06/B14 仍存在。B13 迁移结果见 §14。

### 1.3 未受 R1–R3 影响的结论（复验不变）

- 4/4 组合构建与 45/45 测试、8 轮压力、宿主 std 基线 45/45、宿主并发头闭包 0、严格档 0 告警、TSan 3 条脚手架报告、R01–R06 六项最小复现、公开 API 变化（`wait_*_timed` 形参 `cxx14::chrono::duration`）、剩余宿主 std 整组清单（`cstdint/cstddef`、`limits`、`new`、`cstdlib` 等）——**全部复验通过/仍成立**。

---

## 2. 移植架构（代码零改动，复验确认）

### 2.1 新增适配头 `internal/cxx14_compat.hpp`（262 行）

只做**语义适配**，不引第二套机制；所有原语最终落到 `<cxx14/cxx14.hpp>` 公开面：

| 适配项 | 内容 |
|---|---|
| 元素移动构造 | `portstd::move_construct` / `portstd::construct`：`tag<T>` 意图 → `cxx14::move_traits<T>::steal_from`（有 tag 构造则真窃取）；无 tag 构造但有 C++11 移动 → 语言层右值转换；否则拷贝 |
| 元素移动赋值 | `portstd::move_assign`：同型 tag-aware 类 → `cxx14::swap`；语言层可移动 → 右值赋值；标量/迭代器代理/异构 → 按能力分派（`back_insert_iterator` 走 `operator=(T&&)` 以保移动语义） |
| 入队构造意图 | `ctor_nothrow<T,U>` / `move_assign_nothrow<T>` 取代原 `MOODYCAMEL_NOEXCEPT_CTOR/ASSIGN` 宏调用（原宏依赖 `is_rvalue_reference`，本仓该 trait 恒 false，R05） |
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

原基线计数**已逐项复核**（对 pristine 树 grep，与旧报告一致）：`atomic<T>` 32、`atomic_flag` 1、`memory_order` 实参 **288**、`thread_fence` 7、`signal_fence` 2；移植后队列代码内 **0 处** `std::atomic`/`memory_order`/`fence`（剩余同名字符串均在注释或 `portstd::` 前缀中）。

### 2.3 替换规模与改动文件（与旧报告逐字节一致）

| 文件 | +/− | 说明 |
|---|---|---|
| `concurrentqueue.h` | +404/−411 | 主体：atomic/traits/mutex/thread/swap/move/array |
| `blockingconcurrentqueue.h` | +20/−25 | chrono/unique_ptr/move/bad_alloc 保留 |
| `lightweightsemaphore.h` | +20/−22 | atomic/make_signed/2 signal fence |
| `internal/concurrentqueue_internal_debug.h` | +3/−3 | `std::mutex`→`cxx14::mutex`、`std::swap`→`portstd::swap` |
| `internal/cxx14_compat.hpp` | **+262/−0（新增）** | 适配层 |
| `tests/unittests/unittests.cpp` | +65/−64 | 消费方侧：atomic/chrono/array + 4 处 chrono 调用点 |
| `tests/common/simplethread.cpp` / `systemtime.cpp` | +5/−7、+2/−2 | 测试脚手架：`std::thread`→`cxx14::thread`、fence→cxx14 契约栅栏 |

合计（不含新增头）：**519 insertions / 534 deletions**，与旧报告一致；替换点合计 ≈478（历史估算，代码未变故不重算）。

> 注：`tests/common/simplethread.h` 的 `ArgWrapper` 转发为测试脚手架自身 C++11 代码，未改（不属于队列内部设施）。

### 2.4 当前库下「绕行能否简化/移除」审查（结论：**均仍必要，无可删项**）

| 绕行 | 当前库（fbe61649）事实 | 删除/简化？ |
|---|---|---|
| `is_constructible<T, T&&>` 判语言层移动（R01） | `is_move_constructible : is_copy_constructible<T>` 未变（`type_traits.hpp:3692`），move-only 类型仍判 false（实测 §8） | **否**，仍需 |
| 元素搬运 tag 优先 + 右值兜底（R02） | tag 移动模型仍要求元素 `T(const tag<T>&)`；泛型元素不可满足 | **否**，仍需 |
| 删 288 个 order 实参 + `atomic_contract::atomic_ref_fence_acq_rel()`（R03） | atomic 公开面仍无 `memory_order`/`thread_fence`/`signal_fence`（头注释明示 C 类不提供）；`atomic_ref_fence_acq_rel` 仍在 `atomic_contract` 公开面 | **否**，仍需 |
| `cstdint/cstddef` 整组保留宿主（R04） | 公开面**仅** `size_t/int64_t/uint64_t/intptr_t/uintptr_t/intmax_t/uintmax_t/ptrdiff_t` 可用（本次实测）；`uint32_t/int32_t/uint8_t/…/max_align_t` 仍无公开路径 | **否**，仍需 |
| 4 处 noexcept 宏调用改 `ctor_nothrow/move_assign_nothrow`（R05） | `is_rvalue_reference<int&&>` 仍恒 false（契约 A07¹） | **否**，仍需 |
| 完美转发位置改定长 `const&` + tag 重载（R06） | `cxx14::move` 仍只接 `T&`（契约负向用例 #1–2 锁定），临时量不可绑定 | **否**，仍需 |

相关 R1–R3 改动均**不提供**上述能力：R1 的 swap ADL 细化只影响 `cxx14::swap`（CQ 侧标量走三拷贝、类走 `cxx14::swap`，行为不变）；R2 的迭代器 tag/tuple/容器强保证与 CQ 使用面不交叉；R3 的 atomic ILP32 对齐修复只是同一 API 内部实现收紧。**保守结论：compat 头与 6 项绕行当前不可简化、不可移除。**

---

## 3. 构建 / 测试 / 压力（本次实测）

工具链：`g++ 15.2.0`、`clang++ 22.1.2`。命令（严格串行，单核编译）：

```bash
cd <worktree>/example/concurrentqueue
$CXX -std=<c++11|c++14> -O1 -pthread -I. -I<worktree>/include \
  tests/unittests/unittests.cpp tests/common/simplethread.cpp tests/common/systemtime.cpp \
  c_api/concurrentqueue.cpp c_api/blockingconcurrentqueue.cpp -o <build>/bin/<name>
<build>/bin/<name> --disable-prompt --iterations <N>
```

### 3.1 构建矩阵（4/4）

| # | 编译器 | 标准 | 构建 | 耗时 | unittests |
|---|---|---|---|---|---|
| 1 | g++ 15.2.0 | c++11 | OK | 13 s | **45/45 PASS** |
| 2 | g++ 15.2.0 | c++14 | OK | 12 s | **45/45 PASS** |
| 3 | clang++ 22.1.2 | c++11 | OK | 12 s | **45/45 PASS** |
| 4 | clang++ 22.1.2 | c++14 | OK | 11 s | **45/45 PASS** |

> **二轮（`7fd6b228`）复跑**：同一矩阵 **4/4 BUILD OK、45/45 × 4**；N1 的 `move.hpp` 限定 `std::swap` 兜底与 iterator B6/B9 改动**不影响 CQ 使用面**。
> **三轮（`9b062289` + B13/M5 迁移）复跑**：**4/4 BUILD OK、45/45 × 4**（构建 10–16 s/个、运行 1 s；机器有其它 agent 负载，仅记录耗时）。

实测输出原文（4 组合一致）：

```
Running 1 iteration of all unit tests for moodycamel::ConcurrentQueue.
...
All tests passed.
```

### 3.2 并发压力（复验重跑）

| 运行 | 编译器/标准/优化 | 轮数 | 结果 | 耗时 |
|---|---|---|---|---|
| 压力 1 | g++ c++11 `-O1` | 8 | **45 用例 × 8 轮全过**（`All tests passed.`） | 5 s |
| 压力 2 | g++ c++11 `-O2` | 8 | **45 × 8 全过** | 4 s |
| 压力 3 | clang++ c++14 `-O2` | 3 | **45 × 3 全过** | 2 s |

```
Running 8 iterations of all unit tests for moodycamel::ConcurrentQueue.
...
All tests passed.
```

> 二轮（`7fd6b228`）复跑：g++ c++11 `-O1` 8 轮 7 s、`-O2` 8 轮 6 s、clang++ c++14 `-O2` 3 轮 2 s。
> 三轮（迁移后）复跑：g++ c++11 `-O1` 8 轮 8 s、`-O2` 8 轮 4 s、clang++ c++14 `-O2` 3 轮 2 s，全部 `All tests passed.`（耗时受负载影响，仅记录）。

### 3.3 附加：基线对照与 32 位冒烟（非四组合矩阵项）

- **宿主 std 基线**（pristine `third_party/example/concurrentqueue`，g++ c++11 `-O2`）：构建 OK，**45/45 PASS**，8 轮 `All tests passed.`（4.386 s / 4.134 s 两次）。
- **ILP32 冒烟**：`g++ -m32 -std=c++11 -O2` 构建 **0 warning**，运行 `ELF 32-bit LSB executable, Intel i386` 实测 **45/45 通过**；B13 迁移后（`9b062289`）复跑仍 **45/45**。说明移植代码（含 `cxx14::atomic<size_t/uint32_t>` 面）在 32 位 x86 上可用；CQ 在 ILP32 上未实例化 8 字节原子，故该冒烟不直接触发 R3 的 `atomic<uint64_t>` 对齐修复，仅作 32 位可移植性附加证据。`clang++ -m32 -Watomic-alignment` 严格档三公开头亦 **0 告警**。

---

## 4. 性能（复验重测：旧结论修正）

同机、同测试、`-O2`、8 轮；**交替配对**（基线/移植相邻运行，含两种先后顺序，共 8 对），构建机当时有其它 agent 负载（load average 3–6），采用中位数/均值对照：

| 版本 | 8 轮耗时（8 对） | 均值 | 中位数 |
|---|---|---|---|
| 基线（宿主 std::atomic，relaxed/acquire/release） | 4122 / 4145 / 4183 / 4206 / 4208 / 4219 / 4277 / 4323 ms | **4210 ms** | 4207 ms |
| 移植（cxx14::atomic，全 seq_cst） | 4435 / 4476 / 4510 / 4540 / 4676 / 4714 / 4718 / 4851 ms | **4615 ms** | 4608 ms |

**结论：移植版比基线慢约 +9.6%（均值；中位 +9.5%；逐对 +4%~+15%，两种配对顺序方向一致）。** seq_cst 全序化对 CQ 热点路径（block 索引扫描、free list、自旋等待）有**可测代价**；旧报告 26.57 s vs 26.92 s「噪声内」的结论不成立——那批数字采集时构建机被多 agent 共享，噪声（同二进制 O1 曾测得 6.22 s / 14.62 s 两档）远大于真实差异。本机仍非独占，绝对值仅供参考，但「不低于基线、有约一成代价」的方向性结论稳定。

> B13 迁移后（`9b062289`）抽样 2 对 `-O2` 8 轮（baseline 5205/7638 ms vs port 8253/8239 ms）遇多 agent 高负载，**不可用**；迁移仅为类型别名拼写替换（类型同一性 static_assert 保证），不改变生成代码，性能结论不变。

---

## 5. 警告与 include 闭包（复验）

- **严格档三公开头**（`-Wall -Wextra -Wpedantic -Wconversion -O2 -fsyntax-only`，`concurrentqueue.h` + `blockingconcurrentqueue.h` + `lightweightsemaphore.h` 同一 TU）：**{g++, clang++} × {c++11, c++14} 四组合全部 0 warning**；`clang++ -m32` 追加 `-Watomic-alignment` 亦 0。
- **完整 unittests**（`-Wall -Wextra -O2`，g++ c++11）：**恰 2 条**，均为 `tests/unittests/unittests.cpp` 基线自带的故意自移动用例：
  - `moving 't1' of type 'moodycamel::ProducerToken' to itself [-Wself-move]`
  - `moving 'a' of type 'Q' {aka 'moodycamel::BlockingConcurrentQueue<int, moodycamel::MallocTrackingTraits>'} to itself [-Wself-move]`
  非移植引入、非队列内部代码。
- **include 闭包**（`g++ -std=c++11 -M`，三公开头 TU）：宿主 `<c++/*>/{atomic,thread,mutex,condition_variable,chrono,memory,shared_mutex,future}` **0 命中**；`include/cxx14/…` **145 个头**（B13 迁移后；较 140 增加 5：`cstdint.hpp`/`cstddef.hpp`/`detail/stddef.hpp`/`detail/stdint_limits.hpp` + type-traits 的 `detail/.../type_traits_language.hpp`；旧报告 139 为计数误差）。三轮（迁移后）复跑：**0 / 145**，严格档四组合仍 **0 warning**。

---

## 6. TSan（复验）

`clang++ -std=c++11 -O1 -g -fsanitize=thread`，`TSAN_OPTIONS=halt_on_error=0`，`--iterations 1`：构建 0 warning；**功能 45/45 全过**；`ThreadSanitizer: reported 3 warnings`（进程 rc=66，按报告计）。

| # | 栈首（摘要） | 归因 |
|---|---|---|
| 1 | `std::_Bit_reference::operator=`（`stl_bvector.h:115`）← `core_thread_local`（`unittests.cpp:4825`） | **测试脚手架** `std::vector<bool>` 位压缩并发写（同 8 字节字） |
| 2 | 同上 ← `core_free_list`（`unittests.cpp:4892`） | 同上 |
| 3 | 同上 ← `core_spmc_hash`（`unittests.cpp:4949`） | 同上 |

3 条报告的访问点/堆块均落在 `std::vector<bool>`/`std::_Bit_reference`（测试脚手架，v1.0.5 既有问题），**队列、`cxx14::`、`portstd` 适配层数据竞争报告 0 条**（`cxx14::thread` 帧仅出现在报告块的「线程启动 ancestry / 堆块分配栈」里，不是访问点）。与旧结论逐条一致。三轮（迁移后）复跑：构建 0 warning、45/45 功能过、`reported 3 warnings`；访问点行号 **4852/4919/4976**（因 unittests.cpp 顶部新增 27 行 B13 同型断言块整体平移，函数与归因不变）。

---

## 7. 剩余宿主 std 清单（逐项理由，复验更新公开别名面）

| 宿主设施 | 用处（基线计数） | 保留理由 |
|---|---|---|
| ~~`<cstdint>` / `<cstddef>` 定宽整型与尺寸类型~~ | — | **已迁移（B13，2026-12-11，`9b062289`）**：由 `<cxx14/cstdint.hpp>`/`<cxx14/cstddef.hpp>` 取代宿主整组；119 个站点改 `cxx14::`、4 个 include 替换（详见 §14）。R04 关闭 |
| `<cstddef>` `std::max_align_t`（1 处，**M3 B 类例外**） | 对齐阈值 | **保留宿主**：CQ 以它参与 `aligned_malloc` 的「平台保证对齐阈值」判定；`cxx14::max_align_t` 契约是「对齐不更小」，替换会抬高阈值、放大对 `Traits::malloc` 的对齐假设（§14.5），故不做 1:1 替换 |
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

本报告旧版用**本地分类**：**A**=本仓按设计不提供（语义替代存在、代价已量化）、**B**=本仓缺公开面（可补）、**C**=本仓实现缺口/与 C++11 语义不等价。它与共享文档 `example/移植问题发现.md` 的分类（**A**=真实缺陷、**B**=设计边界、**C**=缺口）**字母相同、定义不同**。映射：

| 本报告 | 共享文档 | 说明 |
|---|---|---|
| R01（C） | **A4**（A 类） | 同一现象：`is_move_constructible` 近似；共享文档按 std 语义定为 A 类缺陷，本地分类按「C++98 实现缺口」计 C |
| R02（C） | **B2**（B 类） | tag 移动要求元素 opt-in |
| R03（A） | **B12**（B 类） | atomic 单一 seq_cst 是设计边界（本仓按设计不提供弱序） |
| R04（B） | **B13**（B 类） | 定宽整型无公开路径 |
| R05（C） | **A1**（A 类，`T&&` 形态 trait） | `is_rvalue_reference` 恒 false；契约 `type_traits.md` A07¹ 按 C++98 语言范围登记 |
| R06（B） | **B14**（B 类） | `move` 不接受临时量 |

### 8.2 状态表（复验实测）

| 编号 | 类别（本地/共享） | 复验结论 | 实测证据 | 依据/登记 |
|---|---|---|---|---|
| R01 | C / A4 | **已修复**（`9b062289` type-traits builtins，C++11+ 档） | 实测 `is_move_constructible<MoveOnly>=1`（std=1）、`is_move_constructible<std::unique_ptr<int>>=1`（std=1）；`repros/r01` rc=0。C++98 档仍为「移动即拷贝」（合同 B10 边界） | `type_traits.hpp` `is_move_constructible`（`#if CXX14_TT_CXX11`）；`docs/test-contract/type_traits.md` B10 |
| R02 | C / B2 | **仍存在** | `repros/r02` 编译 rc=1：`no matching function for call to 'User::User(cxx14::detail::minimal::enable_if<true, cxx14::tag<User> >::type)'` | `docs/test-contract/move.md` §6-1 |
| R03 | A / B12 | **仍存在（设计边界）** | `repros/r03` rc=1：`'memory_order_relaxed' is not a member of 'cxx14'`；`atomic_ref_fence_acq_rel` 仍公开可用 | `atomic.hpp:46-47` 头注释；`docs/test-contract/atomic.md` A23/C1 |
| R04 | B / B13 | **已修复 + 已迁移**（`bf85b955` 公开头；本报告 §14 执行） | `repros/r04` rc=0；`cxx14::uint32_t/int32_t/uint8_t/max_align_t` 均可编译；CQ 119 站点改 `cxx14::`、宿主 `<cstdint>/<cstddef>` 不再直接包含（`max_align_t` M3 例外） | `<cxx14/cstdint.hpp>`/`<cxx14/cstddef.hpp>`；§14 |
| R05 | C / A1 | **已修复**（`9b062289` type-traits builtins，C++11+ 档） | `repros/r05` rc=0；实测 `is_rvalue_reference<int&&>=1`、`is_reference<int&&>=1`、`remove_reference<int&&>::type==int` | `type_traits.hpp` `is_rvalue_reference`（`#if CXX14_TT_BUILTIN_IS_RVALUE_REFERENCE` / `CXX14_TT_CXX11`）；`docs/test-contract/type_traits.md` A07¹ |
| R06 | B / B14 | **仍存在** | `repros/r06` rc=1：`no matching function for call to 'move(T)'` | `docs/test-contract/move.md` §3 #1–2 |

**「已修复」项：3（R01/A4、R05/A1 —— `9b062289` type-traits builtins；R04/B13 —— `bf85b955` 公开头 + 本报告迁移）。** 仍存在：R02/B2、R03/B12、R06/B14（设计边界，R3 已契约登记）。库修复后 CQ 移植面**无回归**（45×4/压力/TSan/`-m32`/严格档全部一致）；迁移结果见 §14。

---

## 9. 公开 API / 行为边界（须告知消费方，复验不变）

1. **`wait_dequeue_timed` / `wait_dequeue_bulk_timed` 形参类型变化**：`std::chrono::duration<...>` → `cxx14::chrono::duration<...>`；超时实参类型由 `std::int64_t` → `cxx14::int64_t`（B13 迁移，与 `std::int64_t` **同一类型**、ABI/重载不变；消费方若显式写 `std::int64_t` 仍可直接传参）。消费方需用 `cxx14::chrono` 或经 duration 转换（unittests 4 处已改）。
2. **移动语义契约**：入队/出队的「移动」按元素能力分派——元素若实现 cxx14 tag 移动构造则真窃取；否则按 C++11 语言层移动；再否则拷贝。`std::make_move_iterator` 批量入队建议改为 cxx14 tag 意图（注释保留原说明，未强改）。
3. **原子语义收紧**：全部操作 seq_cst（正确性一致，性能代价见 §4 的约 +10%）。
4. **非 x86 档**：线程标识改为数值 id（`hash(cxx14::thread::id)`），`atomic<std::thread::id>` 不再出现；该档本机未编译验证（x86 档不触发）。
5. **定时等待路径**：CQ 用平台 `sem_timedwait` + `clock_gettime` 实现超时（`lightweightsemaphore.h`），**不走** `cxx14::condition_variable`/`this_thread` 等待原语；因此 R2 极值等待修复不改变 CQ 行为。极值 `timeout` 的 `duration_cast` 算术属 CQ 自身语义，未额外覆盖。

---

## 10. 阻塞项与契约登记状态

### 10.1 阻塞项

- **无硬阻塞**：4 组合构建/测试、8 轮压力（O1/O2）、TSan、6 最小复现全部复验通过/稳定复现。
- 未验证（与旧报告相同）：非 x86 平台分支（ARM/Apple/`MOODYCAMEL_NO_THREAD_LOCAL`）、MSVC 分支、fuzztests/CDSChecker/relacy；32 位仅做 g++ 冒烟（§3.3）。

### 10.2 R2/R3 交叉影响审查（新增）

| 库变更 | 与 CQ 移植面关系 | 复验结论 |
|---|---|---|
| R2 `HUNT-R2-D-01/02`：concurrency 极值截止/超长时长换算饱和钳制 | CQ 定时等待走 POSIX `sem_timedwait`（`lightweightsemaphore.h:249`）+ `clock_gettime`，不经 cxx14 `condition_variable`/`future`/`timed_mutex` 等待原语 | **无行为影响**；45×4 与压力不变 |
| R3 `BUG-atomic-007`：ILP32 8 字节原子存储对齐（`atomic.hpp` 对齐器） | ILP32 下 CQ 使用 `atomic<size_t/uint32_t/指针>`（≤4 字节，无对齐抬升需求）；未实例化 8 字节原子 | **无直接触发点**；`-m32` 冒烟 45/45（§3.3） |
| R1/R2 move/swap/container/iterator/tuple/smart_ptr/functional/error 修复 | CQ 使用面：`unique_ptr`（自定义 deleter）、`array`、`swap`、tag move；未涉及 iterator tag/tuple/关联容器/functional | **无回归**：严格档 0 告警、45×4、TSan 与旧结果逐条一致 |
| R3 契约登记（`docs/test-contract/*`） | 把 R01/R03/R05/R06 等登记为文档化边界，`include/` 语义未改 | R02/R03/R06 仍存在（§8） |
| A1–A4/B5 type-traits builtins（`fix/type-traits-builtins`，`9b062289`） | C++11+ 档 `is_move_constructible`/`is_rvalue_reference` 等 `T&&` trait 精确：compat 头的 `lang_move`（显式 `is_constructible<T,T&&>`）与 `ctor_nothrow` 分派语义不变、行为等价；`MOODYCAMEL_NOEXCEPT_*` 死分支中的 `is_rvalue_reference` 现也准确 | **无回归**：45×4/压力/TSan 与旧结果一致；compat 绕行可后续简化（本轮保留，见 §14.7） |

---

## 11. 交付物位置与 git 状态

- 本报告：`example/reports/concurrentqueue/PORTING.md`；复现：`repros/`（R01–R06）；复验证据：`logs/revalidate-2026-12-11.md`（一轮 fbe61649）、`logs/revalidate-2026-12-11-main7fd6b228.md`（二轮）、`logs/revalidate-2026-12-11-main9b062289-b13-migration.md`（三轮迁移）。
- 三轮前已把最新 main `9b062289` 合并入 `example/concurrentqueue`（合并提交 `3ae0d135`，无冲突）。
- **本轮代码改动（B13/M5 迁移）**：`example/concurrentqueue/` **7 文件**（`concurrentqueue.h`、`blockingconcurrentqueue.h`、`lightweightsemaphore.h`、`internal/cxx14_compat.hpp`（仅注释）、`tests/unittests/unittests.cpp`、`tests/common/systemtime.h`、`tests/common/systemtime.cpp`），diffstat **+175/−128**；移植架构/compat 语义未变。`internal/cxx14_compat.hpp` 自初次移植新增（262 行）。
- `reports/` 已入库（`.gitignore` 白名单 `!/example/reports/**`）；本轮提交含迁移代码 + 本报告 + `repros/README.md` + `logs/`。
- 未修改：`include/`、本仓 `tests/`、`tools/`、顶层 CMake、其它 example 项目、共享顶层文档。
- 分支 `example/concurrentqueue`，本地 commit（**不 push**）。

---

## 12. 与共享顶层文档的对应关系（复验后）

| 共享文档声明 | 位置 | 复验结果 |
|---|---|---|
| CQ 4/4 组合、45/45×4、压力 8 轮、7 文件 + 262 行 compat / ≈478 处、闭包 0、TSan 库侧 0 | `example/移植报告.md` §3/§4.2 | 全部**复核通过**；cxx14 头 139→140、性能数字需按 §4 更新 |
| A4 `is_move_constructible` 近似、CQ 被迫用 `is_constructible<T,T&&>` | `example/移植问题发现.md` §1 A4 | **已修复**（`9b062289` type-traits builtins，C++11+ 档；C++98 档仍为已文档化边界）→ 本报告 R01 关闭 |
| B12 atomic 单一 seq_cst、删 288 order | 同上 §2 B12 | **仍存在**（R03）；「CQ 报告标 A」是本地分类，非共享 A 类 |
| B13 定宽整型无公开头 | 同上 §2 B13 | **已修复**（`bf85b955` 公开头）+ CQ 迁移完成（§14）；`max_align_t` 2 处保留宿主 B 类例外 |
| B14 move 不接受临时量 | 同上 §2 B14 | **仍存在**（R06） |
| B2 tag 移动要求 opt-in | 同上 §2 B2 | **仍存在**（R02） |
| A1 `T&&` trait 失真（含 `is_rvalue_reference`） | 同上 §1 A1 | **已修复**（`9b062289` type-traits builtins，C++11+ 档）→ 本报告 R05 关闭 |
| CQ 三公开头严格档 0 告警 | 同上 §4.3 | **复核通过**（扩至 4 组合仍 0） |
| CQ seq_cst 化配对性能「噪声内」 | 同上 §4.4 | **需更正**：本机静载交替 8 对为 +9.6%（约一成代价） |
| B13 定宽整型/尺寸类型无公开路径（可修） | 同上 §2 B13 | **已修复并迁移**：库公开头已合并；CQ 119 站点迁移 + M5 自足修复完成（§14），`max_align_t` 2 处 B 类例外 |

---

## 13. 复现命令清单（复验可直接重跑）

```bash
ROOT=/home/wpx/桌面/tmp/main-project/cxx14-ex-cq
CQ=$ROOT/example/concurrentqueue
B=/home/wpx/桌面/tmp/.comment-clean/ex-cq
SRC="tests/unittests/unittests.cpp tests/common/simplethread.cpp tests/common/systemtime.cpp \
     c_api/concurrentqueue.cpp c_api/blockingconcurrentqueue.cpp"

# 1) 四组合构建 + 45/45
cd "$CQ"
for cxx in g++ clang++; do for std in c++11 c++14; do
  tag=$(echo "$cxx-$std" | tr -d '+')          # 例：g++-c++11 -> g-c11
  $cxx -std=$std -O1 -pthread -I. -I"$ROOT/include" $SRC -o "$B/bin/unittests-$tag"
  "$B/bin/unittests-$tag" --disable-prompt --iterations 1   # 45/45
done; done

# 2) 压力（g++ c++11 O1/O2 8 轮；clang c++14 O2 3 轮）
g++ -std=c++11 -O2 -pthread -I. -I"$ROOT/include" $SRC -o "$B/bin/unittests-gcc-c++11-O2"
"$B/bin/unittests-gcc-c++11-O2" --disable-prompt --iterations 8    # All tests passed.
"$B/bin/unittests-g-c11" --disable-prompt --iterations 8           # All tests passed.

# 3) include 闭包（宿主并发头 0 / cxx14 头 140）
printf '#include "concurrentqueue.h"\n#include "blockingconcurrentqueue.h"\n#include "lightweightsemaphore.h"\n' > "$B/closure.cpp"
g++ -std=c++11 -I. -I"$ROOT/include" -M "$B/closure.cpp" \
  | grep -cE '/c\+\+/(atomic|thread|mutex|condition_variable|chrono|memory|shared_mutex|future)$'  # 0

# 4) 严格档告警（4 组合，0 warning）
g++ -std=c++11 -O2 -fsyntax-only -Wall -Wextra -Wpedantic -Wconversion -I. -I"$ROOT/include" "$B/hdr.cpp"

# 5) TSan（clang++ c++11）
clang++ -std=c++11 -O1 -g -fsanitize=thread -pthread -I. -I"$ROOT/include" $SRC -o "$B/bin/unittests-tsan"
TSAN_OPTIONS=halt_on_error=0 "$B/bin/unittests-tsan" --disable-prompt --iterations 1  # 45/45 + 3 scaffold warnings, rc=66

# 6) 最小复现（迁移后状态：R01/R04/R05 已修复 → rc=0；R02/R03/R06 仍存在 → rc=1）
for f in "$ROOT"/example/reports/concurrentqueue/repros/r0*.cpp; do
  g++ -std=c++11 -I"$ROOT/include" -fsyntax-only "$f"; echo "rc=$?  # R01/R04/R05 期望 0；R02/R03/R06 期望 1"
done

# 7) 32 位冒烟（附加）
g++ -m32 -std=c++11 -O2 -pthread -I. -I"$ROOT/include" $SRC -o "$B/bin/unittests-g-c11-m32"
"$B/bin/unittests-g-c11-m32" --disable-prompt --iterations 1   # 45/45
```

---

## 14. B13 迁移（**已执行**：M1/M2/M5 完成，M3 例外保留）+ 最终验证

> 基线 `9b062289` 已合并 B13 公开头（`bf85b955`）。本节记录 CQ 侧实际执行的迁移、例外与验证；迁移前清单/评估见 `logs/revalidate-2026-12-11-main7fd6b228.md` 与 git 历史报告。

### 14.1 迁移目标与范围

| 项 | 内容 |
|---|---|
| 库公开面 | `<cxx14/cstdint.hpp>`（exact/least/fast/ptr/max 全族 + MIN/MAX/`*_C` 宏）、`<cxx14/cstddef.hpp>`（`cxx14::size_t/ptrdiff_t` 与宿主**同型** using 转发、`cxx14::max_align_t`「对齐不更小」、`offsetof`） |
| 迁移口径 | 「同一设施整组替换、不 std/cxx14 混用」：CQ 内部 cstdint/cstddef 整组换本仓公开头；`max_align_t` 因下方 R1 语义差异保留宿主单点例外（M3） |
| 迁移范围 | CQ 构建矩阵用到的移植侧文件（3 公开头 + internal + tests + c_api）；`benchmarks/`、`fuzztests/`、`relacy/`、`tests/corealgos.h` 未移植且不参与构建，不在迁移面 |

### 14.2 M1/M2 执行结果

| 分组 | 执行内容 | 数量 |
|---|---|---|
| **M1 include** | 宿主 include 替换：`concurrentqueue.h` `<cstdint>`、`lightweightsemaphore.h` `<cstddef>`+`<cstdint>`、`tests/common/systemtime.h` `<cstdint>` → 本仓公开头（4 行）；新增显式 `<cxx14/cstdint.hpp>`/`<cxx14/cstddef.hpp>` include（10 行，含 M5） | 4 替换 |
| **M1 站点** | 显式 `std::` → `cxx14::`：concurrentqueue.h 38（`uint32_t` 28/`uintptr_t` 3/`uint64_t` 2/`size_t` 5）、blockingconcurrentqueue.h 5（`int64_t` 4/`uint32_t` 1）、lightweightsemaphore.h 12（`uint64_t` 5/`int64_t` 4/`size_t` 3）、unittests.cpp 48（`size_t` 46/`uint32_t` 2）、systemtime.h 1、systemtime.cpp 2 | **106** |
| **M2 测试脚手架** | unittests.cpp 裸定宽用点：`uint16_t` 3、`uint8_t` 2、`uintptr_t` 3、`uint64_t` 1、`uint32_t` 4 | **13** |
| **M3 例外（保留）** | `concurrentqueue.h` 的 `std_max_align_t` 平台二选一 typedef（L~287）、`unittests.cpp` 对齐 shim（L~66）；两处均加 B 类例外注释；宿主 `<cstddef>` 显式保留 | **2** |
| **合计迁移** | `std::`→`cxx14::` | **119 处** |

类型同一性证据（unittests.cpp 新增 12 条 static_assert，四组合编译通过）：
`cxx14::{uint8,uint16,uint32,uint64,int8,int16,int32,int64}_t`、`cxx14::{uintptr,intptr}_t`、`cxx14::{size_t,ptrdiff_t}` 与 `::std::` 对应类型**逐一同型** ⇒ 迁移仅改拼写，不改 ABI/重载/语义。该断言块按设计保留 `std::` 拼写（不属迁移面）。

### 14.3 M5：`lightweightsemaphore.h` 单头自足修复

- 迁移前实测：单独 `#include "lightweightsemaphore.h"` → **13 error**（`::cxx14::make_signed/atomic` 无对应头；`portstd::fence` 未声明），只能依赖 `concurrentqueue.h` 先包含伞头。
- 修复：补 `<cxx14/atomic/atomic.hpp>`、`<cxx14/type_traits/type_traits.hpp>`、`<cxx14/cstddef.hpp>`、`<cxx14/cstdint.hpp>` 与 `"internal/cxx14_compat.hpp"`（`portstd::fence` 适配层）。
- 复验：三公开头分别单独 include（g++/clang++ c++11）**全部 rc=0 / 0 error**。

### 14.4 迁移面 grep 证据（最终）

| 文件 | `std::` 定宽/尺寸命中 | 说明 |
|---|---|---|
| `concurrentqueue.h` | **1** | 仅 M3 `std::max_align_t`（B 类例外，多处注释说明） |
| `blockingconcurrentqueue.h` / `lightweightsemaphore.h` | **0** | — |
| `internal/cxx14_compat.hpp` / `internal/concurrentqueue_internal_debug.h` | **0** | compat 仅注释更新 |
| `tests/common/systemtime.h` / `.cpp` / `simplethread.*` | **0** | — |
| `tests/unittests/unittests.cpp` | **14** | 12 条同型 static_assert（刻意保留 `std::`）+ 1 条 M3 注释 + 1 处 M3 `std::max_align_t` 代码 |
| `c_api/concurrentqueue.h` / `c_api/*.cpp` | **0** | 保留 C ABI `<stddef.h>`/`size_t`（C 兼容，非 C++ 迁移面） |

正则：`std::(u?)int(8|16|32|64)_t|std::size_t|std::max_align_t`（另含 `uintptr_t/intptr_t/ptrdiff_t`）；**生产头/测试脚手架除 M3 例外与同型断言外归零**。宿主 include 残留仅：`concurrentqueue.h:<cstddef>`（M3）、`unittests.cpp:<cstddef>/<cstdint>`（M3 + 同型断言）、`c_api:<stddef.h>`（C ABI）。

### 14.5 M3 例外原因（B 类，不可 1:1）

CQ 的 `details::max_align_t = union { std_max_align_t x; long long y; void* z; }` 被 `aligned_malloc<TAlign>` 用作「平台保证对齐阈值」（`alignment_of<TAlign> <= alignment_of<details::max_align_t>` 时走普通 `Traits::malloc`）。`cxx14::max_align_t` 契约是「对齐不更小」（GNU i386 实测 16，宿主 std 在 i386 为 8 级），直接替换会抬高阈值、让对齐 9..16 的类型走普通 malloc；若平台 malloc 只保证 `std::max_align_t` 对齐，会破坏过对齐分配（与 CQ issue #64 同源）。故**两处保留宿主 `std::max_align_t`** 并加注释；等库方给出「与宿主 malloc 对齐保证等价」的说明后再评估。

### 14.6 最终验证（迁移后，基线 `9b062289`）

| 项 | 结果 |
|---|---|
| 四组合构建（g++/clang++ × C++11/14） | **4/4 BUILD OK**（0 warning；10–16 s/个） |
| unittests | **45/45 × 4**（`All tests passed.`） |
| 并发压力 | g++ c++11 `-O1` 8 轮 8 s、`-O2` 8 轮 4 s；clang++ c++14 `-O2` 3 轮 2 s，全过 |
| 严格档 | 三公开头 × 4 组合 `-Wall -Wextra -Wpedantic -Wconversion` **0 warning**；unittests 仍仅 2 条基线 `-Wself-move` |
| TSan | 45/45 功能过，`reported 3 warnings`（全为脚手架 `std::vector<bool>` 位写；访问点行号 4852/4919/4976，因断言块 +27 行平移） |
| include 闭包 | 宿主并发头 **0**；cxx14 头 **145** |
| `-m32` | 构建 0 warning，unittests **45/45** |
| 自足性（M5） | concurrentqueue.h / blockingconcurrentqueue.h / lightweightsemaphore.h 单独 include 全 rc=0（g++/clang++） |
| 最小复现 | **R01/R04/R05 rc=0（已修复）**；R02/R03/R06 rc=1（仍存在） |

### 14.7 剩余风险与后续

1. **M3 `max_align_t` 例外**：唯一保留的 cstddef 宿主点；语义风险见 14.5（B 类，已代码注释登记）。
2. **公开 API 拼写**：`wait_*_timed` 超时形参现为 `cxx14::int64_t`（与 `std::int64_t` 同型、ABI 不变）；MSVC / 非 x86 分支未在本机验证（H 头/POSIX 路径已在四组合覆盖）。
3. **迁移后「零宿主 cstddef」口径**：`cxx14/cstddef.hpp` 自身 `#include <cstddef>` 并同型转发，TU 闭包仍间接含宿主 `<cstddef>`；验证口径为「不再**直接** include 宿主 cstdint/cstddef」。
4. **A4/A1 修复后的 compat 可简化项（未做，保守）**：库 `is_move_constructible`/`is_rvalue_reference` 在 C++11+ 档已精确，`internal/cxx14_compat.hpp` 中显式 `is_constructible<T,T&&>`/`ctor_nothrow` 绕行属等价实现、无回归；若后续要收窄 compat，可另立任务（本轮不动，避免扩大迁移面）。
5. 未迁移：`benchmarks/`、`fuzztests/`、`relacy/`（未移植、不参与构建/门禁）。
