# 测试规范（C++14 兼容层 · 测试重写 Phase 0）

> **验证口径（现行）**：每台系统只用系统主版本 gcc（默认 `g++`）＋同时代 clang
> （默认 `clang++`）；不追多版本 gcc。Windows 用系统主编译器 MSVC ＋同时代 clang，
> macOS 用 AppleClang。历史多版本 gcc 矩阵不再属于验证范围。
>
> **语言口径（纯 C++98）**：**库只承诺 C++98；C++11/14/17/20 编译器可编译本库
> （C++98 代码），但不提供基于 C++11 的精确语义（B 类边界）。** oracle 参考侧的
> `-std=c++14` 仅用于差分对照，不代表本库承诺 C++14 语义；历史归档说明见
> `docs/cxx14兼容说明.md` §12.1。


> 本文是 18 个模块测试重写任务的**契约式规范**，与 `docs/test-contract/_TEMPLATE.md`
> 配套。目标不是「覆盖率数字好看」，而是**公开接口的黑盒行为等价**：
> line 100% + branch 100%（公开接口口径，可测部分），并且每条断言都能被
> 「先红后绿」证明有效。

## 1. 黑盒铁律（机器门禁：`test_purity.py`）

测试 TU **只允许**：

```cpp fragment
#include <cxx14/cxx14.hpp>                 // 伞头（推荐做模块导出自足性验证时用）
#include <cxx14/<模块>/<模块>.hpp>          // 模块聚合头（契约测试默认入口）
#include "本模块 oracle 目录内的 .hpp/.inc"  // oracle 差分共享用例表（自动登记）
```

**禁止**（`test_purity.py --gate` 会 FAIL）：

| # | 禁止项 | 原因 |
|---|---|---|
| ① | `#include <cxx14/detail/...>`、`#include <cxx14/<模块>/detail/...>` | 白盒依赖私有实现；实现一改测试就碎，且掩盖公开面缺陷 |
| ② | 恒真断言：`EXPECT_TRUE(true)`、`EXPECT_FALSE(false)`、`|| true`、`EXPECT_EQ(x, x)` | 永不失败的断言 = 假绿 |
| ③ | 自带 `int main()` | 与 `gtest_main` 冲突；绕过框架 |
| ④ | 运行时跳过：`GTEST_SKIP()`、`DISABLED_` 测试、打印 `SKIP`/“跳过” | 跳过不得冒充通过；平台不支持走条件编译 + 负向测试并写清理由 |
| ⑤ | 相对路径/绝对路径 include（`"../../include/..."`、`"/path/..."`） | 破坏可移植性、绕过公开面检查 |
| ⑥ | 每个 `*_test.cpp` 必须至少 1 个 `EXPECT_*`/`ASSERT_*` | 无断言 TEST = 空测试 |

**判据来源**：C++14 标准条款（`[meta]`、`[utilities]`、`[containers]`、`[thread]` …）
+ cppreference 的 C++14 页面 + GCC 6.4 libstdc++ 的**公开头**。**不看实现代码**
（`include/cxx14/` 的实现细节只用于定位缺陷，不用于推测试期望）。

**禁止**照抄实现逻辑写测试（同义反复）、`static_cast` 绕开类型缺陷、
测试私有成员/私有布局、依赖未文档化的实现巧合。

## 2. 目录与命名约定（GLOB 自动注册，模块任务永不改 CMakeLists）

```
tests/unit/<模块>/                     # 17 个模块 + 伞头目录 cxx14（18 个公开映射）
├── <name>_test.cpp                        # gtest TU，-std=c++98 编译，自动注册为
│                                          #   cxx14_test_unit_<模块>_<name>_test
│                                          #   LABELS: cxx14_public;cxx14_module_<模块>
└── oracle/                                # 双标准 oracle 差分资产（路径白名单）
    ├── <name>_stdref.cpp                   # C++14 std:: 参考侧，自动编成 STATIC 库并链接
    │                                      #   （<name> 必须与 <name>_test.cpp 配对）
    ├── *.hpp / *.inc                      # 共享用例表/声明（纯 C++98 语法）
    └── README.md                          # 可选说明
tests/negative/<模块>/*.cpp            # 必须编译失败的负向用例（NEG-EXPECT/NEG-LINE）
tests/negative/<模块>/*.txt            # 期望文件/说明（不参与编译）
```

- CMake 用 `file(GLOB tests/unit/<模块>/*_test.cpp)` 自动注册：往目录丢文件后
  重新 `cmake` 即可，**不需要也不允许**改 `CMakeLists.txt`（18 路并行零冲突）。
- 顶层只允许 `*_test.cpp` 与 `oracle/`；其它文件视为「未登记资产」→
  `test_scope_matrix.py --gate` FAIL。辅助资产一律放 `oracle/`（路径白名单，
  自动登记，不需要清单）。
- 旧差分命名 `*_cxx14_diff_test.cpp` 已废弃：双标准差分统一走 `oracle/` 机制。
- `tests/integration/composite/**`、`tests/gcc/**` 是**旧语料**
  （`LABELS=cxx14_legacy_corpus`，Phase 2 重写/外部语料）：不计覆盖率分母、
  不计契约完成度，新测试不得往这些目录放。

