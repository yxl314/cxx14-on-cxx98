# range-v3 移植：cxx14 缺陷/缺口最小复现与正向探针（1.1.0 预发布快照）

> **快照元数据**
> - **适用版本**：`cxx14_on_cxx98` **1.1.0 预发布**
> - **库代码基线**：**`5c2cfafe`**（当前 HEAD `2430298d` 清理提交；`include/` 树一致；`version.hpp` 常量仍 1.0.8 未 bump）
> - **快照日期**：**2026-12-17**
> - **证据基线**：本快照在 `5c2cfafe` 上重跑 `run.sh`（g++ 15.2 与 clang++ 22.1 **双跑 pass=10 fail=0**）；`results.txt` 为 **port-v5（`9b062289`，2026-12-11）** 的历史输出，仅作对照。详见 `../PORTING.md` §8/§8.1。

复现/探针口径：`bash run.sh`（默认 g++；`CXX=clang++` 交叉验证），编译参数 `-std=c++14 -isystem <repo>/include`，逐条串行。

**状态口径**：`PASS(...)` 表示「当前基线下预期结果成立」——`FIXED-NOT-REPRODUCED`/`FIXED-COMPILES` = 原缺陷已修复（不再复现）；`REPRODUCED`/`REPRODUCED-COMPILE-ERROR` = 仍开放的边界（复现）；`POSITIVE` = 正向探针（替换 + compat 绕行 / 新公开 API 可用）。

| 文件 | 类别 | 说明 | 本快照状态（`5c2cfafe`） |
|---|---|---|---|
| r01_A1_is_nothrow_destructible.cpp | A1/A3（共享 A3） | `cxx14::is_nothrow_destructible` 对「非平凡但 noexcept」析构 | **PASS(FIXED-NOT-REPRODUCED)**：`std=1 cxx14=1` |
| r02_A2_rvalue_ref_traits.cpp | A1/A2（共享 A1） | `T&&` 形态 trait（`remove_reference`/`is_reference`/`decay`/`add_rvalue_reference` 4 项） | **PASS(FIXED-NOT-REPRODUCED)**：4 项全 0 |
| r03_A4_move_only_traits.cpp | A4（共享 A4） | `is_move_constructible`/`is_nothrow_move_constructible` 对 move-only 类型 | **PASS(FIXED-NOT-REPRODUCED)**：`std=1 cxx14=1` |
| r04_B1_integral_constant_constexpr.cpp | B1（共享 B5） | `cxx14::integral_constant` 对象字面量参与常量表达式 | **PASS(FIXED-COMPILES)**：编译通过并运行 |
| r04b_B1_value_ok.cpp | B1 绕行 | 改 `::value`（旧绕行，现仍可用） | **PASS(POSITIVE)** |
| r05_B2_std_tag_boundary.cpp | B2（共享 §4.2） | `std::tuple_size<std::pair>` 派生自 std `integral_constant`，与 cxx14 tag 不同源 | **PASS(REPRODUCED)**：`std-base=1 cxx14-base=0`（仍开放） |
| r06_B3_move_tag_vs_rvalue.cpp | B3（共享 B1/B14） | cxx14 tag 模型不能绑定 C++11 `T&&` | **PASS(REPRODUCED-COMPILE-ERROR)**（仍开放） |
| r07_positive_vector_sort.cpp | 正向探针 | `cxx14::vector<int>` + 迭代器 + `cxx14::sort` | **PASS(POSITIVE)**：`sorted-sum=123` |
| r08_positive_unique_ptr_move.cpp | 正向探针 | `cxx14::unique_ptr` + `cxx14::move` 自洽 | **PASS(POSITIVE)**（rc=0） |
| r09_b6_b9_public_api.cpp | 正向探针 | B6/B9 新公开 API（`normalize_iterator_tag` 五形态 + `cxx14::begin/end` 成员兜底） | **PASS(POSITIVE)** |

> 本快照实测：`CXX=g++ bash run.sh` 与 `CXX=clang++ bash run.sh` 均 **pass=10 fail=0**，与 port-v5 逐条一致（唯一差异为 `results.txt` 中记录的基线行号/日期）。
> 修复归属：r01/r02/r03/r04 由 type_traits 内建化（`9b062289`）修复；r05（B2 tag 身份）与 r06（B3 语言边界）仍开放，compat 层继续绕行（`../PORTING.md` §7/§8）。
