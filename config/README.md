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
| `ci-el6.toml` | **el6 专用**：cxx-ci 的 `[build] mode="command"` 适配器，把 `src/tools/el6_ci.py` 接进统一入口（el6 的 cmake 3.6 不支持 `-S/-B`） |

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
#    只处理部分文件：cxx_standardize -c config/standardize.toml --check <自己的文件...>
#    （agent 提交前“只查自己改动文件”的完整写法见 docs/工具链_cxx_tools接入.md §8）

# 4) el6（在 el6 仓库根执行；CXX 选编译器）
#    PYTHONPATH=/tmp/cxx14-toolsmith/cxx_tools/src \
#      CXX=/usr/local/bin/g++-9 python3.11 -m cxx_tools.ci -c config/ci-el6.toml
```

## 依赖与三端能力（实测，main 30df179）

| 环境 | ci | audit（ASan/UBSan） | standardize | 说明 |
|---|---|---|---|---|
| 本机（Ubuntu, g++15.2 / clang-format+tidy 21/22, python3.11, pmd） | ✅ PASS 57/57，24.5s | ✅ 8 项全执行（asan/ubsan/debug BUILT，asan-test PASS，ubsan-test 1 个真实 UB；compat/cpd 基线红） | ✅ 63 文件有差异（仅排版 3.95s，diff ≈3.3 万行） | 工具主环境 |
| Windows（MSYS2 UCRT64, g++16.2, cmake4.5, python3.14, clang-format/tidy 23.1.5） | ✅ platform 修复树 PASS 57/57 22.5s；当前 main 树受已知 `diamond_resource_test` 缺陷 build 失败（platform 任务范围） | ⚠️ 可跑 `--check-config`；asan/ubsan 按平台 SKIPPED | ✅ clang-format/tidy 可用 | 用 `scripts/win-sync.sh` 同步后经 MSYS2 bash 执行 |
| el6（CentOS 6.10, g++4.4.7 + g++-9, python3.11, cmake3 3.6.1） | ❌ 原生 CMake 路径不可用（cmake 3.6 无 `-S/-B` 且低于 3.16）；✅ 用 `config/ci-el6.toml` 驱动 `el6_ci.py`：g++4.4.7 PASS 54/54 40.3s、g++-9 PASS 54/54 27.4s | ❌ 无 clang-tidy；g++-9 缺 libasan/lubsan | ❌ 无 clang-tidy；clang-format 3.4 过旧 | el6 门禁入口 = `src/tools/el6_ci.py`（经 ci-el6 适配） |

> 完整实测数据（含失败清单分类/耗时/diff 规模）见 `docs/工具链_cxx_tools接入.md` §4。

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
- `audit.toml` 的 `[tidy].fail_on_warnings=false`：11 组全开的静态检查在 C++98 移植代码上
  必然有大量风格告警（实测 8061 条），warning 只进报告不改红；error/构建失败才失败。
- `clang-tidy` 的忽略正则键名是 `<Category>IgnoredRegexp`（结尾 p）；写成 `IgnoredRegex`
  会被静默忽略（已修正 19 处）。
