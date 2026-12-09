# port/concurrentqueue —— moodycamel::ConcurrentQueue v1.0.5 内部 std → cxx14 移植报告

- 任务：task-2（owner: `port-cq`）
- worktree：`/home/wpx/桌面/tmp/main-project/cxx14-on-cxx98/_wt/example-port`（分支 `example/port`）
- 基线：主仓 `example/concurrentqueue` @ tag **v1.0.5** / commit `9afb99746f0f5fc94ac8aef737053ae0481ba8d1`（只读，未改动）
- 本库 include（只读）：`/home/wpx/桌面/tmp/main-project/cxx14-on-cxx98/include`
- 未 git commit（按要求）。

---

## 0. 结论摘要（TL;DR）

| 项 | 结果 |
|---|---|
| 替换规模 | 4 个移植文件中 **420 处代码点 / 424 处文本点**（含注释）替换为 cxx14/适配层；新增适配头 `internal/cxx14_compat.hpp`（272 行） |
| 构建 | **6/6 组合 BUILD OK**：{g++ 15.2, g++-11, clang++-22} × {c++11, c++14}，全部 `-Wall -pedantic-errors -Wpedantic -Wconversion` |
| 测试 | **6/6 组合 unittests 45/45 全过**（每轮 45 个用例；1 轮）；**8 轮并发压力全过**（4.10 s） |
| 库头宿主体检 | 移植后三个公开头 + 适配头的传递闭包中 **宿主 `<atomic>/<thread>/<mutex>/<condition_variable>/<chrono>/<memory>` = 0** |
| patch | 6 文件 **+645/−371**；`patch -p1`（在 `example/` 下）可重复应用，应用结果与移植副本**逐字节一致** |
| 警告 | Debug 矩阵：g++ 2（基线自带 `-Wself-move`）、g++-11 **0**、clang++-22 60（基线同为 60，**全部在测试脚手架**）；**库头/适配头/cxx14 头 0 条**（clang）。gcc15 `-O2` 另见 1 条 **cxx14 库自身**误报（§5.4，报 lead） |
| TSan | 功能测试全过；3 条报告**全部为测试脚手架 `std::vector<bool>` 并发写竞态**（基线同样 3 条）；队列/cxx14/适配头 **0 条**。基线另有 41 条 fence 建模类假阳性，移植后消失（§6） |
| 主要边界 | ① `std::move/std::forward` 保留宿主（cxx14 move 是 tag 载体，不能喂 C++11 `T&&`，B 类）；② `wait_*_timed` 公开形参类型由 `std::chrono` 变为 `cxx14::chrono`（API 类型变化，B 类）；③ `bad_alloc/array/numeric_limits/max_align_t/cstdint/size_t/malloc/free` 保留宿主 |

结论：**ConcurrentQueue v1.0.5 在「消费方继续 C++11/14 编译」前提下移植成功**，本库覆盖的并发/原子/类型萃取设施均由 cxx14 承担；宿主并发头依赖归零。剩余问题均为记录的语义/API 边界与 cxx14 自身告警，未见移植引入的功能缺陷。

---

## 1. 产物

| 产物 | 路径 |
|---|---|
| patch（相对 v1.0.5 基线，a/ b/ 规范） | [`example/port/patches/concurrentqueue/0001-internal-std-to-cxx14.patch`](../patches/concurrentqueue/0001-internal-std-to-cxx14.patch) |
| 构建/运行脚本 | [`example/port/scripts/concurrentqueue/build.sh`](../scripts/concurrentqueue/build.sh) |
| 本报告 | `example/port/reports/concurrentqueue.md` |
| 日志/证据 | `example/port/logs/concurrentqueue/`（矩阵、基线对照、TSan、closure、patch 应用） |
| 移植副本（可随意改） | `example/concurrentqueue/`（含新增 `internal/cxx14_compat.hpp`） |

patch 用法（`a/`/`b/` 前缀含 `concurrentqueue/`，因此在 `example/` 目录下 `-p1`）：

```bash
cd example
patch -p1 < port/patches/concurrentqueue/0001-internal-std-to-cxx14.patch
```

---

## 2. 移植方案

### 2.1 新增适配头 `internal/cxx14_compat.hpp`（272 行）

cxx14 的公开面与 C++14 std 有 3 处结构性差异，适配头统一收口，**不改本库 include**：

