# 测试契约文件（`docs/test-contract/`）

本目录为 **19 份模块契约**（17 个公开模块 + `container` 两半区 + 伞头 `cxx14`）的**契约交付物**：每份一个
`<模块>.md`，从 [`_TEMPLATE.md`](_TEMPLATE.md) 复制填写。

v8.3.1 契约与测试规模（2026-12-09，真实项目移植吸收轮；**历史存档**）
--------------------------------------------------------

本轮 v8.3 接口一致性探针后，各模块契约与测试资产如下（TU/用例/负向按
`tests/unit/<模块>/*.cpp`、`grep -rhE '^[[:space:]]*TEST(_F|_P)?\('`、`tests/negative/<模块>/*.cpp` 实点；
契约文件行数以 `tools/check_contract_refs.py --repo .` 的计数为准）。每个模块新增
`tests/unit/<模块>/api_conformance*_test.cpp`（契约表每个 A/B 行一个
`CONFORMANCE-ROW` 签名级探针；container 按两半区拆 2 个 TU）。

| 模块 | 契约文件 | 单元 TU | gtest 用例 | 负向用例 |
|---|---|---|---|---|
| algorithm | `algorithm.md` | 22 | 263 | 10 |
| atomic | `atomic.md` | 18 | 104 | 14 |
| bitset | `bitset.md` | 9 | 89 | 3 |
| chrono | `chrono.md` | 14 | 103 | 18 |
| concurrency | `concurrency.md` | 29 | 313 | 14 |
| container（两半区） | `container-sequences.md` + `container-associative.md` | 55 | 528 | 18 |
| error | `error.md` | 5 | 70 | 12 |
| functional | `functional.md` | 22 | 184 | 14 |
| iterator | `iterator.md` | 14 | 101 | 6 |
| memory | `memory.md` | 14 | 130 | 13 |
| move | `move.md` | 12 | 115 | 12 |
| smart_ptr | `smart_ptr.md` | 25 | 172 | 20 |
| tuple | `tuple.md` | 14 | 106 | 21 |
| type_traits | `type_traits.md` | 12 | 167 | 44 |
| typeindex | `typeindex.md` | 6 | 47 | 4 |
| utility | `utility.md` | 9 | 85 | 11 |
| variadic | `variadic.md` | 7 | 64 | 7 |
| **17 模块合计** | 18 份（container 两半区） | **287** | **2,641** | **241** |
| 伞头 `cxx14` | `cxx14.md` | 32 | 104 | 6 |
| **全仓合计** | **19 份契约** | **319** | **2,745** | **247** |

> 验收口径（v8.3.1 起）：`ctest` 全量 **375/375**（319 单元 TU + 11 集成 + 45
> infra，`CXX14_ENABLE_INFRA_TESTS=ON`；`-DCXX14_ENABLE_COVERAGE=ON` 为 **376**
> = 375 + 1 覆盖率门禁；默认 330；`-DCXX14_BUILD_EXAMPLES=ON` 为 380）；
> 各门禁脚本独立运行（`conformance_guard.py` 等）；库头零语言分支由静态检查保证；
> **每个 A/B 契约行都有 `CONFORMANCE-ROW` 签名级探针**
> （973 条契约行、`tools/conformance_guard.py --gate` PASS，规范见
> `../test-spec.md` §5.6）；覆盖率例外登记使用源码行锚点（§5.1 v8.3 格式，
> 12 份非空例外文件共 **376 条**（`docs/test-contract/` 下 17 份例外文件，5 份为空），
> 锚点失效门禁 FAIL）；分支分母 = 控制流决策点（§5.1.2）。探针使 v8.2.0 的接口级逃逸缺陷（返回类型/模板未实例化/
> 隐式转换）成为编译期可捕获错误。
> 各模块狩猎/修复的缺陷与边界证据见 `（已归档，不入库）`。
>
> **历史存档说明**：以上「319 单元 TU / 2745 用例 / 375 全量」等为 v8.3.1 **旧测试体系**的数字
> （`api_conformance` 探针 / `oracle/` 资产 / `conformance_guard` 随后续测试重写整体移除）。
> **当前测试体系**为 `tests/unit + tests/integration + tests/regression + tests/cxx14 + tests/negative`，
> 规模以 `tests/README.md` 与各模块契约 §0 为准（2026-12-11 于 main `519a21bf` 实测：默认 ctest **226**、
> infra ctest **237**，其中单元 161 + 集成 17 + 回归 40 + C++14 标准模式 8 个 TU）。

真实项目验证（v8.3.1 历史证据；最新复验见 `example/reports/*/PORTING.md` 与 `example/移植报告.md`）
------------------------

两项真实项目移植作为**C++98 口径 canary**（消费者以 C++11/14 编译器编译本库头，库语义仍为 C++98；不改变本文件 §1 的 A/B 契约行统计口径，
新增测试只作证据补强、不新增契约行）：

- **cpp-sort 1.17.3**（C++14）：1356/1356 PASS、0 warning；**ConcurrentQueue v1.0.5**
  （C++11 单头）：g++15/g++-11/clang++-22 × c++11/c++14 六组合 45/45 PASS。
  证据：真实项目移植验证材料（已归档到工作区外，不入库；最小复现随归档材料保存）。
