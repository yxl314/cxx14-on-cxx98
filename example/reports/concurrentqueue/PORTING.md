# ConcurrentQueue v1.0.5 → cxx14_on_cxx98 移植验证报告（1.1.0 快照）

- **适用版本**：`cxx14_on_cxx98` **1.1.0**
- **快照日期**：**2026-12-17**
- **项目**：moodycamel::ConcurrentQueue v1.0.5（上游 pin `9afb99746f0f5fc94ac8aef737053ae0481ba8d1`）
- **验证环境**：`g++ (Ubuntu 15.2.0-16ubuntu1) 15.2.0`、`Ubuntu clang version 22.1.2 (1ubuntu1)`、x86-64 Linux；构建/日志目录在桌面 tmp（`/home/wpx/桌面/tmp/cxx14-110-reports-run/`）
- **当前结果**：4/4 组合构建 OK（0 warning）、**unittests 45/45 × 4 PASS**；压力 O1/O2 8 轮 + clang c++14 3 轮全过；TSan 45/45 功能过（3 条测试脚手架报告）；`-m32` 45/45；严格档三公开头 × 4 组合 0 warning；include 闭包宿主并发头 0 / cxx14 头 **147**
- **移植位置**：`example/concurrentqueue/**`（就地修改）；本报告：`example/reports/concurrentqueue/PORTING.md`
- **口径**：消费方按 CQ 原标准（C++11/14）编译；队列内本库覆盖的同功能设施一律换 `cxx14::`，同一设施不 std/cxx14 混用；本库没有的设施整组保留宿主并逐项列明（§9）；移动语义走 `cxx14::move`/`move_traits` tag 模型，**不使用 `std::move`/`std::forward`**。

---

## 0. 结论摘要

| 项 | 结果 |
|---|---|
| 构建（g++/clang++ × C++11/14） | **4/4 BUILD OK**（0 warning） |
| unittests | **45/45 × 4 全过**（`All tests passed.`） |
| 并发压力 | g++ c++11 `-O1` 8 轮 **5.02 s**、`-O2` 8 轮 **4.87 s**；clang++ c++14 `-O2` 3 轮 **2.10 s**，全 `All tests passed.` |
| 宿主 std 基线对照 | **45/45 PASS**（pristine `third_party/example/concurrentqueue`，g++ c++11 `-O2`） |
| 严格档三公开头 | **0 warning**（{g++,clang++}×{c++11,c++14} 四组合） |
| unittests `-Wall -Wextra` | **2 条 `-Wself-move`**（基线自带故意自移动用例，非移植引入） |
| TSan（clang++ c++11） | 45/45 功能过；`reported 3 warnings`，全为测试脚手架 `std::vector<bool>` 位写（`unittests.cpp:4852/4919/4976`）；队列/cxx14 0 条 |
| include 闭包 | 宿主并发头 **0**；cxx14 头 **147** |
| `-m32` 32 位冒烟 | 构建 0 warning，`ELF 32-bit LSB pie executable, Intel i386`，**45/45 PASS** |
| 自足性 | 三公开头单独 include 全 rc=0（g++/clang++ c++11） |
| 性能（8 对 `-O2` 8 轮） | 基线均值 **4096 ms**、移植均值 **4358 ms**，**+6.4%**（中位 +5.6%；逐对 +2%~+13%） |
| 问题清单 R01–R06 | **3 已修复 / 3 仍存在**：R01/R04/R05 rc=0；R02/R03/R06 rc=1 |
| B13 公开面与迁移 | 已完成：119 站点、7 文件 +175/−128；`max_align_t` 2 处 B 类例外 |

> **结论**：CQ v1.0.5 在 1.1.0 库上构建/测试/压力/TSan/`-m32`/严格档/自足性全部通过；R01/R04/R05 已修复，R02/R03/R06 为设计边界；`max_align_t` 2 处为 B 类例外（对齐阈值语义不可 1:1）。

---

## 1. 环境与基线