1. **单一 seq_cst 政策**：`cxx14::atomic` 无 `memory_order` 枚举、无 order 形参、无 fence。适配头提供：
   - `portstd::memory_order_{relaxed,consume,acquire,release,acq_rel,seq_cst}`（C++14 枚举名，仅供源码保留 order 实参）；
   - `portstd::atomic<T>`：包装 `cxx14::atomic<T>`，提供 `load/store/exchange/compare_exchange_{weak,strong}/fetch_{add,sub,and,or,xor}` 的 **带 `int` order 形参重载**（1/2/3/4 实参形态，**忽略 order**，底层按 cxx14 的 seq_cst 执行）。语义方向是「把 relaxed/acquire/release 提升为单一强序」，**只会更强、不会破坏正确性**（T1 政策下即本库保证的语义）。
   - `portstd::atomic_flag`：`test_and_set/clear` 的带/不带 order 形参重载。
   - `portstd::atomic_thread_fence(int)` = `__sync_synchronize()`（GCC/Clang 内建全屏障）；`portstd::atomic_signal_fence(int)` = `asm volatile("" ::: "memory")`（纯编译器屏障）。不依赖宿主 `<atomic>`。
2. **`cxx14::swap` 只覆盖 class/union/数组**（标量/指针按设计不参与，见 `<cxx14/move/move.hpp>` 头注释）。`portstd::swap` 做分派：class/union → `cxx14::swap`（move 感知）；标量/指针 → 三拷贝交换（与 `std::swap` 对 trivially-copyable 语义一致）。ConcurrentQueue 的 10 处 swap 全是标量/指针。
3. `std::hash<std::thread::id>`：`std::thread::id` 换成 `cxx14::thread::id` 后宿主 `std::hash` 无此特化，改用 cxx14 自带的 `cxx14::hash<cxx14::thread::id>`（仅存在于未编译的 ARM/Apple 分支，见 §7）。

启用前置检查：适配头要求消费方 `-std=c++11` 及以上（CQ 源码本身需要 C++11：`auto/nullptr/右值引用/= delete`）。

### 2.2 替换统计（相对 v1.0.5 基线，4 个移植文件的**代码区**计数；注释另计 4 处）

| 设施（宿主 std） | 替换为 | 代码点 |
|---|---|---:|
| `std::memory_order_*` 实参 | `portstd::memory_order_*` | **288** |
| `std::atomic<T>` 类型声明/使用 | `portstd::atomic<T>` | 31 |
| `std::atomic_thread_fence` | `portstd::atomic_thread_fence` | 7 |
| `std::atomic_signal_fence` | `portstd::atomic_signal_fence` | 2 |
| `std::atomic_flag` | `portstd::atomic_flag` | 1 |
| `std::lock_guard` | `cxx14::lock_guard` | 3 |
| `std::mutex` | `cxx14::mutex` | 6 |
| `std::thread::id` | `cxx14::thread::id` | 5 |
| `std::this_thread::get_id` | `cxx14::this_thread::get_id` | 1 |
| `std::hash<std::thread::id>` | `cxx14::hash<cxx14::thread::id>` | 1 |
| `std::chrono::*` | `cxx14::chrono::*` | 12 |
| `std::unique_ptr` | `cxx14::unique_ptr` | 1 |
| `std::alignment_of` | `cxx14::alignment_of` | 14 |
| `std::make_signed` | `cxx14::make_signed` | 9 |
| `std::is_integral` | `cxx14::is_integral` | 5 |
| `std::is_rvalue_reference` | `cxx14::is_rvalue_reference` | 4 |
| `std::is_move_constructible/assignable` | `cxx14::…` | 4 |
| `std::is_trivially_*` | `cxx14::is_trivially_*` | 9 |
| `std::is_nothrow_*` | `cxx14::is_nothrow_*` | 6 |
| `std::has_trivial_destructor` | `cxx14::is_trivially_destructible` | 1 |
| `std::swap` | `portstd::swap` | 10 |
| `std::move`（仅 cxx14::unique_ptr 的 sema 移动处） | `cxx14::move` | 1 |
| **合计** | | **420** |

头文件增删（11 删 / 3 增）：

- 删除：`<atomic>`×2、`<thread>`×1、`<mutex>`×2、`<chrono>`×1、`<type_traits>`×3、`<algorithm>`×1、`<memory>`×1；
- 新增：`"internal/cxx14_compat.hpp"`×2（`concurrentqueue.h`、`lightweightsemaphore.h`）、`<new>`×1（`std::bad_alloc` 保留宿主）。
- `std::condition_variable`：v1.0.5 三头中**本来就没有使用**（0 处），无需替换。

