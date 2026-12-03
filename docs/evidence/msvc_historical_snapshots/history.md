# MSVC 19.51 历史基线证据（非当前基线）

> **历史证据，非当前基线、非豁免依据**：本文记录历史提交 `dae52bd` 的 **78 测试扁平布局快照**，
> 以及后续 80 测试时期的实测记录（§9/§10）。这些数字只作历史对照：
> - **当前 MSVC harness 的公开用例计数以 [README.md](README.md) 与 `run_matrix.sh` 的 `CANONICAL_TESTS=86` 为准**
>   （当前树 staged 86 = native 76 + win32-emulation 10）；当前结果必须用
>   `tools/msvc/run_matrix.sh --strict` 重新实测，不得引用本文旧数字当作当前结果。
>   最近的真实 MSVC 结果引用：`docs/msvc_allocator_verify.md`（P41 后过滤矩阵真实结果，非全量）、
>   `docs/msvc_preflight.md`（历史计数口径与 harness 自测历史，当前值以 README 为准）。
> - 历史失败（78 测试时 5/78 编译、0 运行；80 测试时期 §9 71/80、§10 80/80）**均不代表当前状态**，
>   也不构成“已通过/可放行/豁免”依据。
> - `baseline/` 只是历史快照原始证据；当前门禁与验收不以本文为准。
- 历史源码基线：提交 `dae52bd`（该历史时点 `src/` 未改，本目录只新增 harness 脚本）
- 目标编译器：VS2022 MSVC **19.51.36260**（`cl` banner），Windows 11
- 命令：

  ```bash
  tools/msvc/run_matrix.sh --label baseline-msvc19.51-unadapted
  ```

- 结果目录（本地 `tools/msvc/out/20261202-103807/`，证据已复制到本目录 `baseline/`）
- 耗时：约 75 秒（156 次 cl 调用 + 2 次库 TU）
- 说明：`summary` 里 `tree=dirty` 仅因为当时 `tools/msvc/` 新脚本尚未提交；`src/`
  与 `dae52bd` 完全一致（`git diff dae52bd -- src/` 为空）。

## 1. 历史结论（78 测试时代；非当前基线）

| 指标（每架构） | x64 | x86 |
| --- | --- | --- |
| 测试总数 | 78 | 78 |
| 编译通过 | **5** | **5** |
| 编译失败 | **73** | **73** |
| `libs.cpp` 库 TU 编译 | **失败**（rc=2） | **失败**（rc=2） |
| 链接成功（BUILD_OK） | **0** | **0** |
| 链接失败（LINK_FAIL） | 0 | 0 |
| 无法链接（LINK_SKIP：测试自身编译过、但库 TU 失败） | 5 | 5 |
| 运行通过 | **0** | **0** |
| 运行失败 / 超时 | 0 / 0 | 0 / 0 |
| 自检一致性 | ok | ok |

- **x64 与 x86 的 78 个测试状态完全一致**（逐测试状态 diff 为空），该历史基线下
  没有发现架构相关的差异。
- 两架构合计：8272 条 error 行、92 条 fatal error、12 条 warning。
- 0 链接/0 运行**不是伪造的“全部失败”**：`run_one.bat` 规范要求把
  `test.obj + libs.obj` 一起链接，而 `src/src/libs.cpp` 这个库 TU 自身编译失败
  （`atomic.hpp:207` 的 `#error` fatal C1189），`libs.obj` 根本不存在，所以 5 个
  编译通过的测试只能记 `LINK_SKIP`（明确不算通过）。等库 TU 能编译后，链接/运行
  指标自然会出现。

## 2. Top 10 错误（按 (文件, 错误码) 聚合，两架构合计；每架构为一半）