CTest 标签（模块任务自查用）：

```bash
ctest --test-dir build -L cxx14_module_error      # 只跑 error 模块
ctest --test-dir build -L cxx14_public            # 公开矩阵
ctest --test-dir build -L cxx14_legacy_corpus     # 旧语料（默认 infra 开关下注册）
ctest --test-dir build -L cxx14_coverage          # 覆盖率门禁（需 CXX14_ENABLE_COVERAGE=ON）
```

## 3. oracle 双标准差分（必做，每模块至少 1 组）

**问题**：把被测实现与 `<std 头>` 放进同一个 C++14 TU，被测实现会跟着 C++14
语义编译——C++98 交付口径下的缺陷被掩盖（历史教训：BUG-TT-003/005 就是这样假通过）。

**方案**：同一张用例表，两侧分别用**各自的标准**编译，运行期比对：

```
              oracle/<name>_cases.hpp（纯 C++98 声明 + 用例表宏）
                 /                              \
  <name>_test.cpp（-std=c++98）          oracle/<name>_stdref.cpp（-std=c++14）
  include cxx14 公开头 + 用例表           只 include <std 头> + 用例表
  求值 → {name,value}[]                    求值 → extern "C" 导出 {name,value}[]
                 \                              /
          gtest：逐项 EXPECT_EQ(name,value)，不一致即 FAIL
```

**最小可复制示例**（Phase 0 骨架自带、可运行）：
`tests/unit/cxx14/oracle_smoke_test.cpp` +
`tests/unit/cxx14/oracle/oracle_smoke_stdref.cpp` +
`tests/unit/cxx14/oracle/oracle_smoke_cases.hpp`。
直接复制到 `tests/unit/<模块>/`、改前缀/用例即可；CMake 自动识别
`<name>_test.cpp ↔ oracle/<name>_stdref.cpp` 配对，把参考侧用 C++14 编成
STATIC 库并链接。

硬性要求：

- 参考侧 `*_stdref.cpp` **只允许** include 标准库头与本 oracle 目录内资产
  （不得 include `<cxx14/...>`，否则退化成自我比较；`test_purity.py` 检查）。
- 共享用例表 `.hpp/.inc` 必须是 **C++98 可编译**语法（被测 TU 是 C++98）。
- 差分结果不一致 → 测试 FAIL；**已知语义差异禁止静默白名单**，必须：
  ①在用例表中单列；②C++14 std 侧期望值 + C++98 侧期望值都写死（双向核对）；
  ③在契约文件 `A/B/C/D` 分类里写清理由与语言/编译器边界；④清单必须真实命中
  （差异消失/扩散都会 FAIL）。
- 每模块至少 1 组 oracle 差分覆盖「关键公开契约」；纯 C++14 语法独有的接口
  （如 `auto`、变参模板）不进 C++98 用例表，改由负向测试证明「C++98 口径下
  不可用/不提供」。

## 4. 负向测试规范（C/D 类接口的“显式不提供”证明）

- 位置：`tests/negative/<模块>/*.cpp`（recursive glob，由
  `tools/run_negative_tests.py` 驱动；`--module` 可单模块跑）。
- 每个 TU 必须编译失败，且自带**恰一条**：

```cpp fragment
// NEG-EXPECT: <措辞无关正则>
... 触发诊断的语句;  // NEG-LINE: 说明
```

- **措辞无关正则**（铁律）：正则只描述语言/标准库语义，**禁止绑定编译器文案**。
  禁止 token：`gcc`/`clang`/`msvc`/`mingw`/`cc1plus`/`note:`/`warning:`/
  `<source>`/`in expansion of`（`run_negative_tests.py` 与 `test_purity.py` 双重检查）。

  反例（会假红）：`// NEG-EXPECT: gcc says no matching function`
  正例（跨 GCC/Clang 稳定）：
  ```cpp fragment
  // NEG-EXPECT: no matching (function|member)|no match for
  // NEG-EXPECT: is (private|protected)|within this context
  // NEG-EXPECT: (deleted|use of deleted)|no viable conversion
  // NEG-EXPECT: no type named .(type|value_type).|is not a member
  ```
- 每个 C 类（不可诚实模拟）/D 类（C++11/14 后废弃、不提供）公开接口至少 1 条
  负向用例，证明「真的没有、而且拒绝原因正确」；A/B 类的约束违反（如
  `unique_ptr` 不可拷贝）也要有负向用例。
- 负向用例编译失败 = 规格成立；**编译通过 = 约束失效 FAIL**；失败原因不命中
  正则 = WRONG-REASON FAIL（防“因别的原因失败”假绿）。
- 平台相关拒绝（如异常关闭、无 RTTI）用条件编译 + 注释说明，不得运行时跳过。

## 5. 覆盖率验收（公开接口 line 100% + branch 100%）