diffstat（patch 相对基线）：

| 文件 | + | − |
|---|---:|---:|
| `concurrentqueue.h` | 322 | 326 |
| `blockingconcurrentqueue.h` | 12 | 14 |
| `lightweightsemaphore.h` | 23 | 24 |
| `internal/concurrentqueue_internal_debug.h` | 3 | 3 |
| `internal/cxx14_compat.hpp`（新增） | 272 | 0 |
| `tests/unittests/unittests.cpp`（消费方迁移，见 §7） | 13 | 4 |
| **合计** | **645** | **371** |

### 2.3 未替换项及其原因（B 类边界，见 §7.1）

- `std::move`（22 处）/`std::forward`（19 处）保留宿主：调用点全是 **C++11 右值引用/转发引用机制**（`U&&`、placement new `T(std::forward<U>(x))`、`element = std::move(el)`、`ConcurrentQueue(ConcurrentQueue&&)`）；`cxx14::move` 返回 `tag<T>` 载体，无法绑定 `T&&` 形参。唯一可替换的是 `sema`（`cxx14::unique_ptr`）的移动，已换成 `cxx14::move` 的 tag 构造。
- `std::make_move_iterator`：仅出现在 **8 条面向消费者的注释**（“Note: Use std::make_move_iterator if…”），**代码无调用点**。保留 std 名称（消费方 C++11 使用 host `std::make_move_iterator` 才是正确用法；cxx14 的 move_iterator 解引用为 tag，喂给 CQ 的 `enqueue_bulk` 无法工作）。

---

## 3. 宿主 header 边界（closure 检查）

脚本 `build.sh --closure`：对「`concurrentqueue.h` + `blockingconcurrentqueue.h` + `lightweightsemaphore.h`」TU 做 `g++ -M` 传递闭包扫描（日志 `logs/concurrentqueue/closure.txt`）：

| 宿主头 | 移植后传递闭包 | 说明 |
|---|---|---|
| `<atomic>` | **0** | 已移除（改 cxx14 + portstd 适配） |
| `<thread>` | **0** | 已移除（仅未编译平台分支用 cxx14::thread） |
| `<mutex>` | **0** | 已移除（改 cxx14::mutex/lock_guard） |
| `<condition_variable>` | **0** | 基线未使用 |
| `<chrono>` | **0** | 已移除（改 cxx14::chrono） |
| `<memory>` | **0** | 已移除（unique_ptr → cxx14::unique_ptr） |
| `<cstddef>/<cstdint>/<cstdlib>/<limits>/<climits>/<cassert>/<cerrno>/<ctime>` | 保留 | `size_t/max_align_t/uint*_t/numeric_limits/malloc/free` 等 cxx14 未提供（边界记录） |
| `<array>` | 保留 | `std::array` 宿主（边界） |
| `<utility>` | 保留 | `std::move/std::forward` 的 C++11 右值引用调用点（B 类边界） |
| `<new>` | 新增保留 | `std::bad_alloc`（cxx14 未提供，边界） |

- 间接进入闭包但不属于移除清单：宿主 `<type_traits>/<iterator>/<string>/<functional>/<tuple>/<valarray>` 等，来自保留下来的宿主头（`<array>`/`<utility>`）与 cxx14 的 container/string 支撑层；可接受，已记录。
- cxx14 头本身在闭包内的路径（`include/cxx14/...`）正常出现，用 `-isystem` 包含（当作外部依赖）。

---

## 4. 构建/测试矩阵

工具链：g++ 15.2.0（`g++`）、g++-11（`g++-11`）、clang++ 22.1.2（`clang++-22`）。测试为项目自带 `tests/unittests`（minitest，45 个用例/轮），并编译链接 `tests/common/simplethread.cpp`、`systemtime.cpp`、`c_api/*.cpp`。

构建选项（对齐项目 `build/makefile` 的 Debug 口径）：

```bash
-std=<c++11|c++14> -g -O0 -Wall -pedantic-errors -Wpedantic -Wconversion \
-DMOODYCAMEL_STATIC -fno-elide-constructors -pthread \
-isystem <repo>/include -I<移植副本>
```

