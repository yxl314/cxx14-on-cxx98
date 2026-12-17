# example/ —— 移植验证基线（1.1.0 预发布快照，2026-12-17）

> 适用版本：**1.1.0 预发布快照**
> 库代码基线：**`5c2cfafe`**（当前 HEAD `2430298d`，2026-12-17；HEAD 相对该基线仅删除旧文档/配置，库代码树未变）
> 快照日期：**2026-12-17**
> 复验证据基线：**`9b062289`**（port-v5，2026-12-11，历史对照）
> 本快照重跑：**2026-12-17 在本机干净构建目录、当前库 `5c2cfafe` 上重跑三项目测试，全部 PASS**（见下「1.1.0 快照重跑」节）

本目录内嵌三个开源项目的**上游源码快照**，用于「消费方保持其原有语言标准（C++11/14，以
**C++14 标准模式**为主）、只把功能模块的 std 设施替换为 `cxx14::`」的移植验证。三个快照均已删除 `.git`，
作为本仓普通源码内嵌，不参与本仓构建（未加入 CMake），也不进入 `tests/` 门禁与覆盖率统计。

> 版本口径：`include/cxx14/version.hpp` 的版本常量仍为 **`1.0.8`**（正式发布时统一 bump）；
> 本文的 **1.1.0** 是预发布快照口径，与代码内版本宏的差异为已知状态。

## 项目与 pin

| 目录 | 项目 | 版本 | 上游 | pin commit | 消费方语言标准 | 复验结果（1.1.0 快照重跑） | 详细报告 |
|---|---|---|---|---|---|---|---|
| `cpp-sort/` | cpp-sort（C++14 排序库） | 1.17.3 | https://github.com/Morwenn/cpp-sort | `54a0587bb87d5345a94b207479ee8e5e026d9966` | `-std=gnu++14` | **ctest 1356/1356 PASS**（g++ 15.2；0 error / 21 warning 全在系统注入头） | [`reports/cpp-sort/PORTING.md`](reports/cpp-sort/PORTING.md) |
| `concurrentqueue/` | moodycamel::ConcurrentQueue | v1.0.5 | https://github.com/cameron314/concurrentqueue | `9afb99746f0f5fc94ac8aef737053ae0481ba8d1` | C++11 / C++14 | **unittests 45/45 × 4 组合**（g++/clang++ × C++11/14）；`-m32` 45/45；TSan 45/45（3 条测试脚手架报告） | [`reports/concurrentqueue/PORTING.md`](reports/concurrentqueue/PORTING.md) |
| `range-v3/` | range-v3（header-only） | 0.12.0 | https://github.com/ericniebler/range-v3 | `a81477931a8aa2ad025c6bda0609f38e09e4d7ec` | `-std=c++14` | **ctest 255/255 PASS ×2**（g++ 15.2 / clang++ 22.1；0 error） | [`reports/range-v3/PORTING.md`](reports/range-v3/PORTING.md) |

说明：

- **表中测试数字来自 2026-12-17 本机干净构建目录重跑**（当前库代码树 `5c2cfafe`、HEAD `2430298d`；
  库头用当前 `include/`，`example/` 项目源码与测试未改），三项目结果与 port-v5 对照一致。
  逐项目命令、日志与证据见下节、[`移植报告.md`](移植报告.md) §3.1 与各 `PORTING.md`。
- **未在本轮重跑、仍按 port-v5（`9b062289`，2026-12-11）证据标注的项**：cpp-sort clang++
  全量矩阵与映射重放、range-v3 宿主 std 基线树与 trait 矩阵、CQ 性能配对（`+9.6%`）与宿主
  std 基线、三项目宿主机基线对照；这些项不属于本轮主矩阵实测，不得当作本快照重跑结果。
- 三项目源码快照自 port-v5 复验后未再改动（各目录最后一次提交均为 `cbcbe81c`）。
- 版本与 pin 与历史移植轮一致，便于对照当年报告与最小复现。
- `range-v3/doc/gh-pages` 是文档子模块（非库本体），未内嵌；其 `.gitmodules` 一并移除。
  库本体与 `test/` 测试完整。
- 本目录只承载三项目移植验证，不参与本仓构建（未加入 CMake），也不进入 `tests/` 门禁与覆盖率统计。

## 1.1.0 快照重跑（2026-12-17，本机干净构建目录）

工具链：`g++ (Ubuntu 15.2.0-16ubuntu1) 15.2.0`、`Ubuntu clang 22.1.2`、CMake 4.2.3；Linux x86-64。
三项目均从**干净构建目录**全量重建：库头以 `-isystem <repo>/include` 使用当前 `include/`，
`-std=gnu++14`/`-std=c++14`、Release，构建目录在桌面 tmp（仓库外、非系统 `/tmp`），
`example/` 项目源码与测试未改。

| 项目 | 本轮重跑配置 | 实测结果 | 警告/错误 |
|---|---|---|---|
| cpp-sort | g++ 15.2，ctest | **1356/1356 PASS**，0 failed | 0 error / 21 warning（全在系统注入头，cpp-sort 源码 0） |
| ConcurrentQueue | g++/clang++ × C++11/14 | **45/45 × 4 PASS**；`-m32` 45/45；TSan 45/45（3 条测试脚手架报告） | 0 error；严格档公开头 0 warning |
| range-v3 | g++ 15.2 + clang++ 22.1，`-std=c++14` | **ctest 255/255 PASS ×2**，0 failed | g++ 0 error / 5 warning；clang++ 0 error / 52,063 warning（全部上游旧代码，`include/cxx14` 0 告警） |

