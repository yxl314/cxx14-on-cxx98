# R2-HUNT-atomic — atomic 模块 Round-2 盲猎报告

- 任务：task-5（hunter-atomic2），盲猎 `src/include/cxx14/atomic/**` + `src/tests/unit/atomic/**`
- 口径：`docs/round2-hunting-spec.md`（只记 B1/B2/B3 **运行期**缺陷；语言限制、纯编译期差异不记；
  `docs/test-contract/atomic.md` 已声明的 B/C/D 边界不算缺陷，除非实现与声明不符）
- 环境：本机 gcc 15.2.0 / clang 22.1.2（x86-64，可 `-m32`）；`ssh centos6` gcc 4.4.7 + clang 3.4.2；
  `ssh ubuntu16` gcc 5.4.0 + clang 3.8.0。ASan/UBSan/TSan 可用。
- 基线：仓库 HEAD `caa4e39`；现有 atomic 单测 16/16 在 Release / Debug / clang-Release 三种 build 下全绿；
  负向用例 **14/14 PASS**（C/D 类确实不提供）。
- 实验资产：`hunt-reports/atomic/`（探针源码）+ `hunt-reports/atomic/evidence/`（输出/日志）。
- 未修改任何产品源码与既有测试（`git status` 无改动）。

---

## 0. 结论摘要

**未发现可复现的 B1/B2/B3 运行期缺陷（B1=0，B2=0，B3=0）。**

依据：

1. **逐值差分**：777 行输出（752 项逐操作观测）覆盖 12 个整型特化 × 全成员/运算符/自由函数、
   bool、指针（含 `void*`/`const T*`/函数指针）、`atomic_flag`、`is_lock_free`/`ATOMIC_*_LOCK_FREE`；
   本机 gcc15 `-std=c++98` 三后端与 std `-std=c++14` 同机对拍，**除已声明边界外逐字一致**。
2. **随机算子序列差分**：41,000 行随机操作（同 seed，14 整型 + bool + 指针）在 11 种远端配置
   （centos6 gcc4.4.7 / ubuntu16 gcc5.4 × default/sync/lock × 64/32 位 × clang）**md5 与 std 参考完全相同**。
3. **并发语义**：计数 RMW、CAS 栈、Treiber 栈、atomic_flag 自旋互斥、严格 seq_cst Dekker 反例、
   seq_cst 发布-消费、指针 fetch_add 并发、8 字节计数——三后端 × 本机/centos6/ubuntu16 × 64/32 位全部正确；
   **gcc15 / clang22 TSan 0 race**（LOCK/SYNC/默认后端均为 0）。
4. **UB/内存工具**：ASan+UBSan（`-fno-sanitize-recover=all`）在差分探针、41000 行随机回绕探针、
   并发探针、兼容设施探针上 **0 runtime error / 0 ASan error**（含 `-m32`）。
5. **接口完整性**：C++14 `<atomic>` 的 A 类接口逐名核对齐全；C/D 类缺失由负向用例证明；
   未发现「应提供却缺失」（B2）或「提供却行为有误」（B3）的运行期现象。

已声明的边界（B1/B3/B4、老编译器宏回退、i386 全降级）逐条复核**与契约声明一致**，见 §4，不计缺陷。

---

## 1. 覆盖矩阵

### 1.1 类型 × 接口

| 类型 | 覆盖的操作 |
|---|---|
| `atomic<char/signed char/unsigned char/short/ushort/int/uint/long/ulong/long long/unsigned long long/wchar_t>`（12 个整型特化） | 构造/load/store/exchange/CAS weak+strong（成功、失败回写）/`fetch_add/sub/and/or/xor`（旧值）/`++ -- += -= &= \|= ^=`（前缀新值、后缀旧值）/`operator=`/`operator T`/自由函数全套/极值二补回绕（max 上溢、min 下溢）/`is_lock_free`+`atomic_is_lock_free` |
| `atomic<bool>` | 构造/load/store/exchange/CAS weak+strong（成功/失败回写）/赋值/转换/自由函数/lock-free |
| `atomic<T*>`（`int*`、`char*`、`double*`、`void*`、`const int*`、函数指针 `int(*)(int)`） | 构造/load/store/exchange/CAS（含失败回写与 `nullptr`）/`fetch_add/sub`（**元素单位**、正负偏移）/`++ -- += -=`（前后缀返回值）/自由函数/lock-free |
| `atomic_flag` | 默认状态（契约 B2：clear）、`test_and_set` 状态机/幂等/独立实例/自由函数/多线程互斥 |
| 宏 | `ATOMIC_BOOL/CHAR/CHAR16_T/CHAR32_T/WCHAR_T/SHORT/INT/LONG/LLONG/POINTER_LOCK_FREE` 与运行期 `is_lock_free()` 一致性（同机与 std 对拍） |
| 非标准兼容设施（契约 §1.8 A27–A31） | `cxx14::spinlock`（lock/try_lock/unlock/互斥）、`CXX14_ATOMIC_LOCK_GUARD`、`detail::refcount_ops`（并发 ±1、add_ref_lock）、`atomic_contract::*` |

