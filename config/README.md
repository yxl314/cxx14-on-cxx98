# config/ —— cxx_tools 配置目录

本目录存放 **cxx_tools**（<https://pad:/home/honor/桌面/code/cxx_tools>，本机 clone 位于
`/home/yxl/桌面/cxx14-work/tools/cxx_tools`）在 **cxx14_on_cxx98** 项目上的全部配置。
cxx_tools 由四个工具组成：`cxx-ci`（构建测试流水线）、`cxx-audit`（全量审计：
compat / tidy / cpd / ASan / UBSan / Debug / sanitizer 测试）、`cxx-standardize`
（clang-format / clang-tidy 排版与命名风格）、`cxx-pkg`（打包，本项目暂不使用）。

## 文件

| 文件 | 作用 |
|---|---|
| `ci.toml` | cxx-ci 流水线：CMake（`src/CMakeLists.txt`）+ CTest，`clean → configure → build → test` |
| `audit.toml` | cxx-audit 全量检查：compat 全规则、tidy 全 11 组、pmd CPD、ASan/UBSan/Debug 构建 + sanitizer 测试（CTest） |
| `standardize.toml` | cxx-standardize：排版（clang-format）+ 命名/静态检查（clang-tidy），`tidy_apply = false`（只报告不自动改名） |
| `clang-format` | 排版规范：C++ 标准库（GCC / libstdc++）风格，2 空格、大括号起新行、80 列、include 不排序 |
| `clang-tidy` | 命名规范：libstdc++ 命名约定（lower_case 公开名、`_M_` 成员、`_Tp` 模板参数等）+ bugprone/performance 检查 |

## 用法（在仓库根执行）

```bash
# 0) 可执行入口（二选一）：安装到 PATH，或用 PYTHONPATH 从源码运行
#    pip install /home/yxl/桌面/cxx14-work/tools/cxx_tools
#    或：
CXXTOOLS=/home/yxl/桌面/cxx14-work/tools/cxx_tools
cxx_ci()        { PYTHONPATH=$CXXTOOLS/src python3.11 -m cxx_tools.ci        "$@"; }
cxx_audit()     { PYTHONPATH=$CXXTOOLS/src python3.11 -m cxx_tools.audit     "$@"; }
cxx_standardize(){ PYTHONPATH=$CXXTOOLS/src python3.11 -m cxx_tools.standardize "$@"; }

# 1) 提交前必跑：CI 流水线（clean → configure → build → test）
cxx_ci -c config/ci.toml
#    产物：build/ci/（含 compile_commands.json），日志：ci-logs/

# 2) 全量审计（ASan/UBSan 等全开；首次或大改后跑）
cxx_audit -c config/audit.toml all
#    报告：reports/（clang-tidy.txt / cpd.txt / compat.txt / test-asan.txt / test-ubsan.txt / summary.*）

# 3) 排版与命名风格（提交前）
cxx_standardize -c config/standardize.toml --check            # 只检查差异，退出码 1 = 有差异
cxx_standardize -c config/standardize.toml --apply            # 应用暂存结果（只应用 clang-format）
#    只处理部分文件：cxx_standardize -c config/standardize.toml --check src/include/cxx14/container/vector.hpp
```

## 依赖与三端能力

| 环境 | ci | audit（ASan/UBSan） | standardize | 说明 |
|---|---|---|---|---|
| 本机（Ubuntu, g++15.2 / clang++21-22, python3.11） | ✅ | ✅ | ✅ | 工具主环境；clang-format/clang-tidy/pmd/valgrind 齐备 |
| Windows（MSYS2 UCRT64, g++16.2, python3.14） | 可跑（MSYS2 bash 环境） | ❌（工具按平台不构建 sanitizer） | 需 clang-format/clang-tidy | Windows 构建测试另见 `scripts/win-build.sh` 流程 |
| el6（CentOS 6.10, g++4.4.7, python3.4） | ❌（python3.11 不满足） | ❌（g++4.4.7 无 sanitizer） | ❌ | el6 用 `src/tools/el6_ci.py` 或 bash 门禁脚本等价执行 |

## 集成顺序（重要）

1. 先跑 `cxx_ci`：它会生成 `build/ci/compile_commands.json`，供 `cxx_standardize` 的 clang-tidy 复用。
2. 再跑 `cxx_standardize --check/--apply`。
3. 全量收尾再跑 `cxx_audit all`（会额外构建/运行 sanitizer 变体，耗时最长）。

## 约定

- 格式化的**唯一事实源**是本目录的 `clang-format` / `clang-tidy`；不要在各处另写 `.clang-format`。
- **standardize 的排版范围只覆盖手写代码**（`src/src`、`src/tests`、`example`）：
  - `src/include/cxx14/**` 是 GCC 6.4 源码逐行镜像，保持原文排版（其本身即
    C++ 标准库风格）；重排会使 `src/tools/port_audit.py` 的“逐字保留率 /
    可保留改动”硬门禁失败，并破坏与 `src/third_party/` 参考源的逐行对照；
  - `src/tests/negative/**` 的 `NEG-LINE` 注解依赖行号，不参与重排。
- `standardize.toml` 固定 `tidy_apply = false`、`header_steps = false`：命名建议只报告、
  头文件成员区不重排（避免改动 ABI / 误改移植代码语义）。
- `src/third_party/`（GCC 6.4 只读参考源）不参与排版、审计、CPD。
