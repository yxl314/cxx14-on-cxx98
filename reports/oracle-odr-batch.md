# oracle 共享用例头 ODR 批量卫生（task-163）：118 个侧相关用例函数 `static inline`

| 项 | 内容 |
|---|---|
| 任务 | task-163（post-freeze 卫生）· tuple_core（`f09bb96`/task-162）同模式批量修复 |
| 基线 / 分支 | `acceptance-20261204-3` → 分支 **`fix/oracle-odr-batch`**（基于 `f09bb96`） |
| 实际改动 | **6 文件 / 118 个函数**：atomic_diff 20、cxx14 umbrella 38、smart_ptr 17+16+10、tuple_misc 17；另同步 atomic 前向声明宏 |
| 验证 | 本机 g++15 / clang++22：build **0E/0W**、`ctest -L cxx14_public` **236/236 PASS**（两编译器）；PR 证据见 §4 |
| 范围修正 | 原报告 §6 的 10 资产中，`complexity_cases.hpp`/`oracle_diff_cases.hpp`/`move_diff_cases.hpp` 的 inline 全是**同名同体辅助/计数设施**，**不改**（见 §2）；`bitset_oracle_cases.hpp` 改后暴露真实差异，**拆出 task-166**、本次不提交（见 §6） |

## 1. 背景与正确修法

task-162 在 `tuple_core_cases.hpp` 发现：共享 oracle 头的用例函数若为**全局 `inline`**，两侧 TU
（`TUP=cxx14` / `TUP=std`）会生成**同名不同体** inline → ODR 违规，链接期只保留一份，选谁取决于
链接顺序/内联决策（MSVC `/Od` 假 PASS、`/O2` 暴露）。正确修法：**侧相关的用例函数**改
`static inline`（TU 内链接，每侧如实求值）。

**关键教训（本任务范围修正）**：不能对所有 `inline` 一刀切。共享头里的**计数/辅助设施**（如
`mv_copy_count()`、`sh_oracle_alive()`、`tt_cmp_count()`）是**同名同体**定义，且刻意用
「inline 函数内 `static` 全程序共用」实现跨 TU 共享计数（资产注释原文："C++98 ODR 合规，链接后
全程序共用"）。若改成 `static inline` 会退化为每 TU 一份 → 计数语义变化（初版 182 函数全改导致
本机 5–6 个 oracle 测试失败，已回退并按 §2 重新划定范围）。

## 2. 逐文件改动（6 个提交文件）

| 文件 | 改 `static inline` 函数数 | 保留 `inline`（同名同体/共享设施） | diff |
|---|---|---|---|
| `atomic/oracle/atomic_diff_cases.hpp` | 20（全部用例体） | —（另同步前向声明宏 `ATOMIC_DIFF_DEFINE` 为 `static inline`） | +27/−21 |
| `cxx14/oracle/umbrella_cases.hpp` | 38（全部用例函数） | — | +44/−38 |
| `smart_ptr/oracle/shared_ptr_oracle_cases.hpp` | 17（`sh_case_*`） | 4 个计数设施 `sh_oracle_{alive,dtor,del_calls,reset}` | +23/−17 |
| `smart_ptr/oracle/unique_ptr_oracle_cases.hpp` | 16（`up_case_*`） | 4 个计数设施 `up_oracle_*` | +22/−16 |
| `smart_ptr/oracle/weak_ptr_oracle_cases.hpp` | 10（`wk_case_*`） | 2 个计数设施 `wk_oracle_*` | +16/−10 |
| `tuple/oracle/tuple_misc_cases.hpp` | 17（`tuple_misc_*` 用例体） | `tuple_misc_adl_swap_calls`、`swap`、`tuple_misc_matrix_fill`、`tuple_misc_exception_destroyed`（同名同体） | +23/−17 |

### 明确**不改**的 3 个资产（原清单项，经逐一核对）

| 文件 | 原 inline 数 | 不改原因 |
|---|---|---|
| `algorithm/oracle/complexity_cases.hpp` | 10 | 全部为同名同体计数/辅助设施（`tt_*_count`/`tt_fill_*`/`tt_checksum`/ADL `swap`），改 static 会破坏跨 TU 共享计数（实测导致 complexity_test 失败） |
| `algorithm/oracle/oracle_diff_cases.hpp` | 1 | `tt_digest` 同名同体纯函数 |
| `move/oracle/move_diff_cases.hpp` | 4 | 计数设施（注释明确"全程序共用"）+ `mv_demo_function`；用例函数在 `.inc` 中已是 `static` |

