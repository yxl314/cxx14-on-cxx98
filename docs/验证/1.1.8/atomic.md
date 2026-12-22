# atomic 模块 1.1.8 审查报告（标准属性 / 对齐 / TLS）

| 项 | 内容 |
|---|---|
| 版本 / 属性族 | 1.1.8（标准属性 `[[noreturn]]` / `[[deprecated]]` / `[[carries_dependency]]`；对齐 `alignas` / `alignof` / `CXX14_ALIGNAS` / `CXX14_ALIGNOF` / `CXX14_ALIGNOF_DIRECT` / `CXX14_ALIGNED_TYPE` / over-aligned / `operator new`；TLS `thread_local` 载体与公开 API 缺口） |
| 模块 | `atomic`：公开聚合头 `include/cxx14/atomic/atomic.hpp`（2764 行）、`include/cxx14/atomic/detail/` 2 个转发头（各 9 行）、`include/cxx14/detail/atomic/` 2 个后端支撑头（`atomic_futex.hpp` 362 行、`atomic_futex_platform.hpp` 68 行）；**库实现 0 改动** |
| 任务 | `task-187`（1.1.8 审查线程池；原 owner `w118-2` 失败后由 lead 重派 `w118b-2` 接续完成；复用并纠正其 `/tmp/cxx14-118-worker2/probes` 遗留探针） |
| worktree / 分支 / 基线 | `/home/wpx/桌面/tmp/cxx14-111-base` / `ver118/integration` @ `069fe61a3fb93df681981a213b009b0e8ef3dd27`（工作区含 lead 与其它 worker 未提交改动；只读基线，未 commit / 未切分支 / 未建 worktree） |
| 参考 | `接口属性审查范围.md` §5（1.1.8 行；属性族 / 对齐 / TLS 审查项）；`docs/1.1.8计划书.md`；`docs/铁面测试规范.md` R1–R16；`tests/cxx14/README.md`；`docs/test-contract/atomic.md`（B9–B11、§3 #19–#20）；`docs/验证/1.1.7/atomic.md`（报告 9 节基线）；`docs/验证/1.1.6/atomic.md`（MSVC x86 8 字节 load 修复）、`GCC 6.4`（`third_party/gcc-6.4/`）`bits/atomic_base.h:243-246`（`_S_alignment = max(sizeof, alignof)`）与 `:152`（`atomic_flag` 无 `alignas`） |
| 审查日期 / 编译器 | 2026-12-22；本机 Ubuntu 26.04.1 LTS x86_64（Linux 7.0.0-31-generic），`g++ (Ubuntu 15.2.0-16ubuntu1) 15.2.0`、`Ubuntu clang version 22.1.2`；严格档 `-std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors`（-m32 探针另加 `-m32`） |
| 结论 | **P0 = 0**（源码未改）；**P1 = 0 / P1-B = 0**（无近似实现项）；**P2 = 2**（① 新增 C++14 正向证据 TU + 2 条 C++14 负向；② 契约计数/B9–B11/负向清单/文末 1.1.8 复核节与本报告同步）；**B 类边界 +3（B9 TLS 载体、B10 标准属性零消费点、B11 对齐 `_S_alignment`/over-aligned/`operator new`）**；C/D 类 8+4 不变；`include/cxx14/atomic/**` 与 `include/cxx14/detail/atomic/**` **未改**（1.1.6 MSVC x86 8 字节 load 修复与 constexpr 修复均未回退） |
| 测试 | 新增 `tests/cxx14/atomic/atomic_cxx14_attrs_align_tls_test.cpp`（477 行、6 TEST、14 处 `static_assert`、140 处 `EXPECT_*`、3 个 `CONTRACT:` 标记 B9–B11）；新增负向 `tests/negative/atomic/neg_atomic_not_overaligned.cpp`（24 行）、`neg_atomic_alignment_not_weakened.cpp`（22 行，均 `NEG-STD: c++14` + `NEG-EXPECT` + `NEG-LINE`）；既有 18 个 atomic TU 与 21 条负向未改动并回归通过 |
| 验证 | 两编译器严格档直接编译运行 19 TU × 2 = **38/38 PASS**（每编译器 95 TEST = cxx14 20 + unit 75）；负向 **23/23 PASS**（两编译器）；独立 CMake/Ninja `/tmp/w118b-2-atomic/build` 构建 atomic 相关目标 rc=0，`ctest -R atomic` **21/21 Passed**；`-m32` 对齐/尺寸/std 对拍探针 **4 组全 rc=0、SAME**；门禁 contract refs 5/5、purity 16/16、includes PASS、license bad=0、layer PASS、layout PASS、platform 10/10、`git diff --check` rc=0 |
| 文件清单 | 新增：1 个 C++14 测试 TU、2 条 C++14 负向、本报告；修改：`docs/test-contract/atomic.md`；**未改**：`include/cxx14/atomic/**`、`include/cxx14/detail/atomic/**`、`include/cxx14/detail/platform/**`、`tests/CMakeLists.txt`、tools、根文档、version、既有测试 |
| 独立构建/验证目录 | `/tmp/w118b-2-atomic/`（`gt/` 自建 gtest 静态库、`bin/` 直接编译产物与日志、`probes/` 对齐/属性/诊断探针、`build/` 独立 CMake/Ninja 构建；复用 `/tmp/cxx14-118-worker2/probes` 并修正） |

## 0. 结论摘要