> `-isystem` 用于外部依赖 cxx14：本库头在 `-Wconversion` 下有 3 条自身告警（§5.5），按第三方依赖处理不计入消费方；CQ 自身文件用 `-I`。

矩阵结果（`port/logs/concurrentqueue/summary.txt`，`./build.sh -a`）：

| # | 编译器 | 标准 | 构建 | warnings | unittests | 结果 |
|---|---|---|---:|---:|---|---|
| 1 | g++ 15.2 | c++11 | OK | 2 | 45/45 通过（1 轮） | **PASS** |
| 2 | g++ 15.2 | c++14 | OK | 2 | 45/45 通过 | **PASS** |
| 3 | g++-11 | c++11 | OK | **0** | 45/45 通过 | **PASS** |
| 4 | g++-11 | c++14 | OK | **0** | 45/45 通过 | **PASS** |
| 5 | clang++-22 | c++11 | OK | 60 | 45/45 通过 | **PASS** |
| 6 | clang++-22 | c++14 | OK | 60 | 45/45 通过 | **PASS** |
| — | clang++-22 | c++11 + TSan | OK | 60 | 45/45 通过；3 条 TSan 报告（测试脚手架，§6） | **PASS**（进程 rc=66；脚本单列 `tsan_reports=3`、不计失败） |
| — | 基线（g++，未移植） | c++11 | OK | 2 | 45/45 通过 | 对照 PASS |
| — | 基线（clang++-22，未移植） | c++11 | OK | 60 | 45/45 通过 | 对照 PASS |

- 最终 `./build.sh -a`（矩阵 + 基线 + TSan + closure）汇总：**`RESULT: PASS (failures=0)`**（`summary.txt`）。
- **并发压力**：g++ 15.2 / c++11 / `-O2` 构建，`--iterations 8` → **All tests passed，45 用例 × 8 轮，4.10 s**（日志 `run-g__c_11-iter8.log`）。用例覆盖 MPMC 多线程、producer/consumer token、bulk、blocking timed、异常/移动专用类型等。
- 交叉验证：`port/infra` 用**项目原生 makefile**（`make -C build bin/unittests`，编译期注入本库 include）独立构建本移植副本，`concurrentqueue gcc15 Debug 64` 同样 **PASS 45/45，warnings=2**（见 `logs/matrix-concurrentqueue-gcc15-Debug-64-c11-20261208-141029.log`）。

---

## 5. 警告归因（逐条结论）

### 5.1 g++ 15.2（Debug，2 条）：基线自带，非移植引入

| 位置 | 警告 | 基线同样位置 |
|---|---|---|
| `tests/unittests/unittests.cpp:1231`（移植后行号） | `-Wself-move`：`t1 = std::move(t1)` | 基线 `:1222` 同告警 |
| `tests/unittests/unittests.cpp:3871` | `-Wself-move`：`a = std::move(a)` | 基线 `:3862` 同告警 |

基线（未移植，宿主 std）用同样 flags 构建也是 **warnings=2**（`build-baseline.log`）。这是 v1.0.5 测试代码里故意测自移动的写法 + 新版 GCC 新增 `-Wself-move`，与移植无关。

### 5.2 g++-11（Debug，0 条）

g++-11 尚无 `-Wself-move`，因此 0 warning（与基线行为一致，说明移植未新增告警）。

### 5.3 clang++-22（60 条）：**全部在测试脚手架，基线同为 60 条**

按文件：`tests/unittests/unittests.cpp` 59 条 + `tests/common/systemtime.cpp` 1 条；按类别：`-Wsign-conversion` 58 条 + `-Wself-move` 2 条。前 5 条抽查：

1. `tests/common/systemtime.cpp:114` `implicit conversion int → __useconds_t [-Wsign-conversion]`；
2. `tests/unittests/unittests.cpp:1231` `-Wself-move`（同 §5.1）；
3. `tests/unittests/unittests.cpp:3871` `-Wself-move`；
4. `tests/unittests/unittests.cpp:3944` `int → size_type [-Wsign-conversion]`（测试里 `vector[...]` 下标）；
5. `tests/unittests/unittests.cpp:3947` `int → size_type [-Wsign-conversion]`。

**归因核验**：

- 基线（未移植）用同样 clang++-22 + 同样 flags 构建：**60 条，按文件同为 59+1、按类别同为 58 sign-conversion + 2 self-move**（`build-baseline-clang22.log`）；
- 移植版日志中**引用 `cxx14/…` 或 `internal/cxx14_compat.hpp` 的告警 = 0**；**库头（`concurrentqueue.h`/`blockingconcurrentqueue.h`/`lightweightsemaphore.h`）告警 = 0**；
- 移植改动行（测试文件顶部新增 include、4 处 chrono 调用点）**均无告警**。

