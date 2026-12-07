# 狩猎 M-atomic — findings（atomic 模块：数据竞争 / 内存序 / 32 位 8 字节原子性 / MSVC / O3 / CAS 边界 / C++14 语义偏差）

- 仓库：`cxx14-on-cxx98`（worktree `_wt/rev-engineering-atomic`，分支 `hunt/atomic`，基线 `d67d7f1`，已合并 main）
- 方法：双标准 oracle 差分（tests/unit/atomic/oracle，既有 18 用例）、自研探针（`_hunt/atomic/probes/p1..p8`）、TSan/ASan/UBSan、`-m32`（i686 与 i386）、`-O3 -Werror -D_FORTIFY_SOURCE=2`、5 编译器 × 4 后端 × 64/32 本地矩阵 + 远端矩阵（ubuntu16/centos6/ubuntu22/win11 可达性见 §5）
- 只读代码；未改 include/tests；产物全部在 `_hunt/atomic/`。**无 allowlist/豁免/跳过**（除编译器无 C++14 参考侧时的可审计 SKIP，见 P1-1）。
- 结论：**未发现 P0（内存安全隐患/数据竞争）**。TSan 0 race、ASan 0 error、UBSan 0 UB、32 位 8 字节无撕裂（累计 ~10⁹ 次并发读写）。发现 **P1 ×1（已由 main d67d7f1 修复并复验）+ P1 ×1（链接期，转 task-17）**、P2 ×3、P3 ×3。

---

## P1-1（FIXED-IN-MAIN，已验证）oracle SKIP 探测正则漏匹配 `atomic_diff_std_*` → GCC 4.4.7（el6）链接失败

