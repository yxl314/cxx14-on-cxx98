# MSVC 分配器构造/析构修复验证报告

> **历史局部结果，非全量通过**：本文是 P41 后（`main 46657a5`、工作树 p50）的 **27 用例过滤矩阵**；
> x64/x86 各 `tests=27`、`compile_pass=26 / compile_fail=1`（合计 54 实例：52 通过、2 编译失败）。
> **不是全量 MSVC 矩阵，也不是最终 MSVC 结果**；引用时不得写成全量通过，当前 84 公开测试矩阵以新跑为准。

- 日期：2026-12-03
- 环境：Windows 11 + MSVC 19.51.36260（x64 / x86），经 `ssh win11` 远程执行
- 工作树：`/tmp/platform-team/p50`，分支 `platform/p50`，基线 `main 46657a5`
- 范围：只做分配器/内存/智能指针/容器相关过滤矩阵；不跑全 MSVC 矩阵、不跑 Linux 全量、未改源码
- harness：`tools/msvc/run_matrix.sh`（未改动）

## 1. 结论摘要

| 项目 | 结果 |
| --- | --- |
| 新增分配器回归用例 `container_allocator_construct_destroy_test` | x64/x86 **BUILD_OK + 运行 PASS**（各 2 个 gtest 用例） |
| 新增分配器回归用例 `shared_ptr_allocator_construct_destroy_test` | x64/x86 **BUILD_OK + 运行 PASS**（各 3 个 gtest 用例） |
| 过滤矩阵总体（27 用例/架构，非全量） | x64/x86 各 `tests=27`：`compile_pass=26 / compile_fail=1`、`link_ok=26`、`run_pass=26`；合计 54 个测试实例：52 通过、2 编译失败 |
| strict 门禁 | 退出码 2（唯一失败为下述与本修复无关的用例，见 §4） |
| 失败分类 | 1 个测试用例 × 2 架构：**测试/工具链限制**（MSVC 不允许 256 对齐类型按值传参），与 P41 无关、非库缺陷、非环境问题 |
| P41 分配器修复结论 | **局部过滤矩阵内的真实 MSVC x64/x86 验证通过**（非全量，2 个 compile_fail 见 §4），未发现 P41 相关失败 |

## 2. 验证命令

```bash
tools/msvc/run_matrix.sh --arch "x64 x86" \
  --filter 'allocator_construct_destroy|memory|smart_ptr|container' --strict \
  --out /tmp/p50-msvc-out \
  --remote-root 'D:\Program Files\msys2\tmp\cxx14-msvc-p50'
```

过滤按用例文件基名匹配，实际命中 27 个用例/架构；`libs.cpp` 与 gtest 在两架构编译 `rc=0`
（`LIBS_OK` / `GTEST_OK`）。全部原始结果与日志在 `/tmp/p50-msvc-out/`
（`summary`、`build_results.txt`、`run_results.txt`、`top_errors.txt`、
`failed_logs/{x64,x86}/`、`x64/logs/`、`x86/logs/`）。

## 3. 分配器回归用例（重点）

| 用例 | x64 | x86 |
| --- | --- | --- |
| `unit/container/container_allocator_construct_destroy_test` | BUILD_OK；运行 2/2 PASS | BUILD_OK；运行 2/2 PASS |
| `unit/smart_ptr/shared_ptr_allocator_construct_destroy_test` | BUILD_OK；运行 3/3 PASS | BUILD_OK；运行 3/3 PASS |

- 用例覆盖 LWG2070 的分配器成员 `construct/destroy` 优先分派（含私有构造/析构 + friend 分配器的
  编译期形态）、无成员钩子时回退 placement new/直接析构；`allocate_shared` 路径同样验证成员钩子。
- P41 修改仅涉及 `detail/container/allocator.hpp`、`detail/memory/allocator_traits.hpp` 与两个新增
  测试文件；MSVC 专属的 `decltype` 尾置返回探测在真实 `cl /std:c++14` 下编译、链接、运行全部通过。

## 4. 唯一失败：`container_hashtable_overaligned_test`（两架构）

- 现象：x64/x86 均 `COMPILE_FAIL`（`compile_rc=2`）；`top_errors`：`C2719 ×2`，
  首次阻塞位置 `src/include/cxx14/detail/container/pair.hpp(90)`：
  `C2719: "__y": 要求 256 对齐的形参将不被对齐`。
- 实例化链：测试 `container_hashtable_overaligned_test.cpp:71` →
  `check_map_value_alignment<Aligned256>` → `cxx14::make_pair<int, Aligned256>`
  → `make_pair(_T1 __x, _T2 __y)` 按值传递 256 对齐类型。
- 分类：**测试/工具链限制，与 P41 无关**：
  1. P41 提交只改 `allocator.hpp`、`allocator_traits.hpp` 与两个新测试；`pair.hpp` 与
     `container_hashtable_overaligned_test.cpp` 均未被 P41 修改；
  2. 同一用例在 Linux/GCC 下定向运行 **1/1 Passed**（本任务仅为分类跑此单用例），说明是
     MSVC 对 over-aligned 按值形参的限制（C2719），不是库实现或测试逻辑缺陷；
  3. 该用例是 P21 新增的哈希节点对齐回归，此前未进入 MSVC 过滤矩阵，故本次首次暴露；
     两架构结果一致，非传输/工具链环境问题。
- 建议（后续矩阵前，由测试/矩阵负责人处理，本次未改源码）：该用例避免把 256 对齐类型按值传给
  `make_pair`（如直接构造 `pair<int, Aligned256>` / 用 `insert(value_type)` 等以引用传递的路径），
  在保持“哈希节点值地址满足对齐”验证目标不变的前提下做 MSVC 兼容写法；不建议为此改
  `make_pair`/`pair` 的公开语义。
- **分类不等于豁免**：该 2 个 `compile_fail` 必须在最终验收前修复（或形成正式规则并登记为 must_fix 缺陷），
  过滤矩阵 52/54 不得当全量通过；本文不能作为最终 MSVC 结果引用。

## 5. 其它说明

- `CANONICAL_TESTS=82` 仍为旧值；当前树实际用例数 93（P41 新增 2 个）。按任务要求，过滤运行使用
  当前实际命中数（27/架构），未把旧常量计为失败；最终全量矩阵前建议更新该常量与相关文档计数。
- 未跑全 MSVC 矩阵、未跑 Linux 全量；唯一 Linux 定向运行为上述分类所需的单用例。
- 本轮过滤范围内除 `container_hashtable_overaligned_test` 外全部编译+链接+运行通过；
  P41 分配器修复在真实 MSVC 双架构上确认可用。