| 严重级 | 数量 | 处理 |
|---|---|---|
| **P0** | **0** | 无库头硬错误/语义差异；标准属性、对齐、TLS 三族在 atomic 公开面均无缺陷；1.1.6 MSVC x86 8 字节 load 修复（`detail/platform/compiler/msvc_atomic.hpp:24-25` x86 8 字节 load 走 `_InterlockedCompareExchange64`）与 constexpr 修复保持，未回退；库实现 0 改动 |
| **P1 / P1-B** | **0** | 无近似实现项；标准属性/对齐/TLS 在 C++98 与 C++14 档的差异均落入既有 B 口径（C++98 走编译器扩展拼写、非标准公开兼容设施、关键字缺失） |
| **P2** | **2** | ① 证据补强：新增 C++14 结构/运行期 TU（自然对齐/数组/成员/静态存储/`alignas` 缓冲/`aligned_storage`/`operator new`/over-aligned 包装/TLS 每线程状态/完整公开面 `-Werror` 哨兵）+ 2 条对齐负向；② 契约同步：§0 计数与 1.1.8 变更行、§1.7 新增 B9–B11 行、§3 新增 #19–#20、§7 核对清单、文末「1.1.8 标准属性 / 对齐 / TLS 审查」节，以及本报告 |
| **C 类（明确不提供）** | **0 新增** | `[[deprecated]]` 公开名、`carries_dependency`/`memory_order_consume`/`kill_dependency`、公开 TLS API、C++14 aligned-new 均按既有 C/D 或语言/标准边界不提供，不伪造；B10/B11/B9 登记 |
| **B 类新增** | **3** | B9 TLS 载体边界、B10 标准属性零消费点、B11 对齐（`_S_alignment`/over-aligned/`operator new`）——见契约 §1.7 与本文 §5 |

- **范围对照**：`接口属性审查范围.md` §5 要求复核 1.1.8 三族——① 标准属性公开消费点（`[[noreturn]]`/`[[deprecated]]`/`[[carries_dependency]]`，无适用项须给 grep/探针证据并登记 B/C）；② 对齐（`CXX14_ALIGNAS`/`CXX14_ALIGNOF`/`CXX14_ALIGNOF_DIRECT`/`CXX14_ALIGNED_TYPE` 在 C++14 标准拼写映射后的原子对齐与 i386 ABI 探针、over-aligned、`operator new`）；③ TLS（`thread_local` 公开 API 缺口登记、内部 TLS 载体，不新增公开 TLS API）。三项均已完成且结论为结构性无 P0。
- **与 `docs/1.1.8计划书.md` 的差异**：计划书 atomic 行按「标准属性 / 对齐 / TLS 只读审计 + 证据/契约补强」估算；本次实测**源码无需改动**（P0=0，P2 为测试/契约/报告），未超出计划书口径；`include/cxx14/atomic/**` 与 `include/cxx14/detail/atomic/**` 零改动。建议 lead 在计划书 atomic 行备注「审计完成：源码未改，B9–B11 登记，P2 测试/契约补强（task-187）」。
- **验证概览**：见上表「验证」与 §5；未执行项见 §5 末与 §6。

## 1. 审计口径与范围

### 1.1 P 级与判定口径（1.1.8）

- **P0**：公开接口硬编译错误/静默行为差异、C++14 标准属性/对齐/TLS 语义与标准或 GCC 6.4 基线不符、原子对齐弱于 ABI 要求或 over-aligned 破坏标准可观察语义、对齐/属性宏映射在 C++14 档错误等必须修复项。
- **P1**：非硬错误但语义/契约不完整；**P1-B**：C++98/C++11 语言或实现差异以近似/边界收口。
- **P2**：契约/测试/文档同步与证据补强，不改变库行为。
- 语言基线：atomic 家族是 C++98 可用的平台后端/兼容实现；C++14 档标准属性/对齐拼写由 `include/cxx14/detail/platform/compiler/attributes.hpp`（T0/lead 写域，1.1.8 标准拼写映射已合入）提供。C++14 对拍只用标准强制且各实现一致的语义/布局（`sizeof`/`alignof` 与宿主 `std::atomic`、GCC 6.4 `_S_alignment` 公式、自然对齐、`max_align_t` 上界），不写宿主内部实现字节断言。

### 1.2 检查面与源码静态证据