**结构体 / 泛型类型**：`atomic<T>` 主模板按契约 C6（A12）只声明不定义（C++98 无法判定
trivially-copyable）→ 属已声明 C 类；负向用例 `neg_generic_type_not_provided` /
`neg_generic_long_double_not_provided` PASS。`atomic_thread_fence` / `atomic_signal_fence` 为契约 C3/C4
（单序政策不提供）→ 无运行期接口可测，负向用例 PASS。

### 1.2 后端 × 平台 × 工具

| 平台/编译器 | 后端 | 差分探针 | 随机算子差分 | 并发压力 | 工具 |
|---|---|---|---|---|---|
| 本机 gcc 15.2 x86-64 | 默认 `__atomic_*` / `FORCE_SYNC` / `FORCE_LOCK` | ✅ 752 项 | ✅ 41000 行 | ✅ 9 组（含 8B 计数） | UBSan+ASan 0；gcc15 TSan 0 race；clang22 TSan 0 race |
| 本机 gcc 15.2 `-m32`（i686，cmpxchg8b） | 默认 / SYNC / LOCK | ✅ | ✅ | ✅（含 B4 降级路径 8B 计数） | UBSan 0 |
| 本机 gcc 15.2 `-m32 -march=i386`（无 cmpxchg8b） | 默认（全部宽度降级锁池） | ✅（与 std+libatomic 仅 lock-free 差异，宏=1 合法） | — | — | — |
| centos6 gcc 4.4.7 x86-64（**无 `__atomic`，走 shim + SYNC 后端**） | 默认(SYNC/shim) / FORCE_LOCK | ✅ | ✅ md5 同 std | ✅ | — |
| centos6 gcc 4.4.7 `-m32`（8B 类型降级锁池） | 默认(SYNC) / FORCE_LOCK | ✅ | ✅ md5 同 -m32 std | ✅ | — |
| ubuntu16 gcc 5.4.0 | 默认 / SYNC / LOCK | ✅ | ✅ md5 同 std | ✅ | UBSan+ASan 0（64/32 位） |
| ubuntu16 gcc 5.4 `-m32` | 默认 / SYNC | ✅ | ✅ md5 同 -m32 std | ✅ | UBSan+ASan 0 |
| centos6 clang 3.4.2 / ubuntu16 clang 3.8.0 | 默认（`__atomic`） | ✅ | ✅ md5 同 std | ✅ | — |

### 1.3 附加检查

- **头文件卫生**（BUG-atomic-002/003/CXX14-002/003 回归点）：包含后 `noexcept/constexpr/alignas/alignof`
  不泄漏；`__glibcxx_assert` 恢复宿主定义（`-D_GLIBCXX_ASSERTIONS` 下 `vector` 越界断言照常 abort）。
- **锁池散列冲突压力**（LOCK 后端）：`probe_array_pool.cpp` — 256 个不同地址的 `atomic<int>`（散列到 64 把锁）
  × 8 线程 × 20000 轮，并含堆对象数组；**逐元素无丢更新**（160000/元素）、TSan 0 race、无死锁。
- **跨 TU 一致性**（锁池静态成员合并）：两个 TU 各自取 `atomic_lock_pool::select(同一地址)` 得到**同一把锁**；
  跨 TU 并发 8B 计数（默认/LOCK/-m32 SYNC 降级）无丢更新。
