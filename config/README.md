# config/ —— cxx_tools 配置目录

本目录存放 **cxx_tools 1.0.0** 在 **cxx14_on_cxx98** 项目上的全部配置。工具源码的
本地 clone 位于 `/home/wpx/cxx_tools-latest`（对应 honor 上游 `63f07f4`），本仓库
**经 PYTHONPATH 从源码运行，不 pip install**（要求 Python 3.11+，TOML 解析用标准库
`tomllib`）。

cxx_tools 由四个工具组成：`cxx-ci`（构建测试流水线）、`cxx-audit`（全量审计：
compat / tidy / cpd / ASan / UBSan / Debug / sanitizer 测试）、`cxx-standardize`
（clang-format / clang-tidy 排版与命名风格，最新版另有 `--rename` 命名规范化模式）、
`cxx-pkg`（打包，本项目暂不使用）。

> **文档口径（门禁零容忍）**：`config/*_allowlist.json` 与 allowlist/baseline/“只减不增”/豁免机制
> 已全部删除；配置与门禁按零容忍执行：任何违规/缺工具都必须 FAIL，不 SKIP、不放行。
> **平台适用性（api_guard）**：规则用 `platforms` 声明**适用平台**（该底层 API 只在这些平台
> 存在/可被 AST 覆盖；缺省 = 全平台适用）。非适用平台记 `N/A`（由规则数据事实可证明，不计入
> “未覆盖”、不判 FAIL，也不是 skip）；适用平台必须由对应平台 job 实际执行并覆盖，无法证明
> 覆盖（缺目标预检/缺工具/跨目标执行）判“未覆盖 = FAIL”。Windows 专属规则在 Windows 上
> 未覆盖/违规同样 FAIL，语义不弱化（Windows job 必须实际执行同一规则集）。
> 历史轮次的矩阵/门禁数字仅作追溯，不得作为当前通过依据；当前结论以
> `python3 tools/guards/run_all.py --repo .` 实跑输出为准。

> **源码分发契约**：`include/` 头树内的 19 个 `CMakeLists.txt` 与 2 个 `README.md`
> 属源码分发构建元数据（CMake < 3.13 的 `install(TARGETS)` 必须与目标定义同目录），
> 安装树已全部排除、只含 `.hpp`——打包器（vcpkg/Conan）应只复制安装树，指引与
> 验证命令见 [`docs/source-distribution.md`](../docs/source-distribution.md)。

## 文件

| 文件 | 作用 |
|---|---|
| `ci.toml` | cxx-ci 流水线：CMake（`CMakeLists.txt`）+ CTest，`clean → configure → build → test` |
| `audit.toml` | cxx-audit 全量检查：compat 全规则、tidy 全 11 组、PMD CPD、ASan/UBSan/Debug 构建 + sanitizer 测试（CTest） |
| `standardize.toml` | cxx-standardize：排版（clang-format）+ 命名/静态检查（clang-tidy），`tidy_apply = false`（只报告不自动改名） |
| `clang-format` | 排版规范：C++ 标准库（GCC / libstdc++）风格，2 空格、大括号起新行、80 列、include 不排序 |
| `clang-tidy` | 命名规范：libstdc++ 命名约定（lower_case 公开名、`_M_` 成员、`_Tp` 模板参数等）+ bugprone/performance 检查 |
| `ci-el6.toml` | **el6 专用**：cxx-ci 的 `[build] mode="command"` 适配器，把 `tools/el6_ci.py` 接进统一入口（el6 的 cmake 3.6 不支持 `-S/-B`） |
| `../tools/layer_rules.json` | `layer_guard`（include 层叠方向）：层与 deny 规则（零白名单/零豁免）；已随工具移至 `tools/` |
| `../tools/api_rules.json` | `api_guard`（Clang AST 调用层）：底层 API 规则 + 路径所有权 + `platforms` 平台适用性声明（零白名单/零豁免；非适用平台 N/A 不计未覆盖，适用平台未覆盖仍 FAIL）；已随工具移至 `tools/` |
| `module_graph.json` | 模块/模块头/owner/platform facade/允许依赖规则表（`module_guard` 路径 owner 规则数据源；不是豁免/放行基线）。派生计数（模块数 18、头文件数、各模块 `allowed_dependencies`/`public_headers`、facade 消费计数）与当前磁盘树保持一致，由 `config_check` 动态校验 |
| `violations_inventory.json` | 全量违规**缺陷清单**（must_fix 待修项，**不是豁免/白名单**；门禁禁止读取它放行）。条目逐条与 `config_check` 静态审计一致（文件/行号/类型/计数）；某批修完该批条目必须从清单删除（数量归零），不得改状态或长期登记 |