- **标准属性**：`[[noreturn]]`、`[[deprecated`、`[[carries_dependency`、`CXX14_NORETURN`、`CXX14_DEPRECATED*`、`CXX14_CARRIES*`、`memory_order_consume`、`kill_dependency` 在 `include/cxx14/atomic/**` 与 `include/cxx14/detail/atomic/**` 的命中；`CXX14_DETAIL_NOEXCEPT`（212 处）/`CXX14_DETAIL_CONSTEXPR`（20 处）消费面核对。
- **对齐**：`CXX14_ALIGNAS`、`CXX14_ALIGNOF`、`CXX14_ALIGNOF_DIRECT`、`CXX14_ALIGNED_TYPE`、裸 `alignas`/`alignof`、`_M_aligner`、`max_align_t`、over-aligned 用户类型、`operator new` 在 atomic 头的使用点；GCC 6.4 `bits/atomic_base.h` `_S_alignment` 基线；i386 SysV ABI 探针（`-m32`）。
- **TLS**：`thread_local`、`__thread`、内部 TLS 载体、`spinlock_pool` 存储期、`atomic_futex` 静态状态；C++14 标准 `std::atomic` 无 TLS 公开 API 的缺口登记。
- **源码事实（只读）**：
  - `atomic.hpp:56` 注释提及 `kill_dependency`（C5：不提供，负向 `neg_kill_dependency_not_provided.cpp` 锁定）；`atomic.hpp` 无 `memory_order_consume`/`memory_order_*` 公开枚举（单序 seq_cst 政策，C1）。
  - `atomic.hpp:1276-1284`：`struct CXX14_ALIGNAS(sizeof(__int_type)) _M_aligner { char _M_pad[sizeof(__int_type)]; };` + `_M_i`/`_M_align` union——C++98 无 `alignas`，经平台宏在 C++14 档展开为标准 `alignas(sizeof(T))`；作用：ILP32（i386 SysV，`long long` ABI 自然对齐 4）上把 8 字节子原子存储抬到 8 字节对齐，避免 `-Watomic-alignment` 与跨核未对齐撕裂。
  - `atomic.hpp:411-416`：`typedef CXX14_ALIGNED_TYPE(T, sizeof(T)) _Aligned; typedef CXX14_ALIGNED_TYPE(const T, sizeof(T)) _ConstAligned;`——`atomic_ops` 转发点重新声明存储对齐（BUG-atomic-007，1.1.6）；C++14 标准档 `CXX14_ALIGNED_TYPE` 仍为 GNU `__attribute__((aligned(n)))`（见 §2.2 映射表；`attributes.hpp` 不定义 C++14 档 `CXX14_ALIGNED_TYPE` 的标准等价物，C++14 无“typedef 声明对齐”标准拼写，属平台扩展 B 口径）。
  - `atomic.hpp:1283` 注释说明 32 位 8 字节类型 `alignof(atomic<T>)` 变为 8，与 `std::atomic` 一致；`atomic.hpp:1267` 整型基类 `_M_aligner` 仅针对整型/指针基类，`atomic_flag`（`CXX14_ATOMIC_FLAG_BASE`）无 `alignas`（与 GCC 6.4 `:152` 一致）。
  - `atomic.hpp:266/277/281`：`spinlock_pool` 为 `static locks_[]` 进程级数组（非 TLS）；`detail/atomic/atomic_futex.hpp`/`atomic_futex_platform.hpp` 无 `thread_local`/`__thread`。
  - 源码扫描结果：`[[noreturn]]`/`[[deprecated`/`[[carries_dependency`/`CXX14_NORETURN`/`CXX14_ALIGNOF`/`CXX14_ALIGNOF_DIRECT`/`thread_local`/`__thread`/`memory_order_consume` 在 atomic 与 detail/atomic 共 **0 命中**；裸 `alignas`/`alignof` 仅注释 `:1276-1283`；裸 `alignof` 代码 0 处。唯一 `CXX14_ALIGNAS` 代码点在 `:1284`，唯一 `CXX14_ALIGNED_TYPE` 代码点在 `:415-416`。
- **共享平台头（只读，归 T0/lead）**：`include/cxx14/detail/platform/compiler/attributes.hpp` 当前工作树有 T0/lead 的 1.1.8 未提交 diff（`40 insertions(+), 18 deletions(-)`，C++14 档 `CXX14_ALIGNAS→alignas`、`CXX14_ALIGNOF/CXX14_ALIGNOF_DIRECT→alignof`、`CXX14_NORETURN→[[noreturn]]`；C++98 档保留 `__attribute__`/`__alignof__`；GNU `__i386__` 下 C++98 `CXX14_ALIGNOF` 走 `alignof_abi` 布局探针）。atomic **未改**该头；其 diff 属 T0/lead 写域，atomic 仅消费 `CXX14_ALIGNAS`/`CXX14_ALIGNED_TYPE` 并购买该映射（C++14 档 `alignas` 展开）。
- **MSVC 后端（只读，归平台层）**：`include/cxx14/detail/platform/compiler/msvc_atomic.hpp:23-26` 记录 1.1.6 MSVC x86 8 字节 load 走 `_InterlockedCompareExchange64`（cmpxchg8b）修复；`git status --short include/cxx14/detail/platform/compiler/msvc_atomic.hpp` 为空，修复未回退；本机无 MSVC，未复测。

## 2. 审计：标准属性 / 对齐 / TLS

### 2.1 方法与原始证据（全部本机真实执行）

- **静态扫描**（`grep -rnE`）：`include/cxx14/atomic/**`、`include/cxx14/detail/atomic/**`、`include/cxx14/detail/platform/compiler/attributes.hpp`、GCC 6.4 `third_party/gcc-6.4/include/c++/6/bits/atomic_base.h`。
- **宏映射探针** `/tmp/w118b-2-atomic/probes/probe_macro.cpp`（非变参宏，打印拼写；修正 worker2 原版在 C++98 `-pedantic-errors` 下变参宏告警）：

| 宏 | C++14 g++/clang++（标准拼写） | C++98 g++/clang++（扩展拼写） |
|---|---|---|
| `CXX14_ALIGNAS(8)` | `alignas(8)` | `__attribute__((aligned(8)))` |
| `CXX14_ALIGNOF(int)` | `alignof(int)` | `__alignof__(int)` |
| `CXX14_ALIGNOF_DIRECT(int)` | `alignof(int)` | `__alignof__(int)` |
| `CXX14_NORETURN` | `[[noreturn]]` | `__attribute__((noreturn))` |
| `CXX14_ALIGNED_TYPE(int,4)` | `int __attribute__((aligned(4)))` | `int __attribute__((aligned(4)))` |

  g++/clang++ × C++14/C++98 4 组均编译/运行 rc=0，输出与上表一致（`/tmp/w118b-2-atomic/probes/probe_macro_*.out`）。
- **对齐/尺寸探针** `probe_align.cpp`（8 变体：g++/clang++ × C++14/C++98 × x64/`-m32`；每份 20 个类型断言，含 `atomic<T>` 全家族、`atomic_flag`、`CXX14_ATOMIC_BASE<T>`/`CXX14_ATOMIC_FLAG_BASE`、`alignas(16)` 结构、`CXX14_ALIGNED_TYPE(long long,8)`）：8/8 编译+运行 rc=0，全 OK。
  - x64：`atomic<int> 4/4`、`atomic_llong 8/8`、`atomic<int*> 8/8`、`atomic_flag 1/1`、`ALIGNAS(16) struct align=16`。
  - **i386（`-m32`）**：`atomic_llong size=8 align=8`（普通 `long long` `alignof=4`，由 `_M_aligner` 抬到 8）、`atomic<long> 4/4`、`atomic<int*> 4/4`、`CXX14_ATOMIC_BASE<long long> 8/8`、`atomic_flag 1/1`、`ALIGNOF(double)=4`（i386 SysV ABI）；`ALIGNOF_DIRECT(double)=4`；`ALIGNED_TYPE(ll,8) __alignof__=8`。
