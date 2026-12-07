# third_party/ —— vendored 第三方资产总索引

本目录只存放**第三方原始源码快照（vendored snapshot）**，不存放本项目代码。
库本体（`include/cxx14/`）不包含、不依赖本目录；本目录只被「移植对照」与
「测试/门禁」使用。

## 1. 资产清单

| 资产 | 版本 | 上游 | 许可 | vendored 提交 / 日期 | 用途 | 入口文档 |
|---|---|---|---|---|---|---|
| `gcc-6.4/` | GCC **6.4.0**（libstdc++，release 2017-07-04） | <https://gcc.gnu.org/>（`aarch64-linux-gnu` 交叉工具链安装树 + libstdc++-v3 源码/测试集） | **GPLv3 + GCC Runtime Library Exception v3.1**（仓库根 `COPYING3` / `COPYING.RUNTIME`） | `66e64a9` / 2026-11-26 | 改造基底与逐行对照原文；GCC 原生测试套件由 `tools/run_gcc_tests.py` 驱动 | [`gcc-6.4/README.md`](gcc-6.4/README.md) |
| `googletest/` | GoogleTest **release-1.8.1**（最后支持 C++98 的版本） | <https://github.com/google/googletest/releases/tag/release-1.8.1> | **BSD-3-Clause**（`googletest/LICENSE`） | `af698a8` / 2026-12-02 | 测试框架：源码编译为 `cxx14_gtest` / `cxx14_gtest_main` 两个静态库 | [`googletest/VENDORING.md`](googletest/VENDORING.md) |

`third_party/` 在最近一次结构重构（`a717231`，标准模块化布局）中由
重构前的 `src/` 下旧布局整体迁移到仓库顶层，内容未变。

## 2. vendored 方式

- **源码快照直接入版控**（与主仓库同一次提交），不是 git submodule、不是
  `FetchContent`/`ExternalProject` 下载、也不在构建期 clone 外部仓库。
- 构建只使用快照内的源码（`add_subdirectory`/`add_library` 直接编译），
  因此**离线可构建**、**构建可复现**、第三方代码变更可与主仓库同 PR 审查。
- 目录内文件按上游原样保留（含 `LICENSE`/`README.md`/`CMakeLists.txt` 等），
  便于版本核对；项目侧的集成方式写在根 `CMakeLists.txt` 与 `tests/CMakeLists.txt`。

### 为什么不用 submodule / 构建期外部 clone

1. **可复现性**：submodule 指向的 commit 可能被上游 force-push 或删除，
   而快照随仓库分发，任何历史提交都能独立构建；
2. **离线/内网构建**：CI 与 el6 验收机常常无外网；
3. **审计与许可**：第三方许可全文、版本、来源与本地修改记录在同一仓库内可审计；
4. **C++98 约束**：googletest 1.8.1 是最后一个支持 C++98 的版本，必须钉死。

## 3. 升级流程（两者通用）

1. 新建任务/分支，从上游下载目标版本的**源码发行包**（不要用开发分支快照）；
2. 用新快照**整体替换**对应子目录（保留目录结构；不要手工挑文件）；
3. 更新本 README 的「资产清单」行：版本、日期、vendored 提交；
4. 更新对应入口文档：
   - `gcc-6.4/README.md`（来源/许可/维护约定）；
   - `googletest/VENDORING.md`（版本、上游 URL、本地修改记录、升级步骤）；
5. 运行全量回归：`cmake -S . -B build -DCXX14_ENABLE_INFRA_TESTS=ON` +
   `cmake --build build -j` + `ctest --test-dir build -j`（必须 335/335 PASS）；
6. 若新版 googletest 不再支持 C++98，**不得升级**（保持 1.8.1），
   或另立任务先解除 C++98 上限。

## 4. 许可与合规

- 仓库根 `LICENSE`（GPLv3 + RLE 适用说明）、`COPYING3`、`COPYING.RUNTIME`
  覆盖 `gcc-6.4/` 中的 GCC 原始文件；
- `googletest/LICENSE` 为 BSD-3-Clause 逐字副本，**必须随快照保留**；
- 本目录第三方文件**只读**：除本项目自研的垫片/参考实现（见各子目录
  README）外不得修改；不得把本目录加入库的公开 include 路径。

## 5. 不要做

- 不要在本目录 `git add -f` 构建产物（`build/`、`*.o`、`*.a`）；
- 不要把 `third_party/` 加入 `include/cxx14/` 的聚合头依赖；
- 不要为「让门禁变绿」而修改第三方文件——门禁对第三方目录的处置口径见
  `config/README.md` 与 `tools/guards/run_all.py`。