**覆盖率的适用边界（v8.3 重要）**：gcov 只度量「执行过的行」，
**不度量「承诺的接口是否存在、签名是否正确、模板是否可实例化」**——未实例化
的模板接口根本不在分母里，返回类型错误但测试丢弃返回值的接口 100% 行覆盖也
抓不到。因此公开接口验收 = 本节的 line/branch 100% **+ §5.6 的签名级探针
门禁**（两者缺一不可）。

「公开接口」= `include/cxx14/<模块>/**.hpp`，**排除路径中任意 `detail/`**
（私有实现）；伞头 `cxx14/cxx14.hpp` 与 `version.hpp` 不计入任何模块分母
（伞头契约由 `cxx14` 模块用导出自足/宏哨兵测试负责）。

口径说明（与 lead 确认）：

- line/branch = gcov 可执行行/分支记录；**gcov 只统计真实编译过的代码**
  （模板未实例化的部分不出现在分母）——这是行覆盖率的标准语义。
  「头文件是否被 include、公开接口是否可编译」由 `module_guard`、
  `test_scope_matrix`、契约文件与 `-fsyntax-only` 类检查另管。
- 平台分支：gcov 天然只统计本平台编译过的行（未编译行没有 DA 记录），
  所以 `--platform linux` 不会把 Windows/Mac 专属分支算进分母；
  `--platform` 只做合法性校验 + 其它平台专属文件排除（不手工解析 `#if`）。

> **覆盖构建口径（v1.5，2026-12-03）**：`-DCXX14_ENABLE_COVERAGE=ON` 时
> CMake **强制** `-O0 -g --coverage`（`c7a7d59`；`Release` 构建类型会被压平），
> 历史 **-O3 覆盖率数字全部作废**；本仓库权威 -O0 基线见
> `coverage-rebaseline-o0.md`（git 历史归档）
> （17 模块 13 PASS / 4 个真实缺口 + 562 条结构性例外登记，697→562 修剪口径）。
> 当前 236 TU 的最终重基线以 task-138 验收报告为准（本文件只固定口径，不复制数字）。

命令（Phase 0 骨架已接入 CMake）：

```bash
# 1) 覆盖率构建（--coverage -O0 -g）
#    **覆盖率构建必须纯 -O0**：CMake 在 CXX14_ENABLE_COVERAGE=ON 时已把所有构建
#    类型的优化旗标压平为 -O0（c7a7d59）。历史上曾因 Release 旗标（-O3）覆盖 -O0，
#    导致 cleanup landing-pad/EH 边膨胀、行/分支归属偏移（container 序列半区
#    branch 62.7% vs 纯 -O0 91.0%）；**历史 -O3 数字与据此登记的例外全部作废**，
#    以 `coverage-rebaseline-unified.md`（git 历史归档）的 -O0 权威数字为准。
cmake -S . -B build-cov -DCMAKE_BUILD_TYPE=Release -DCXX14_ENABLE_COVERAGE=ON
cmake --build build-cov -j
# 2) 跑测试产 .gcda（先公开矩阵，模块任务可只跑自己模块）
ctest --test-dir build-cov -L cxx14_public
# 3) 全库门禁 / 单模块自查（模块任务日常用后者，不必跑全库）
ctest --test-dir build-cov -L cxx14_coverage        # = coverage_report.py --gate
python3 tools/coverage_report.py --build-dir build-cov --module error --gate
python3 tools/coverage_report.py --build-dir build-cov --format json
```

输出示例（`--module concurrency --gate`，失败时）：

```
-- concurrency：line 25.00% < 100%（3/12）
  cxx14/concurrency/thread.hpp:455   [line]   execute_native_thread_routine(void* __p)
  cxx14/concurrency/thread.hpp:460   [line]   __t->_M_run();
  cxx14/concurrency/thread.hpp:460   [branch 0/0] __t->_M_run();
  ...
覆盖率门禁 FAIL：1 个模块未达 100%
```

- 未覆盖清单必须带 `头文件:行号` + 该行源码片段，模块任务直接照着补测试。
- 数据后端：优先 lcov（`geninfo` 采集 `.info`，Python 解析 DA/BRDA）；
  无 lcov 环境自动降级 `gcov -b -c -j`。行/分支口径两者一致（Phase 0 已同构建
  交叉验证）。
- Phase 0 空测试集下覆盖率是 0%、`coverage_gate` 失败——**这是预期**，
  不是基建坏了。

### 5.1 结构化不可达与覆盖率例外登记（v1.1，2026-12-03）

branch 100% 在 GCC + gcov 下有**三类结构性不可达**，它们不是"测试没写够"，
必须从分母剔除并逐条登记，否则「双 100%」目标在数学上不可达：

| 类型 | 来源 | 例 |
|---|---|---|
| **异常边（throw:true）** | `geninfo` 把 gcov 的 `throw:true` 边输出为 block/branch 以 `e` 开头的 BRDA | `BRDA:42,e0,0,...`：只有 `std::string` 构造抛 `bad_alloc` 才走 |
| **cleanup landing-pad 分支** | GCC `-O0 --coverage` 对「返回非平凡对象」的函数自动生成；只有返回对象拷贝抛异常才走 | `std::string f(){ return std::string(...); }` 在返回行的 2 个恒 0 分支 |
| **防御性不可达代码** | `CXX14_BUILTIN_ABORT()` / `terminate()` 收尾（前置逻辑必抛） | `rethrow_exception` 末尾 abort、`throw_with_nested` 末尾 terminate |