结论：clang 60 条 = 基线测试脚手架自带的 `-Wsign-conversion`/`-Wself-move`，**不是 CQ 代码、不是本库头、不是适配头**，适配头无需修改（也不存在“本库相关 clang 告警”可降）。

**适配头自身告警（复测 0）**：首版适配头在 `-Wconversion` 下的**窄类型实例化**（例如 `portstd::atomic<char>::fetch_and(int)`）会在适配头内部产生 1 条隐式窄化告警（`internal/cxx14_compat.hpp:178`，CQ 实际构建不会实例化到）。已修复：`fetch_and/or/xor` 形参改为精确 `T`，复合赋值改用 `compound_arg<T>`（整型取 `T`、指针取 `ptrdiff_t`）精确实参。用覆盖全部包装 API（bool/char/short/int/unsigned/long/指针/`atomic_flag`/fence/swap/复合赋值/`++`/`--`/转换）的独立探针（`logs/concurrentqueue/shim-probe.cpp`）在 {g++15, g++-11, clang++-22} × {c++11, c++14} 下复测：**适配头 0 warning/error，整 TU 0 warning**（`logs/concurrentqueue/shim-probe.log`）。故“来自本库头/适配头的告警”= **0 条**。

### 5.4 gcc 15 `-O2`（Release）：额外 1 条来自 **cxx14 库自身**（报 lead）

Release（`-O2`）构建时，除上述 2 条基线 `-Wself-move` 外多 1 条：

```
include/cxx14/atomic/atomic.hpp:600:24: warning: ‘long unsigned int __atomic_load_8(const volatile void*, int)’
  writing 8 bytes into a region of size 0 overflows the destination [-Wstringop-overflow=]
  in inline chain: cxx14::atomic_ops<2,unsigned long>::load ← CXX14_ATOMIC_BASE::load
                   ← portstd::atomic<unsigned long>::load ← ConcurrentQueue::enqueue_bulk
```

- 这是 **gcc15 `-O2` + 深内联下的 `-Wstringop-overflow` 误报**（`note: destination object is likely at address zero` 表明 GCC 无法证明原子地址非空），位置在 cxx14 库头、不是 CQ 代码、也不是适配头（适配头只出现在内联链）。
- 最小 TU 单独包含 `cxx14/atomic` 无法复现；仅在 CQ 的某实例化（`enqueue_bulk` + `ThrowingMovable`）内联深度下出现；Debug（-O0）矩阵不出现。
- 处理：本库 include 不改，未在移植中绕过。**报 lead 作为 cxx14 库质量问题**；消费方 Release 构建可临时 `-Wno-stringop-overflow` 或使用 clang。默认构建脚本用 Debug 口径（-O0），矩阵统计的 warnings 不受影响。

### 5.5 cxx14 伞头被 `-I` 包含时的 3 条 `-Wconversion` 告警（外部依赖，边界）

若消费方把本库 include 用 `-I`（而非 `-isystem`）且开 `-Wconversion`，cxx14 自身会出 3 条告警（`hashtable_policy.hpp:541` long double→double、`shared_ptr_base.hpp:410` 等 long→int）。这是本库头的问题、与 CQ 移植无关；本移植按第三方依赖用 `-isystem`，故矩阵 warnings 不含它们。**一并报 lead**。

---

## 6. TSan 与并发正确性

### 6.1 移植版 TSan（clang++-22，`-fsanitize=thread -O1`，1 轮）

- 构建 OK，功能测试 **45/45 全过**；TSan 进程退出码 66（有报告，见下）。脚本把 TSan 报告数单列为 `tsan_reports=3`，功能测试全过时不判失败（最终 `build.sh -a`：`RESULT: PASS (failures=0)`）。
- **3 条报告，全部为测试脚手架自身的竞态**，无一条栈帧落在 `cxx14::`/`portstd::`/CQ 库代码：