- **宿主 std 对拍** `probe_std_cmp.cpp`（g++/clang++ × C++14 × x64/`-m32` 4 组，重跑并落盘 `.out`）：`atomic<bool>`、`atomic<int>`、`atomic<long long>`、`atomic<int*>`、`atomic_flag` 全部 `SAME`（GCC/Clang 宿主；MSVC 宿主 `std::atomic_flag` 为 4/4，本库按 GCC 6.4 基线保持 1/1，测试不做跨宿主 flag 尺寸对拍）。i386：`atomic<long long> cxx14(size=8 align=8) std(size=8 align=8) SAME`，`GCC64 formula ll: max(sizeof=8, alignof=4)=8`。即 1.1.6 `_M_aligner` 修复与 GCC 6.4 `_S_alignment` 公式在 i386 一致。
- **属性语法/诊断探针**（`-Werror` 严格档）：
  - `probe_noreturn_diag.cpp`（`[[noreturn]]` 函数含 `return`）：g++/clang++ 均 rc=1（g++ `function declared ‘noreturn’ has a ‘return’ statement [-Werror]`；clang `function ... declared 'noreturn' should not return [-Werror,-Winvalid-noreturn]`）。
  - `probe_deprecated_diag.cpp`（`[[deprecated("probe-deprecated")]]` 调用）：g++/clang++ 均 rc=1（`is deprecated ... [-Werror=deprecated-declarations]`）。证明 C++14 标准属性在本库严格档下真实可诊断（atomic 无使用点，零回归）。
  - worker2 遗留负向探针复核：`neg_alignas_typedef.cpp`（对齐说明符位置）两编译器 rc=1 但测的是语言位置而非库证据、未采用；`neg_alignas_weaken.cpp`（`alignas(1)` 弱对齐成员）**g++ 接受**（`weak alignof=8 plain=8`，只读输出：`weak alignof=8` 被自然对齐忽略）而 clang++ 拒绝 → 跨编译器不一致，**不作负向用例**；`neg_alignof_incomplete.cpp` 两编译器 rc=1（不完整类型），未采用。改以两编译器确定性失败的 `static_assert` 对齐下界（#20）锁定 B11。
- **TLS 探针/测试**：`atomic.hpp`/`detail/atomic` 0 `thread_local`/`__thread`；`spinlock_pool` 为进程级 `static`（:266/:277/:281）；C++14 用户侧 `thread_local cxx14::atomic<long long>` 每线程独立状态、不同线程地址不同、地址满足原子自然对齐（新 TU `ThreadLocalAtomicCarriesIndependentPerThreadState`）。
- **`operator new` / over-aligned**：C++14 无 aligned-new（`operator new(size_t, align_val_t)` 为 C++17），新 TU 验证普通 `operator new` 分配 `atomic` 对象/数组满足自然对齐（`new atomic_llong[...]` 的地址满足 `% alignof == 0`）、`alignas(32/64)` 容器结构的原子成员保持原子对齐；不主张标准库为 over-aligned 堆分配提供超自然对齐（C++14 无此保证，B11）。

### 2.2 逐项结论