| 项 | 值 |
|---|---|
| 上游基线 | CQ v1.0.5，pin `9afb99746f0f5fc94ac8aef737053ae0481ba8d1` |
| 工具链 | `g++ (Ubuntu 15.2.0-16ubuntu1) 15.2.0`、`Ubuntu clang version 22.1.2 (1ubuntu1)`、CMake 4.2.3 |
| 构建/日志目录 | `/home/wpx/桌面/tmp/cxx14-110-reports-run/`（`bin/`、`logs/`；`TMPDIR` 同目录） |
| 验证矩阵 | 4 组合构建+unittests、压力、宿主 std 基线、严格档四组合、unittests 告警、TSan、`-m32`、include 闭包、6 复现、三公开头自足性、性能配对 |

## 2. 移植架构

### 2.1 新增适配头 `internal/cxx14_compat.hpp`（262 行）

只做**语义适配**，不引第二套机制；所有原语最终落到 `<cxx14/cxx14.hpp>` 公开面：

| 适配项 | 内容 |
|---|---|
| 元素移动构造 | `portstd::move_construct` / `portstd::construct`：`tag<T>` 意图 → `cxx14::move_traits<T>::steal_from`（有 tag 构造则真窃取）；无 tag 构造但有 C++11 移动 → 语言层右值转换；否则拷贝 |
| 元素移动赋值 | `portstd::move_assign`：同型 tag-aware 类 → `cxx14::swap`；语言层可移动 → 右值赋值；标量/迭代器代理/异构 → 按能力分派（`back_insert_iterator` 走 `operator=(T&&)` 以保移动语义） |
| 入队构造意图 | `ctor_nothrow<T,U>` / `move_assign_nothrow<T>` 取代原 `MOODYCAMEL_NOEXCEPT_CTOR/ASSIGN` 宏调用（原宏依赖 `is_rvalue_reference`） |
| 栅栏 | `portstd::fence()` = `cxx14::atomic_contract::atomic_ref_fence_acq_rel()`（atomic 聚合头的稳定契约面；seq_cst RMW 全栅栏，比 acquire/release 更强） |
| swap | `portstd::swap`：类/联合 → `cxx14::swap`；标量/指针 → 三拷贝 |

### 2.2 原子：单一 seq_cst 化（机械规则）

| 原写法 | 移植后 |
|---|---|
| `x.load(std::memory_order_*)` | `x.load()` |
| `x.store(v, std::memory_order_*)` | `x.store(v)` |
| `x.fetch_add/sub/and/or/xor(v, std::memory_order_*)` | `x.fetch_*(v)` |
| `x.compare_exchange_{weak,strong}(e, d, o1, o2)` | `x.compare_exchange_{weak,strong}(e, d)` |
| `std::atomic_thread_fence(std::memory_order_acquire/release)` | `portstd::fence()` |
| `std::atomic_signal_fence(std::memory_order_acquire)` | `portstd::fence()`（纯编译屏障升级为运行时全屏障：自旋等待略慢，语义安全） |

原基线计数（对 pristine 树 grep）：`atomic<T>` 32、`atomic_flag` 1、`memory_order` 实参 **288**、`thread_fence` 7、`signal_fence` 2；移植后队列代码内 **0 处** `std::atomic`/`memory_order`/`fence`（剩余同名字符串均在注释或 `portstd::` 前缀中）。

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

合计（不含新增头）：**519 insertions / 534 deletions**；替换点合计 ≈478。B13 迁移另见 §12。

> 注：`tests/common/simplethread.h` 的 `ArgWrapper` 转发为测试脚手架自身 C++11 代码，未改（不属于队列内部设施）。

---

## 3. 构建 / 测试 / 压力

命令（严格串行；构建目录仅桌面 tmp）：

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

### 3.1 构建矩阵（4/4）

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

### 3.2 并发压力

| 运行 | 编译器/标准/优化 | 轮数 | 结果 | 耗时 |
|---|---|---|---|---|
| 压力 1 | g++ c++11 `-O1` | 8 | **45 用例 × 8 轮全过** | 5.02 s |
| 压力 2 | g++ c++11 `-O2` | 8 | **45 × 8 全过** | 4.87 s |
| 压力 3 | clang++ c++14 `-O2` | 3 | **45 × 3 全过** | 2.10 s |