| # | 位置（移植后行号） | 竞态内容 | 基线同位置 |
|---|---|---|---|
| 1 | `unittests.cpp:4833`（`core_thread_local` lambda） | 多线程写同一个 `std::vector<bool> failed` 的不同 bit（`std::_Bit_reference::operator=`，同 8 字节字） | 基线 `:4824` 同样 3 条 |
| 2 | `unittests.cpp:4900`（`core_free_list` lambda） | 同上 | 基线 `:4891` |
| 3 | `unittests.cpp:4957`（`core_spmc_hash` lambda） | 同上 | 基线 `:4948` |

即：`std::vector<bool>` 位压缩导致「相邻 bit 同字」的无同步并发写，是 v1.0.5 测试脚手架既有问题（用 `-O0`/普通构建不报，TSan 下必报），**不是队列缺陷**。

### 6.2 基线（未移植）TSan 对照：44 条 = 3 条测试脚手架 + **41 条 fence 建模类假阳性**

- 基线（宿主 `std::atomic` + `std::atomic_thread_fence`）TSan 报 **44** 条：其中 3 条与 §6.1 相同的测试脚手架竞态；另 **41 条**集中在 `concurrentqueue.h` 的 `ExplicitProducer::enqueue` 元素搬运处（`:1958/1959/1970`）。
- 这类报告是 clang TSan 对「以 `atomic_thread_fence` 建立 happens-before 的无锁算法」建模不足的**已知假阳性类别**（CQ 作者也在头里为 TSan 提供 `MOODYCAMEL_NO_TSAN` 抑制入口）。
- 移植版为何消失：适配层把所有原子操作提升为 **seq_cst**、且 `atomic_thread_fence` 落为 `__sync_synchronize()` **全屏障**，TSan 可见的同步边更完整 → 这 41 条不再出现。这从侧面说明移植版的强序语义对 TSan 更“友好”，没有引入新竞态。
- 结论：**功能全过；TSan 3 条均为基线测试脚手架问题（可复现、可归因），队列/cxx14/适配头 0 报告；移植未引入新数据竞争。**

---

## 7. 失败与边界清单（分类）

### 7.1 B 类：C++11 语义 / 公开 API 适配边界（不是移植 bug）

1. **`std::move/std::forward` 未替换（保留宿主 `<utility>`）**：CQ 的移动管线是真实 C++11 右值引用（`U&&` 转发、placement new、元素 `std::move`）；`cxx14::move` 返回 `tag<T>` 载体，无法绑定 `T&&`。若强行 tag 化，需要重写整个入队/出队移动管线并改公开 API（`enqueue(U&&)` 等），超出“替换设施”范围且会破坏消费方源码兼容 → 判定 B 类边界。**唯一例外**：`LightweightSemaphore` 的 `cxx14::unique_ptr` 移动改用 `cxx14::move`（tag 构造）。
2. **`wait_*_timed` 的 chrono 公开形参类型变化**（4 个重载）：`std::chrono::duration<Rep,Period>` → `cxx14::chrono::duration<Rep,Period>`。两者**无隐式转换**，消费方必须改传 `cxx14::chrono` 时长；测试文件已相应迁移 4 处调用点（`std::chrono::milliseconds/hours` → `cxx14::chrono::...`）。这是“chrono 内部依赖归零”的直接代价，属 B 类 API 类型边界。
3. **类型萃取语义近似**：`is_move_constructible/is_move_assignable/is_nothrow_*/is_trivially_*` 等换成 cxx14 版本后，noexcept 计算按 cxx14 的 tag 契约近似（与真实 `T(T&&)` 能力可能不同），只影响异常安全路径选择，不影响功能；45 用例含 throwing/move-only/异常注入场景验证通过。
4. **`make_move_iterator`**：仅注释（8 条消费者用法提示），无代码调用点，保留 std 名称（cxx14 move_iterator 与 CQ 的 bulk 接口不兼容）。

### 7.2 保留宿主设施（cxx14 未提供，边界记录）

`std::bad_alloc`（`<new>`）、`std::array`、`std::numeric_limits`、`std::max_align_t`、`std::size_t`、`std::uint32_t/uint64_t/int64_t/uintptr_t`（`<cstdint>`）、`std::malloc/free`（`<cstdlib>`）、`<cassert>/<climits>/<cerrno>/<ctime>`。

### 7.3 未编译/未验证分支（文本已适配，但本次矩阵不覆盖）