- **负向用例** 14/14 PASS（C/D 类缺失为真）。
- **现有单测** 16/16 PASS × 3 种构建（Release gcc / Debug gcc / Release clang）。

---

## 2. 缺陷清单

**无。**

（B1=0，B2=0，B3=0。以下 §4 的边界项均已在 `docs/test-contract/atomic.md` 明确声明，
按 hunting-spec §0/§5 不计缺陷；§5 的工具差异为工具限制，非库缺陷。）

---

## 3. 复现方式（探针与命令）

探针源码（全部自包含、不放产品源码/测试目录）：
`hunt-reports/atomic/{probe_atomic_diff,probe_fuzz_ops,probe_atomic_threads,probe_treiber,probe_ptr_edge,probe_compat,probe_hygiene,probe_misalign,probe_tu_*}.cpp`

### 3.1 逐值双标准差分（std c++14 对拍）

```bash
INC=/home/wpx/桌面/tmp/cxx14-local/on_cxx98/src/include
D=/home/wpx/桌面/tmp/cxx14-local/hunt-reports/atomic
g++ -std=c++14 -DUSE_STD $D/probe_atomic_diff.cpp -o /tmp/probe_std   && /tmp/probe_std  > /tmp/std.out
g++ -std=c++98 -I $INC     $D/probe_atomic_diff.cpp -o /tmp/probe_cxx14 && /tmp/probe_cxx14 > /tmp/cxx14.out
diff /tmp/std.out /tmp/cxx14.out          # 本机默认后端：仅第 1 行 side 标识不同（752 项全等）
# 后端/位数变体：
g++ -std=c++98 -I $INC -DCXX14_FORCE_SYNC_BACKEND  $D/probe_atomic_diff.cpp -o /tmp/p_sync && /tmp/p_sync > /tmp/SYNC.out
g++ -std=c++98 -I $INC -DCXX14_FORCE_LOCK_BACKEND  $D/probe_atomic_diff.cpp -o /tmp/p_lock && /tmp/p_lock > /tmp/LOCK.out
g++ -m32 -std=c++14 -DUSE_STD $D/probe_atomic_diff.cpp -o /tmp/p_std32 && /tmp/p_std32 > /tmp/std32.out
g++ -m32 -std=c++98 -I $INC $D/probe_atomic_diff.cpp -o /tmp/p_32 && /tmp/p_32 > /tmp/cxx1432.out
diff /tmp/std32.out /tmp/cxx1432.out      # -m32 默认后端：仅第 1 行不同
```

实际输出（证据 `evidence/diff_summary.txt`、`evidence/std.out`、`evidence/cxx14.out`）：

```
# std vs cxx14 default backend (x86-64 gcc15)
1c1
< probe: side=std __cplusplus=201402
---
> probe: side=cxx14 __cplusplus=199711 backend=2
# 即除首行外 0 值差异（752/752 项一致）
```

`-m32 -march=i386`（无 cmpxchg8b；std 侧必须 `-latomic`，cxx14 侧可无 libatomic 链接）：

```
$ diff i386_std.out i386_cxx14.out | grep -c '^[<>]'   # 142 行，全部是 is_lock_free 值：
# std(libatomic 运行期判据)=1，cxx14(编译期 always_lock_free 保守判据)=0；
# ATOMIC_*_LOCK_FREE 两侧同为 1（"sometimes"），宏=1 不要求运行期 true → 标准合法
```

### 3.2 随机算子序列差分（同 seed 逐行对拍）

```bash
g++ -std=c++14 -DUSE_STD $D/probe_fuzz_ops.cpp -o /tmp/fz_std && /tmp/fz_std > /tmp/fz_std.out   # 41000 行
g++ -std=c++98 -I $INC $D/probe_fuzz_ops.cpp -o /tmp/fz_def && /tmp/fz_def > /tmp/fz_def.out
diff -q /tmp/fz_std.out /tmp/fz_def.out        # 相同（md5 c6a59b9d…）
# 三后端 + -m32 三后端 + 远端 5 种编译器配置：md5 全部与本地 std 相同
```

证据：`evidence/fuzz_md5.txt`（本地三后端 + 两套 -m32）、`evidence/platform_matrix.txt`
（centos6 gcc4.4.7 / clang3.4.2、ubuntu16 gcc5.4 / clang3.8 共 11 份远端输出 md5 与 std 相同）。