### 3.3 基线对照与 32 位冒烟

- **宿主 std 基线**（pristine `third_party/example/concurrentqueue`，g++ c++11 `-O2`）：构建 rc=0，**45/45 PASS**，`All tests passed.`。
- **ILP32 冒烟**：`g++ -m32 -std=c++11 -O2` 构建 **0 warning**，`ELF 32-bit LSB pie executable, Intel i386`，运行 **45/45 通过**。说明移植代码（含 `cxx14::atomic<size_t/uint32_t>` 面）在 32 位 x86 上可用；CQ 在 ILP32 上未实例化 8 字节原子，故该冒烟不直接触发 ILP32 8 字节原子对齐路径，仅作 32 位可移植性附加证据。

---

## 4. 性能（`-O2`，8 对交替配对）

同机、同测试、`-O2`、8 轮；交替配对（基线/移植相邻运行，含两种先后顺序，共 8 对）：

| 版本 | 8 轮耗时 | 均值 | 中位数 |
|---|---|---|---|
| 基线（宿主 std::atomic，relaxed/acquire/release） | 4288 / 4173 / 4188 / 4176 / 4025 / 3986 / 3985 / 3949 ms | **4096 ms** | 4099 ms |
| 移植（cxx14::atomic，全 seq_cst） | 4379 / 4307 / 4537 / 4350 / 4301 / 4493 / 4211 / 4286 ms | **4358 ms** | 4328 ms |

**结论：移植版比基线慢约 +6.4%（均值；中位 +5.6%；逐对 +2%~+13%）。** seq_cst 全序化对 CQ 热点路径（block 索引扫描、free list、自旋等待）有**可测代价**；本机非独占，绝对值仅供参考，「不低于基线、有个位数百分比代价」的方向性结论稳定。

---

## 5. 警告与 include 闭包

- **严格档三公开头**（`-Wall -Wextra -Wpedantic -Wconversion -O2 -fsyntax-only`，`concurrentqueue.h` + `blockingconcurrentqueue.h` + `lightweightsemaphore.h` 同一 TU）：**{g++, clang++} × {c++11, c++14} 四组合全部 0 warning**。
- **完整 unittests**（`-Wall -Wextra -O2`，g++ c++11）：**恰 2 条**，均为 `tests/unittests/unittests.cpp` 基线自带的故意自移动用例：
  - `moving 't1' of type 'moodycamel::ProducerToken' to itself [-Wself-move]`
  - `moving 'a' of type 'Q' {aka 'moodycamel::BlockingConcurrentQueue<int, moodycamel::MallocTrackingTraits>'} to itself [-Wself-move]`
  非移植引入、非队列内部代码。
- **include 闭包**（`g++ -std=c++11 -M`，三公开头 TU）：宿主 `<c++/*>/{atomic,thread,mutex,condition_variable,chrono,memory,shared_mutex,future}` **0 命中**；`include/cxx14/…` **147 个头**。闭包口径为「不再直接 include 宿主并发/定宽整型头」。
- **自足性**：`concurrentqueue.h` / `blockingconcurrentqueue.h` / `lightweightsemaphore.h` 分别单独 include（g++/clang++ c++11）**全部 rc=0**。

---

## 6. TSan

`clang++ -std=c++11 -O1 -g -fsanitize=thread`，`TSAN_OPTIONS=halt_on_error=0`，`--iterations 1`：构建 **0 warning**；**功能 45/45 全过**；`ThreadSanitizer: reported 3 warnings`（进程 rc=66，按报告计）。

| # | 栈首（摘要） | 归因 |
|---|---|---|
| 1 | `std::_Bit_reference::operator=`（`stl_bvector.h:115`）← `core_thread_local`（`unittests.cpp:4852`） | **测试脚手架** `std::vector<bool>` 位压缩并发写（同 8 字节字） |
| 2 | 同上 ← `core_free_list`（`unittests.cpp:4919`） | 同上 |
| 3 | 同上 ← `core_spmc_hash`（`unittests.cpp:4976`） | 同上 |