## 测试布局与测试框架口径（重要）

测试已从 `tests/` 根目录扁平布局迁到按类型分层的 gtest/CTest 布局（与
`CMakeLists.txt` 的自动发现一致）：

```text
tests/
├── CMakeLists.txt                    唯一测试描述（GLOB 自动注册；加测试无需改 CMake）
├── unit/<模块>/*_test.cpp            公开模块单元测试（C++98；一 TU 一个 CTest 用例）
│   └── oracle/                       双标准 oracle 差分资产（_stdref.cpp 用 -std=c++14 编译）
├── unit/cxx14/                       伞头 cxx14.hpp / version.hpp 契约测试
├── integration/phase2/*_test.cpp     集成测试（LABELS=cxx14_integration）
├── integration/composite/            复合场景；cross/ 为多 TU/ODR、必须编译失败等对抗探针
├── negative/<module>/                「必须编译失败」负向用例（NEG-EXPECT/NEG-LINE）
├── gcc/fail_lib_repros/              GCC 6.4 套件暴露的库缺陷最小复现
├── msvc/、win32/                     MSVC 兼容层与 Win32 线程测试资产
└── README.md                         测试目录/标签/注册口径（本文件不复制细节）
```

- **gtest 1.8.1**（最后一个支持 C++98 的版本）以源码 vendored 在
  `third_party/googletest`，由 CMake 编译为 `cxx14_gtest` / `cxx14_gtest_main`；
  `unit`/`integration` 下每个 `*_test.cpp` 注册为一个独立的 **CTest 用例**，无外部
  gtest 依赖。目录/标签/注册口径以 `tests/README.md` 与 `tests/CMakeLists.txt` 为准。
- `ci.toml` 与 `audit.toml` 的 `[test].framework` **继续用 `ctest`**（不是 `gtest`）：
  cxx-ci 的 test 阶段与 cxx-audit 的 `asan-test`/`ubsan-test` 都只运行 CTest，由 CTest
  逐用例驱动 gtest；`audit.toml` 的 `target` 是一个 gtest 可执行目标（见下）。
- 双标准差分只在 `unit/<module>/oracle/`（`_stdref.cpp` 以 `-std=c++14` 编参考侧）；
  无 C++14 模式的平台（el6 g++4.4.7）明确 SKIP 不注册并打印汇总，不静默降级。
  el6 的 C++98 门禁走 `tools/el6_ci.py` 等价测试。
- `negative/` 用例由 `negative_tests` 门禁驱动；其余 CTest 门禁：`gcc_tests`、
  `layout_guard`、`test_include_guard`、`std_deps_guard`、`module_guard`、
  `platform_guard`/`platform_guard_selftest`、`layer_guard`/`layer_guard_selftest`
  以及 `cxx14_cross_*`（cross 探针的运行/编译门禁）。