### 3.3 多线程语义压力（含严格 seq_cst 反例检测）

```bash
g++ -std=c++98 -I $INC -O2 -pthread $D/probe_atomic_threads.cpp -o /tmp/th_def && /tmp/th_def
g++ -std=c++98 -I $INC -O2 -pthread -DCXX14_FORCE_SYNC_BACKEND ... ; -DCXX14_FORCE_LOCK_BACKEND ...
g++ -std=c++98 -I $INC -O2 -pthread -fsanitize=thread -O1 -g $D/probe_atomic_threads.cpp -o /tmp/tsan_def
```

gcc15 本机 default 后端实际输出（三后端逐字相同，见 `evidence/tsan_*.log`）：

```
counter            = 800000 (expect 800000) OK
counter64          = 200000 (expect 200000) OK
casstack nodes     = 8 (expect 8) OK
flagspin counter   = 80000 (expect 80000) OK
dekker both-zero   = 0 (expect 0) OK          # 严格 seq_cst 双向握手反例检测
pub seen data==0   = 0 (expect 0) OK
ptr offset         = 400000 (expect 400000) OK
```

`probe_treiber.cpp`（4 线程各 push 5000 + 4 线程并发 pop，校验总数/重复/缺失/空栈）：

```
popped=20000 (expect 20000) dups=0 (expect 0) missing=0 (expect 0) head_null=1
OK
```

### 3.4 工具

| 工具 | 命令要点 | 结果 |
|---|---|---|
| TSan gcc15 / clang22 | `-fsanitize=thread -O1 -g -pthread`，default/sync/lock，threads+treiber 探针 | **0 `WARNING: ThreadSanitizer`**，全部断言 OK |
| ASan+UBSan gcc15 | `-fsanitize=undefined,address -fno-sanitize-recover=all`，差分/fuzz/并发/兼容探针 × 三后端（含 `-m32`） | **0 runtime error / 0 ASan error** |
| UBSan+ASan gcc5.4 (ubuntu16) | 同上（64/32 位） | 0 |
| 负向测试 | `python3 src/tools/run_negative_tests.py --repo src --module atomic --cxx g++` | 14/14 PASS |
| 现有单测 | `build-gcc-rel` / `build-gcc-debug` / `build-clang-rel` 下 `cxx14_test_unit_atomic_*` | 16/16 PASS × 3 |

---

## 4. 契约声明边界复核（**已声明，不计缺陷**）

> 契约依据：`docs/test-contract/atomic.md`。以下每项都做了独立复现，结论=实现与声明一致。

### 4.1 B1 默认构造值初始化（契约 atomic.md:38 A11 / :93 B1）

- 现象：`atomic<T> a;`（T 整型/bool/指针）后 `a.load()` 为 0/false/空；std C++14 默认构造不初始化。
- 复现：`probe_fuzz_ops.cpp` 首版在未显式初始化的对象上操作时，std 侧读到不确定值、cxx14 侧读到 0
  （fuzz 首版 diff 只看得到该项差异）；显式 `atomic<T> a(0)` 后两侧 41000 行全等。
- 判定：契约 B1 明确"本库默认构造值初始化，比 C++14 更确定，不是缺陷" → 不计。

### 4.2 B2 atomic_flag 默认构造即 clear（契约 atomic.md:53 A16 / :94 B2）

- 复现（默认后端与 FORCE_LOCK 后端结果相同）：

  ```cpp
  #include <cxx14/atomic/atomic.hpp>
  int main(){ cxx14::atomic_flag f; bool a=f.test_and_set(); bool b=f.test_and_set();
              // a=false（默认构造即 clear），b=true（已置位）
  }
  ```
  实际输出 `first_tas=0 second_tas=1`。与契约 B2 一致（std 侧默认构造后必须 `ATOMIC_FLAG_INIT`/`clear()`，
  该宏按 D3 已删除）→ 不计。

### 4.3 B3 `is_lock_free()`/宏取值随后端变化（契约 atomic.md:95 B3 / :223-231 §6.1）

