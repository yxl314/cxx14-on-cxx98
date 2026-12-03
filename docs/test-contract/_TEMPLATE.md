# 契约文件模板（复制为 `docs/test-contract/<模块>.md`）

> 填写规则见 [`README.md`](README.md)；测试规范见
> [`../test-spec.md`](../test-spec.md)。本模板中 `<!-- ... -->` 为填写说明，
> 交付时删除或保留均可，但**不得留空项**。
>
> 验收定义：本模块**所有公开接口**在本文件有行；每行有标准条款、语义/边界、
> 测试证据（gtest 用例 / oracle 差分 / 负向用例 / mutation 证据），且
> `coverage_report.py --module <模块> --gate` 通过（line 100% + branch 100%，
> 公开接口口径，排除 detail/ 与伞头）。

## 0. 模块概览

| 项 | 内容 |
|---|---|
| 模块 | `<模块>`（聚合头 `#include <cxx14/<模块>/<模块>.hpp>`） |
| 公开头文件 | `src/include/cxx14/<模块>/**`（排除 `detail/`；本模块公开头共 N 个） |
| 标准依据 | C++14 条款列表，如 `[meta.unary]`、`[utilities]`；cppreference 对应页面 |
| 测试目录 | `src/tests/unit/<模块>/`、`src/tests/negative/<模块>/` |
| 负责任务 | task-XX / 分支 `feat/test-<模块>` |
| 完成状态 | `进行中 / 已完成（日期）`；覆盖率记录、门禁结果 |

## 1. 接口契约表

> 一行一个公开接口（类/函数/别名/常量/宏）。A/B/C/D 分类：
> **A** = 语义等价；**B** = 有边界近似（必须写边界并测边界）；
> **C** = C++98 不可诚实模拟（显式不提供）；**D** = C++11/14 后废弃（不提供）。
> C/D 类行也必须出现（用负向测试证明「真的没有」）。

| # | 接口签名 | A/B/C/D | 标准条款 | 语义要求 | 边界 / 近似说明 | 异常保证 | 复杂度 | 测试用例 | 已覆盖 |
|---|---|---|---|---|---|---|---|---|---|
| 1 | `cxx14::foo<T>(...)` | A | `[foo]` NNNN | 标准原文语义摘要 | 特殊值/空/边界/异常路径 | `noexcept` / 异常类型 | O(1)/O(n) | `tests/unit/<模块>/foo_test.cpp:TEST(Foo, ...)` | `[x]` |
| 2 | `cxx14::bar` | B | `[bar]` NNNN | 近似实现的语义 | **近似边界 + 与 std 的已知差异**（差异必须登记 oracle 已知差异清单） | — | — | `...` | `[ ]` |
| 3 | `cxx14::baz` | C | `[baz]` NNNN | 不提供的原因（C++98 缺什么语法/语义） | — | — | — | `tests/negative/<模块>/baz_not_provided.cpp`（NEG-EXPECT …） | `[x]` |
| 4 | `cxx14::qux` | D | `[qux]` NNNN | 标准已废弃/移除 | — | — | — | 负向用例 | `[x]` |

## 2. oracle 双标准差分清单（每模块至少 1 组，建议每契约簇 1 组）

| 组 | 被测契约 | 用例表（`oracle/*.hpp/.inc`） | 参考侧（`oracle/*_stdref.cpp`） | 被测侧 TU | 已知差异清单 |
|---|---|---|---|---|---|
| 1 | `foo/bar` 的关键语义 | `oracle/foo_cases.hpp` | `oracle/foo_stdref.cpp` | `foo_test.cpp` | `无` 或「差异条目：C++98 侧期望 X / std 侧期望 Y / 原因 + 语言边界引用」 |

> 已知差异必须双向核对（两侧期望值都写死），禁止静默白名单；
> 差异消失或扩散都要让测试 FAIL。

## 3. 负向测试清单（C/D 类与被禁止用法）

| # | 契约点 | 用例文件 | NEG-EXPECT（措辞无关正则，禁止绑定编译器文案） | 期望 |
|---|---|---|---|---|
| 1 | `baz` 不提供 | `tests/negative/<模块>/baz_not_provided.cpp` | `no (matching function|…|type named .baz.)` | 编译失败 |
| 2 | `foo` 禁止的实参类型 | `tests/negative/<模块>/foo_bad_arg.cpp` | `no matching function|no viable conversion` | 编译失败 |

## 4. 覆盖率记录（公开接口口径）

| 头文件 | line 覆盖 | branch 覆盖 | 未覆盖行/分支说明（不可达分支必须写原因） |
|---|---|---|---|
| `cxx14/<模块>/...hpp` | `N/N = 100%` | `N/N = 100%` | — |

命令与结果（贴实际输出摘要）：

```bash
cmake -S src -B build-cov -DCXX14_ENABLE_COVERAGE=ON && cmake --build build-cov -j
ctest --test-dir build-cov -L cxx14_module_<模块>
python3 src/tools/coverage_report.py --build-dir build-cov --module <模块> --gate
# 结果：覆盖率门禁 PASS（<模块> line 100% / branch 100%）
```

## 5. 先红后绿（mutation）证据

| # | 契约点 | 注入位置（头文件:行） | 注入内容（kind/old→new） | 结果 | 备注 |
|---|---|---|---|---|---|
| 1 | `foo` 边界 | `src/include/cxx14/<模块>/...hpp:NNN` | `flip-comparison: >= → <` | `MUTATION KILLED`（哪个测试 FAIL） | 还原 OK |

命令模板：

```bash
python3 src/tools/test_mutation_smoke.py --repo src --build-dir build \
  --module <模块> --file include/cxx14/<模块>/...hpp --line NNN --kind flip-comparison
```

## 6. 完成核对清单

- [ ] 公开头文件逐个列尽（`grep`/`nm`/契约矩阵自查），无遗漏接口行
- [ ] A 类全部等价验证；B 类边界与已知差异已登记并测试；C/D 类有负向用例
- [ ] 每契约簇有 gtest 断言（无恒真、无运行时跳过、无 detail include）
- [ ] oracle 双标准差分至少 1 组，已知差异双向核对
- [ ] `tests/negative/<模块>/` 覆盖 C/D 类与禁止用法，NEG-EXPECT 措辞无关
- [ ] `coverage_report.py --module <模块> --gate` PASS（line/branch 100%）
- [ ] 至少 1 条 mutation KILLED 证据（本文件第 5 节）
- [ ] `ctest -L cxx14_module_<模块>` 全绿；`test_scope_matrix`/`test_purity` 全绿
- [ ] 报告/PR 说明已覆盖、未覆盖（含理由）、边界、验证证据