> `atomic_diff_cases.hpp` 额外陷阱：文件用 `ATOMIC_DIFF_DEFINE` 宏生成**前向声明**（原 `inline long f(...);`）。
> 只改定义会得到 "declared 'extern' and later 'static'" 冲突，导致 CMake oracle 支持探测把
> `atomic_diff_test` 判 **SKIP**（configure 计数 236→235）。本任务同步把声明宏改为 `static inline`。

## 3. 验证（本机）

| 项 | g++ 15.2 | clang++ 22.1 |
|---|---|---|
| configure | 236 public tests（atomic_diff 未 SKIP） | 同 |
| build warnings/errors | **0 / 0** | **0 / 0** |
| `ctest -L cxx14_public` | **236/236 passed（100%）** | **236/236 passed（100%）** |
| 相关模块 | algorithm/atomic/bitset/cxx14/move/smart_ptr/tuple 全 PASS | 同 |

### 范围自证（grep + nm，非"全量无差别替换"）

- 每个文件 `git diff | grep -c '^+static inline '` 与 §2 计数一致（20/38/17/16/10/17 = 118）；
- **nm 证据（W→t）** 以 `shared_ptr_oracle` 为例：`sh_case_default` 在**两个 TU 的对象文件里都是
  本地符号**，不再合并：
  ```
  test  obj: 0000000000000000 t _ZL15sh_case_defaultv
  stdref obj: 0000000000000000 t _ZL15sh_case_defaultv
  ```
  （`atomic_diff_int_store_load` 同样两侧各一个 `t`；`tuple_core`（已修）同模式。）
- **共享计数设施保持共享**（未被误改）：`mv_copy_count`/`sh_oracle_alive` 等仍为 inline 弱符号
  （`W`），链接后全程序唯一；对应用例（move/complexity/smart_ptr 计数类）语义不变、测试全 PASS。

### 不弱化判定说明
`static inline` 只改变**链接归属**（每 TU 一份），不改变每侧求值逻辑；两侧表格仍逐项 `EXPECT_EQ`
比较（判定强度与修复前相同，且消除了"两侧共用同一 body 的假差分"）。修复前正是这种假差分让
`/Od` 矩阵假 PASS（task-162 已用 `/O2` 复现 local=1/std=0 证明判定真实）。本任务 118 个函数改后
两编译器严格差分（全部 52/50 项全等）仍 PASS，且原"共用计数"类测试 PASS，说明判定既未弱化也
未被误伤。`bitset` 的 `stream_in_wide` 恰好证明这一点：修 ODR 后 clang 侧暴露出真实差异（§6）。

## 4. win11 / macOS

- win11：本任务未跑（按 lead 决定由 **v4 六机重跑**覆盖；改动为纯链接卫生、无平台分支差异）。
- macOS：不涉及平台分支（只改存储类/链接属性），v4 六机重跑覆盖。

## 5. 复现

```bash
cd /home/wpx/桌面/tmp/cxx14/wt-cleanup-odr
cmake -S . -B /tmp/build-gcc && make -C /tmp/build-gcc -j2
(cd /tmp/build-gcc && ctest -L cxx14_public)          # 236/236
CXX=clang++ cmake -S . -B /tmp/build-clang && make -C /tmp/build-clang -j2
(cd /tmp/build-clang && ctest -L cxx14_public)        # 236/236
# nm 自证
nm -C /tmp/build-gcc/src/CMakeFiles/cxx14_test_unit_smart_ptr_shared_ptr_oracle_test.dir/tests/unit/smart_ptr/shared_ptr_oracle_test.cpp.o | grep sh_case_default
nm -C /tmp/build-gcc/src/CMakeFiles/cxx14_oracle_unit_smart_ptr_shared_ptr_oracle_test_std.dir/tests/unit/smart_ptr/oracle/shared_ptr_oracle_stdref.cpp.o | grep sh_case_default
```

## 6. 附：bitset 发现（已拆出 task-166，本次不提交）

- `bitset/oracle/bitset_oracle_cases.hpp`（35 个用例函数）改 `static inline` 后：**g++ 通过、
  clang22 失败**，失败点 `stream_in_wide`，std 侧抛 `bitset::_M_copy_from_ptr`
  （libstdc++ 宽流 `operator>>(wistream&, bitset&)` 路径在 clang 下异常）。
- 含义：该 oracle 此前同样是**假差分**（全局 inline 令两 TU 转为同一 body，std 侧实际未执行）；
  修 ODR 后暴露 **clang/libstdc++ 行为差异**（A/D 类待 bitset-hunter 定性）。
- 故 bitset 文件**保持原样**、不纳入本批；task-166 在专用工作树 `wt-cleanup-bitset` 处理。