| 检查项 | 结果 | 证据/说明 |
|---|---|---|
| `[[noreturn]]` / `CXX14_NORETURN` | **0 消费点**（atomic 无 noreturn 声明点；全部原子操作正常返回，抛异常路径由底层/兼容设施承担） | grep atomic/detail/atomic 0；平台映射 `attributes.hpp:61` C++14 `[[noreturn]]` 已被 error/concurrency 消费（非本模块）；B10 |
| `[[deprecated]]` / `CXX14_DEPRECATED*` | **0 消费点**（无 deprecated 公开名；平台无 `CXX14_DEPRECATED*` 宏；不伪造） | grep 0；`probe_deprecated_diag` 证明标准属性诊断可用；B10 |
| `[[carries_dependency]]` / `memory_order_consume` / `kill_dependency` | **0 消费点**（单序 seq_cst 政策，C1 `memory_order` 不提供、C5 `kill_dependency` 不提供；头 `:56` 仅注释） | grep 0；负向 #3/#8；B10 |
| C++14 标准拼写映射 | `CXX14_ALIGNAS→alignas`、`CXX14_ALIGNOF/_DIRECT→alignof`、`CXX14_NORETURN→[[noreturn]]` 在 C++14 档生效；`CXX14_ALIGNED_TYPE` 仍 GNU 扩展（C++14 无 typedef 对齐标准拼写；属既有 B 口径） | `probe_macro` 4/4 输出；`attributes.hpp` 属平台层未改；atomic 仅用 `CXX14_ALIGNAS`（`:1284`）与 `CXX14_ALIGNED_TYPE`（`:415-416`） |
| 对齐-自然对齐/尺寸 | 全家族 `sizeof/alignof` == 宿主 `std::atomic`（GCC/Clang 宿主；MSVC 的 `std::atomic_flag` 为 4/4，本库按 GCC 6.4 基线为 1/1，测试不做 flag 跨宿主尺寸对拍）；`atomic_llong` x64 8/8、i386 8/8（**由 `_M_aligner` 从 ABI 4 抬到 8**）；`atomic_flag` 1/1（无 alignas，同 GCC 6.4:152）；全家族 `alignof <= alignof(max_align_t)`，非 over-aligned | `probe_align` 8/8、`probe_std_cmp` 4/4、新 TU TEST 1/2/4 + static_assert；B11 |
| 对齐-GCC 6.4 `_S_alignment` | 8 字节整型对齐 = `max(sizeof(T), alignof(T))`（x64 8、i386 `max(8,4)=8`）；GCC 6.4 `bits/atomic_base.h:243-246` 同式；1.1.6 MSVC x86 8 字节 load 修复（`msvc_atomic.hpp:24-25`）保持未改 | `probe_std_cmp` 输出、`neg_atomic_alignment_not_weakened.cpp`（#20）、新 TU static_assert；B11 |
| 对齐-数组/成员/静态存储 | `atomic` 数组元素、聚合成员（`offsetof` 对齐）、静态存储对象均自然对齐；`alignas(16/32/64)` 用户包装的原子成员保持原子自然对齐（不弱化、不 over-aligned） | 新 TU TEST 2/4；B11 |
| 对齐-`alignas` 缓冲/`aligned_storage`/`operator new` | `alignas(atomic<T>) unsigned char buf[...]`、`std::aligned_storage<sizeof, alignof>::type`（C++14 宿主）、普通 `operator new` 分配的 atomic 对象/数组满足对齐；`alignas(32)` 局部/静态缓冲对齐满足 | 新 TU TEST 3；B11 |
| over-aligned 堆分配 | C++14 无 aligned-new，标准库/本库不保证 over-aligned 类型的 `operator new` 超自然对齐；不伪造 aligned-new/对齐分配 | 契约 B11 登记；新 TU 只断言普通 `new` 的自然对齐与栈/静态 `alignas(32/64)` |
| TLS 公开 API 缺口 | C++14 `std::atomic` 无 TLS 公开 API；本库不新增公开 TLS API；C++98 无 `thread_local` | grep `thread_local` 0；契约 B9 |
| 内部 TLS 载体 | 模块内 **无内部 TLS 载体**；`spinlock_pool` 为进程级 `static` 数组；`atomic_futex` 无 TLS 状态 | `atomic.hpp:266/277/281`；grep 0；B9 |
| 用户 TLS 原子（C++14+） | `thread_local cxx14::atomic<T>` 可用：每线程独立、地址不同、对齐满足；TLS 的初始化/析构由用户声明对象自身生命周期管理（原子类型 trivially destructible） | 新 TU TEST 5；B9 |
| C++98 档对照 | C++98 无 `[[attr]]`/`alignas`/`alignof`/`thread_local`，走扩展拼写（`__attribute__((aligned))`/`__alignof__`）；`CXX14_ALIGNED_TYPE` 仍扩展；既有 unit 14 TU / 75 TEST 回归 PASS | `probe_macro` C++98 输出；直接运行结果；B9/B10/B11 |
| 1.1.6 MSVC x86 8 字节 load 修复 | **未回退**：`msvc_atomic.hpp` 工作树无改动；x86 8 字节 load 仍走 `_InterlockedCompareExchange64`；库头未改 | `git status --short` 空；`:24-25`；本机无 MSVC 未复测 |

## 3. P0 / P1 / P2 处置

- **P0 = 0（库实现 0 改动）**：三族在 atomic 公开面均无适用缺陷。对齐上 1.1.6 已修复的 `_M_aligner`/`CXX14_ALIGNED_TYPE`（i386 8 字节对齐、`-Watomic-alignment`）与本轮 i386 探针一致，无需新改；标准属性零消费点属结构性事实；TLS 无公开 API、无内部载体，不新增。
- **P1 = 0 / P1-B = 0**：无近似实现项；既有 B 口径（C++98 扩展拼写、非标准兼容设施）延续。
- **P2-1（已做）**：新增 `tests/cxx14/atomic/atomic_cxx14_attrs_align_tls_test.cpp`（477 行、6 TEST、14 `static_assert`、140 `EXPECT_*`、3 `CONTRACT:` 标记 B9–B11）：
  1. `NaturalSizeAndAlignmentMatchStd`：全家族 `sizeof/alignof` 对拍宿主 `std::atomic`；`q` i386 下界 static_assert（`_S_alignment` 公式）；`<= max_align_t`；
  2. `AtomicArraysMembersAndStaticStorageAreNaturallyAligned`：数组/成员偏移/静态存储对齐；
  3. `AlignasBuffersAlignedStorageAndOperatorNewSatisfyAlignment`：`alignas` 缓冲、`std::aligned_storage`、普通 `operator new`；
  4. `OverAlignedAtomicHoldersPreserveAtomicAlignment`：`alignas(32/64)` 包装内原子成员对齐与 `offsetof`；
  5. `ThreadLocalAtomicCarriesIndependentPerThreadState`：用户 `thread_local atomic` 每线程独立/地址不同/对齐；
  6. `PublicSurfaceIsUsableWithoutStandardAttributeConsumption`：完整公开面在 `-Werror` 下编译运行哨兵，证明零标准属性消费不破坏可用性。
  新增负向 2 条（§3 #19/#20）：`neg_atomic_not_overaligned.cpp`（上界 `alignof <= max_align_t`，`static_assert` 失败）与 `neg_atomic_alignment_not_weakened.cpp`（下界 `alignof(atomic_llong) >= max(sizeof, alignof)`，i386/公式锁定）。选型理由：与 1.1.8 契约 B11 的上下界对应；用两编译器确定性失败的 `static_assert`（不用 g++ 接受的 `alignas(1)` 弱对齐，见 §2.1）。
