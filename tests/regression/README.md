# tests/regression/ —— 回归测试（bug 修复后的防回退用例）

本目录存放**回归测试**：每个已修复的 bug 在修复时补一条用例，把「修复前必然
失败的缺陷行为」固化成断言。目的不是覆盖新接口，而是**防止已修复缺陷回退**。
它与 `tests/unit`、`tests/integration`、`tests/negative` **并列**，不改变三者既有
语义（单元仍按契约测公开行为、集成仍测跨模块组合、负向仍只做编译失败）。

```text
tests/regression/<module>/hunt_r1_<bugid>_test.cpp   第 1 轮 bug hunt 的回归用例
tests/regression/<module>/hunt_r2_<bugid>_test.cpp   第 2 轮
tests/regression/<module>/hunt_r3_<bugid>_test.cpp   第 3 轮
tests/regression/<module>/hunt_r4_<bugid>_test.cpp   第 4 轮（当前仅 type_traits 的 R4-TT）
tests/regression/<module>/hunt_ex_<bugid>_test.cpp   example 真实项目移植复验（EX）发现的缺陷
tests/regression/cxx14/regression_infra_smoke_test.cpp  基础设施 smoke（非业务回归）
```

`<module>` 取 17 个公开模块名之一（`algorithm`、`atomic`、…、`variadic`），目录名与
`tests/unit/<module>/` 完全一致；`cxx14/` 是伞头/基础设施级用例。**用例按缺陷归属
的模块落目录**，不按缺陷发现的入口（跨模块缺陷取主要责任模块）。

当前共 **40 个回归 TU**（R1–R4 引用缺陷 + example 移植复验的 `HUNT-EX-A5/B6/B8/B9/B13/N1/EM-01` 等），
与单元 161 + 集成 17 合计 C++98 口径 **218 个 TU**。

## 命名规范

- 文件名：`hunt_r<轮次>_<bugid>_test.cpp`，轮次从 `r1` 开始，`bugid` 用轮内编号
  （如 `c1_01`、`c2_03`）；example 真实项目移植复验轮发现并修复的缺陷用
  `hunt_ex_<bugid>_test.cpp`（`<bugid>` 如 `a5`/`b8`/`b9`/`b13`/`n1`/`em_01`，
  `ex` = example，标记形态 `// REGRESSION: HUNT-EX-<编号>`）。一个文件一个 CTest 用例。
- 例：`tests/regression/container/hunt_r1_c1_01_test.cpp` →
  CTest 目标 `cxx14_test_regression_container_hunt_r1_c1_01_test`，
  标签 `cxx14_public;cxx14_regression;cxx14_module_container`。
- 辅助 TU（跨 TU/ODR 类缺陷）沿用统一约定：同目录下 `<stem>_*.cpp`（不以
  `_test.cpp` 结尾）会被自动链接进该回归目标，不单独注册 CTest。
- README 与用例之外不新增配置：`tests/CMakeLists.txt` 用
  `file(GLOB_RECURSE regression/*/*_test.cpp)` 自动注册，新增用例后重新 `cmake` 即可。

## 标记规范

每个回归 `TEST()` 上方写标记，**一行一个**（可多行）：

```cpp
// REGRESSION: HUNT-R1-C1-01
TEST(ContainerRegression, HuntR1C101VectorPushBackInvalidatesIterators)
{
  // ...
}
```

- 形态固定为 `// REGRESSION: HUNT-<轮次>-<类>-<编号>`：轮次与文件名 `hunt_r<轮次>`
  一致（`HUNT-R1` ↔ `hunt_r1`），`<类>/<编号>` 与 `<bugid>` 对应（`C1-01` ↔ `c1_01`）。
  example 移植复验的回归用 `// REGRESSION: HUNT-EX-<编号>`（如 `HUNT-EX-B8` ↔
  `hunt_ex_b8_test.cpp`）。一个 TEST 可写多条标记（同一缺陷多面），但每条独占一行、不得合并。
- 回归用例**不使用** `// CONTRACT:` 标记：契约覆盖对账
  （`gates/test_cross_platform/check_contract_refs.py`）只扫 `tests/unit/**`、`tests/integration/**`；
  回归标记不参与契约行覆盖统计，也不得用来冒充契约覆盖。