> **v1.5 起**：上表「cleanup landing-pad」中落在**普通语句**（调用/`new`/赋值右侧/
> 返回非平凡对象）上的分支臂，由 §5.1.2 的「决策点分支」口径自动剔除、不再需要
> 逐行登记；落在**控制流决策点**上的臂与所有**行**（cleanup 行/平台宽度行/UB
> 防御行）仍按本节登记带 `sha=` 源码行锚点的例外。

**工具已内建处理（v1.1 起）**：
- `coverage_report.py` 的 lcov 后端自动加 `--filter exception`；解析 BRDA 时
  再兜底跳过 `e*` block/branch；gcov 后端跳过 `throw: true` 分支。
- 每个模块可写 **`docs/test-contract/<模块>.coverage-exceptions`** 登记结构性
  不可达行（登记项从 line/branch 分母剔除；输出里显示"例外登记 N 条"）。
  **v8.3 起登记项必须带「源码行锚点」**（`sha=<12hex>`，规范化空白后的
  sha1 前 12 位）：v8.2.0 之前用「文件:行号」登记，头文件上方插行后行号整体
  漂移，实测 17 份例外文件在最终 main 上全部错位（bitset 例外 `:152` 实际对应
  `:176`），gate 要么误删真实未覆盖行（假绿）要么把例外算进分母（假红）。

  ```
  # 语法：<相对 include 根的路径>:<行号> sha=<12hex> [分类] 原因
  # '#' 开头为注释；路径可写 include/ 前缀，会自动归一；
  # 'module-zero-executable-lines: <原因>' 为模块级指令（§5.2）
  cxx14/error/system_error.hpp:478 sha=8c1f0a9e2d34 [EH] gcov cleanup landing-pad（返回 string 的清理分支）
  cxx14/error/exception.hpp:210     sha=2b7d4e1f9a05 [C] 防御性 abort（impl 必抛）
  ```

  门禁逐条校验锚点：行号越界 / 源码行内容变化 → **FAIL**（`锚点失效：...须人工
  复核后重新登记`），绝不允许确认不到源码的例外继续生效。行被登记时该行的
  全部 branch 一并从分支分母剔除（历史行为保持不变）。
- `--module <m>` 时自动发现该文件；也可显式 `--exceptions <path>`；
  `--no-exceptions` 拿原始（未剔除）未覆盖清单，供迁移/审计脚本使用。
- 迁移工具：`tools/migrate_coverage_exceptions.py --repo . --build-dir build-cov
  [--module <m>] [--write]`：按旧登记的理由文本匹配当前源码行、补锚点，输出
  「迁移 / 待人工分类 / 已覆盖移除」三类清单；`[待复核]` 项必须人工判定
  （补测试或写清结构性理由）。
- **登记纪律**：①每行必须写原因 + 分类（`[platform]`/`[UB]`/`[EH]`/`[C]`）
  ②锚点必须对得上当前源码 ③lead 抽查 ≥20 条 ④不得登记"懒得写测试"的行——
  可达的普通条件分支必须真的测到 ⑤不得提交未迁移的旧行号格式登记。
- 模块报告必须同时给**剔除前/剔除后两套数字**，并给出结构性不可达条数的分布
  （异常边 / cleanup / 防御代码各多少）。

### 5.1.1 后端选择（v1.4，实测修订）

**branch 主口径 = lcov + 例外登记**。`--backend gcov` 的 branch 计数按「同一行分支
出现序」编号，不区分模板实例/分支块 —— 同一 build 实测 branch 分母
**1711（gcov） vs 469（lcov）≈3.6× 模板实例重复计数**；且 call-site EH edge
在 gcov JSON 里**不带 `throw: true`**（后端的异常边跳过逻辑对它们不生效）。

因此：
- gcov 后端**只作 line 口径交叉验证与参考**（两后端 line 数字实测完全一致，line 口径稳健）
- branch gate 一律用 lcov + `.coverage-exceptions` 登记
- 若某模块在 gcov 下 branch 明显低于 lcov，先怀疑模板实例重复计数，不要据此补测试
- **已交付（v1.5，2026-12-08）**：lcov call-site EH edge 兜底剔除 → 统一由
  「分支分母 = 控制流决策点」口径实现（见 §5.1.2），lcov 与 gcov 后端共用同一判定；
- 待办（`task-95` 基建维护）：gcov 后端分支按 `(line, block)` 合并粒度修正，
  避免模板实例重复计数（不影响 branch 主口径，主口径用 lcov）

### 5.1.2 分支分母 = 控制流决策点（v1.5，2026-12-08）