3 条报告的访问点/堆块均落在 `std::vector<bool>`/`std::_Bit_reference`（测试脚手架，v1.0.5 既有问题），**队列、`cxx14::`、`portstd` 适配层数据竞争报告 0 条**（`cxx14::thread` 帧仅出现在报告块的「线程启动 ancestry / 堆块分配栈」里，不是访问点）。

---

## 7. 剩余宿主 std 清单（逐项理由）

| 宿主设施 | 用处（基线计数） | 保留理由 |
|---|---|---|
| `<cstdint>` / `<cstddef>` 定宽整型与尺寸类型 | — | **已迁移（B13）**：由 `<cxx14/cstdint.hpp>`/`<cxx14/cstddef.hpp>` 取代宿主整组；119 个站点改 `cxx14::`、4 个 include 替换（详见 §12）。R04 关闭 |
| `<cstddef>` `std::max_align_t`（1 处，**M3 B 类例外**） | 对齐阈值 | **保留宿主**：CQ 以它参与 `aligned_malloc` 的「平台保证对齐阈值」判定；`cxx14::max_align_t` 契约是「对齐不更小」，替换会抬高阈值、放大对 `Traits::malloc` 的对齐假设（§12.5），故不做 1:1 替换 |
| `<limits>` `std::numeric_limits` 5 | 整型极值/`is_signed` 静态断言 | 本仓无公开 limits 模块 → B 类，保留 |
| `<cstdlib>` `std::malloc` 2 / `std::free` 1 | 块分配 | 本仓不提供 malloc/free → 保留（B 类） |
| `<new>` `std::bad_alloc` 2 | 分配失败抛错 | 本仓无 bad_alloc → B 类，保留 |
| `<cassert>` / `<climits>` / `<cerrno>` / `<ctime>` / `<semaphore.h>` | assert / CHAR_BIT / EINTR / clock_gettime / 平台信号量 | C 标准库/平台头，非本仓模块面 |
| 平台分支头 `<windows.h>` `<mach/mach.h>` `<zos-semaphore.h>` | 非 x86/非 POSIX 档 | 平台适配，未在本矩阵内编译 |
| `MOODYCAMEL_NOEXCEPT_CTOR/ASSIGN` 宏定义内 `::cxx14::is_rvalue_reference` | 仅 MSVC < 1800/1900 死分支 | GCC/Clang 走 `#else noexcept(expr)` 分支；所有**调用点**已改为 `ctor_nothrow/move_assign_nothrow` |

> 明确**未**保留：`<atomic>`、`<thread>`、`<mutex>`、`<chrono>`、`<memory>`、`<type_traits>`、`<algorithm>`、`<array>`、`<utility>`（均由 cxx14 对应模块替代）。

---

## 8. 缺陷 / 缺口状态（R01–R06：3 已修复 / 3 仍存在）

**分类映射**（本报告本地分类 vs 共享分类，见 `example/移植报告.md` §5.1）：R01→A4、R02→B2、R03→B12、R04→B13、R05→A1、R06→B14。本地口径：**A**=本仓按设计不提供（语义替代存在、代价已量化）、**B**=本仓缺公开面（可补）、**C**=本仓实现缺口/与 C++11 语义不等价。

