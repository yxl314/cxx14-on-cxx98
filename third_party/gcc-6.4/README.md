# GCC 6.4 libstdc++ 参考源码树（vendor 快照，只读）

本目录是 **GCC 6.4.0** 的 libstdc++ 头文件与测试集快照，作为本仓库
（GCC 6.4 libstdc++ → 纯 C++98 移植）的**改造基底与逐行对照原文**。

- 来源：GCC 6.4.0 发行版（release 6.4.0，2017-07-04），取自
  `aarch64-linux-gnu` 交叉工具链的 libstdc++ 安装树（`include/c++/6.4.0`）
  及 libstdc++-v3 的源码与测试集。
- 状态：**只读 vendor 快照**。除 `testsuite/compat/`（本项目的测试设施垫片：
  `bits/functexcept.h`、`ext/alloc_traits.h`，仅在 `tools/run_gcc_tests.py` 的
  `-I` 路径注入）外不得修改；历史说明（移植说明/兼容垫片登记）已随文档精简
  归档删除，可用 `git log -- docs/移植说明.md` 追溯。库的编译与
  公开 include 路径（`include/cxx14/`）不包含、不依赖本目录，本目录只被
  移植对照与测试工具读取。

## 目录

| 路径 | 内容 |
|---|---|
| `include/c++/6/` | 目标无关的 libstdc++ 头文件树（`bits/`、`ext/`、`debug/`、`tr1/`、`type_traits`、`array` 等），容器与基础模块的改造原文 |
| `include/c++/6.4.0`、`include/aarch64-linux-gnu/c++/6.4.0` | 指向同目录 `6/` 的兼容符号链接（工具链安装树原样保留） |
| `include/aarch64-linux-gnu/c++/6/` | 目标相关配置头（`bits/c++config.h`、`bits/c++allocator.h` 等） |
| `src/shared_ptr.cc` | GCC 6.4 libstdc++-v3 的 `shared_ptr` 实现原文（用于核对共享所有权实现） |
| `reference/` | **本项目自研**：`vendor.py`（智能指针生成器）、`compat.h`、`bits/*.h`（生成式 `cxx14` 参考输出，供 `tools/port_audit.py` 逐行对照），非 GCC 原始文件 |
| `testsuite/` | GCC 6.4 libstdc++ 官方测试集原样快照（`20_util/`、`util/`），由 `tools/run_gcc_tests.py` 驱动 |
| `testsuite/compat/` | **本项目**测试设施垫片（`bits/functexcept.h`、`ext/alloc_traits.h`），仅在 `run_gcc_tests.py` 的 `-I` 路径注入，不进入库的公开 include 路径 |

## 许可

本目录中 GCC 原始文件（`include/`、`src/`、`testsuite/20_util/`、`testsuite/util/`）
的版权归 **Free Software Foundation, Inc.** 所有，按 **GNU GPL v3（或更新版本）
+ GCC Runtime Library Exception v3.1** 授权。许可全文见仓库根目录：

- `COPYING3` —— GNU General Public License, Version 3（逐字副本，MD5
  `d32239bcb673463ab874e80d47fae504`）；
- `COPYING.RUNTIME` —— GCC Runtime Library Exception, Version 3.1（逐字副本）。

本项目自研部分（`reference/vendor.py`、`reference/bits/*.h`、`reference/compat.h`、
`testsuite/compat/`）按与派生头文件相同的 GPLv3 条款发布。派生头文件与本树的
对应关系见仓库根 `LICENSE`。

## 维护约定

- 本树只读；升级 vendored 版本需另开任务，并同步更新本 README、`LICENSE`
  与 `third_party/README.md` 资产清单中的版本引用（历史移植说明已归档删除，
  `git log -- docs/移植说明.md` 可追溯）。
- 不要在本目录下新增构建脚本，也不要把 `include/` 加入编译 include 路径。