## 硬约束（与单元/集成完全一致，机器门禁 `gates/test_cross_platform/test_purity.py` 校验）

1. **gtest 1.8.1 + 纯 C++98**：不使用 C++11 及以后语法；入口由 `gtest_main` 提供，
   **不得自带 `main()`**。
2. **只用公开接口**：只允许 `#include <cxx14/cxx14.hpp>`（伞头）或
   `#include <cxx14/<module>/<module>.hpp>`（模块聚合头）；禁止细头、
   `detail/`、`<bits/*>`。
3. **无平台/编译器/语言标准分支**：禁止 `#if/#ifdef/#ifndef/#elif` 按平台/编译器/
   标准切换，禁止 `_MSC_VER`/`__GNUC__`/`__clang__`/`__cplusplus` 等探测宏，禁止
   `#pragma` 编译器抑制。同一份用例在 Linux/macOS/Windows、GCC/Clang/MSVC 上语义一致。
4. **无自带 main、无运行时跳过**（`GTEST_SKIP`/`DISABLED_`/打印跳过文案）、
   **无恒真/恒假断言**：每条断言必须能在实现回退时真实失败。
5. **确定性**：不使用时钟/随机数/环境/文件系统/网络/线程调度等不可复现输入；
   回归判据只依赖公开语义（越界、异常、迭代器失效、返回值、复杂度上界等）。
6. **只断言缺陷行为，不锁实现细节**：回归断言对象必须是公开可观察量；不得把
   内部符号、内部布局、实现私有算作判据（与单元测试同一口径）。

## 与其它测试目录的区别

| 目录 | 驱动来源 | 目的 | 标记 |
|---|---|---|---|
| `tests/unit/<module>/` | `docs/test-contract/<module>.md` 的 A/B 契约行 | 证明公开承诺成立 | `// CONTRACT: <stem>:<行>` |
| `tests/integration/` | 契约的跨模块组合面 | 证明模块协同成立 | `// CONTRACT: <stem>:<行>` |
| `tests/negative/` | 契约的 C/D「不提供」项 | 证明必须编译失败 | `NEG-EXPECT`/`NEG-LINE` |
| `tests/regression/<module>/` | **已修复 bug 的缺陷行为** | **防止修复回退** | `// REGRESSION: HUNT-R<轮>-<类>-<号>` |

回归用例不改变覆盖率门禁口径：它不要求新增契约覆盖，也不为凑行覆盖而写；若某条
回归用例恰好覆盖了库的公开行则更好，但**不得**为覆盖率拆改契约用例。

## 运行方式

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j3
ctest --test-dir build -L cxx14_regression          # 只跑回归用例
ctest --test-dir build -L cxx14_public              # 单元 + 回归（公开面）
ctest --test-dir build                              # 全量（226 = 218 C++98 + 8 C++14 标准模式）
python3 gates/test_cross_platform/test_purity.py --repo . --module <module> --gate   # 规范自查
```

回归用例默认参与 `ctest` 全量与 `-L cxx14_public`（当前默认构建 **226 项** =
218（单元 161 + 集成 17 + 本目录 40 个回归 TU）+ 8 个 C++14 标准模式 TU；
infra 构建（`-DCXX14_ENABLE_INFRA_TESTS=ON`）为 **237 项** = 226 + 11 个门禁用例）。
新增回归用例后数量按 `+N` 同步增长。
（2026-12-11 于 main `519a21bf` 实测：默认 `ctest` 226/226、infra `ctest` 237/237 全绿。）

## 新增回归用例流程

1. 修复缺陷的同一提交里，在归属模块目录新建 `hunt_r<轮>_<bugid>_test.cpp`；
2. 在触发缺陷的最小输入上写断言（修复前失败、修复后通过），失败信息能直接指向
   回退点；
3. 标记 `// REGRESSION: HUNT-...`（一行一个）；
4. 重新 `cmake` 后跑 `ctest -L cxx14_regression`、`gates/test_cross_platform/test_purity.py --gate`、
   `gates/header_invocation/check_test_includes.py`、`gates/anti_fake_green/fake_green_guard.py --build-dir <build> --gate`。