- **P2-2（已做）**：`docs/test-contract/atomic.md` 同步：§0 计数（contract 55 行 = A32/B11/C8/D4；unit 14 TU/75 TEST；cxx14 5 TU/20 TEST；负向 23 条）与 1.1.8 变更行；§1.7 增 B9/B10/B11 三行；§3 增 #19/#20；§7 核对清单；文末追加「1.1.8 标准属性 / 对齐 / TLS 审查」节；本报告新建。
- **跨模块事项（已报告 lead）**：
  - `include/cxx14/detail/platform/compiler/attributes.hpp` 的 1.1.8 标准拼写映射属 T0/lead 写域，本轮只读依赖、未改；atomic 在 C++14 档的 `alignas`/`[[noreturn]]` 可观察性建立在该映射上，若 lead 最终回退该映射需重跑本模块探针/测试。
  - `platform_guard.py --gate` 在本轮初次运行时曾报 `include/cxx14/error/exception.hpp:419/:548` 的 `CXX14_COMPILER_CLANG` identity_branch 单项 FAIL（error 模块，非 atomic 写域）；终检复跑已 **10 项 FAIL 0**（含既存 R9 警告：3 文件 `!defined(_WIN32) || defined(__CYGWIN__)` 重复复合条件，警告级、非本轮引入）。
  - 未改 `tests/CMakeLists.txt`（新 TU 由既有 glob 注册；独立 CMake 构建已复核 `ctest -R atomic` 21/21）。
  - 未改 `detail/platform/**` 任何共享头。

## 4. 契约与测试同步

- `docs/test-contract/atomic.md`（本轮仅改此文档）：
  - §0：`完成状态` 计数同步为 1.1.8 快照（契约 **55 行** = A 32 / B 11 / C 8 / D 4；公共头 1 个 2764 行；测试目录 unit 14 TU/75 TEST、cxx14 5 TU/20 TEST、负向 23 条）；新增 `1.1.8 变更` 行；`契约维护` 口径不变。
  - §1.7：B 行 8→11，新增 B9（TLS 载体边界）、B10（标准属性零消费点）、B11（对齐 `_S_alignment`/over-aligned/`operator new`），均带边界说明与测试/文档锚点。
  - §3：负向 21→23，新增 #19（对齐上界非 over-aligned）、#20（对齐下界/i386 `_S_alignment`），均 `NEG-STD: c++14`、`NEG-EXPECT: static assertion failed|static_assert failed|static_assertion<false>`、`NEG-LINE`。
  - §7：核对清单增加 1.1.8 条目；`ctest` 预估口径注为「unit 14 + std14 5 = 19，以集成实际输出为准」（本轮独立 `ctest -R atomic` 为 21/21，含 integration/smart_ptr atomic 交叉用例，见 §5）。
  - 文末：新增「1.1.8 标准属性 / 对齐 / TLS 审查」节（P0/P1/P2、三族结论与证据、新测试/负向、验证命令结果、B 边界/残余风险、文件清单）。
- 新测试符合 `tests/cxx14/README.md` 与 `铁面测试规范`：只 include 公开聚合头 `<cxx14/atomic/atomic.hpp>`（含 `<atomic>`/`<cstddef>`/`<cstdint>`/`<thread>`/`<type_traits>`/gtest 等标准或测试头，均为公开面/宿主标准），无平台/编译器/标准宏、无条件编译、无 `detail` include、无内部宏、无 `using namespace std`、无恒真/跳过断言；负向文件头带 `// NEG-STD: c++14`、`NEG-EXPECT`、`NEG-LINE`；新文件带标准许可头。
- 未改 `include/cxx14/atomic/**` / `include/cxx14/detail/atomic/**`，1.1.6 MSVC x86 8 字节 load 修复与 constexpr 修复保持原样。

## 5. 验证命令与结果（真实执行）

> 独立路径 `/tmp/w118b-2-atomic/`；gtest 静态库为本 worker 独立构建（`gt/libgtest{,_main}.{g++,clang++}.a`）；未使用共享全量构建，未运行 `build-1.1.8` 全量；全部命令为本机真实执行，未执行项列于表后。

