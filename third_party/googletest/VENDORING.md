# GoogleTest vendoring 记录

本目录是 **GoogleTest release-1.8.1** 的源码快照（vendored snapshot），
供本仓库的 C++98 测试套件使用。本文件记录来源、版本、许可、vendored 方式与
升级步骤；**修改本目录前必须先更新本文件**。

## 1. 版本与来源

| 项 | 值 |
|---|---|
| 项目 | GoogleTest（Google C++ Testing Framework） |
| 版本 | **release-1.8.1**（2017-08 发布；**最后一个支持 C++98 的正式版本**） |
| 上游仓库 | <https://github.com/google/googletest> |
| 上游发布页 | <https://github.com/google/googletest/releases/tag/release-1.8.1> |
| 上游 tag | `release-1.8.1` |
| 许可 | **BSD-3-Clause**，逐字副本见本目录 [`LICENSE`](LICENSE)（MD5 `cbbd27594afd089daa160d3a16dd515a`） |
| 本仓库 vendored 提交 | `af698a8`（`test: 引入 C++98 GoogleTest 测试骨架`，2026-12-02 16:29:05 +0800） |
| 结构迁移提交 | `a717231`（重构前 `src/` 下旧布局 → 顶层 `third_party/googletest`，内容未变） |
| 快照规模 | 204 个文件（约 3.5 MB） |
| 集成点 | `tests/CMakeLists.txt`（编译 `cxx14_gtest` / `cxx14_gtest_main` 静态库） |

## 2. vendored 方式

- **源码快照直接入版控**：不是 git submodule，不在构建期 clone 或下载，
  `cmake` 配置阶段不访问网络（离线可构建）。
- 快照按上游发行包原样保留目录结构（`include/`、`src/`、`cmake/`、
  `CMakeLists.txt`、`configure.ac`、`LICENSE` 等），便于与上游 diff 核对。
- 测试侧只编译 `src/gtest-all.cc` 与 `src/gtest_main.cc` 两个 TU；
  第三方头按 `SYSTEM` include（`-w` 编译），避免污染本库的
  `-Wall -Wextra -pedantic` 告警面。

### 版本标记核对

- 本仓库在 `CMakeLists.txt`、`tests/CMakeLists.txt`、README 与
  `docs/cxx14兼容说明.md` 中统一声明为 **1.8.1**；
- 快照内 `configure.ac` 的 `AC_INIT` 版本串为 `1.8.0`（上游 `release-1.8.1`
  标签沿用了 1.8.0 的 autotools 版本串，属上游标签状态；**使用方以项目声明
  1.8.1 与 `release-1.8.1` 标签为准**）；
- 若后续核对发现快照与 `release-1.8.1` 存在内容差异，必须以「重新整体替换
  快照」修正，而不是改版本声明。

## 3. 本地修改记录

本目录仅包含一项 clang 3.2 语法兼容补丁（上游 release-1.8.1 原文其余不变），
逐行差异见同目录 [`cxx14-local-changes.diff`](cxx14-local-changes.diff)：

- `include/gtest/internal/gtest-internal.h`：两处默认实参
  `GenerateNames<DefaultNameGenerator, Types>()` 外层加括号为
  `(GenerateNames<DefaultNameGenerator, Types>())`。
- 目的与上游行为：绕开 clang 3.2 在依赖模板函数调用默认实参上的解析缺陷
  （`expected '>'` / `expected ')'`）；表达式语义不变，其他编译器行为不变。
- 不能通过升级上游解决：release-1.8.1 是最后支持 C++98 的正式版本，且该
  缺陷属于 clang 3.2 解析器自身问题。

> 任何「本地修改」都必须在提交前登记到本节，写明文件名、目的、对应上游
> 行为，并说明为何不能通过上游版本升级解决。

## 4. 升级步骤

1. **确认兼容性**：新版必须仍支持 C++98（当前仓库 `-std=c++98` 是硬约束，
   C++11 起的新版本**不可升级**）；
2. 从 <https://github.com/google/googletest/releases> 下载目标版本的
   **源码发行包**（`googletest-<ver>.tar.gz` 或 `release-<ver>` 标签归档），
   不要用开发分支快照；
3. 用新快照**整体替换**本目录（`rm -rf` 前先确认路径为
   `third_party/googletest`，再解包；保留 `LICENSE`）；
4. 更新本文档 §1 表格：版本、上游发布页、tag、许可 MD5、vendored 提交/日期；
5. 更新 `third_party/README.md` 资产清单中 googletest 一行；
6. 全量回归（必须全绿，否则回退）：
   ```bash
   cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DCXX14_ENABLE_INFRA_TESTS=ON
   cmake --build build -j
   ctest --test-dir build -j
   ```
   验收口径：**335/335 PASS**、0 warning（gtest 自身 `-w`）；
7. 提交信息注明 `vendor(googletest): bump to <ver>`，并在 PR 描述附上新旧版本
   `CHANGES` 摘要与本文件 §3 的「本地修改记录」复核结论。

## 5. 许可合规

- 本目录 `LICENSE` 为 BSD-3-Clause 逐字副本，**必须保留**；
- 分发本仓库时，`third_party/googletest/LICENSE` 随源码分发即满足版权声明
  与免责声明保留要求；
- 本目录不得加入库的公开 include 路径（`include/cxx14/` 不依赖 gtest）。