**口径**：`branch` 门禁的分母只统计**控制流决策点**上的分支臂——`if` / `for` /
`while` / `switch` / `case` / `default:` / `catch` / 三目 `?:` / `&&` / `||`。
普通语句（函数调用、`new`/构造/析构、赋值右侧、返回非平凡对象等）上的分支臂是
**编译器 EH 记账边（landing pad）**，不属于「代码里有几个分支方向」的语义，
**不计入分母**；工具把它们单独计数，JSON 输出 `eh_bookkeeping_branches`（text
报表仍打印原始臂/例外条数，便于与历史数字对账）。

**为什么 `lcov --filter exception` 不够**：`geninfo --filter exception` 只剔除
gcov 标记 `throw: true` 的异常边（`BRDA:...,e0,...`）。**调用点 EH 落板臂不带该
标记**（gcov 把它当普通分支），因此 `--filter exception` 之后仍残留在分母里；
而 `-O0 --coverage` 下这些臂的 `taken` 恒为 0（只有 `std::bad_alloc` 之类异常
才可达），导致「行为测试全绿、分支覆盖率却永远 < 100%」。这不是测试缺口，无法
用测试补到，只能按语句类型剔除。

**可审计性论证**（为什么这不是「放宽门禁」）：

1. **规则可复算**：判定函数是 `tools/coverage_report.py` 的
   `is_decision_point(lines, lineno)`——把该行所在**语句**拼成一行（回溯到上一条
   `;`/`{`/`}`，向后到语句终止），去掉 `//` 注释后匹配上述决策点词法；任何评审者
   可用 `--format json` 的 `eh_bookkeeping_branches` 逐模块复算。
2. **只动分支、不动行**：line 覆盖率仍要求 100%；行不可达（cleanup 行/平台宽度
   行/UB 防御行）**仍须**走 §5.1 的带锚点例外登记并逐条校验。
3. **决策点臂一律计入**：`if/for/while/...` 上的臂一个都不剔除；若该臂不可达
   （平台专属/UB 防御），**仍须**登记 `.coverage-exceptions` 锚点。
4. **两后端同源**：lcov 与 gcov 后端都从同一份 gcov 计数解析，决策点判定在聚合层
   做一次，不会出现后端口径漂移。
5. **原始分母保留**：JSON 同时输出 `raw_branch_covered/raw_branch_total`
   （未剔除的原始臂数），任何数字都可还原、可对账。
6. **不放行真实缺口**：`--no-exceptions` 仍可拿原始未覆盖清单（迁移/审计用）；
   被剔除的臂在源码里找不到决策点语句，可人工抽查。

**反例（若把普通语句分支计入，分支 100% 数学不可达）**：`-O0 --coverage` 下
`std::string f() { return std::string(); }` 的调用点 EH 臂恒 `taken=0`，只有
`std::bad_alloc` 才可达，任何测试都无法取到。实测（v8.3 全量 `_covfull`）：
`bitset` 原始臂 180、例外锚点 23、`eh_bookkeeping_branches=40`，gate 分母
180−23−40=117，报 `branch 117/117 = 100%`；若把这 40 条 EH 记账边计入，bitset
分支永远停在 ~65%，与「双 100%」验收目标矛盾。

**与 §5.1 例外登记的关系（两者正交）**：

| 对象 | 处理 |
|---|---|
| 决策点上的分支臂（异常/平台专属/UB 防御） | 仍走 `.coverage-exceptions` 锚点（§5.1） |
| 普通语句上的 EH 记账臂 | 由本口径自动剔除，**不需要也不得**登记锚点 |
| 行（cleanup 行/平台宽度行/UB 防御行） | 仍走例外锚点（行口径不因本口径放宽） |

**已知近似**：`?:` 用正则近似（跨行复合条件按语句拼接判定）；`&&`/`||` 短路块
按 §5.3 的并集归并处理。两者只影响「哪些臂计入」，不会把真实决策点的臂排除。

### 5.2 聚合头模块（0 可执行行）的「真空 100%」口径（v1.2）

有的模块公开头**全是聚合/转发**（`#include` + `using` + 注释），实现实体在
`detail/`（§5 排除出分母），因此 line/branch 分母天然为 0。这类模块不能与
"测试没交付"混为一谈，也不能静默 PASS。

**判定（两个条件必须同时满足）**：
1. 该模块的 `.coverage-exceptions` 文件里显式写一行模块级指令：
   ```
   module-zero-executable-lines: 公开头仅 include/using 转发，实现实体在 detail/
   ```
2. 该模块**确实交付了测试**（`tests/unit/<模块>/*_test.cpp` ≥ 1 个文件）

满足时：`coverage_report.py --gate` 输出
`<- 聚合头（0 可执行行，已登记；测试已交付）` 并 **PASS**；
不满足（`tests/unit/<模块>/` 为空）时仍然 **FAIL**（视为测试未交付）。

**配套要求**：聚合头模块必须额外给出「实现层证据」——对
`detail/<模块>/**` 或共享实现（如 `detail/container/{allocator,memory}.hpp`）
单独统计 line/branch 两套数字，证明行为确实被测到；报告里写明该口径。

### 5.3 模板头的分支臂并集归并（v1.3，2026-12-03）