| 编号 | 类别（本地/共享） | 当前状态 | 实测证据 | 依据/登记 |
|---|---|---|---|---|
| R01 | C / A4 | **已修复**（C++11+ 档） | `is_move_constructible<MoveOnly>=1`（std=1）、`is_move_constructible<std::unique_ptr<int>>=1`（std=1）；`repros/r01` rc=0。C++98 档仍为「移动即拷贝」（契约 B10 边界） | `type_traits.hpp`；`docs/test-contract/type_traits.md` B10 |
| R02 | C / B2 | **仍存在** | `repros/r02` 编译 rc=1：`no matching function for call to 'User::User(cxx14::detail::minimal::enable_if<true, cxx14::tag<User> >::type)'` | `docs/test-contract/move.md` §6-1 |
| R03 | A / B12 | **仍存在（设计边界）** | `repros/r03` rc=1：`'memory_order_relaxed' is not a member of 'cxx14'`；`atomic_ref_fence_acq_rel` 仍公开可用 | `atomic.hpp` 头注释；`docs/test-contract/atomic.md` A23/C1 |
| R04 | B / B13 | **已修复 + 已迁移** | `repros/r04` rc=0；`cxx14::uint32_t/int32_t/uint8_t/max_align_t` 均可编译；CQ 119 站点改 `cxx14::`、宿主 `<cstdint>/<cstddef>` 不再直接包含（`max_align_t` M3 例外） | `<cxx14/cstdint.hpp>`/`<cxx14/cstddef.hpp>`；§12 |
| R05 | C / A1 | **已修复**（C++11+ 档） | `repros/r05` rc=0；`is_rvalue_reference<int&&>=1`、`is_reference<int&&>=1`、`remove_reference<int&&>::type==int` | `type_traits.hpp`；`docs/test-contract/type_traits.md` A07¹ |
| R06 | B / B14 | **仍存在** | `repros/r06` rc=1：`no matching function for call to 'move(T)'` | `docs/test-contract/move.md` §3 #1–2 |

**已修复：3（R01/A4、R05/A1、R04/B13）；仍存在：R02/B2、R03/B12、R06/B14（设计边界，已契约登记）。**

---

## 9. 公开 API / 行为边界（须告知消费方）

1. **`wait_dequeue_timed` / `wait_dequeue_bulk_timed` 形参类型变化**：`std::chrono::duration<...>` → `cxx14::chrono::duration<...>`；超时实参类型由 `std::int64_t` → `cxx14::int64_t`（B13 迁移，与 `std::int64_t` **同一类型**、ABI/重载不变；消费方若显式写 `std::int64_t` 仍可直接传参）。消费方需用 `cxx14::chrono` 或经 duration 转换（unittests 4 处已改）。
2. **移动语义契约**：入队/出队的「移动」按元素能力分派——元素若实现 cxx14 tag 移动构造则真窃取；否则按 C++11 语言层移动；再否则拷贝。`std::make_move_iterator` 批量入队建议改为 cxx14 tag 意图（注释保留原说明，未强改）。
3. **原子语义收紧**：全部操作 seq_cst（正确性一致，性能代价见 §4 的个位数百分比）。
4. **非 x86 档**：线程标识改为数值 id（`hash(cxx14::thread::id)`），`atomic<std::thread::id>` 不再出现；该档本机未编译验证（x86 档不触发）。
5. **定时等待路径**：CQ 用平台 `sem_timedwait` + `clock_gettime` 实现超时（`lightweightsemaphore.h`），**不走** `cxx14::condition_variable`/`this_thread` 等待原语；因此极值等待修复不改变 CQ 行为。极值 `timeout` 的 `duration_cast` 算术属 CQ 自身语义，未额外覆盖。

---

## 10. 契约登记与未覆盖面

- **无硬阻塞**：4 组合构建/测试、压力、TSan、`-m32`、严格档、自足性、6 最小复现全部通过/稳定复现。
- **未覆盖**：非 x86 平台分支（ARM/Apple/`MOODYCAMEL_NO_THREAD_LOCAL`）、MSVC 分支、fuzztests/CDSChecker/relacy；32 位仅做 g++ 冒烟（§3.3）。
- 契约登记：R01/R03/R05/R06 等已作为文档化边界登记在 `docs/test-contract/*`，`include/` 语义未改；R02/R03/R06 仍存在（§8）。

---

## 11. B13 迁移（已完成）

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

- 修复内容：补 `<cxx14/atomic/atomic.hpp>`、`<cxx14/type_traits/type_traits.hpp>`、`<cxx14/cstddef.hpp>`、`<cxx14/cstdint.hpp>` 与 `"internal/cxx14_compat.hpp"`（`portstd::fence` 适配层）。
- 验证：三公开头分别单独 include（g++/clang++ c++11）**全部 rc=0 / 0 error**（§5）。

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