- **事实**：`tests/CMakeLists.txt` 的「编译器无 C++14 参考侧 → SKIP 整个 oracle 用例」探测正则旧值只匹配 `_std_cases(` 与 `tt_<name>_std_(count|run|name|check)(`；而 `tests/unit/atomic/atomic_diff_test.cpp:18-22` 引用的 C-API 名是 `atomic_diff_std_count/name/check/aux_check/run`（前缀 `atomic_diff_`，不是 `tt_`）→ **不匹配** → 被测 TU 被注册、oracle 静态库被 SKIP → 链接失败。
- **证据（修复前）**：`cmake --build build-gcc44 --target cxx14_test_unit_atomic_atomic_diff_test`：
  ```
  undefined reference to `atomic_diff_std_count'
  undefined reference to `atomic_diff_std_aux_check'
  undefined reference to `atomic_diff_std_run'
  undefined reference to `atomic_diff_std_name'
  undefined reference to `atomic_diff_std_check'
  collect2: ld 返回 1
  ```
  影响面：GCC 4.4.7 / 任何无 `-std=c++14` 的编译器（CentOS6 el6 是项目声明的首要兼容目标）；同类非 `tt_` 前缀 oracle TU 全部受害。
- **修复**：main `d67d7f1` 将正则通用化为 `_std_cases[ \t]*\(|_std_[A-Za-z0-9_]+[ \t]*\(`。
- **复验（修复后）**：gcc-4.4.7 重建，`atomic_diff_test` 正确 SKIP（`SKIP oracle 用例（编译器无 C++14 参考侧）`），atomic 套件 **19/19 PASS**（20 − 1 SKIP）。
- **状态**：CONFIRMED + FIXED（main d67d7f1，本 worktree 已合并）。归属：tests/CMakeLists.txt 共享基础设施（lead 已转 task-17 收口）。

## P1-2（未修，转 task-17）`-m32 -march=i386` / 真 i386 上的 SYNC 后端链接失败：`__sync_*` 未定义（未链接 libatomic）

- **事实**：`detail/platform/compiler/atomic_ops<atomic_backend_sync, T>` 直接调用 `__sync_val_compare_and_swap` / `__sync_fetch_and_add` 等内建（`include/cxx14/atomic/atomic.hpp:669-770`）。在**没有 `cmpxchg` 的 i386 目标**上 GCC 无法内联这些内建，只能生成对 libatomic 的调用（`__sync_val_compare_and_swap_4` / `__sync_fetch_and_add_4`），而本库 header-only **不链接 libatomic**（BUG-atomic-002 的设计目标就是「不拖入 libatomic」，见 `atomic.hpp:494-545` 注释）。
- **最小复现**：
  ```bash
  cat > repro_i386_sync.cpp <<'EOF'
  #include <cxx14/atomic/atomic.hpp>
  int main(){ cxx14::atomic<int> a(0); cxx14::atomic<void*> p(0);
             return a.fetch_add(1) + (int)(long)p.load(); }
  EOF
  g++ -m32 -march=i386 -O2 -DCXX14_FORCE_SYNC_BACKEND -Iinclude repro_i386_sync.cpp -o repro
  # → undefined reference to `__sync_fetch_and_add_4'
  # → undefined reference to `__sync_val_compare_and_swap_4'
  ```
  - `g++ -m32 -march=i386 -O2`（默认 ATOMIC 后端）**链接通过**（4 字节类型经 `__atomic_always_lock_free` 判据降级锁池，不带 libatomic 引用）——只有 **SYNC 后端**触发。
  - `g++ -m32 -O2 -DCXX14_FORCE_SYNC_BACKEND`（i686，有 cmpxchg）链接通过。
  - 复现矩阵（本地）：`build-i386`（`-m32 -march=i386` 默认后端）中 4 个显式 `#define CXX14_FORCE_SYNC_BACKEND 1` 的 TU（`atomic_backend_sync_test`、`atomic_backend_sync_contention_test`、`atomic_raw_sync_fallback_test`、`atomic_sync_cas_contention_test`）全部链接失败；`_i386bb` 加 `-latomic` 后（见 §5）恢复。
- **影响**：① 项目文档的「三后端矩阵」在真 i386 目标上不可构建；② 真正 32 位 i386（无 486）上，GCC 4.4.7 等无 `__atomic_*` 的编译器**默认后端就是 SYNC**（`atomic_backend.hpp:177-188`），用户代码链接必然失败，与「不拖入 libatomic」承诺冲突；③ el6 实机是 i686，**默认路径不触发**（本次 centos6 矩阵见 §5），属边界平台。
- **建议**：CMake 用 `check_cxx_source_compiles` 探测 `__sync_*` 是否可内联（或探测 `-latomic` 可用性）：不可内联时 ① 对 i386 追加 `-latomic`（测试/消费方 `target_link_libraries`），或 ② 全部降级锁池（`selected_backend` 对 SYNC 也按「无 cmpxchg → LOCK」），或 ③ 在 `atomic_backend.hpp` 明确 `#error` 并文档化 C 类边界；同时把 `-march=i386` 加入测试矩阵。**归属：构建/平台层（task-17 接手）**。

## P2-1 FORCE_LOCK 后端矩阵 6/20 测试失败：测试未按后端门控（「三后端 8×3 全绿」契约声明不成立）

- **事实**：`-DCXX14_FORCE_LOCK_BACKEND -O2` 构建下 atomic 套件 **14/20 PASS、6 FAIL**：
  | 失败测试 | 断言 | 期望 |
  |---|---|---|
  | `AtomicBasicOps.BoolSpecialization` | `atomic_basic_ops_test.cpp:136` `atomic_is_lock_free(&a)` | true（LOCK 后端应为 false） |
  | `AtomicRawSyncFallback.BackendIsSyncAndConsistent` | `atomic_raw_sync_fallback_test.cpp:85-89` `is_lock_free()`/宏 == 2 | true/2 |
  | `AtomicSyncBackend.ForcedBackendActive` | `atomic_backend_sync_test.cpp:26-27` | 同上 |
  | `AtomicSyncContention.ForcedBackendActive` | 同族 | 同上 |
  | `AtomicSyncCasContention.ForcedBackendActive` | 同族 | 同上 |
  | `AtomicDiff.Cxx14MatchesStdValues` | `atomic_diff_test.cpp:53-60` aux 111 vs 0（is_lock_free 跨实现差异） | 与 std 等值 |
- **根因**：这些 TU 要么在源码内 `#define CXX14_FORCE_SYNC_BACKEND 1`（与命令行 `FORCE_LOCK` 冲突时 `FORCE_LOCK` 优先，见 `atomic_backend.hpp:167-175`），要么无条件断言 `is_lock_free()==true`；而 `docs/test-contract/atomic.md:95`（B3）已明确「LOCK 后端：全部宏=0、`is_lock_free()==false`」——**库行为正确，测试未按后端门控**。
- **影响**：`docs/test-contract/atomic.md:13` 与 `:221-223` 声称「三后端一致性矩阵 8×3 TEST 全绿」「三后端矩阵 8×3」，当前代码下 **不成立**；CI 若加 FORCE_LOCK 列会永久红。
- **建议**：测试以 `#if CXX14_ATOMIC_BACKEND == ...` 或运行时 `is_lock_free()` 门控（sync 专用 TU 用「仅当未定义 FORCE_LOCK」编译）；matrix runner 对同一构建目录只用互斥的单一 force 宏；把 FORCE_LOCK 列纳入门禁前先修这 6 处。**归属：tests/unit/atomic（本模块）**。

## P2-2 `cxx14::atomic<T>` / `atomic_flag` 非 trivially destructible / trivially default constructible（与 C++14 编译期契约偏差，未登记）

- **事实**：`std::is_trivially_destructible<cxx14::atomic<int>>::value == 0`，而同 TU 的 `std::atomic<int>` == 1（`p8_traits` 实测，C++11/14/`-m32`/LOCK 后端四种配置一致；`atomic_flag` 同）。原因：`CXX14_ATOMIC_BASE`/`atomic` 提供了**用户定义的空析构**（`~CXX14_ATOMIC_BASE() noexcept { }`、`~atomic() noexcept { }`，`atomic.hpp:1466,1497,1826` 等）与值初始化默认构造。
- **标准依据**：C++14 [atomics.types.generic]/1 要求 `atomic<T>` 是 standard-layout 且 **trivially destructible**（libstdc++/libc++ 均 `~atomic() = default;`）。当前实现 standard-layout 满足（p8 输出 std_layout 1/1），trivially destructible 不满足。
- **可观察影响**：泛型代码 `static_assert(std::is_trivially_destructible<>)`、静态存储期/共享内存 `atomic<T>` 的析构注册（atexit 开销）、`memcpy` 初始化模式、部分容器的平凡性分派。运行期语义不受影响（A 类「运行时一致」仍成立），属**编译期契约缺口**。
- **建议**：C++11+ 用 `~atomic() = default;`（C++98 无法 trivial，用 `CXX14_ATOMIC_TRIVIAL_DTOR` 宏在 C++11+ 展开 default、C++98 展开空体）；默认构造的零初始化是文档化差异（B），但可在 docs/test-contract/atomic.md B 表补一行「trivially destructible 不满足（C++98 语法限制→C++11+ 修复）」。**归属：include/cxx14/atomic（本模块）**。

## P2-3 32 位 8 字节原子性/撕裂/丢失更新：**验证通过，无缺陷**

- 实测（`p2_tear32`，5 配置 × 3 写 1 读 2e6 次/线程 + 16 线程 × 1e7 fetch_add + 8 线程 × 2e6 CAS + 10 万次 exchange 序列）：
  | 配置 | `ATOMIC_LLONG_LOCK_FREE` | `is_lock_free()` | 撕裂 | 丢失更新 |
  |---|---|---|---|---|
  | `-m32`（i686，`__atomic` cmpxchg8b） | 2 | true | 0 | 0（160000000 精确） |
  | `-m32 -march=i386`（降级锁池） | 1 | false | 0 | 0 |
  | `-m32 -DCXX14_FORCE_LOCK_BACKEND` | 0 | false | 0 | 0 |
  | 64 位 ATOMIC / LOCK | 2 / 0 | true / false | 0 | 0 |
- 对齐：`atomic<long long>` 在 32/64 位均 8 字节对齐（`__alignof__ == 8`，cmpxchg8b 前提成立）。
- `ATOMIC_LLONG_LOCK_FREE` 与 `is_lock_free()` 的 i386「1/false」、i686「2/true」组合与文档 B4 一致（1 = 有时无锁，允许运行期 false）→ **B 边界登记准确**，非缺陷。

## P2-4 内存序（seq_cst）litmus：x86_64 三后端全通过；弱内存架构未验证（B 边界）

- 实测 `p3_seqcst`（MP / SB-Dekker / IRIW，每用例 20k~200k 轮 × pthread barrier 精确对齐）：
  - ATOMIC（默认）、SYNC、LOCK 三后端 **0 violation**；`-O3` 与 TSan 构建同样 0。
  - 说明：LOCK 后端 `lock()` 用 acquire RMW（x86 上是全栅栏 `lock bts`）、`unlock()` 用 release store——在 x86 TSO 上 SC 成立（acquire 指令提供 StoreLoad 栅栏）；**在 ARM（release/acquire 无 StoreLoad 栅栏）上的 SC 保证未验证**（本环境无 ARM 交叉工具链/qemu）。库文档宣称「单一 seq_cst 语义（最强序），运行时与 C++14 顺序一致」，建议：① 若要支持 ARM，锁后端 `unlock()` 需 `__atomic_store_n(..., RELEASE)` + `__atomic_thread_fence(SEQ_CST)`（或 unlock 用 seq_cst）；② 文档补「SC 只在 x86 TSO 实测」的 B 边界。**归属：include/cxx14/atomic（本模块，P3 级风险）**。

## P2-5 futex（atomic_futex）语义验证通过（含 Linux futex 与 pthread-condvar 回退两路径）

- `p5_futex`（单等待者 2 万次无丢失唤醒、4 等待者 notify_all、超时 false、值已变 EAGAIN true、waiter bit 清理、GCC 8+ `_M_wait` 别名）在 ATOMIC/SYNC/LOCK 三后端 + `-DCXX14_ATOMIC_FUTEX_NO_LINUX`（强制 condvar 回退）全 0 失败；TSan 0 race。
- 布局：`CXX14_ATOMIC_FUTEX_UNSIGNED` 等待字偏移 0、`sizeof==sizeof(unsigned)`、原生 4 字节原子宽度（编译期自检 `is_native_atomic_width<4>` 生效）。
- 未发现缺陷。

## P3 级

- **P3-1 信号安全**：文档已声明自旋锁后端「不保证异步信号安全」（`atomic.hpp:339-343` 注释、`docs/test-contract/atomic.md` B 类）；ATOMIC 后端为 `__atomic_*` 内建（信号安全）。本次未在 handler 中做死锁复现（属已知文档边界），建议 CI 加一条「handler 中 ATOMIC 后端 fetch_add」冒烟。
- **P3-2 `atomic_ref_fence_acq_rel` 的全局假共享**：`atomic.hpp:2545-2560` 用函数内 `static int __s_fence_word` 的 RMW 实现 ACQ_REL 栅栏——语义正确（seq_cst RMW），但所有使用方（smart_ptr/future）竞争同一 cacheline；建议改用后端 fence 原语（ATOMIC 后端 `__atomic_thread_fence(__ATOMIC_ACQ_REL)`、SYNC 后端 `__sync_synchronize()`），或每线程/每对象 padding。**归属：include/cxx14/atomic（本模块，P3）**。
- **P3-3 MSVC 后端未做运行时验证**：本机无 Windows/cl.exe（win11 可 ssh 但矩阵脚本 `_matrix/run_win11.sh` 未在本次时间窗内执行）；静态审查（`detail/platform/compiler/msvc_atomic.hpp` 578 行）未发现 P0/P1，但以下点需 Windows 实机确认：`_InterlockedExchangeAdd8/16` 在 x86/x64 的可用性、x86 8 字节 `exchange/fetch_*` 的 cmpxchg8b CAS 循环、`WaitOnAddress` 动态解析（KernelBase 优先）与 `_mm_mfence` 在 `/arch:IA32` 的编译性、`alignas(8)` 保证的 8 字节对齐。建议 lead 的 win11 矩阵任务（task-17 或后续）补 MSVC 列。
- **P3-4 编译期属性**：`atomic<T>` 的 `value_type`/`difference_type` 为 C++17 设施但已公开（C++14 无要求，属扩展，向后兼容）；`atomic_flag` 默认零初始化/无 `ATOMIC_FLAG_INIT` 为文档化 B/D 类差异（`docs/test-contract/atomic.md:94`、`:53`），本次确认实现与文档一致。
- **P3-5 2038 / `long` 秒域**：`atomic_futex` 绝对时间纳秒→秒用 `long`（32 位 `-m32` 上 2038 溢出；`_M_load_and_test_until_impl` 的 `__s/__ns`），属 B 边界，建议文档登记。

---

## 4. 探针与覆盖

| 探针 | 内容 | 结果 |
|---|---|---|
| `p1_api.cpp` | 522 断言：12 整型 + bool/指针/flag 的 load/store/exchange/CAS 成功失败/`fetch_*` 返回值/`++ -- += -= &= \|= ^=`/二补回绕/`is_lock_free` 与宏一致性/自由函数/`_Atomic_word` dispatch/`refcount_ops`/`atomic_contract`/futex 基础 | **5 编译器 × 3 优化 × 3 后端 = 45 配置全 PASS**（含 g++ 4.4.7 默认 SYNC） |
| `p2_tear32.cpp` | 32 位 8 字节撕裂/丢失更新/CAS/exchange 序列/对齐（见 P2-3） | 5 配置全 PASS |
| `p3_seqcst.cpp` | MP / SB / IRIW litmus（barrier 对齐，2e5 轮） | 三后端 × O2/O3/TSan 全 0 violation |
| `p4_ub.cpp` | INT_MAX/MIN、ULLONG、指针 fetch_add 边界、`atomic_wrap_*`（UBSan `-fno-sanitize-recover`） | 三后端全 PASS（0 UB） |
| `p5_futex.cpp` | futex 等待/唤醒/超时/waiter bit/多等待者/回退路径 | 三后端 + NO_LINUX 全 PASS |
| `p6_concurrency.cpp` | flag 自旋锁 8M、16 线程 1.6e8、Treiber 栈 1.6M push/pop、refcount、shared_ptr 跨线程 | 全 PASS；TSan/ASan 0 报告 |
| `p7_alias.cpp` | 35 个 `atomic_*` 别名 + 自由函数 + 10 个 `ATOMIC_*_LOCK_FREE` | 四配置全 PASS |
| `p8_traits.cpp` | 编译期属性 vs `std::atomic`（C++11/14、-m32、LOCK） | 发现 P2-2 |

## 5. 矩阵结果

### 5.1 本地（本机 x86_64，8 核）

| 配置 | 结果 |
|---|---|
| gcc 15.2 `-O2`（RelWithDebInfo）、`-O3`、`-O0 -g` | **20/20 PASS** |
| clang 22.1 `-O3` | **20/20 PASS** |
| g++-11.5 `-O3` | **20/20 PASS** |
| g++-5.4 `-O2` | **20/20 PASS** |
| g++-4.4.7（C++98 默认 SYNC；oracle 修复后） | **19/19 PASS**（`atomic_diff_test` 按设计 SKIP） |
| ASan（`-static-libasan`） | **20/20 PASS**，0 error/leak |
| TSan | **20/20 PASS**，0 race |
| UBSan（`-fno-sanitize-recover=all`） | **20/20 PASS**，0 UB |
| `-m32`（i686） | **20/20 PASS** |
| `-m32 -march=i386`（默认后端） | 14 个可构建目标：13 PASS / 1 FAIL（`AtomicBasicOps.BoolSpecialization` 断言 `is_lock_free()==true`，i386 锁池为 false —— B4 边界，测试未门控）；另 4 个显式 SYNC TU **链接失败**（P1-2），`atomic_diff_test` 的 C++14 参考侧（libstdc++ `std::atomic`）同样需要 libatomic → 链接失败 |
| `-DCXX14_FORCE_SYNC_BACKEND` | **20/20 PASS** |
| `-DCXX14_FORCE_LOCK_BACKEND` | 14/20（6 项测试假设未门控，P2-1） |
| `-O3 -D_FORTIFY_SOURCE=2 -Wall -Wextra -pedantic -Werror`（g++15/11/5.4/4.4、clang22 头文件编译） | 全 rc=0（0 warning） |

### 5.2 远端矩阵（沙箱 ssh 修复后）

- 修复方式：`export PATH=/home/wpx/桌面/tmp/main-project/_wt/fix-code-functional/_hunt/bin:$PATH`（包装器 `-F /dev/null` + 别名展开）。
- 已实测：**ubuntu16（g++ 5.4，CMake 3.5，`-O2 -m64`）**：`ctest` 335 项中 **atomic 模块 16/16 + 公开矩阵相关 0 失败**；全量 4 项失败全部在**非 atomic 的 infra/gate 用例**（`cxx14_cross_compile_fail_repro_void_neg`、`gcc_tests`、`module_guard`、`negative_tests`），属其它模块/门禁既有项（见 lead 汇总），不构成本模块缺陷。
- centos6（g++ 4.4.7 + clang 3.4，el6，32/64 位）**结论不可用**：`_matrix/run_matrix.sh` 在 CMake 2.8.12 上 `ctest --test-dir` 不支持（ctest 2.8 无该选项），且远端快照早于 main 的 oracle 正则修复（`bitset_oracle_test` 仍链接失败）→ 远端 el6 全量矩阵需 lead 修 runner/重跑；**el6 的 atomic 证据以本地 g++ 4.4.7 为准（19/19 PASS）**。
- 未执行：ubuntu22（gcc 11）、macos（Apple clang 17）、win11（MSVC 19.51）——沙箱时间窗/`run_win11.sh` 未跑；MSVC 后端仍无运行时验证（P3-3）。
- 已知环境限制：本机 8 核被 8 个队友同时编译过载，矩阵按 lead 要求 `-j2` 上限 + 本地只跑 atomic 单测。
- **push 不可用**：沙箱无 GitHub 凭据（lead 指示不 push）→ 分支 + commit hash 回 lead。

## 6. 结论与建议优先级

1. **P1-2 链接期 libatomic 边界（task-17）**：SYNC 后端在无 cmpxchg 的 i386 上未链接 libatomic → 链接失败；CMake 探测 + 降级/`-latomic`/`#error` 三选一，并补 `-march=i386` 矩阵。
2. **P2-1 FORCE_LOCK 测试门控**：6 处测试假设与 B3 文档矛盾，修测试（或 matrix runner 互斥 force 宏）后才能宣称「三后端 8×3 全绿」。
3. **P2-2 trivially destructible**：C++11+ 改 `= default` 析构，补文档 B 行；对泛型/共享内存用户有意义。
4. P3：ARM SC 边界文档化（P2-4 风险）、`atomic_ref_fence_acq_rel` 假共享、win11 MSVC 列、2038。


---

## 7. 修复状态（task-17，2026-12-07，commit e4c658e）

| # | 状态 | 修复内容 | 回归证据 |
|---|---|---|---|
| P1-2 | **FIXED** | `atomic_backend.hpp` 新增 `__GCC_HAVE_SYNC_COMPARE_AND_SWAP_4` 判据：无 486+ RMW 目标上 SYNC 后端**整体降级 LOCK**（宏=0、is_lock_free false、无 libatomic 引用）；新增 `CXX14_ATOMIC_SYNC_ACTIVE` 公开门控宏 | `-m32 -march=i386 -DCXX14_FORCE_SYNC_BACKEND` 探针链接+运行通过（原 5 个 `undefined reference to __sync_*`）；i386 库本体 19/19（不链接 libatomic）、全量 20/20；`default_backend:No486SyncDowngradeSemantics` |
| P2-1 | **FIXED** | 4 个 sync 专属 TU 按目标 RMW 可用性 + 未 force 其它后端门控；`atomic_backend_matrix.hpp` 按最终 `CXX14_ATOMIC_BACKEND` 分支；`BoolSpecialization` 按 `ATOMIC_BOOL_LOCK_FREE` 断言；oracle diff 的 `is_lock_free` 新增 `ATOMIC_DIFF_AUX_BACKEND_DEPENDENT` 哨兵不跨实现比较 | FORCE_LOCK **20/20**、FORCE_SYNC 20/20、默认 20/20；-m32 20/20 |
| P2-2 | **FIXED** | 删除 17 处用户定义空析构（隐式析构）→ `atomic<T>`/`atomic_flag` trivially destructible；`types_test` 加 GCC/Clang 内建编译期断言 | `std::is_trivially_destructible` C++14 断言通过（g++/clang++）；C++98 档内建断言通过 |
| P2-4/P3 | **DOCUMENTED** | `docs/test-contract/atomic.md`：B3 补 SYNC 内联判据、新增 B7（i386 SYNC 降级锁池/无 libatomic）、B8（trivially destructible）、§6.4 task-17 修复记录；`_matrix/local_baseline.sh` 补 i386/sync/lock 四列 | contract_refs PASS（52 行计数） |
| P3-3 MSVC | **待 win11** | 本轮已提交 fix 后跑 win11 MSVC x64/x86 矩阵（atomic 函数用例；infra/gate 失败另行归口） | `_matrix/results/fix-at-msvc-*.txt` |

修复后全量：**ctest 335/335 PASS、run_all 14/14 PASS**；本地 12 配置 atomic 全绿（gcc15 O2/O3/Debug、gcc11/5.4/4.4、clang22、-m32、i386、FORCE_SYNC、FORCE_LOCK、TSan/ASan/UBSan 0 报告、0 warning）。