模板头里同一行条件会被多个模板实例化各自生成一份 basic block，`gcov`/`lcov`
会为每个 block 各输出一套 BRDA 臂。若按「臂记录数」当分母，同一行会出现
N 份重复臂，**branch 100% 在模板模块上数学不可达**（container 序列半区实测
9458 → 3794 条臂，其中 1260 条是重复实例化臂）。

**口径（v1.3 起默认）**：同一 `(文件, 行号)` 上，不同 basic block 的分支臂
按 **arm 编号并集**归并：
- 分母 = 该行出现过的**不同 arm 编号**个数
- 覆盖 = 该 arm 在**任一** block/实例化里被取到即算覆盖

即语义为「该条件语句的每个分支方向，在至少一个实例化中被执行到」。
非模板代码（单 block）不受影响，数值与旧口径完全一致。

**透明性要求**：工具 JSON 同时输出 `raw_branch_covered/raw_branch_total`
（未归并的原始臂数），模块报告必须同时给：
- 归并后 line/branch（gate 口径）
- 原始臂数（参考）
- 例外登记条数分布

**限制**：`&&`/`||` 短路块在同一行时也会被并集归并（近似），属于已知近似，
在报告里注明即可。

**v1.4 修订（2026-12-03）**：v1.3 按 `(行, branch 编号)` 并集在**编号不对齐**时会产生
「单实例化独有编号」的幽灵臂（实测 container 序列半区：block0={0,2,3}、
block1={0,2,4,5}，剩余 41 条此类）。v1.4 改为：
- 每个 block 内按臂**出现顺序**归一化为序号 `0..k-1`
- 跨 block 按**序号位**并集：第 i 个位置在任一 block/实例化被取到即算覆盖
- 单 block 行数值不变（不影响其它模块既有数字）

若仍有无法对齐的残余臂，可按 §5.1 登记，但类别须标
`# gcov 臂号口径残余（单实例化独有）` 并附 BRDA 原文证据。





### 5.6 签名级接口一致性探针（v8.3，接口级缺陷的根因修复）

**为什么覆盖率 100% 仍然漏掉了接口级缺陷。** v8.2.0 bug 狩猎的逃逸缺陷里，
大多数是接口级（契约承诺的签名与实现不一致 / 模板接口从未被实例化）：

| 逃逸缺陷 | 行为测试为何绿 | 行覆盖率为何仍 100% |
|---|---|---|
| `vector::insert(pos,n,v)` 承诺返回 `iterator`，实现返回 `void` | 测试调用 `v.insert(pos,n,v);` 丢弃返回值（C++ 允许丢弃 void 与非 void），断言只查容器内容 | 函数体每一行都被执行 |
| `bind<void>`（TR1 结果类型 `R=void`）硬编译错误 | 没有任何测试写过 `bind<void>`，模板成员从未实例化 | **未实例化的模板根本不进 gcov 分母** |
| `inplace_merge` 双向迭代器形态编译失败 | oracle/行为用例只用随机访问迭代器 | 实例化过的路径 100% |
| 转换构造应非 explicit 被写成 explicit | 测试只写显式构造 `tuple<int>(...)`，从不写拷贝初始化 | 已实例化路径 100% |

结论：**覆盖率度量「执行过哪些行」，不度量「承诺的接口是否存在、签名是否正确、
模板是否可实例化」**；这两类检查必须分开做，缺一不可。因此新增「签名级探针」
（编译期）作为覆盖率之外的第二类验收，并把「契约表每一行都有探针」做成门禁。

**探针文件与标记**

- 每个模块新增 `tests/unit/<模块>/api_conformance*_test.cpp`（GLOB 自动注册，
  不需要改 CMakeLists）；容器模块按两半区契约可写多个文件。
- 契约表（`docs/test-contract/<模块>.md` §1）的每个 **A/B 类接口行**必须在探针
  文件中有标记：

  ```cpp
  // CONFORMANCE-ROW: <契约文件名去 .md>:<行编号>
  ```

  例如 `// CONFORMANCE-ROW: container-sequences:38`、`// CONFORMANCE-ROW: typeindex:A4`。
- 标记之后到下一个标记/文件末尾的代码块**必须至少含一个
  `CXX14_CONFORMANCE_*` 宏调用**（空标记 = 假绿，门禁直接 FAIL）。
- C/D 类行不需要探针，但必须有真实负向用例（`tests/negative/<模块>/` 下
  带 `NEG-EXPECT` + `NEG-LINE` 的文件，契约表测试证据列必须引用它）。
- **探针文件禁止条件编译**（`#if/#ifdef/#ifndef/#elif/#else`）——不允许用
  预处理把探针静默跳过；平台差异必须由头文件内部处理，探针面平台一致。

**宏（`tests/api_probe/conformance.hpp`，全部 C++98 语法）**