CQ 的 `details::max_align_t = union { std_max_align_t x; long long y; void* z; }` 被 `aligned_malloc<TAlign>` 用作「平台保证对齐阈值」（`alignment_of<TAlign> <= alignment_of<details::max_align_t>` 时走普通 `Traits::malloc`）。`cxx14::max_align_t` 契约是「对齐不更小」（GNU i386 实测 16，宿主 std 在 i386 为 8 级），直接替换会抬高阈值、让对齐 9..16 的类型走普通 malloc；若平台 malloc 只保证 `std::max_align_t` 对齐，会破坏过对齐分配（与 CQ issue #64 同源）。故**两处保留宿主 `std::max_align_t`** 并加注释。

### 11.6 迁移后验证

| 项 | 结果 |
|---|---|
| 四组合构建（g++/clang++ × C++11/14） | **4/4 BUILD OK**（0 warning） |
| unittests | **45/45 × 4** |
| 并发压力 | g++ c++11 `-O1` 8 轮 5.02 s、`-O2` 8 轮 4.87 s；clang++ c++14 `-O2` 3 轮 2.10 s，全过 |
| 严格档 | 三公开头 × 4 组合 0 warning；unittests 仍仅 2 条基线 `-Wself-move` |
| TSan | 45/45 功能过，`reported 3 warnings`（全为脚手架 `std::vector<bool>` 位写；访问点 4852/4919/4976） |
| include 闭包 | 宿主并发头 0；cxx14 头 147 |
| `-m32` | 构建 0 warning，unittests 45/45 |
| 自足性（M5） | 三公开头单独 include 全 rc=0 |
| 最小复现 | R01/R04/R05 rc=0（已修复）；R02/R03/R06 rc=1（仍存在） |

### 11.7 剩余风险

1. **M3 `max_align_t` 例外**：唯一保留的 cstddef 宿主点；语义风险见 §11.5（B 类，已代码注释登记）。
2. **公开 API 拼写**：`wait_*_timed` 超时形参现为 `cxx14::int64_t`（与 `std::int64_t` 同型、ABI 不变）；MSVC / 非 x86 分支未在本机验证。
3. **迁移后「零宿主 cstddef」口径**：`cxx14/cstddef.hpp` 自身 `#include <cstddef>` 并同型转发，TU 闭包仍间接含宿主 `<cstddef>`；验证口径为「不再**直接** include 宿主 cstdint/cstddef」。
4. **compat 可简化项（未做，保守）**：`internal/cxx14_compat.hpp` 中显式 `is_constructible<T,T&&>`/`ctor_nothrow` 绕行与库 trait 语义一致、无回归；若后续收窄 compat，可另立任务。
5. 未迁移：`benchmarks/`、`fuzztests/`、`relacy/`（未移植、不参与构建/门禁）。

---

## 12. 与共享文档一致

本报告是 CQ 移植的逐项目详细报告与证据来源；数字口径与 `example/README.md`、`example/移植报告.md` §3.1/§5.1 一致（4/4、45/45×4、TSan 3 条脚手架、`-m32` 45/45、闭包 147、严格档 0 warning）。

## 13. 复现命令清单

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

# 6) 最小复现（R01/R04/R05 rc=0；R02/R03/R06 rc=1）
for f in "$REPO"/example/reports/concurrentqueue/repros/r0*.cpp; do
  g++ -std=c++11 -I"$REPO/include" -fsyntax-only "$f"; echo "rc=$?  # R01/R04/R05 期望 0；R02/R03/R06 期望 1"
done

# 7) 32 位冒烟
g++ -m32 -std=c++11 -O2 -pthread -I. -I"$REPO/include" $SRC -o "$RUN/bin/unittests-g-c11-m32"
"$RUN/bin/unittests-g-c11-m32" --disable-prompt --iterations 1   # 45/45
```

## 14. 交付状态

- **移植代码**：`example/concurrentqueue/**`（含 B13/M5 迁移 7 文件 +175/−128）；本次未改源码。
- **本次改动**：`example/reports/concurrentqueue/PORTING.md`、`example/reports/concurrentqueue/repros/README.md`。
- **验证日志**：仓库外 `/home/wpx/桌面/tmp/cxx14-110-reports-run/logs/`。
- **未修改**：本库 `include/`、`tests/`、`tools/`、顶层 CMake、其它 example 项目、共享顶层文档。