- **api_guard**：需要现代 `clang-query` + `compile_commands.json`，CI 单独 job 用
  `cmake -S . -B build -DCXX14_ENABLE_API_GUARD=ON` 显式开启；规则按 `platforms`
  声明平台适用性：非适用平台记 **N/A**（不计未覆盖），适用平台（含 Windows 专属规则
  在 Windows 上）必须由对应平台 job 实际执行并覆盖，**缺 clang-query/无法证明覆盖
  一律判未覆盖 FAIL（退出 1/2），不 SKIP、不静默通过**。历史“缺工具 SKIP”口径已废止。
- **workspace_guard**：`run_all.py` 按「`PASS：工作区合规` 摘要 + worktree 统计行
  （工作区外 0 WARN / 0 FAIL）」双重证据判 PASS；缺统计行即使退出 0 也按 FAIL
  （无统计即 FAIL，不当作通过）。
- **cpd_guard 不进 ctest**：作为 audit 必做项用
  `python3 tools/cpd_guard.py --repo . --gate` 执行；已删除 allowlist/baseline/
  “只减不增”机制，**任何 actionable 克隆存在即 FAIL（缺 pmd/未覆盖同样 FAIL，不 SKIP）**。
  历史旧口径“776 组克隆、排除 761、actionable 15、新增基线 0”已作废，仅作历史证据；
  actionable 克隆全部 must_fix，当前门禁应 FAIL 直到真实归零。

## 用法（在仓库根执行）

```bash
# 0) 可执行入口：用 PYTHONPATH 从 cxx_tools 源码运行（无需安装；config/ 不再提供包装脚本）
export CXX_TOOLS=/home/wpx/cxx_tools-latest/src
cxx_ci()         { PYTHONPATH=$CXX_TOOLS python3 -m cxx_tools.ci         "$@"; }
cxx_audit()      { PYTHONPATH=$CXX_TOOLS python3 -m cxx_tools.audit      "$@"; }
cxx_standardize(){ PYTHONPATH=$CXX_TOOLS python3 -m cxx_tools.standardize "$@"; }

# 1) 提交前必跑：CI 流水线（clean → configure → build → test，ctest 驱动 gtest + 门禁）
cxx_ci -c config/ci.toml
#    产物：build/ci/（含 compile_commands.json），日志：ci-logs/

# 2) 全量审计（ASan/UBSan 等全开；首次或大改后跑）
cxx_audit -c config/audit.toml all
#    报告：reports/（clang-tidy.txt / cpd.txt / compat.txt / test-asan.txt / test-ubsan.txt / summary.*）

# 3) 排版与命名风格（提交前）
cxx_standardize -c config/standardize.toml --check            # 只检查差异，退出码 1 = 有差异
cxx_standardize -c config/standardize.toml --apply            # 应用暂存结果（只应用 clang-format）
#    只处理部分文件：cxx_standardize -c config/standardize.toml --check <自己的文件...>

# 4) 配置校验（只读预检，不构建）
cxx_ci    -c config/ci.toml    --check-config
cxx_audit -c config/audit.toml --check-config
cxx_ci    -c config/ci-el6.toml --check-config

# 5) el6（在 el6 仓库根执行；CXX 选编译器；cxx_tools 路径按 el6 实际部署调整）
#    PYTHONPATH=/tmp/cxx14-toolsmith/cxx_tools/src \
#      CXX=/usr/local/bin/g++-9 python3.11 -m cxx_tools.ci -c config/ci-el6.toml
```

## 依赖与三端能力（历史实测，仅作追溯；当前结论以 run_all 实跑为准）