| 宏 | 用途 |
|---|---|
| `CXX14_CONFORMANCE_MEMBER(Class, Ret, Member, Args)` | 成员函数精确签名：`Ret (Class::*)(Args)` 必须可取到 |
| `CXX14_CONFORMANCE_MEMBER_T(Class, Ret, Member, TArgs, Args)` | 成员函数模板 + 显式模板实参 |
| `CXX14_CONFORMANCE_FUNC(Ret, Fn, Args)` | 自由函数精确签名 `Ret (*)(Args)` |
| `CXX14_CONFORMANCE_FUNC_T(Ret, Fn, TArgs, Args)` | 自由函数模板 + 显式模板实参 |
| `CXX14_CONFORMANCE_CTOR(Class, (args))` | 构造函数（无法取成员指针，用真实直接初始化） |
| `CXX14_CONFORMANCE_IMPLICIT(Class, value)` | 隐式转换/非 explicit 契约（拷贝初始化） |
| `CXX14_CONFORMANCE_TYPE(Type)` | 类型/类模板实例化（`sizeof` 强制完整类型） |
| `CXX14_CONFORMANCE_SAME(A, B)` | 别名等价（`result_type`/`value_type`/`iterator` 等） |

约定：

- 含逗号的模板实参类型先 `typedef`（宏实参里的逗号会拆分参数），
  例如 `typedef cxx14::map<cxx14::type_index, int> M; CXX14_CONFORMANCE_TYPE(M);`。
- 重载必须逐个锁定（`insert(pos,v)` / `insert(pos,n,v)` / `insert(pos,first,last)`
  / `insert(pos,tag)` 是四条独立签名），并用 `const_iterator` 形态的实参
  锁定 C++14 签名对应的重载（历史 F-01 缺陷就藏在 const_iterator 形态里）。
- 模板接口必须用代表性实参**真实实例化**：迭代器类别（input/forward/bidi/
  random-access）、`void`/引用/`const` 值类型、0~8 元函数、`tag<T>` 载体等，
  按契约表的边界列逐一实例化。
- 探针所在 TEST **必须真实调用接口一次**（不能只取地址不调用）：只取地址会让
  函数体进入覆盖率分母却 0 次执行 → 覆盖率门禁 FAIL。这样「编译期签名锁定」
  与「运行期执行覆盖」互相约束。
- 探针从**契约表**（标准承诺）推导期望签名，不得照抄头文件当前写法；
  发现头文件与契约不一致 = 找到 bug，先红后绿修复并记录证据。

**门禁**

```bash
python3 tools/conformance_guard.py --repo . --gate            # 全 18 份契约
python3 tools/conformance_guard.py --repo . --module container --gate
python3 tools/conformance_guard.py --repo . --selftest        # 合成 fixture 自检
```

门禁硬性检查：每个 A/B 行有标记、标记块非空（含宏）、标记不悬空、C/D 行有
负向用例、探针文件无条件编译。零白名单 / 零 allow / 零 skip 参数。

**验收组合（缺一不可）**

1. `tools/conformance_guard.py --gate` PASS（每个承诺的公开接口都有签名级探针）；
2. `coverage_report.py --gate` PASS（探针执行后的 line/branch 100%，结构性不可达
   逐条锚点登记，见 §5.1）；
3. 模块内至少一条**先红后绿**证据：把契约签名故意改坏（改返回类型/删重载/
   加 explicit）→ 探针编译失败 → 还原后 PASS，记入契约文件 §5。

## 6. 先红后绿（每条契约簇必须证明测试有效）

**手工步骤**（最小版，Phase 0 可操作）：

1. 基线全绿：`ctest --test-dir build -L cxx14_module_<模块>`。
2. 用 `grep -n` 在实现的公开头里定位一段与待验证契约相关的行（不读实现写期望，
   只借它做破坏验证）。
3. 注入一处语义改动（把 `==` 改 `!=`、把常量改一个值、替换一个表达式）。
4. 重编译该模块测试并运行：**必须有测试 FAIL**；仍全绿 = 测试抓不住该行为，
   补契约测试。
5. 还原头文件（`git status` 确认无残留改动），重跑确认恢复全绿。

**可自动化机制** `tools/test_mutation_smoke.py`（Phase 0 交付的 1 个可跑示例）：

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug && cmake --build build -j
# 示例：把 make_signed<wchar_t> 的宽度比较翻掉，oracle 差分应立刻红
python3 tools/test_mutation_smoke.py --repo . --build-dir build \
    --module cxx14 \
    --file include/cxx14/type_traits/type_traits.hpp \
    --line "$(grep -n 'sizeof(wchar_t) >= sizeof(int)' \
              include/cxx14/type_traits/type_traits.hpp | head -1 | cut -d: -f1)" \
    --kind flip-comparison
