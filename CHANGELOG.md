# Changelog

本文件记录 **cxx14_on_cxx98** 的所有重要变更。

- 格式基于 [Keep a Changelog 1.1.0](https://keepachangelog.com/zh-CN/1.1.0/)。
- 版本号遵循 [Semantic Versioning 2.0.0](https://semver.org/lang/zh-CN/) 的项目定制
  （MAJOR = 既有交付轮次、MINOR = 阶段性任务、PATCH = 阶段内小修），
  规则、tag 纪律与**兼容承诺边界**见 [`docs/VERSIONING.md`](docs/VERSIONING.md)。
- 版本号唯一事实源：`include/cxx14/version.hpp`（`CXX14_VERSION_*`）。
- 条目只写可由 git 历史/验证证据核实的事实；无日期的「待发布」条目统一放在
  `Unreleased` 段。

## [8.1.0] - 2026-12-07

> 基于 `a717231`（标准模块化布局）+ 本轮修复提交；已按 `docs/VERSIONING.md`
> §5 检查清单验证并打 annotated tag `v8.1.0`。验证依据：`ctest` 335/335 PASS、
> `run_all.py` 14/14 门禁 PASS（违规 0）、CMake 2.8.12/3.5.2/3.12.4/3.13.5/4.2
> 五版本 install+find_package 消费者 PASS、安装树 181 头自足矩阵 724 项（16 项
> Windows 平台 C 类预期 FAIL）、g++/clang++ × C++98/11/14/17/20 `-Werror` 消费者
> 全 PASS、example/taskforge 双模式 0 warning。

### Added

- **v8.1 吸收项 API**（2026-12-06，`25cd3f9`）：`CXX14_VERSION_*` 编译期版本宏
  （`MAJOR/MINOR/PATCH/ENCODE/STRING/ATLEAST`，伞头可查，CMake 侧抽取作单一
  事实源）；公开 `cxx14::result_of`（`result_of_t` 为 C++98 alias template 硬限制，
  负向固化，契约 `functional.md` #53 由 C 改 B）；工厂 `ref/cref` 解包
  （`make_shared`/`allocate_shared`/`make_unique` 0~8 元 `ctor(T&)`）；`packaged_task`
  去 `result_type` 依赖；新增测试 version_macros(4)/result_of_public(5)/
  factory_ref_unwrap(8)/no_result_type_dependency(4)。
- **v8.1 吸收项工程化**（2026-12-06，`35de560`）：CMake install/export 包
  （`find_package(cxx14)` → `cxx14::cxx14` + 17 个 `cxx14::<module>` + 兼容
  `cxx14::smart_ptr`）；四道带 `--selftest` 的吸收门禁：`license_guard`、
  `fake_green_guard`、`doc_block_guard`、`install_export_guard`。
- 标准模块化布局（2026-12-07，`a717231`）：`include/ src/ tests/ third_party/
  tools/` 顶层化（原 `src/include` 等迁移），17 个模块目录各自 `CMakeLists.txt`，
  全部测试收敛到唯一 `tests/CMakeLists.txt`（GLOB 自动注册）。
- `docs/VERSIONING.md`（版本策略 + tag 纪律 + 兼容承诺边界 + 发布检查清单，
  取代已删的历史版本策略页）与本 `CHANGELOG.md`。
- `src/libs.cpp` 运行期版本串改为由 `CXX14_VERSION_STRING` 拼接（单一事实源）。

### Added（结构补齐 P1-3/P1-5/P1-6）

- **安装包纯净契约**（P1-3）：`cmake --install` 只装头文件——`include/**` 的
  19 个 `CMakeLists.txt` 与 2 个 `README.md` 显式排除，`install_export_guard`
  逐文件断言（出现非头文件即 FAIL）；新增 `docs/source-distribution.md`
  （源码分发 vs 安装包契约 + vcpkg/Conan/RPM/DEB 打包器指引）。
- **示例接入主构建**（P1-5）：顶层 `-DCXX14_BUILD_EXAMPLES=ON` 时
  `add_subdirectory(example)` 把 taskforge 纳入同一构建/CTest（标签
  `cxx14_examples`），子目录模式链接父工程 `cxx14_smart_ptr`（不重复编译
  `libs.cpp`）；示例内部 `example/` → `demo/` 重命名，删旧布局不可达回退分支。
- **根元数据**（P1-6）：新增 `.gitattributes`（行尾/二进制规则）、
  `.editorconfig`、`.github/workflows/ci.yml`（gcc/clang × 全量 ctest ×
  安装消费者 × 示例双模式）、`CONTRIBUTING.md`、`SECURITY.md`、
  `CODE_OF_CONDUCT.md`。

### Changed

- **版本单一事实源**：运行期 `cxx14::smart_ptr_module_version()` 不再硬编码版本号，
  改为 `"cxx14::smart_ptr " CXX14_VERSION_STRING " (pure C++98, ported from
  GCC 6.4 libstdc++)"`；`umbrella_version_test`/`umbrella_export_test` 断言
  与 `CXX14_VERSION_STRING` 联动，消除「包版本 / 宏 / 运行期串」漂移。
- **CMake 安装归位（P0 修复）**：`install(TARGETS ...)` 移回目标定义目录
  （`src/CMakeLists.txt` 与各模块目录），修复 CMake < 3.13 下跨目录
  `install(TARGETS)` configure 失败；2.8.12 按 `CXX14_OLD_CMAKE` 跳过 install。
- **BUILD_TESTING 惯例**：顶层 `include(CTest)`，测试由 `BUILD_TESTING` 控制；
  保留 `CXX14_BUILD_TESTS` 兼容（显式设置时覆盖并提示）；`add_subdirectory`
  子工程默认不注册测试。
- **C++17/20 消费者兼容**：`std::uncaught_exception` 弃用点按
  `__cplusplus`/`_MSVC_LANG` 守卫改用 `std::uncaught_exceptions()`（C++98 保持旧函数）。
- **MSVC 消费面**：库目标以 INTERFACE 编译选项传播 `/utf-8`（源文件为 UTF-8 注释，
  cl 默认 936 代码页会破坏多字节字符）；`/EHsc`、`/std:c++14` 说明入文档。
- `cmake/cxx14-config.cmake.in` 的兼容承诺注释改指向 `docs/VERSIONING.md`（并明确
  ABI 不承诺），消除对已删历史版本策略页的悬空承诺。

### Fixed

- **include guard 规范化**：137 个 `.hpp` 的 include guard 统一为
  `CXX14_<路径>_HPP` 口径（含清理旧宏），避免同名宏冲突。
- **门禁收口**：`config_check`（26 项数据不一致：181 头/17 模块/旧路径/计数）、
  `workspace_guard` 解析、`api_guard` 平台适用性（非适用平台记 N/A 而非未覆盖）、
  `module_guard`/`module_api_guard` 跨模块 `detail/` 引用迁移、
  `cpd_guard` 结构性重复去重。
- 文档悬空引用清理（`reports/` 引用、`src/` 旧路径、过期计数）、第三方
  vendoring 溯源（`third_party/README.md`、googletest `VENDORING.md`）。

### Verification

- v8.1 吸收项合并时基线：g++15.2 / clang21 0 error 0 warning，**330/330 PASS**
  （2026-12-06，`eba423f`）。
- 本轮结构重构后目标：`ctest -j2` **335/335 PASS**、`run_all` 门禁全 PASS、
  install + `find_package` 消费者 PASS、CMake 2.8.12/3.5/3.12/3.13/4.x 矩阵 PASS。
- 证据落盘：本次重构工作树 `_fix/`（仓库外，不入库）下各修复报告
  （`build-report.md`、`version-report.md`、`docs-report.md`、`gates-report.md`、
  `code-gates-report.md`）。

## [8.0.0] - 2026-12-04

第四轮 Bug 狩猎 **15 条 A 类修复** + 覆盖率 17/17 验证（本地完整验证版；
六机全量验收待安排）。口径来源：历史版本策略页（git 历史提交 `b8273e4`）。

### Fixed

- **容器 allocator 扩展构造 4 条**：2×P0 跨 allocator `deallocate` UB、P1
  `copy + alloc` 忽略 `__a`、P2 `map/multimap` 缺扩展构造。
- **算法 move-only 3 条**：`stable_sort`/`inplace_merge` 数据丢失（P1×2）+
  四算法 move-only 元素搬移。
- **functional 3 条**：`function` 函数左值 decay、volatile PMD INVOKE、
  `bind` 的 `tag<_Func>` 可调用体。
- **concurrency 3 条**：`packaged_task`/`async` tag 调用体、`thread` 丢弃结果路径。
- `memory` [util.dynamic.safety] 6 个名字、`type_traits` `is_convertible`
  访问检查硬错误。
- 契约/文档同步与新增回归测试。

### Verification

- 本地 Release 全量 ctest **308/308 PASS**（public 260 + infra/integration 48）。
- 6 个修复分支红→绿，lead 独立复核 CONFIRMED；门禁全绿
  （platform/layout/contract/purity/scope/workspace）。
- 58 个公开头 × g++15.2 / g++4.4.7 / clang++22 全 PASS。
- 覆盖率权威口径 **17/17 模块 line/branch 100%**（例外 707 条）。

## [7.7.1] - 2026-12-04

六机 B 类测试资产补丁（**不改库代码**）。

### Fixed

- `neg_thread_moveonly` 的 `NEG-ALLOW-LINE` 指向声明处行号。
- `neg_compare_arity_mismatch` 诊断正则补 `"invalid operands"`。
- umbrella oracle hash 数值差分改为跨标准库语义差分。

## [7.7.0] - 2026-12-04

第三轮正式验收版本（六机实测 sha `8eb4b7d`）。

### Verification

- **六机 6/6 PASS**：ubuntu26（g++15.2）/ ubuntu22（g++11.4）/ ubuntu16
  （g++5.4）/ centos6（g++4.4.7，el6_ci 269/269）/ macOS（clang17）/
  win11（MSVC19.51 x64+x86）；A 类探针 12/12（win11 10/10）与 std C++14
  语义一致，无库 A 类失败。
- **覆盖率 17/17**：全库 line 100.00%（12774/12774）/ branch 100.00%
  （4729/4729），例外 16 文件 / 602 行。
- 本地 Release 全量 ctest **299/299 PASS**。
- 验收包 `reports/acceptance-8eb4b7d/`（224 文件）；`FINAL-REPORT-v1.2` 定稿。

## 历史版本（v7 系列，前三轮交付归档）

以下版本号记录于历史版本策略页（已随旧布局删除，可用 git 历史检索）；
tag/合并记录在 honor 仓库。

| 版本 | 提交 | 阶段内容 |
|---|---|---|
| v7.0.0 | `79e493f` | 基线：Round-1/2 全部修复 + 六机验收通过 |
| v7.1.0 | `6182dd5` | 第三轮 Wave-1/2 修复集成（A-001~A-004 主） |
| v7.2.0 | `d93a94a` | 第三轮收口修复（A-004 残/A-005/A-006/A-007）+ atomic CAS 竞争测试 |
| v7.3.0 | `9c9bc65` | 覆盖率与并发覆盖收口（functional 例外重映射、macOS barrier、branch 607/607） |
| v7.4.0 | `c494d48` | 能力缺陷第一批（A-008 thread INVOKE 全形态 + function 编译器门控） |
| v7.4.1 | — | 版本策略文档（不含库/测试语义变更） |
| v7.4.2 | — | 逐版本合并 honor main 收尾（详见 git 历史） |
| v7.5.0 | — | A-011 序列/无序容器 tag 移动 allocator 分派修复（P1） |
| v7.6.0 | — | A-009 packaged_task/async PMD、A-010 `reference_wrapper<PMD>`、A-012 thread move-only |
| v7.6.1 | `bbc0832` | A-010 返工：const 对象 PMD 返回类型 cv 保持；可移植门控 |
| v7.6.2 | `8eb4b7d` | A-012 残缺陷 A-013 补齐 + 覆盖率例外重映射 |

> `r2-final-20261207`（Round-2 收口最终交付）等历史验收 tag 保留不动，
> 作为语义化版本之前的前身证据。