- `-DCXX14_FORCE_LOCK_BACKEND`：全部类型宏=0、`is_lock_free()==false`（自旋锁池实现，如实反映）。
  复现：`diff std.out LOCK.out` 共 100 行差异**全部**是 `is_lock_free`/`atomic_is_lock_free` 值
  （std=1/cxx14=0），其余 752 项运行值一致。判定：契约 B3 明确声明 → 不计。
- 默认后端三平台（gcc15/gcc5.4/clang3.4/3.8）宏=2 且 `is_lock_free()==true`，与 std 逐值相同（A9 断言成立）。
- `-m32` 默认后端：`ATOMIC_LLONG_LOCK_FREE=2` 且 `atomic<long long>::is_lock_free()==true`，与 std 相同
  （历史 BUG-atomic-002 回归点未被破坏）。

### 4.4 B4 SYNC 后端宽类型降级（契约 atomic.md:96 B4 / :247-250 §6.4）

- 组合：`-m32 -DCXX14_FORCE_SYNC_BACKEND` + 8 字节类型。复现：
  `g++ -m32 -std=c++98 -I $INC -DCXX14_FORCE_SYNC_BACKEND probe_atomic_diff.cpp` 后对拍：
  `llong/ullong` 的 `is_lock_free()/atomic_is_lock_free()` = false，宏仍=2 —— 与 std 差 6 行。
- 判定：契约 B4 已逐字声明"仅该组合的已知边界（宏=2 但非 __atomic 代码路径），默认后端无此矛盾"
  → **不计缺陷**（实现与声明一致）。
- 补充：GCC 4.4.7（无 `__GCC_ATOMIC_*_LOCK_FREE`）的默认 SYNC 后端在 `-m32` 下宏回退为 **1**
  （"sometimes"），运行期 8B `is_lock_free()==false`；1 与 false 不矛盾（契约 B3 同款声明）→ 不计。

### 4.5 老编译器 shim / 老编译器宏回退（契约 atomic.md:14、:36 A9；`atomic.hpp:2562-2569`、`atomic_backend.hpp:160-185`）

- centos6 gcc 4.4.7 无 `__atomic_*` → 走 `detail::atomic_builtin_shim` + SYNC 后端；`ATOMIC_*_LOCK_FREE`
  无编译器权威宏 → 契约声明"按 `__sync_*` 可用性给保守值 1"。实测 10 个宏均为 1，运行期
  `is_lock_free()` 对 ≤指针宽度类型为 true、8B/-m32 降级为 false；与声明一致 → 不计。
- shim 路径实测正确：12 整型 + bool + 指针（含指针 fetch_add 的字节 CAS 循环、8B 降级锁池）
  与 std 的 41000 行随机序列 md5 相同（`evidence/platform_matrix.txt`）。

### 4.6 i386（无 cmpxchg8b）全宽度降级（文件末 B 边界注释、契约 B3）

- 复现：`g++ -m32 -march=i386 -std=c++98 probe_atomic_diff.cpp`（cxx14 无需 `-latomic` 即链接成功）；
  std 侧必须 `-latomic`。
- 结果：所有类型降级锁池、`is_lock_free()==false`；std（libatomic 运行期按 CPU 能力）报 true；
  `ATOMIC_*_LOCK_FREE` 两侧同为 1。宏=1 → 运行期 false 合法；且这是文件末声明的"非恒定无锁宽度降级
  锁池，避免拖进 libatomic"设计 → 不计缺陷（属已声明 B 边界）。

### 4.7 其它已声明 C/D 类（契约 atomic.md:112-126）

`memory_order`/弱序/`*_explicit`/`atomic_thread_fence`/`atomic_signal_fence`/`kill_dependency`/
泛型 `atomic<T>`/`atomic_char16_t/32_t`/`atomic_init`/`ATOMIC_VAR_INIT`/`ATOMIC_FLAG_INIT`/
volatile 原子操作/拷贝构造赋值封印：负向用例 14/14 PASS，确认"真的没有" → 不计缺陷。

---

## 5. 工具/环境限制（非库缺陷，登记避免误判）

1. **gcc 5.4 的 TSan 不建模 `__atomic_test_and_set/__atomic_clear` 的 happens-before**：
   ubuntu16 gcc5.4 TSan 对 `probe_atomic_threads.cpp` 的 atomic_flag 自旋互斥段报 plain counter
   "data race"。**对照实验**：同一模式换 `std::atomic_flag`（`ctl_flag.cpp`）在 gcc5.4 TSan 下
   报完全相同 race（exit=66）；同一 cxx14 探针在 **gcc15 / clang22 TSan 下 0 race**。
   → 旧工具局限，非库缺陷。