| # | 文件:行 | 错误码 | 次数/架构 | MSVC 中文诊断样例 | 根因 |
| --- | --- | --- | --- | --- | --- |
| 1 | `type_traits.hpp:711` | C2143 | 371 | 语法错误: 缺少“;”(在“'template<'”的前面) | GCC 扩展关键字 `__extension__` 被 MSVC 当标识符 |
| 2 | `type_traits.hpp:711/716` | C4430 | 901 | 缺少类型说明符 - 假定为 int。注意: C++ 不支持默认 int | 上面解析失败后的级联 |
| 3 | `type_traits.hpp` | C2059 | 530 | 语法错误:“常数” | `__extension__` / `__attribute__` 展开失败级联 |
| 4 | `type_traits.hpp` | C3646 | 530 | “type”: 未知重写说明符 | 同上 |
| 5 | `type_traits.hpp:3036` | C2027 | 477 | 使用了未定义类型“cxx14::detail::__attribute__” | `__attribute__((aligned(N)))` 未适配 |
| 6 | `type_traits.hpp:711/716` | C2086 | 318 | “int cxx14::detail::__extension__”: 重定义 | `__extension__` 被当类型声明 |
| 7 | `gthread.hpp` | C2065 | 156 | “`__gthread_key_t`”: 未声明的标识符 | 并发宿主层依赖 pthread TLS 类型，MSVC 无 |
| 8 | `type_traits.hpp` | C2275 | 106 | “T”: 应为表达式而不是类型 | 前面模板声明被破坏后的级联 |
| 9 | `gthread.hpp:560/567` | C2146 | 102 | 语法错误: 缺少“)”(在标识符“__attribute__”的前面) | `CXX14_UNUSED __attribute__((__unused__))` |
| 10 | `gthread.hpp:612–689` | C2143 / C2447 | 102 / 107 | 语法错误: 缺少“;”(在“{”的前面) / “{”: 缺少函数标题 | `__attribute__` 破坏整段 gthread 函数声明 |

> 计数口径：`top_errors.txt` 的 [D] 段为两架构合计，表中“次数/架构”取合计的一半
> （两架构完全对称）。

### Top 错误码（全部 error 行，两架构合计；每架构为一半）

| 排名 | 错误码 | 次数（两架构） | 每架构 | 典型含义 |
| --- | --- | --- | --- | --- |
| 1 | C4430 | 1936 | 968 | 缺少类型说明符（级联） |
| 2 | C2059 | 1180 | 590 | 语法错误（级联） |
| 3 | C3646 | 1100 | 550 | 未知重写说明符（级联） |
| 4 | C2143 | 1000 | 500 | 缺少 `;`（`__extension__`/`__attribute__`） |
| 5 | C2027 | 982 | 491 | 未定义类型 `detail::__attribute__` |
| 6 | C2086 | 688 | 344 | `detail::__extension__` 重定义 |
| 7 | C2065 | 348 | 174 | `__gthread_*` 未声明 |
| 8 | C2146 | 236 | 118 | 缺少 `)`（`__attribute__`） |
| 9 | C2275 | 214 | 107 | 应为表达式而不是类型（级联） |
| 10 | C2447 | 214 | 107 | 缺少函数标题（gthread） |

### Top 源文件（error 行数，两架构合计；每架构为一半）

| 排名 | 文件 | 次数/两架构 | 每架构 |
| --- | --- | --- | --- |
| 1 | `type_traits/type_traits.hpp` | 6476 | 3238 |
| 2 | `detail/concurrency/gthread.hpp` | 1284 | 642 |
| 3 | `tests/type_traits_cxx14_compat_test.cpp` | 86 | 43 |
| 4 | `detail/container/tree.hpp` | 76 | 38 |
| 5 | `atomic/atomic.hpp` | 70 | 35 |
| 6 | `error/system_error.hpp` | 66 | 33 |
| 7 | `tests/error_system_error_test.cpp` | 48 | 24 |
| 8 | `tests/type_traits_test.cpp` | 32 | 16 |
| 9 | `chrono/ratio.hpp` | 22 | 11 |
| 10 | `detail/container/hashtable_policy.hpp` | 20 | 10 |

（`tree.hpp`/`system_error.hpp`/`ratio.hpp`/`hashtable_policy.hpp` 的报错大概率是
`type_traits.hpp` 解析崩溃的级联；先修根因再复测，不要逐条追。）

## 3. 首错阻塞分布（每个测试首次报错，每架构 73 个编译失败）

| 首错位置/错误码 | 测试数/架构 | 说明 |
| --- | --- | --- |
| `type_traits.hpp` C2143（`__extension__ template<>`） | **51** | 绝大多数容器/智能指针/工具测试 |
| `atomic.hpp:207` C1189（fatal `#error` MSVC 未移植） | **11** | atomic 全家 + 4 个含 atomic 的测试（见下） |
| `gthread.hpp` C2146（`__attribute__`） | **6** | `concurrency_gthread_test`、`mutex_test`、`condition_variable_test`、`thread_test`、`future_test`、`shared_mutex_test` |
| `bitset.hpp` C3861（`__builtin_popcountl`） | 1 | `bitset_typeindex_test` |
| `move.hpp:372` C2248（`NonCopyable` 私有构造） | 1 | `move_test` |
| `pthread.h` C1083（无该头文件） | 2 | `shared_ptr_test`、`shared_atomic_stress_test` |
| `variadic_test.cpp:407` C2977（typelist 模板参数太多） | 1 | `variadic_test` |

> 同一 TU 往往同时踩多个根因（如 23 个测试日志里既有 atomic `#error` 又有
> `__extension__` 错误），上表按“最先出现的那条错误”归类；日志标记统计为：
> 52 个编译失败 TU 出现 GCC 扩展关键字错误、34 个 TU 出现 atomic `#error`。

### fatal error 明细（每架构）

| fatal 错误码 | 次数/架构 | 涉及测试 |
| --- | --- | --- |
| C1189 | 35 | 34 个测试 + `libs.cpp` TU（`atomic.hpp:207` 的 `#error`） |
| C1003 | 8 | 错误数 > 100 被截停：`concurrency_gthread_test`、`condition_variable_test`、`error_system_error_test`、`future_test`、`mutex_test`、`shared_mutex_test`、`thread_test`、`type_traits_cxx14_compat_test` |
| C1083 | 2 | `shared_ptr_test`、`shared_atomic_stress_test`（`pthread.h`） |
| C1201 | 1 | `chrono_ratio_test`（`chrono.hpp:359` 类模板定义语法错误后无法继续） |

warning 仅 12 行（两架构）：C4003 ×10、C4180 ×2，与本基线结论无关。

## 4. 根因与建议修复顺序

1. **core：`type_traits.hpp` 的 GCC 扩展关键字（最高优先）**
   - 头文件里实际代码使用 `__extension__` 20 处、`__attribute__` 36 处（分布在
     `type_traits.hpp`、`error/exception.hpp`、`move.hpp`、`abi.hpp`、`gthread.hpp`
     等 12 个文件）；`type_traits.hpp` 首个爆点在 **711/716 行**（`long long`
     特化的 `__extension__ template <>`），另有 3036–3044 行
     `__attribute__((aligned(N)))`。
   - 影响：51/73 测试首错 + `libs.cpp` 首错 + 绝大部分级联错误。
   - 建议：把 `__extension__`/`__attribute__` 做成编译器兼容宏（MSVC 下为空或映射
     到 `__declspec`/`#pragma`），或 GCC-only 分支用 `__GNUC__` 包裹；同时处理
     `tests/type_traits_cxx14_compat_test.cpp:44` 的 `__int64` 别名点。
2. **atomic：去掉 `atomic.hpp:207` 的 `#error`，补 MSVC 后端**
   - 34/73 测试 + `libs.cpp` 因它 fatal C1189；`atomic_futex_test` 还依赖 futex
     语义，需要锁/条件变量或 SRWLock + `_Interlocked*` 后端。
   - 它同时是链接前提：库 TU 能编译后，链接/运行指标才会出现。
3. **thread：`gthread.hpp` 并发宿主层**
   - `CXX14_UNUSED __attribute__((__unused__))`（551 行）、`__gthread_key_t` 等
     pthread 类型未声明、612–689 行一整段函数声明被破坏（C2447 集中区）。
   - 另有 **10 个测试直接 `#include <pthread.h>`**：
     `atomic_test`、`atomic_futex_test`、`condition_variable_test`、
     `diamond_resource_test`、`mutex_test`、`shared_atomic_stress_test`、
     `shared_mutex_test`、`shared_ptr_test`、`stress_atomic_refcount`、
     `stress_atomic_seq_cst`。要么提供 pthread 兼容头，要么让宿主层在 MSVC 下走
     Win32 线程/TLS 并修改测试（本基线未改测试）。
4. **其它独立问题（core / misc）**
   - `move.hpp:372` C2248：匿名命名空间 `NonCopyable` 私有构造（MSVC 访问检查更严，
     6 个测试日志可见，1 个首错）。
   - `variadic_test.cpp:407` C2977：`cxx14::typelist` 模板参数太多（typelist 展开/
     MSVC 模板参数上限）。
   - `bitset.hpp:531/545` C3861：`__builtin_popcountl`/`__builtin_ctzl` 未定义
     （需 `__popcnt`/`_BitScanForward` 等映射）。
   - `chrono.hpp:359` C1201；`error_system_error_test.cpp:133/145` 缺
     `cxx14::__throw_system_error`/`exception_ptr`（error/exception 模块与宿主委托）。
5. **修完 1+2 后重跑本矩阵**：预计 `libs.cpp` 编译通过，5 个 move 测试从
   `LINK_SKIP` 转为 `BUILD_OK` 并出现运行结果；随后再按新日志处理剩余独立问题。

## 5. 已编译通过的测试（每架构 5 个，均 LINK_SKIP）

`move_align_test`、`move_bug_carrier_lifecycle_test`、`move_bug_random_test`、
`move_bug_trivial_matrix_test`（含 1 条无害 C4180 warning）、`move_exception_test`。

它们只依赖 `move.hpp`，不含 atomic/pthread；等 `libs.cpp` 能编译即可链接运行
（它们不引用 `smart_ptr_module_version`，预计无额外 LNK 错误）。

## 6. 证据文件（本目录 `baseline/`）

| 文件 | 内容 |
| --- | --- |
| `build_results.txt` | 两架构逐测试构建结果（`arch\|test\|compile_rc\|link_rc\|status\|log`） |
| `run_results.txt` | 两架构运行结果（本基线只有表头：0 个 exe 可运行） |
| `summary` | 每架构计数、编译器 banner、top 错误码、一致性 `ok` |
| `top_errors.txt` | 首错分类、top 错误码、top 文件、top (文件,错误码) 及样例 |
| `per_test_first_blocker.tsv` | 78 个测试的逐测试状态与首错（文件:行、错误码、诊断样例） |

原始完整日志（每个测试的 cl/link 日志、失败日志 UTF-8 副本）在生成时的
`tools/msvc/out/<时间戳>/` 下，体积较大未入库；需要时重跑即可复现。

## 7. 如何复现 / 判断进展

```bash
# 历史基线复现（x64+x86，78 测试；当前矩阵为 86，见 README）
tools/msvc/run_matrix.sh --label <label>

# 只看编译/链接/运行计数
cat tools/msvc/out/<时间戳>/summary

# 修完一轮后做门禁：任一测试未编译/链接/通过则 exit 2
tools/msvc/run_matrix.sh --strict
```

历史 78 测试时期关注 `summary` 的 `compile_pass`（历史目标 78；当前矩阵为 86）、`libs_compile_rc`（到 0）、
`link_ok`、`run_pass`；`LINK_SKIP` 永远不算通过。

## 8. 注意事项

- 本历史基线**没有修改任何库代码**，只新增 `tools/msvc/` harness；它只是历史证据，**不是当前基线，也不能当“已通过/可豁免”依据**。
- 中文诊断来自中文版 VS 资源；日志本身是 UTF-8（`chcp 65001` + `/utf-8`），
  `analyze.py` 另有 GB18030 兜底解码。
- MSVC 错误数超过 100 会 `fatal error C1003` 截停（8 个测试/架构受影响），
  这些 TU 的真实错误数可能更多；先修 `type_traits.hpp` 根因再复测。
- 级联错误（C4430/C2059/C3646/C2027/C2086/C2275 等）不要逐条追。

## 9. 历史实测：适配后实测（msvc-thread2 集成分支，2026-12-02；80 测试，历史证据）

> 本节是 80 测试时期的历史证据，非当前基线；当前 86 测试矩阵必须重新实测。

本节记录 thread 组完成 **CONCURRENCY 测试基础设施 MSVC 适配**后的真实矩阵结果
（不是“已全部通过”；未通过项照实列在下面）。

- 分支：`msvc-thread2`（基于 `msvc`），测试专用 pthread/sys-time 兼容层
  `src/tests/msvc/pthread.h` + `src/tests/msvc/sys/time.h`，`run_one.bat` 的
  `TEST_INCLUDES`，`run_matrix.sh` 镜像 `src/tests/msvc/`。
- 命令（远程工作目录必须用独立的，避免与其它组并发冲突）：

  ```bash
  tools/msvc/run_matrix.sh \
    --remote-root 'D:\Program Files\msys2\tmp\cxx14-msvc-thread2' \
    --out /tmp/msvc-thread2/final
  ```

- 历史结果（旧 80 测试口径 × 2 架构，真实运行；**非当前 86 测试矩阵**）：

  | 指标（每架构） | x64 | x86 |
  | --- | --- | --- |
  | 测试总数 | 80 | 80 |
  | 编译通过 | **71** | **71** |
  | 编译失败 | 9 | 9 |
  | `libs.cpp` 库 TU 编译 | 成功（rc=0） | 成功（rc=0） |
  | 链接成功 / 失败 | 71 / 0 | 71 / 0 |
  | 运行通过 | **71** | **71** |
  | 运行失败 / 超时 | 0 / 0 | 0 / 0 |
  | 自检一致性 | ok | ok |

- 剩余 9 个编译失败（两架构相同，均**不属于** thread/concurrency 测试基础设施，
  属 container / variadic / type_traits 模块的 MSVC 适配，需对应组修复）：
  `container_hashtable_test`（EBO 私有基类访问 C2247/C2248）、
  `container_priority_queue_test`、`container_unordered_map_test`、
  `container_unordered_multimap_test`、`container_unordered_multiset_test`、
  `container_unordered_set_test`（同 EBO 访问）、`type_traits_cxx14_compat_test`
  （`__int64` 声明语法）、`variadic_test`、`variadic_bug_macro_matrix_test`
  （`typelist` 参数个数/`detail::value`）。
- 本组目标测试全部真实通过（x64/x86 一致，0 失败）：
  `atomic_test`、`atomic_sync_wide_test`、`atomic_cxx14_compat_test`、
  `atomic_seq_cst_api_test`、`atomic_std_diff_test`、`atomic_gcc_source_test`、
  `atomic_futex_test`、`atomic_std_diff_test`、`condition_variable_test`、
  `future_test`、`shared_atomic_stress_test`、`shared_ptr_test`、`shared_mutex_test`、
  `mutex_test`、`thread_test`、`concurrency_gthread_test`、`stress_atomic_refcount`、
  `stress_atomic_seq_cst`、`platform_test`、`diamond_resource_test` 等。
- Win32 后端独立自测（`src/tests/win32/run_win32_thread_test.bat`，不经矩阵）：
  x64 `checks=113 failures=0`、x86 `checks=113 failures=0`。

## 10. 历史实测：最终集成实测（msvc 分支，2026-12-02；80 测试，历史证据）

> 本节 80 测试数字仅作历史证据，不是当前 86 测试矩阵的通过依据；当前结果以新跑矩阵为准。

本节记录 core2 + thread2 合入后的最终矩阵。MSVC 支持随后已合并 `main`（merge commit `2edc8d9`）。

- 分支：`msvc`，代码收尾提交 `6e0a5da`
- 合并内容：`msvc-core2`（`ce5037a`，core/container 首错与根因）+
  `msvc-thread2`（`9982814`，pthread shim/Win32 后端/并发原子测试）+
  integration 冲突修正与两处收尾：
  - 去掉合并后重复的 Win32 gthread 静态初始化宏（递归锁误用 `{ 0 }` 导致 AV）；
  - `atomic_futex` 忙等后端改用 `_ftime64` 毫秒墙钟，修 50ms 超时在秒边界的抖动。
- 命令（独立 remote-root，避免上一轮 Windows 文件句柄未释放）：

  ```bash
  tools/msvc/run_matrix.sh \
    --remote-root 'D:\Program Files\msys2\tmp\cxx14-msvc-green' \
    --label green
  ```

- 历史结果（旧 80 测试口径 × 2 架构，真实编译+链接+运行；**非当前 86 测试矩阵**）：

  | 指标（每架构） | x64 | x86 |
  | --- | --- | --- |
  | 测试总数 | 80 | 80 |
  | 编译通过 | **80** | **80** |
  | 编译失败 | 0 | 0 |
  | `libs.cpp` 库 TU 编译 | 成功（rc=0） | 成功（rc=0） |
  | 链接成功 / 失败 | 80 / 0 | 80 / 0 |
  | 运行通过 | **80** | **80** |
  | 运行失败 / 超时 | 0 / 0 | 0 / 0 |
  | 自检一致性 | ok | ok |

- 本地 GCC/Clang 回归：`ctest` **104/104** 通过（测试布局迁移 + 平台层 P6b 整合后基线）。
- 结果目录：`tools/msvc/out/20261202-141601/`（未入库，按上述命令可复现）。
- 边界：本节结论覆盖合并前后的同一份 `src/`/`tools/` 代码；该支持已合并到 `main`。
  平台层重构以合并后的 `main` 为基线；本节 80 测试记录仍只是历史证据，非当前 86 测试结果。