- 移植暴露的**真实项目验证边界**（B1–B9 + 明确不吸收的 C4/C6/C7）登记在
  [`../cxx14兼容说明.md`](../cxx14兼容说明.md) §12.1 与
  [`../cxx14与std的能力对照表.md`](../cxx14与std的能力对照表.md) §7.1
  （含最小复现要点与消费方适配建议）；A1/A2 属 C++98 语言边界（C++11 类型/`decltype` 形态，本库不提供，见 §12.1）。
- 测试侧新增证据 TU（GLOB 自动注册，`ctest -L cxx14_public`）：
  - 实例化矩阵 5 个：`iterator/container/algorithm/memory/tuple` 的
    `tests/unit/<模块>/instantiation_matrix_test.cpp`——类型类别 × 迭代器类别
    （输入/前向/双向/随机访问 + 代理迭代器与 `vector<bool>` 代理）× 分配器
    （最小/有状态）× 异常路径（可抛拷贝/比较器/谓词）；编译期断言 + 每实例化
    真实调用一次；
  - 行为契约 3 个：`container/algorithm/iterator` 的
    `tests/unit/<模块>/behavior_contract_test.cpp`——insert/erase 返回值语义、
    稳定性/顺序、`equal_range` 精确边界、异常安全/无泄漏、代理/移动边界。
  - 运行：`ctest --test-dir <build> -R 'instantiation_matrix|behavior_contract'`。
- **单一口径**：新增证据 TU 全部 `-std=c++98` 可编译；成员-only range 等内容属 C++98 边界（B 类），测试内以注释标注，不做运行时跳过。

为什么需要契约文件
------------------

测试重写的验收标准是「公开接口黑盒等价 + line/branch 100%」，而不是「测试行数
多」。契约文件把**承诺的公开接口面**先固定下来（A/B/C/D 分类、标准条款、
边界、异常保证、复杂度），再让测试逐条对账——这样能避免历史问题重演：
只测了容易测的接口、恒真断言假绿、差分测试把被测实现用 C++14 编译掩盖
C++98 口径缺陷、负向测试绑定编译器文案。

字段与填写要求
--------------

1. **接口契约表**：一行一个公开接口；必须写 `A/B/C/D` 分类与标准条款；
   B 类写清近似边界与已知差异；C/D 类也必须出现（用负向测试证明不提供）。
2. **oracle 差分清单**：每模块至少 1 组双标准差分；已知差异必须双向核对，
   禁止静默白名单（机制见 [`../test-spec.md`](../test-spec.md) §3）。
3. **负向测试清单**：C/D 类与禁止用法；NEG-EXPECT 必须措辞无关
   （禁止 gcc/clang/msvc/note: 等 token）。
4. **覆盖率记录**：贴 `coverage_report.py --module <模块> --gate` 的实际结果；
   line/branch 必须 100%（公开接口口径，排除 detail/ 与伞头）；例外登记必须是
   v8.3 锚点格式（`sha=`），锚点失效即 FAIL。branch 口径 = **控制流决策点**
   （v1.5，`../test-spec.md` §5.1.2）：普通语句上的调用点 EH 落板臂是编译器
   记账边、不计入分母（JSON 的 `eh_bookkeeping_branches` 单列），**不得**
   把它当测试缺口补测试，也不得为它登记例外锚点。
4.1 **签名级探针记录**：§1 每个 A/B 行都在
   `tests/unit/<模块>/api_conformance_test.cpp` 有 `CONFORMANCE-ROW` 标记 +
   `CXX14_CONFORMANCE_*` 宏；`tools/conformance_guard.py --module <模块> --gate`
   PASS；并记录一条先红后绿证据（改坏签名→探针编译失败→还原）。
5. **先红后绿证据**：至少 1 条 mutation KILLED 记录。
6. **完成核对清单**：全部勾选才算模块任务完成。

文件命名与归属
--------------

- 文件名 = 18 个公开模块目录名之一（`algorithm` / `atomic` / `bitset` /
  `chrono` / `concurrency` / `container` / `error` / `functional` /
  `iterator` / `memory` / `move` / `smart_ptr` / `tuple` / `typeindex` /
  `type_traits` / `utility` / `variadic`）；伞头契约放 `cxx14.md`。
- 模块任务独占自己的契约文件，禁止跨任务改别人的契约文件。
- 契约文件与测试代码同 PR 提交；评审以契约文件为准逐行对测试。

评审清单（lead/评审者）
-----------------------

- [ ] 公开头里的每个公开名字在契约表里都有且仅有一行（无遗漏、无凑数）
- [ ] A 类无「近似」措辞；B 类边界可复现；C/D 类负向用例真的编译失败且原因正确
- [ ] 所有 `EXPECT_*` 能被 mutation 证明有效（抽检 + 契约证据）
- [ ] 无 detail include / 恒真断言 / 自带 main / 运行时跳过 / 相对 include
- [ ] `coverage_report.py --module <模块> --gate` PASS
- [ ] `ctest -L cxx14_module_<模块>` 全绿且无 SKIP/DISABLED

相关文档
--------

- 测试规范（黑盒铁律/oracle/覆盖率/先红后绿/门禁）：[`../test-spec.md`](../test-spec.md)
- C++14 兼容性分类与边界来源：[`../cxx14兼容说明.md`](../cxx14兼容说明.md)
- 模块差分文档：`../cxx14差分-*.md`、`../cxx14模拟-*.md`