| 环境 | ci | audit（ASan/UBSan） | standardize | 说明 |
|---|---|---|---|---|
| 本机（Ubuntu, g++15.2 / clang-format+tidy 21/22, python3.11, pmd） | 历史：ctest 全绿（非当前） | 历史：8 项全执行（asan/ubsan/debug BUILT，asan-test/ubsan-test PASS；compat/cpd 数值为历史基线记录，基线机制已删除） | 历史：全局排版已落地 | 工具主环境 |
| Windows（MSYS2 UCRT64, g++16.2, cmake4.5, python3.14, clang-format/tidy 23.1.5） | 历史：CMake Release 构建 + ctest；**Windows 并发测试已取消跳过并真实接入（win32-emulation/兼容层 PASS 单列，不计入公开矩阵通过）** | 历史：可跑 `--check-config`；asan/ubsan 在 Windows 无等价工具，不得当 PASS | 历史：clang-format/tidy 可用 | 在 MSYS2 UCRT64 bash 中执行 |
| el6（CentOS 6.10, g++4.4.7 + g++-9, python3.11, cmake 2.8.12.2 / cmake3 3.6.1） | ✅ CMake 2.8.12/3.6.1 可 configure/build 工程与测试（最低要求 2.8.12；无 `-S/-B`，用 `mkdir build && cmake ..`）；`config/ci-el6.toml` 仍作为统一门禁入口 | ❌ 无 clang-tidy；g++-9 缺 libasan/lubsan | ❌ 无 clang-tidy；clang-format 3.4 过旧 | el6 门禁入口 = `tools/el6_ci.py`（测试发现需与新布局同步） |

> 上表能力矩阵是旧布局/历史轮次的**历史实测记录**；“ctest 全绿/asan-test PASS”等只代表当时结果，
> 不得引用为当前通过依据。当前 main 的最终矩阵与门禁结论见 README 与 `run_all.py` 实跑结果；
> 白名单/allowlist/跳过/已知差异机制已全部拆除，任何门禁违规都必须 FAIL。

## 集成顺序（重要）

1. 先跑 `cxx_ci`：它会生成 `build/ci/compile_commands.json`，供 `cxx_standardize` 的 clang-tidy 复用。
2. 再跑 `cxx_standardize --check/--apply`。
3. 全量收尾再跑 `cxx_audit all`（会额外构建/运行 sanitizer 变体，耗时最长）。
4. el6 门禁用 `config/ci-el6.toml`（等价 ctest 的 `tools/el6_ci.py`）。

## 约定

- 格式化的**唯一事实源**是本目录的 `clang-format` / `clang-tidy`；不要在各处另写 `.clang-format`。
- **standardize 的排版范围只覆盖手写代码**（`src`、`tests`、`example`）：
  - `include/cxx14/**` 是 GCC 6.4 源码逐行镜像，保持原文排版（其本身即
    C++ 标准库风格）；重排会使 `tools/port_audit.py` 的「逐字保留率 /
    可保留改动」硬门禁失败，并破坏与 `third_party/` 参考源的逐行对照；
  - `tests/negative/**` 的 `NEG-LINE` 注解依赖行号，不参与重排；
  - `tests/integration/composite/cross/**` 是故意不可编译 / 编译门禁探针，
    `*_cxx14_diff*` 是开发机 C++14 差分用例，均不参与排版/命名检查；
  - `third_party/**`（GCC 6.4 参考源 + vendored gtest 1.8.1）不参与排版、审计、CPD。
- `standardize.toml` 固定 `tidy_apply = false`、`header_steps = false`：命名建议只报告、
  头文件成员区不重排（避免改动 ABI / 误改移植代码语义）。
- `audit.toml` 的 `target` 必须是一个**实际存在的可执行目标**：本库本体是静态库，
  因此取测试布局里始终存在的最小 gtest 可执行目标
  `cxx14_test_unit_smoke_gtest_smoke_test`（旧布局的根目录 `smoke` 可执行目标已随
  测试迁移删除）。
- `audit.toml` 的 `[tidy].fail_on_warnings=false`：11 组全开的静态检查在 C++98 移植代码上
  必然有大量风格告警，warning 只进报告不改红；error/构建失败才失败。
- `clang-tidy` 的忽略正则键名是 `<Category>IgnoredRegexp`（结尾 p）；写成 `IgnoredRegex`
  会被静默忽略（已修正 19 处）。