| 项 | 命令（要点） | 结果 |
|---|---|---|
| 新 C++14 TU + 全量 atomic 回归（直接编译运行） | 脚本 `/tmp/w118b-2-atomic/build_run_atomic_tests.sh`：对 `tests/cxx14/atomic/*_test.cpp`（5 TU）与 `tests/unit/atomic/*_test.cpp`（14 TU）以 g++、clang++ 严格档 `-std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -pthread -Iinclude -Itests -Ithird_party/googletest/include` 编译/链接独立 gtest 静态库并运行，校验输出 `[  PASSED  ]` | **38/38 TU PASS、ALL_RC=0**；每编译器 **95 TEST**（cxx14：attrs 6 + constexpr 2 + noexcept 4 + traits 5 + virtual_final 3 = 20；unit：arithmetic 8 + basic_ops 6 + compatibility 6 + concurrency 6 + exception_spec 6 + flag 4 + lockfree 2 + pointer 6 + types 7 + virtual_final 3 + const_volatile 7 + implicit 5 + ref_boundary 5 + special_members 4 = 75）；日志 `/tmp/w118b-2-atomic/bin/*.{compile,run}.log`。注：旧 gtest 1.8.1 不支持 `--gtest_brief`，首轮以该旗标执行时程序仅打印帮助，该轮结果已作废；本表为去掉旗标后按 `[  PASSED  ]` 校验的最终结果 |
| 负向测试（23 条） | `python3 tools/run_negative_tests.py --repo . --module atomic --cxx g++`；`--cxx clang++` | 两编译器均 **23/23 PASS、FAIL 0**（`g++` rc=0、`clang++` rc=0）；新增 #19/#20 PASS，旧 21 条无回归 |
| 独立 CMake/Ninja 构建 | `cmake -S . -B /tmp/w118b-2-atomic/build -G Ninja -DCMAKE_CXX_COMPILER=g++ -DCXX14_ENABLE_INFRA_TESTS=OFF`（注册 cxx14 106 TU）；`cmake --build ...`（atomic 相关 48 个构建步 / 21 目标）；更新 TU 后重建 `cxx14_test_cxx14_atomic_atomic_cxx14_attrs_align_tls_test` | configure rc=0（`/tmp/w118b-2-atomic/cmake_configure.log`）；构建 rc=0（`cmake_build_atomic.log`、`cmake_build_attrs_rebuild.log`）；`ctest -R atomic --output-on-failure` → **21/21 Passed**（cxx14_module_atomic 19 = unit 14 + std14 5；另有 smart_ptr internal atomic 1、integration chrono atomic 1、cxx14_public label 量）；测试总耗时 0.35s |
| `-m32` 对齐/ABI 探针 | `probe_align.cpp` / `probe_std_cmp.cpp`：g++/clang++ × C++14/（align 探针含 C++98）× x64/`-m32`，严格档编译运行 | 对齐探针 8/8 编译+运行 rc=0（全 OK，每份 20 断言）；std 对拍 4/4 rc=0 全 `SAME`（含 i386 `atomic<long long> 8/8 == std 8/8`，`max(8,4)=8`）；产物 `/tmp/w118b-2-atomic/probes/` |
| 宏映射探针 | `probe_macro.cpp`：g++/clang++ × C++14/C++98，严格档 | 4/4 编译+运行 rc=0，C++14→标准拼写、C++98→扩展拼写（§2.1 表） |
| 属性诊断探针 | `probe_noreturn_diag.cpp` / `probe_deprecated_diag.cpp`：g++/clang++ 严格档 | 两编译器均 rc=1 且报出对应 `-Werror` 诊断（`noreturn` / `deprecated`），证明标准属性严格档生效；`probe_macro` 等其余探针 rc=0 |
| 契约对账 | `python3 tools/check_contract_refs.py --repo . --module atomic` | **5 项 FAIL 0**（A 真实违规 0、C 客观未验证 0、B 收口 0）；`契约文件 1 个；A/B 接口契约行 26 条；B 边界行 16 条；契约标记 59 个（14 文件）`；rc=0（复核跑于 #19/#20 契约更新后） |
| 纯度门禁 | `python3 tools/test_purity.py --repo . --module atomic --gate` | **16 项 FAIL 0**（R1–R16 全 0；gtest TU 19、负向 23、helper 4，合计 46；R1–R16=0）；rc=0 |
| 测试包含粒度 | `python3 tools/check_test_includes.py --repo .` | PASS（`检查 1354 条 cxx14 include，允许 21 个头`；0 条细粒度/detail include、0 个 detail 测试目录）；rc=0 |
| 许可证头 | `python3 tools/check_license_headers.py --repo .` | `total=1052 derived=68 self=984 bad=0`；rc=0 |
| 分层守卫 | `python3 tools/layer_guard.py --repo . --gate` | PASS（头 161、include 边 648、违规 0、悬空 0）；rc=0 |
| 平台守卫 | `python3 tools/platform_guard.py --repo . --gate` | **10 项 FAIL 0**、rc=0；含既存 R9 警告（3 文件 `!defined(_WIN32) || defined(__CYGWIN__)`，警告级、非本轮引入）。注：本轮初次执行曾见 error 模块 `exception.hpp:419/:548` 单项 FAIL，终检已 PASS（非 atomic 写域） |
| 布局检查 | `python3 tools/check_layout.py --repo .` | PASS（L7 161 头文件；两级公开面完整；900 个消费者文件）；rc=0 |
| 空白检查 | `git diff --check` | rc=0，无输出 |
| 源码未改确认 | `git diff --stat -- include/cxx14/atomic include/cxx14/detail/atomic`；`git status --short -- include/cxx14/atomic include/cxx14/detail/atomic` | 均无输出（库实现零改动）；`msvc_atomic.hpp`/`attributes.hpp` 不在本 worker 改动集（attributes.hpp 的 diff 为 T0/lead 既有改动） |
| 工作树改动集 | `git status --short -- include/cxx14/atomic tests/cxx14/atomic tests/unit/atomic tests/negative/atomic docs/test-contract/atomic.md docs/验证/1.1.8/atomic.md` | `M docs/test-contract/atomic.md`；新增 `tests/cxx14/atomic/atomic_cxx14_attrs_align_tls_test.cpp`、`tests/negative/atomic/neg_atomic_not_overaligned.cpp`、`tests/negative/atomic/neg_atomic_alignment_not_weakened.cpp`、本报告（`docs/验证/1.1.8/` 为未跟踪目录，与其它模块新报告同）；无其它写域改动 |

> **未执行 / 范围声明**（真实未跑，不虚构）：
> - 全量 `ctest` / 全量 `build-1.1.8` 构建：未跑（仅独立 CMake 构建 atomic 相关目标 + `ctest -R atomic` 21/21）；由 lead 集成统一跑并以实际输出为准。其中 `tests/unit/atomic/*` 在 CMake C++98 单元构建与 `tests/cxx14/atomic/*` 在 C++14 档的注册/运行已通过直接编译运行与 `ctest -R atomic` 交叉验证。
> - **MSVC 多机矩阵 / 实机 MSVC x86 8 字节 load 复测**：本机无 MSVC，未执行；1.1.6 修复仅以源码存在性与 `git status` 未改确认，实际 MSVC 验收由 lead 多机矩阵执行。
> - `-m32` 仅跑对齐/尺寸/std 对拍/宏映射**探针**（真实执行）；未构建/运行 `-m32` 的完整 gtest 正/负向套件（本机无 32 位 gtest 库），相关 ABI 结论由 i386 探针与 `static_assert` 下界负向支撑。
> - TSan/UBSan/ASan 复跑、覆盖率 `coverage_report.py --module atomic --gate`、mutation、fake_green_guard、GCC 6.4 实机编译：未跑；GCC 6.4 仅作 `third_party/gcc-6.4/` 源码对照（`bits/atomic_base.h`），1.1.6/1.1.7 历史矩阵数据保留在各自报告，本轮源码未改动不引入回归。
> - 其它模块修复/门禁：未改其它模块文件；`attributes.hpp` 属 T0/lead 写域未改。