# 期望：baseline PASS → MUTATION KILLED（测试失败）→ restore OK
```

机制说明：自动备份/还原头文件；支持 `replace`（`--old/--new`）、
`flip-comparison`、`change-literal` 三种注入；基线必须全绿、变异必须被
测试失败杀死（编译失败会单独提示，强度弱于断言失败，不算理想证据）。
**验收要求**：每个契约簇在契约文件里记录至少一次 mutation 证据
（命令 + 注入点 + KILLED 结果）。完整变异测试框架（多点注入/自动选行/
mutation score）留 Phase 1 按需扩展。

## 7. 契约文件（A/B/C/D 分类）

- 一模块一文件：`docs/test-contract/<模块>.md`，从
  [`docs/test-contract/_TEMPLATE.md`](test-contract/_TEMPLATE.md) 复制。
- 字段：接口签名 / 标准条款 / 语义要求 / 边界 / 异常保证 / 复杂度 /
  测试用例 / 是否已覆盖；模块级 A/B/C/D 分类沿用
  `docs/cxx14兼容说明.md` 的 A（等价）/B（近似边界）/C（不可诚实模拟）/
  D（C++11/14 后废弃，不提供）。
- A 类：必须等价；B 类：写清近似边界并验证边界行为；C/D 类：**显式不提供**
  → 必须有负向测试证明「真的没有」。
- 契约文件是「完成的定义」：所有公开接口有行、有对应测试/负向/差分证据、
  mutation 证据、覆盖率 100% 核查记录；`docs/test-contract/README.md`
  有填写说明与验收清单。

## 8. 门禁清单（Phase 0 已接入）

| 门禁 | 命令 | Phase 0 空集行为 |
|---|---|---|
| `test_scope_matrix.py --gate` | 结构：18 聚合头/目录卫生/未登记资产/oracle 配对/detail 禁止 | **PASS**（`--require-tests` 严格模式才要求每模块 ≥1 测试） |
| `test_scope_matrix.py --gate --require-tests` | 每模块 ≥1 `*_test.cpp` | 预期 FAIL（模块任务陆续交付） |
| `test_purity.py --gate` | ①detail ②恒真断言 ③自带 main ④运行时跳过 ⑤相对路径 include ⑥负向正则措辞无关 | PASS |
| `run_negative_tests.py`（ctest `negative_tests`） | 负向用例必须编译失败且诊断命中 NEG-EXPECT | PASS（0 用例） |
| `check_test_includes.py`（ctest `test_include_guard`） | include 粒度（公开头/伞头） | PASS |
| `coverage_report.py --gate` / ctest `coverage_gate` | 公开接口 line/branch 100% | **FAIL（预期 0%）** |
| `test_mutation_smoke.py` | 破坏性验证（模块任务自查/证据收集） | 手工/按需 |
| `tools/conformance_guard.py` | 契约表 A/B 行 ↔ 签名级探针零容忍门禁（v8.3） | 缺口 FAIL（初始 972 行待补） |

CMake 开关：`-DCXX14_ENABLE_COVERAGE=ON`（覆盖率构建+门禁）、
`-DCXX14_REQUIRE_MODULE_TESTS=ON`（严格范围模式）、
`-DCXX14_ENABLE_INFRA_TESTS=ON`（legacy 语料/脚本门禁注册）。

## 9. 模块任务开工清单（18 个，按此顺序做）

1. `git switch` 到模块工作分支（基于最新集成）；**不要改 `include/cxx14/**`**
   （只写测试；发现实现缺陷按流程报缺陷任务）。
2. 建 `tests/unit/<模块>/`；先写 1 个最小 `*_test.cpp`（include 模块聚合头 +
   1 条 `EXPECT_*`，先验证 GLOB 自动注册/构建/ctest 跑通）。
3. 从 `docs/test-contract/_TEMPLATE.md` 复制出 `docs/test-contract/<模块>.md`，
   按公开头逐个接口列契约（A/B/C/D 分类 + 边界 + 异常保证 + 复杂度）。
4. 按契约簇写测试 TU（一 TU 一簇），每个断言都有标准条款依据；
   每模块至少 1 组 `oracle/` 双标准差分（复制 `tests/unit/cxx14/` 示例）。
5. C/D 类接口与被禁止用法补 `tests/negative/<模块>/` 负向用例（措辞无关正则）。
6. 覆盖率：`cmake -DCXX14_ENABLE_COVERAGE=ON` 构建 → 跑本模块测试 →
   `coverage_report.py --module <模块> --gate`，把未覆盖行/分支清单补到 100%
   （确实不可达的分支必须在契约文件写明理由，不允许白名单/跳过）。
7. 每契约簇做一次 `test_mutation_smoke.py` 先红后绿验证，证据记入契约文件。
8. 交付前：`ctest -L cxx14_module_<模块>` 全绿、`test_purity`/`test_scope_matrix`
   全绿、契约文件完成、报告写清「已覆盖/未覆盖/边界/证据」。

## 10. Phase 0 状态与遗留

- **已完成**：旧测试删除（330 文件 / 44547 行）；GLOB 自动注册骨架 + oracle
  双标准机制（可跑示例）；覆盖率基建（`coverage_report.py` + CMake 开关/label）；
  测试规范与契约模板；`test_purity.py`/`test_scope_matrix.py`/负向运行器适配；
  `test_mutation_smoke.py` + 1 个可跑示例；空测试集 configure/build/ctest 行为明确。
- **Phase 1 首个模块任务补齐（非阻塞）**：严格 `--require-tests` 模式在 CI 的
  接线（等 18 模块陆续交付后由 lead 打开）；完整变异测试框架（若需要）；
  `docs/test-contract/` 各模块文件（模块任务自己写）。