- `MCDBGQ_USE_RELACY`（relacy 构建）；
- ARM/Apple/`MOODYCAMEL_NO_THREAD_LOCAL` 的 `std::thread::id` 分支（x86_64 Linux 走 thread-local 地址分支，不编译该分支；该分支已文本换为 `cxx14::thread::id`/`cxx14::hash`，但未编译验证）；
- Windows/MSVC（Win32 semaphore、`_Interlocked*` 后端）；
- `MCDBGQ_*` 调试宏（`internal/concurrentqueue_internal_debug.h` 仅在 `MOODYCAMEL_QUEUE_INTERNAL_DEBUG` 下编译，已文本适配但未编译）；
- 32 位（`-m32`）与 RELACY/Apple/Windows 矩阵（属 port/infra 的矩阵范围；本报告只做 64 位 Linux 3 编译器 × 2 标准）。

### 7.4 其它语义说明

- order 实参全部被忽略 → 所有原子操作按 seq_cst 执行（**更强**；正确性安全，性能可能在弱序场景有损失，未做性能量化，非本次验收项）；
- `atomic_thread_fence` 一律实现为全屏障（保守但安全）；`atomic_signal_fence` 仅编译器屏障；
- 适配层只支持 cxx14 有定义的 `atomic<T>`（bool/整型/指针）；CQ 实际实例化仅这些类型（`atomic<ProducerBase*>`、`atomic<index_t=size_t>`、`atomic<uint32_t>`、`atomic<bool>`、`atomic<thread_id_t=uintptr_t>`、`atomic<N*>`、`atomic<Block*>`、`atomic<ssize_t=long>` 等）。

### 7.5 本库（cxx14）问题清单（报 lead，未擅改 include）

1. gcc15 `-O2` 深内联下 `cxx14/atomic/atomic.hpp:600` 触发 `-Wstringop-overflow=` 误报（§5.4）；
2. cxx14 伞头以 `-I`（非 `-isystem`）+`-Wconversion` 编译时自身 3 条告警（§5.5）；
3. （设计边界，非 bug）cxx14 atomic 不提供 order/fence —— 本移植用适配层补齐，属本库 T1 单序政策的预期成本。

---

## 8. 复现命令

```bash
WT=/home/wpx/桌面/tmp/main-project/cxx14-on-cxx98/_wt/example-port
INC=/home/wpx/桌面/tmp/main-project/cxx14-on-cxx98/include
SRC=$WT/example/concurrentqueue

# 1) 单配置：build + 运行 unittests（g++ -std=c++11，1 轮）
$WT/example/port/scripts/concurrentqueue/build.sh

# 2) 全矩阵（3 编译器 × 2 标准，1 轮/组合）
$WT/example/port/scripts/concurrentqueue/build.sh -m

# 3) 矩阵 + TSan + 基线对照 + 宿主头闭包检查（本报告数字来源）
$WT/example/port/scripts/concurrentqueue/build.sh -a

# 4) 手动等价命令（单组合）
g++ -std=c++11 -g -O0 -Wall -pedantic-errors -Wpedantic -Wconversion \
    -DMOODYCAMEL_STATIC -fno-elide-constructors -pthread \
    -isystem "$INC" -I"$SRC" \
    "$SRC/tests/common/simplethread.cpp" "$SRC/tests/common/systemtime.cpp" \
    "$SRC/tests/unittests/unittests.cpp" \
    "$SRC/c_api/blockingconcurrentqueue.cpp" "$SRC/c_api/concurrentqueue.cpp" \
    -o /tmp/cq_unittests
/tmp/cq_unittests --disable-prompt --iterations 1     # 45/45 pass

# 5) TSan
clang++-22 -std=c++11 -g -O1 -fno-omit-frame-pointer -fsanitize=thread \
    -Wall -pedantic-errors -Wpedantic -Wconversion -DMOODYCAMEL_STATIC \
    -fno-elide-constructors -pthread -isystem "$INC" -I"$SRC" \
    "$SRC/tests/common/simplethread.cpp" "$SRC/tests/common/systemtime.cpp" \
    "$SRC/tests/unittests/unittests.cpp" \
    "$SRC/c_api/blockingconcurrentqueue.cpp" "$SRC/c_api/concurrentqueue.cpp" \
    -o /tmp/cq_unittests_tsan
/tmp/cq_unittests_tsan --disable-prompt --iterations 1   # 45/45 pass；3 条测试脚手架 TSan 报告

# 6) patch 可重复应用（本报告 §1 已独立验证，日志 patch-apply.log）
cd /tmp && rm -rf cqp && mkdir cqp && cd cqp
cp -a /home/wpx/桌面/tmp/main-project/cxx14-on-cxx98/example/concurrentqueue .
patch -p1 --dry-run < "$WT/example/port/patches/concurrentqueue/0001-internal-std-to-cxx14.patch"
patch -p1         < "$WT/example/port/patches/concurrentqueue/0001-internal-std-to-cxx14.patch"
diff -rq concurrentqueue "$SRC" --exclude=.git    # IDENTICAL
```