## 6. 跨模块 / 残余风险

- **共享平台头（`detail/platform/compiler/attributes.hpp`）**：T0/lead 1.1.8 标准拼写映射（C++14 `alignas`/`alignof`/`[[noreturn]]`）是本轮宏映射探针与新 TU 的前置依赖；本模块未改。若 lead 集成时调整该头（如回退/扩展），需重跑 `probe_macro`、`probe_align`、新 TU 与 `check_contract_refs`。
- **MSVC 后端（`detail/platform/compiler/msvc_atomic.hpp`）**：1.1.6 x86 8 字节 load 修复存在且工作树未改；未在 MSVC 实机验证（流程性残余，交 lead 多机矩阵）。
- **B 类边界（已在契约 §1.7 B9–B11 登记）**：
  1. **B9 TLS 载体**：公开 API 无 TLS、模块内无内部 TLS 载体（`spinlock_pool` 进程级 `static`）；C++11+ 用户可自建 `thread_local cxx14::atomic<T>`；C++98 无 `thread_local`、标准无公开 TLS 接口 → 不新增公开 TLS API。
  2. **B10 标准属性零消费点**：`[[noreturn]]`/`[[deprecated]]`/`[[carries_dependency]]` 在 atomic 0 消费点（grep + 诊断探针 + 公开面哨兵）；`CXX14_NORETURN` 平台映射已由其它模块消费、非本模块；不伪造 deprecated/noreturn/carries_dependency 设施。
  3. **B11 对齐**：C++14 无 aligned-new / aligned `operator new`，over-aligned 堆分配不由标准/本库保证；`CXX14_ALIGNED_TYPE` 在 C++14 档无标准等价拼写、保留 GNU 扩展（C++14 档 `CXX14_ALIGNAS`/`CXX14_ALIGNOF` 为标准拼写）；`atomic_flag` 无 `alignas`（同 GCC 6.4）；`atomic<T*>`/`atomic<bool>` 组合结构为既有实现。
- **残余风险**：低。三族均为静态/编译期可判定事实；新 TU 已把对齐（自然/上下界/数组/成员/静态/over-aligned 包装/分配/TLS）与公开面可用性锁定，负向 #19/#20 从编译失败侧锁定对齐上下界；唯一流程性残余为 MSVC/`-m32` 完整套件与全量 ctest 未在本 worker 执行（交 lead）。
- **测试有效性说明**：新增负向 #19/#20 均 `NEG-STD: c++14` 且两编译器确定性编译失败（`static_assert` 条件恒假）；未依赖 g++ 特定行为（`alignas(1)` 弱对齐被 g++ 静默接受，已弃用为负向）。新 TU 每 TEST 均有非恒真断言；`static_assert` 中 i386 下界公式与 `max_align_t` 上界互补。

## 7. 文件清单

新增（1 测试 TU + 2 负向 + 本报告）：

- `tests/cxx14/atomic/atomic_cxx14_attrs_align_tls_test.cpp`（477 行、6 TEST、14 处 `static_assert`、140 处 `EXPECT_*`、3 个 `CONTRACT:` 标记 B9–B11）
- `tests/negative/atomic/neg_atomic_not_overaligned.cpp`（24 行；`// NEG-STD: c++14`、`NEG-EXPECT: static assertion failed|static_assert failed|static_assertion<false>`、`NEG-LINE`；对齐上界 `alignof <= alignof(max_align_t)`）
- `tests/negative/atomic/neg_atomic_alignment_not_weakened.cpp`（22 行；同机制；对齐下界 `alignof(atomic_llong) >= max(sizeof, alignof)`，i386 ABI 公式锁定）
- `docs/验证/1.1.8/atomic.md`（本报告）

修改：

- `docs/test-contract/atomic.md`（§0 计数/1.1.8 变更行、§1.7 B9–B11、§3 #19/#20、§7 核对清单、文末「1.1.8 标准属性 / 对齐 / TLS 审查」节）

未改：

- `include/cxx14/atomic/**`（`atomic.hpp` 2764 行、`detail/` 2 转发头原样）、`include/cxx14/detail/atomic/**`（2 支撑头原样）
- `include/cxx14/detail/platform/**`（含 `attributes.hpp` 的 T0/lead 改动、`msvc_atomic.hpp` 1.1.6 修复；本 worker 未触碰）
- `tests/cxx14/atomic/` 既有 4 TU、`tests/unit/atomic/` 14 TU、`tests/negative/atomic/` 既有 21 条（未弱化/跳过/删除）
- `tests/CMakeLists.txt`、`tools/`、`version.hpp`、根文档、其它模块文件

## 8. 结论

`atomic` 模块 1.1.8「标准属性 / 对齐 / TLS」审查为 **P0=0、P1=0 的只读审计型通过**，库实现 **0 改动**：三族在 atomic 公开面均无缺陷——标准属性零消费点（grep 0 + 属性诊断探针 + 公开面 `-Werror` 哨兵），对齐由 GCC 6.4 `_S_alignment` 公式与 1.1.6 `_M_aligner`/`CXX14_ALIGNED_TYPE` 保持（x64 8/8、i386 8/8、全家族 `sizeof/alignof == std::atomic`、非 over-aligned、`alignas`/`aligned_storage`/普通 `operator new` 满足自然对齐），TLS 无公开 API/内部载体且用户 `thread_local` 原子每线程独立可用。B9–B11 已登记，新 C++14 TU（6 TEST）与 2 条负向（#19/#20）锁定证据，验证全绿（38/38 TU 直接运行、23/23 负向、ctest 21/21、门禁全 PASS）。残余仅流程性矩阵（MSVC 实机、`-m32` 完整套件、全量 ctest/覆盖率）留待 lead 集成轮。