- **range-v3（本任务实测）**：g++ 15.2 构建 221.32 s、`ctest -j1` 1.83 s；clang++ 22.1 构建
  260.77 s、`ctest -j1` 1.83 s（均 `-j2` 构建；机器有其它任务负载，墙钟不作性能结论）。
  configure/build/ctest 均 rc=0，255 个测试目标全建、0 failed；g++ 5 条 warning 全部为
  `range/v3/detail/variant.hpp:327 -Wmaybe-uninitialized`（与 port-v5 同源同文），clang++ 告警
  全部来自上游旧代码（`-Wunsafe-buffer-usage` 50,323、`-Wdeprecated-declarations` 852 等）。
  证据日志：`/home/wpx/桌面/tmp/rerun-1.1.0-readme/`（`environment.txt`、`gcc.*`、`clang.*`、
  `EVIDENCE.md`）。
- cpp-sort / ConcurrentQueue 的逐项命令、日志与证据见 [`移植报告.md`](移植报告.md) §3.1 与各
  `PORTING.md`。

## 移植后状态（1.1.0 快照重跑）

- 三个项目全部移植成功、测试全绿（本轮重跑：cpp-sort 1356/1356、CQ 45/45×4、range-v3
  255/255×2；与 port-v5 同值）。
- A 类缺陷 A1–A5 已随库修复全部闭环；N1（pair/tuple 元素 swap 二义）已修复。
- B 类：B5/B8/B9/B13 已修复（B8 残余 0~8 元定长上限、实参含临时量时退回 `const&` 档）；
  B6/B10 部分修复，B7 基本缓解；其余 B 类边界见下节。
- 残余 B/C 边界见下节；逐条证据见各项目 `PORTING.md` 与 [`移植报告.md`](移植报告.md)。

## B/C 边界摘要

> 原 `example/移植问题发现.md`（共享 A/B/C 汇总）已随 HEAD `2430298d` 的文档清理移除；
> 以下为其最终口径摘要（编号沿用共享 A/B/C 分类，逐条证据见各 `PORTING.md`）。

**A 类（真实缺陷；port-v5 已全部修复闭环）**：A1 `T&&` 形态 trait、A2 `char16_t/char32_t` 的
`is_integral`、A3 noexcept 析构判定、A4 move 构造/析构 trait——由 type_traits 内建化/标准版本分支
（`e8f13a01`，merge `9b062289`）修复；A5 `mem_fn` SFINAE 友好性由 `8b444ebc` 修复。C++14 标准模式下
与 std 精确一致，C++98 档保留原近似（零回归，回归用例锁定）。

**B 类（C++14 标准模式语言模型 / API 形态边界）**：

- 已修复：B5 `integral_constant` 的 `constexpr`；B9 range access 成员兜底；B13 公开
  `<cxx14/cstdint.hpp>`/`<cxx14/cstddef.hpp>`（CQ 侧 `max_align_t` 2 处保留宿主，B 类例外）。
- 部分修复/缓解：B6 迭代器 tag 双体系（正向归一入口 `normalize_iterator_tag` 已公开，反向互操作
  仍为边界）；B7 ADL 双名字空间二义（pair/tuple 元素 swap 已修，残余按定制点处理）；B8 容器
  `emplace`（核心已修，残余见上节）；B10 `iter_swap` 语义差异（代理/句柄专用路径已文档化，
  通用语义仍为边界）。
- 仍存在：B1 移动语义 tag 模型（不能绑定 `T&&`/穿完美转发）；B2 tag 移动要求元素 opt-in；
  B3 `tuple` 非变参（定长 8 元 + `null_type` 填充）；B4 `integer_sequence` 惰性编码；
  B11 `chrono` 非字面类型且不与 `std::chrono` 互通；B12 原子单一 `seq_cst`；B14 `move`
  不接受临时量。

**C 类（本库不提供的设施；消费方整组保留宿主 std）**：

- `initializer_list` 构造（C++11 语言类型，C++98 无法模拟）；
- `std::string`/`basic_string`/`string_view`/locale/iostream（本库不提供字符串/流）；
- `numeric_limits`、`<cmath>`、`malloc/free/memcpy`、`bad_alloc`（`constexpr` 求值场景已随 B5
  在 C++14 标准模式闭环，其余仍为缺口）；
- `is_invocable*`/`invoke_result*`/`remove_cvref`/`void_t`/`conjunction/disjunction/negation`
  等公开面不提供；
- `make_unique` 返回 `rvalue<unique_ptr<T>>` 载体；泛型 `swap` 仅对类类型启用；
  `random`（仅测试侧保留宿主）、`type_index` 未使用。

## 移植口径与工作建议

- 以本目录为基线**就地修改并提交**（`git diff` 即补丁）；若需可重放补丁，可先用 `git diff`
  生成 patch 再应用。移植口径见各项目 `PORTING.md`；核心约束是「消费方保持 **C++14 标准模式**
  （`-std=c++14`/`-std=gnu++14`；MSVC `/std:c++14` 或默认 C++14 模式编译），只替换本库覆盖的功能
  模块」，`std::move/std::forward` 与可变参数模板保持宿主。
- 移植本身不修改本库 `include/`、`tests/`、`tools/`（严格纯 C++98）；移植遇到的阻塞/库 bug 只报告
  不修复，库侧修复由库分支独立交付（port-v5 已含 A1–A5/B5/B8/B9/B13/N1 等修复）。
- 许可证：各目录自带上游 LICENSE（`cpp-sort/LICENSE.txt`、`concurrentqueue/LICENSE.md`、
  `range-v3/LICENSE.txt`），以各自条款为准。

## 原版基线

三个项目的**未移植原版**（同一 pin）另存于 [`third_party/example/`](../third_party/example)，用于对照与
移植脚本重放：`diff -rq third_party/example/<project> example/<project>` 可查看全部移植改动。