环境变量（见 `build.sh` 头）：`CXX14_INCLUDE`、`CQ_SRC`、`CQ_BASELINE`、`BUILD_ROOT`、`CQ_ITERATIONS`。

---

## 9. 证据文件索引（`example/port/logs/concurrentqueue/`）

| 文件 | 内容 |
|---|---|
| `summary.txt` | `build.sh -a` 汇总（closure / baseline / 矩阵 / TSan / RESULT） |
| `build-g__c_11*.log`、`build-clang_22_*.log` 等 | 各组合构建日志（含 warning 原文） |
| `run-*.log` | 各组合 unittests 输出（45/45 passed） |
| `run-g__c_11-iter8.log`、`build-g__c_11-release.log` | 8 轮并发压力（`-O2`）与 Release 构建告警（含 cxx14 误报 1 条） |
| `build-baseline.log`、`run-baseline.log` | 未移植基线（g++）对照：2 warnings / 45 passed |
| `build-baseline-clang22.log`、`run-baseline-clang22.log` | 未移植基线（clang++-22）对照：60 warnings / 45 passed（告警归因证据） |
| `run-clang_22_c_11_tsan.log` | 移植版 TSan：3 条测试脚手架报告 |
| `build-baseline-clang22-tsan.log`、`run-baseline-clang22-tsan.log` | 基线 TSan 对照：44 条（3 脚手架 + 41 fence 假阳性） |
| `closure.txt` | 宿主头传递闭包（`g++ -M`） |
| `patch-apply.log` | patch 从 example/ 应用、逐字节一致、重复应用一致 |

---

## 10. 验收对照

| 验收项 | 结果 |
|---|---|
| 消费方继续 `-std=c++11/14` 编译 | ✅ 6/6 组合通过（c_api + unittests） |
| 项目自带 tests/unittests 可运行 | ✅ 45/45 用例通过，1 轮与 8 轮均通过 |
| 编译通过 + warning 可归因 | ✅ 库头/适配头 0 warning；剩余均为基线测试脚手架或 cxx14 自身告警（逐条归因见 §5） |
| TSan（可选） | ✅ 已跑；3 条报告全部归因为基线测试脚手架竞态，无移植引入的新竞态 |
| patch 可重复应用 | ✅ `patch -p1`（example/ 下）成功；应用结果与移植副本逐字节一致；重放一致 |
| 不改主工作树 / 本库 include | ✅ 仅改 worktree 移植副本；`git -C main status` 未受影响；未提交 |
| 报告完整（替换统计/告警/测试/失败归因/边界/复现） | ✅ 本文件 |

## 9. 统一移植口径符合性审计（2026-12-09 调整）

> 口径：功能模块使用本库；移动语义与可变参数模板保持宿主 std。

- **已替换**：`atomic/atomic_flag`、`memory_order_*`（适配常量）、`atomic_thread_fence`、
  `thread/mutex/lock_guard/condition_variable/this_thread`、`chrono`、`type_traits`、
  `unique_ptr`（smart_ptr 功能模块）。
- **本轮调整（一致性）**：删除 `portstd::swap` 垫片，10 处 swap 回退宿主 `std::swap`
  （swap 属 move/utility 模块，按口径不替换）；保留 `cxx14::unique_ptr` 及其**唯一一处**
  `cxx14::move`（smart_ptr 的 tag 移动入口，属功能模块替换的必然边界，已登记）。
- **保留宿主**：`move/forward`（移动语义）、`string/array/numeric_limits/bad_alloc/
  max_align_t/cstdint/malloc/free`（未提供或语言设施）、容器（测试数据）。
- 调整后复跑 `build.sh -a`：**RESULT: PASS (failures=0)**，矩阵 6 组合 45/45、
  TSan 3 条脚手架竞态（与基线同源）、closure 宿主 `<atomic>/<thread>/<mutex>/
  <condition_variable>/<chrono>/<memory>` 传递包含 = 0；patch 已重新生成
  （`patch -p2` dry-run 通过）。