2. 本地 Ubuntu 26 的 ASan 需要 `ASAN_OPTIONS=verify_asan_link_order=0`（系统库顺序告警），
   否则运行期拒绝启动；设置后 0 error。
3. `-m32`（i386 ABI）下 C++98 的 `alignas(x)` 映射为空（语言适配）：`alignof(atomic<long long>)`
   在 -m32 为 4（std 为 8），`sizeof(struct{char[60]; atomic<long long>;})` 为 68（std 72）。
   这是**编译期布局/语言能力差异**（不在 B1/B2/B3 范围）。额外做了运行期兜底验证：
   4 线程对 4 对齐且跨 cache line 的 8B 原子 RMW（`probe_misalign.cpp`，-m32 / -m32+FORCE_SYNC）
   **无丢更新**（x86 允许非对齐 lock 指令），未观察到运行期错误。
4. 本机无 ARM 目标、win11/MSVC 分支未执行（平台已有明确排除口径，MSVC 无 `__sync` 不算）→ 未覆盖。
   理论上 LOCK 后端用"每对象锁"实现单一 seq_cst：x86 上所有 locked 指令全序，实测严格
   Dekker/发布-消费/TSan 均正确；非 x86 弱序架构的可移植性未验证（无机器，不计缺陷）。

---

## 6. 未解决项 / 残余风险

- T-CONTEXT §3 的 `std_deps_guard` S1 失败（`atomic_backend.hpp` 的 `#include <atomic>` 未被
  `probe_std_deps.py` 分类）是**门禁/静态扫描问题**，非 atomic 运行期缺陷，本报告不重复登记（lead 已知）。
- `atomic_flag`/`atomic<T>` 的异步信号安全性：默认后端无锁路径为内建指令（符合
  [support.runtime] 对无锁原子的要求）；LOCK 后端按契约 B3 明确非无锁，未承诺信号安全 → 未作为缺陷。
- 非 x86 弱序架构（ARM/POWER）未验证（无目标机）；B4 组合在非 x86 上语义（lock 池）仍正确，
  但 `is_lock_free` 与宏的一致性口径需另行复核。

---

## 7. 资产清单（可他人复跑）

| 文件 | 用途 |
|---|---|
| `hunt-reports/atomic/probe_atomic_diff.cpp` | 752 项逐值双标准差分（12 整型/bool/指针/flag/宏/lock-free） |
| `hunt-reports/atomic/probe_fuzz_ops.cpp` | 41000 行随机算子序列差分（同 seed） |
| `hunt-reports/atomic/probe_atomic_threads.cpp` | 并发：计数/8B 计数/CAS 栈/flag 互斥/严格 Dekker/发布-消费/指针 |
| `hunt-reports/atomic/probe_treiber.cpp` | Treiber 栈并发 push/pop 压力 |
| `hunt-reports/atomic/probe_ptr_edge.cpp` | `void*`/`const T*`/函数指针原子特化 |
| `hunt-reports/atomic/probe_compat.cpp` | spinlock / lock_guard / refcount_ops / atomic_contract（契约 §1.8） |
| `hunt-reports/atomic/probe_hygiene.cpp` | 宏泄漏与 `__glibcxx_assert` 恢复（BUG-atomic-002/003/CXX14-002/003 回归） |
| `hunt-reports/atomic/probe_misalign.cpp` | -m32 对齐/布局差异的运行期兜底（非缺陷观察） |
| `hunt-reports/atomic/probe_tu_{a,b,main}.cpp` | 跨 TU 锁池合并与跨 TU 8B 计数 |
| `hunt-reports/atomic/probe_array_pool.cpp` | LOCK 后端 256 对象锁池散列冲突并发压力 |
| `hunt-reports/atomic/evidence/` | 全部输出/日志：`diff_summary.txt`、`fuzz_md5.txt`、`platform_matrix.txt`、`sanitizers_and_stress.txt`、`std*.out`、`cxx14*.out`、`tsan_*.log`、`ttr_*.log`、`i386_*.out` |
