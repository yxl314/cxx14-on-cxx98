# 工具链：cxx_tools 接入（ci / audit / standardize）

> 本文是本项目使用 **cxx_tools** 的唯一权威说明：配置文件在 `config/`，包装脚本在
> `/home/yxl/桌面/cxx14-work/bin/`（仓库内 `scripts/tools/` 为同源副本），
> 实测数据最终基于 main `d273387`（2026-11-27 21:3x 收尾复跑；早期 4dd47ea 接入数据保留在注记中；本机 g++15.2 / Windows MSYS2
> UCRT64 g++16.2 / el6 g++4.4.7 + g++-9）。
>
> 工具来源：pad `/home/honor/桌面/code/cxx_tools`，本机 clone
> `/home/yxl/桌面/cxx14-work/tools/cxx_tools`（版本 1.0.0，Python 3.11+，
> 从源码经 `PYTHONPATH=<clone>/src` 运行，不 pip install）。

## 1. 文件与入口

| 路径 | 作用 |
|---|---|
| `config/ci.toml` | cxx-ci：CMake + CTest 流水线（clean → configure → build → test） |
| `config/audit.toml` | cxx-audit：compat / tidy（11 组）/ cpd / asan / ubsan / debug / asan-test / ubsan-test |
| `config/standardize.toml` | cxx-standardize：clang-format 排版 + clang-tidy 命名报告（`tidy_apply=false`，只报告不改名） |
| `config/clang-format` | 排版规范：C++ 标准库（libstdc++/GNU）风格；由 standardize 的 `clang_format_config` 指向 |
| `config/clang-tidy` | 命名规范：libstdc++ 命名约定；由 `clang_tidy_config` 指向 |
| `config/ci-el6.toml` | **el6 专用**：cxx-ci 的 `[build] mode="command"` 适配器，把 `src/tools/el6_ci.py` 接入统一入口 |
| `config/README.md` | 配置目录速查（本文件的精简版） |
| `scripts/tools/cxx-{ci,audit,standardize,tools}` + `install.sh` | 包装脚本源（`PYTHONPATH` 指向 cxx_tools clone + python3.11） |
| `/home/yxl/桌面/cxx14-work/bin/cxx-*` | 已安装到共享 PATH 的包装脚本（复制自 `scripts/tools/`） |

安装/更新共享入口（任何 worktree 都可执行，复制而非软链，删除 worktree 后仍可用）：

```bash
bash scripts/tools/install.sh          # 默认安装到 ~/桌面/cxx14-work/bin
export PATH=/home/yxl/桌面/cxx14-work/bin:$PATH
cxx-ci --version                       # cxx-ci 1.0.0（audit/standardize 同）
```

也可不装脚本，直接用源码运行（等价）：

```bash
CXXTOOLS=/home/yxl/桌面/cxx14-work/tools/cxx_tools
PYTHONPATH=$CXXTOOLS/src python3.11 -m cxx_tools.ci -c config/ci.toml
```

## 2. 三条常用命令（在仓库根执行）

```bash
# 1) 提交前必跑：完整 CI（clean → configure → build → test，约 25s）
cxx-ci -c config/ci.toml

# 2) 排版/命名差异检查（只算差异、不写源文件；退出码 1 = 有差异，属正常）
cxx-standardize -c config/standardize.toml --check

# 3) 全量审计（全部 8 项检查 + sanitizer 构建/运行，约 95s）
cxx-audit -c config/audit.toml all
```

## 3. 配置字段说明（与本项目相关的关键字段）

### 3.1 `ci.toml`

| 字段 | 值 | 说明 |
|---|---|---|
| `[project].root` | `".."` | 项目根=仓库根（配置文件在 `config/`，故相对上一级） |
| `source_dir` | `"src"` | 源码目录 |
| `project_file` | `"src/CMakeLists.txt"` | CMake 入口（顶层 `CMakeLists.txt` 只是 `add_subdirectory(src)` 包装） |
| `build_dir` | `"build/ci"` | 构建目录（每次 clean 删除；含 `compile_commands.json` 供 standardize 复用） |
| `configure_args` | `["-DCMAKE_EXPORT_COMPILE_COMMANDS=ON"]` | 导出编译数据库 |
| `jobs` | `4` | 构建/测试并行度 |
| `[output].dir` | `"ci-logs"` | 构建/测试日志 |
| `[test].framework` | `"ctest"` | 57 个用例（54 自测 + gcc_tests/layout_guard/negative_tests） |

退出码：0 全过；1 阶段失败；2 配置/工具错误。

### 3.2 `audit.toml`

| 字段 | 值 | 说明 |
|---|---|---|
| `[project].root` | `".."` | 仓库根（顶层 `CMakeLists.txt` 已存在，audit 可 `cmake -S .`） |
| `[project].sources/excludes` | `["src"]` / 排除 `third_party` 等 | compat/tidy 扫描范围 |
| `[project].target` | `"smoke"` | asan/ubsan/debug 只构建变体按此找可执行产物（`smoke` 是 `src/tests/smoke.cpp` 生成的可执行用例） |
| `[tidy].groups` | 11 组全 `true` | null_pointer/uninitialized/memory/lifetime/integer/common_bugs/bounds_ub/performance/compiler_warnings/modernize/style |
| `[tidy].fail_on_warnings` | `false` | 全开检查组必然有大量 C++98 风格告警；warning 只记录不改红，错误（error/构建失败）才失败 |
| `[tidy].db_stale_policy` | `"regenerate"` | 每次重新生成编译数据库，避免旧库 |
| `[cpd]` | dirs=`src/include,src/src,src/tests`，min_tokens=70 | PMD CPD 重复代码 |
| `[compat].rules` | 8 条全开 | C++98 兼容性候选扫描（枚举类/嵌套类/lambda/右值引用/move/变参模板/std 并发/cxx11） |
| `[asan]/[ubsan]/[debug]` | `compiler="g++"`，asan/ubsan 带完整 sanitizer 参数 | 本机 g++15；ubsan `checks=["undefined"]`（integer 等组是 clang 专属扩展，g++ 不认） |
| `[test].framework` | `"ctest"` | asan-test/ubsan-test 构建全部目标后跑完整 57 用例 |

> 注意：audit 的 clang-tidy **不读项目 `.clang-tidy`/`config/clang-tidy`**，检查组完全由
> `[tidy.groups]` 生成（命名风格请用 standardize 的 tidy 报告）。

### 3.3 `standardize.toml`

| 字段 | 值 | 说明 |
|---|---|---|
| `[project].root` | `".."` | 仓库根 |
| `paths` | `["src/src","src/tests","example"]` | **只覆盖手写代码**；`src/include/cxx14/**` 是 GCC 6.4 逐行镜像，见 §6 |
| `exclude` | third_party / negative / diff / cross / build / reports / ci-logs | negative 是“必须编译失败”用例、diff 是 `-std=c++14` 对照用例、cross 含故意不可编译探针——clang-tidy 在这三处必然非 0 退出 |
| `clang_format_config` / `clang_tidy_config` | `config/clang-format` / `config/clang-tidy` | 显式指向配置目录（不在仓库根放 `.clang-format`） |
| `clang_tidy` | `["clang-tidy-22","clang-tidy-21","clang-tidy"]` | 候选数组，按序探测 |
| `tidy_apply` | `false` | **命名/风格修正只进报告与 diff，不进可应用暂存**；`--apply` 只写 clang-format 排版结果 |
| `header_steps` | `false` | 不重排头文件成员区（会改 ABI/成员顺序） |
| `auto_compile_commands` | `true` | 优先复用 `build/ci/compile_commands.json`，缺失时现场生成 |
| `jobs` | `4` | 并行度 |

标准退出码：0 无差异；1 `--check` 发现差异（正常状态）；2 工具/配置/处理失败。

### 3.4 `ci-el6.toml`（el6 适配器）

el6 只有 cmake 3.6（不认识 `-S/-B`，也低于项目 `cmake_minimum_required(3.16)`），
无法走 CMake 流水线；本配置用 cxx-ci 的 `[build] mode="command"` 把项目自带的
`src/tools/el6_ci.py`（等价 ctest 全量自测 + negative/layout/port_audit + GCC 原生
测试集门禁）接进统一入口，得到 PASS/FAIL 与耗时：

```bash
# 在 el6 的仓库根；CXX 选择系统 g++4.4.7 或 /usr/local/bin/g++-9
export PYTHONPATH=/tmp/cxx14-toolsmith/cxx_tools/src
CXX=g++                  python3.11 -m cxx_tools.ci -c config/ci-el6.toml
CXX=/usr/local/bin/g++-9 python3.11 -m cxx_tools.ci -c config/ci-el6.toml
```

## 4. 实测结果（main `d273387` 收尾复跑，2026-11-27 21:3x）

> 早期在 main `4dd47ea` 上做过一轮接入验证（platform 修复合入前：Windows main 树构建失败、
> ubsan-test 有 1 个真实 UB）。下列数据为**全部 feat 分支 + 平台修复 + 全局排版合入后**的最终复跑
> （`d273387`）；历史差异在注记中说明。

### 4.1 本机（Ubuntu / g++ 15.2 / clang-format 21.1.8 / clang-tidy 21.1.8+22 / pmd / python 3.11.16）

**cxx-ci：PASS，10.36s**（clean 0.00 / configure 0.53 / build 5.15 / test 4.67s；
**57/57 用例通过**，build 0 警告）。日志：`ci-logs/`。

**cxx-audit all：8 项全部执行（无 SKIPPED）**：

| 检查 | 结果 | 数量/要点 |
|---|---|---|
| compat | **FAIL（全仓基线）** | **220 条候选**（cxx11 / nested_class / lambda / move / rvalue_ref / enum_class；详见 `reports/compat.txt`；多数是逐字保留的 GCC 原文/兼容层/注释，属候选级提示；4dd47ea 时为 219，随容器代码增长） |
| tidy（11 组全开） | **OK** | 55 个编译 TU，**0 error / 8146 warning**（只报告，不判失败），104 个头文件无编译命令被跳过（`reports/clang-tidy.txt`） |
| cpd | **FAIL（全仓基线）** | **142 组**重复，最大 526 tokens / 83 行，涉及 50 个文件（容器族同构代码；`reports/cpd.txt`；4dd47ea 时为 145） |
| asan | **BUILT** | 产物 `build/audit-asan/src/smoke` |
| asan-test | **PASS** | 57/57 ctest 用例通过（ASan debug 构建；删除旧构建目录后复跑通过） |
| ubsan | **BUILT** | 产物 `build/audit-ubsan/src/smoke` |
| ubsan-test | **PASS** | 57/57 通过（历史：4dd47ea 时 1/57 失败 `container_set_test.cpp:219` 空引用，属真实 UB，已由 platform 任务修复为绑定真实对象） |
| debug | **BUILT** | 产物 `build/audit-debug/src/smoke` |

> 复跑提示：`build/audit-asan` 等构建目录若残留旧 main 的构建产物，asan-test 可能
> 报 “ASan runtime does not come first in initial library list”；`rm -rf build/audit-*`
> 后重跑即通过。CI/审计前清构建目录是最稳的。

**cxx-standardize --check（收尾后，仅排版口径）：processed 63 / changed 0 / unchanged 63 / failed 0**
——全局排版提交（`d273387`）已把手写代码按 `config/clang-format` 统一，排版差异归零；
`tidy_apply=false` 下 clang-tidy 命名建议仍只进报告、不写源文件。

历史（4dd47ea，排版提交前）：63 个文件全部有差异，全配置 diff 36341 行、仅排版 diff 33239 行
（`src/tests` 占 31376/31518 行，`example` 134 行，`src/src` 8 行）。

### 4.2 Windows（MSYS2 UCRT64 / g++ 16.2 / cmake 4.5 / ninja 1.13.2 / python 3.14 /
clang-format 23.1.5 / clang-tidy 23.1.5）

cxx_tools 全部可运行（`PYTHONPATH` 指向同步到 `C:/Users/yxl/cxx14-win/cxx_tools/src` 的源码）：

| 项 | 结果 |
|---|---|
| `cxx-ci -c config/ci.toml`（最终 main 树 `d273387`） | **PASS 57/57**（configure/build/test 全 ok）→ cxx_tools 在 Windows 端到端可用 |
| 历史（4dd47ea，platform 修复前） | build FAILED：`diamond_resource_test.cpp` 缺 `sys/socket.h` + 17 个 `-Wlong-long`；platform 修复分支树（7b76c41 + config/）已 PASS 57/57，后合入 main |
| `cxx-audit --check-config` | ok；asan/ubsan/ubsan-test 按工具平台规则 SKIPPED（Windows 无 sanitizer 构建路径），compat/tidy/cpd/asan-test 需按工具文档另行准备工具 |
| `cxx-standardize --check <file>` | 可用（clang-format/clang-tidy 23.1.5 均在 UCRT64 PATH） |

### 4.3 el6（CentOS 6.10 / g++ 4.4.7 + /usr/local/bin/g++-9 / python3.11 / cmake3 3.6.1 / clang 3.4）

python3.11 已装 → **cxx_tools 本身可以运行**（`cxx-ci --version` ok、`--check-config` 可执行），
但 CMake 与 clang 工具链受限：

| 项 | 结果 |
|---|---|
| `cxx-ci -c config/ci.toml` | **不可用**：`test tool not found: ctest`（仅 `ctest3`）；把 `[tools]` 改成 cmake3/ctest3 后 configure 失败：`CMake 3.16 or higher is required. You are running version 3.6.1` |
| `cxx-ci -c config/ci-el6.toml` | **PASS**：g++4.4.7 → 自测 54/54、警告 0、门禁全过、40.3s；g++-9 → 54/54、警告 0、门禁全过、27.4s（注意 el6 为共享机，`el6_ci.py` 默认 `/tmp/el6-ci-<cc>` 输出目录会与其他 agent 并发冲突；已改用 `--out /tmp/el6-ci-toolsmith-<cc>` 复跑确认 PASS） |
| `cxx-audit --check-config` | **不可用**：`clang-tidy not found`（el6 无 clang-tidy；另 cmake 3.6 也不满足构建要求） |
| cxx-audit ASan/UBSan | **不可用**：g++-9 缺 sanitizer 运行库（链接报 `cannot find libasan_preinit.o` / `-lasan` / `-lubsan`），且构建被 cmake 3.6 挡住 |
| `cxx-standardize --check` | **不可用**：clang-tidy 缺失；仅有 clang-format 3.4.2（过旧，不支持 config/clang-format 的现代选项） |

**结论：el6 的门禁入口 = `src/tools/el6_ci.py`（现经 `config/ci-el6.toml` 由 cxx-ci 驱动），
g++4.4.7 仍是 C++98 老编译器权威门禁；g++-9 用于现代编译器侧复核。**

## 5. 三端能力矩阵

| 能力 | 本机（g++15.2） | Windows（g++16.2） | el6（g++4.4.7 / g++-9） |
|---|---|---|---|
| cxx_tools 运行（python3.11+） | ✅ python3.11 | ✅ python3.14 | ✅ python3.11（/usr/local/bin） |
| cxx-ci（CMake+CTest） | ✅ PASS 57/57（10.4s） | ✅ PASS 57/57（最终 main；platform 修复前 main 树曾失败） | ❌ cmake 3.6 无 `-S/-B` 且低于 3.16；✅ 用 `config/ci-el6.toml` 适配器驱动 `el6_ci.py`（两编译器 PASS） |
| cxx-audit compat/tidy/cpd | ✅ 全部执行（compat/cpd FAIL，tidy OK） | ⚠️ 工具可跑；需 clang-tidy/pmd（UCRT64 有 clang-tidy，pmd 未验证） | ❌ 无 clang-tidy；compat/cpd 理论可跑但整套被 cmake 挡住 |
| cxx-audit asan/ubSan 构建 | ✅ asan/ubSan/debug BUILT | ❌ 平台 SKIPPED | ❌ g++-9 缺 libasan/lubsan；cmake 3.6 挡住 |
| cxx-audit asan-test/ubSan-test | ✅ asan-test PASS 57/57；ubSan-test **PASS 57/57**（最终 main；4dd47ea 时曾有 1 个真实 UB 已修） | ❌ 平台 SKIPPED | ❌ |
| cxx-standardize 排版 | ✅ 收尾复跑 changed 0（63 文件已统一；历史 4dd47ea 上仅排版 diff 3.3 万行） | ✅（clang-format 23.1.5） | ❌（clang-format 3.4 过旧、无 clang-tidy） |
| cxx-standardize 命名报告（clang-tidy） | ✅（21/22） | ✅（23.1.5） | ❌ |
| cxx-pkg | 不使用 | 不使用 | 不使用 |

## 6. 风格约定（C++ 标准库 / libstdc++ 口径）

### 6.1 排版（`config/clang-format`）

以 clang-format 内置 `BasedOnStyle: GNU` 为基线（GNU = libstdc++ 手写风格），显式覆盖：
2 空格缩进、`UseTab: Never`、行宽 80、`BreakBeforeBraces: GNU`（大括号另起行；控制语句
大括号再缩进 2 格）、`PointerAlignment: Right`（`const T& __x`）、
`SpaceBeforeParens: ControlStatements`、`BreakTemplateDeclarations: Yes`
（`template<typename _Tp>` 单独一行）、`BreakConstructorInitializers: BeforeColon`、
`SortIncludes: Never` + `IncludeBlocks: Preserve`（include 顺序有语义）、
`ReflowComments: true`、`NamespaceIndentation: None`。

**已知取舍**：clang-format 无法完全复刻手写代码（GCC 原文风格），对任何非空 diff 的
文件都会产生大量纯空白/换行差异（63 个手写文件中 63 个有差异，见 §4.1）。这是“统一
风格”的预期代价，不影响语义（clang-format 只改空白/换行）。

### 6.2 命名（`config/clang-tidy`）

命名口径 = GCC/libstdc++：

- 类型/枚举/typedef：`lower_case`（`_Rb_tree` 等内部类型允许 `_` 开头，由
  `<Category>IgnoredRegexp: '^_'` 放行）；
- 公有函数/方法：`lower_case`（`operator` 与 `_` 开头的实现函数豁免）；
- 私有/保护方法、私有/保护数据成员：`_M_` 前缀 + `lower_case`；
- 模板参数：`_` 前缀 + CamelCase（`_Tp`、`_Alloc`）；
- 函数参数：`lower_case`（`__` 前缀的实现细节放行）；
- 宏：`UPPER_CASE`，`_CXX14_` / `_GLIBCXX_` 等实现宏豁免；
- 检查集：`bugprone-*`、`performance-*`、`readability-identifier-naming`（不做自动
  改名，`tidy_apply=false`）。

> 修复记录：`clang-tidy` 的忽略正则键名必须是 `<Category>IgnoredRegexp`（带结尾 p）；
> 早期写成 `IgnoredRegex` 会被静默忽略（19 处已修正）。

### 6.3 为什么排版范围不含 `src/include/cxx14/**`

`src/include/cxx14/**` 是 GCC 6.4 源码逐行镜像（自由函数/类成员/注释与
`src/third_party/gcc-6.4` 参考源一一对应）。对其做 clang-format 重排会：

1. 让 `src/tools/port_audit.py` 的“逐字保留率 / 可保留改动”硬门禁失败（lead 已实测）；
2. 破坏与 `src/third_party` 参考源的逐行对照与移植矩阵文档的行号引用。

因此 `standardize.toml` 的 `paths` 只含 `src/src`、`src/tests`、`example`（手写代码）。
`src/tests/negative/**` 的 `NEG-LINE` 注解依赖行号，同样不参与重排。

## 7. standardize 收口流程（已由 lead 在合并后全局执行一次）

> **状态：已执行**。lead 在各 feat 分支合并后执行了全仓排版，产出 commit `d273387`
> （`style: 全局排版统一为 C++ 标准库（GCC/libstdc++）风格（cxx-standardize）`）；
> 收尾复跑 `--check` 为 **processed 63 / changed 0 / unchanged 63 / failed 0**。
> 下列流程保留作为复跑/维护参考。

```bash
cd /home/yxl/桌面/cxx14-work/wt/<lead 合并后的树>      # 或主 clone
export PATH=/home/yxl/桌面/cxx14-work/bin:$PATH

# 0) 先跑 ci，生成 build/ci/compile_commands.json（standardize 复用）
cxx-ci -c config/ci.toml

# 1) 只算差异，确认规模（不改任何源文件）
cxx-standardize -c config/standardize.toml --check
#    预期：processed 63 / changed 63 / failed 0；退出码 1；diff 在
#    build/standardize/standardize.diff（≈3.6 万行，仅排版约 3.3 万行）

# 2) 应用（只写 clang-format 排版；tidy_apply=false，命名建议不会落盘）
cxx-standardize -c config/standardize.toml --apply
#    此时只改 src/src、src/tests（negative/diff/cross 除外）、example

# 3) 应用后必须重新验证（排版理论上无语义影响，仍以门禁为准）
git diff --stat            # 确认只有手写代码文件
cxx-ci -c config/ci.toml   # 57/57 PASS
bash scripts/gate-linux.sh --repo . --cxx g++ --out logs/lead/gate-postfmt --jobs 4 --mode all --layout
# el6 / Windows 按各端原门禁复跑；三端全绿后才能提交

# 4) 提交
git add -A && git commit -m "style: 全局排版统一为 C++ 标准库（GCC/libstdc++）风格（cxx-standardize）"
bash /home/yxl/桌面/cxx14-work/scripts/push-to-pad.sh <分支>   # 禁止 git push pad
```

> 若只希望保留移植头文件原文（推荐）：跳过步骤 2，仅把 `--check` 的数字记入交付报告，
> 说明“手写代码排版未统一”属已知残留。是否 apply 由 lead 决策。

## 8. 提交前命令清单（6 个执行 agent 各自执行）

> 前提：`export PATH=/home/yxl/桌面/cxx14-work/bin:$PATH`（或用 `PYTHONPATH` 源码方式）。
> 以下 `<你>` 替换为 tree / deque / list / vector / adaptor / platform。

### 8.1 必跑：完整 CI（约 25s，当前 main 应 57/57 PASS）

```bash
cd /home/yxl/桌面/cxx14-work/wt/<你>
cxx-ci -c config/ci.toml
```

### 8.2 必跑：只针对自己改动的文件做排版/命名自查（不写文件）

```bash
cd /home/yxl/桌面/cxx14-work/wt/<你>
files=$(git diff --name-only main -- src example \
        | grep -E '\.(h|hpp|cpp|cc)$' | grep -v '^src/third_party/')
if [ -n "$files" ]; then
  cxx-standardize -c config/standardize.toml --check $files
else
  echo "未改动 C++ 文件"
fi
# 退出码 1 = 有差异（只报告，不阻塞提交）；把差异文件数报给 lead
```

### 8.3 可选：只格式化自己改动的文件（仅当 lead 明确要求时）

```bash
cd /home/yxl/桌面/cxx14-work/wt/<你>
files=$(git diff --name-only main -- src example \
        | grep -E '\.(h|hpp|cpp|cc)$' | grep -v '^src/third_party/')
[ -n "$files" ] && cxx-standardize -c config/standardize.toml $files   # 暂存这些文件
cxx-standardize -c config/standardize.toml --apply                    # 只写 clang-format 结果
git diff --stat                                                       # 确认只动了列出的文件
```

### 8.4 建议：静态检查冒烟（只跑自己文件的 naming/bugprone 报告）

```bash
cd /home/yxl/桌面/cxx14-work/wt/<你>
files=$(git diff --name-only main -- src example | grep -E '\.(h|hpp|cpp|cc)$' | grep -v '^src/third_party/')
[ -n "$files" ] && for f in $files; do
  clang-tidy --config-file=config/clang-tidy "$f" -- -std=c++98 -I src/include >/dev/null 2>&1 || true
done
# 只做报告，不阻塞；真正硬门禁是 cxx-ci + 三端门禁
```

### 8.5 合并前最终检查（lead 执行）

```bash
# 1) 本机全量
cxx-ci -c config/ci.toml
cxx-audit -c config/audit.toml all        # 记录 8 项结果（compat/tidy/cpd 失败数 + sanitizer 结果）
# 2) 全仓 standardize 统计（不 apply）
cxx-standardize -c config/standardize.toml --check
# 3) el6（老编译器权威）
CXX=g++ python3.11 -m cxx_tools.ci -c config/ci-el6.toml        # 需在 el6 上、PYTHONPATH 已设
CXX=/usr/local/bin/g++-9 python3.11 -m cxx_tools.ci -c config/ci-el6.toml
# 4) Windows
bash scripts/win-sync.sh wt/<branch> <branch> && ssh windows '...win-build.sh...'
# 5) push 只能用 bundle 协议
bash /home/yxl/桌面/cxx14-work/scripts/push-to-pad.sh feat/<branch>
```

### 8.6 不要提交的产物

`build/`、`build-*/`、`reports/`、`ci-logs/`、`.standardize/`、`standardize.diff`
（`.gitignore` 已覆盖；`config/standardize.toml` 的 diff/stage 已放到 `build/standardize/` 内）。

## 9. 已知限制

1. **el6 无法跑 cxx-ci/cxx-audit/cxx-standardize 的原生 CMake/clang 路径**：cmake 3.6
   无 `-S/-B` 且低于 3.16；无 clang-tidy；g++-9 缺 sanitizer 运行库。el6 门禁以
   `config/ci-el6.toml`（驱动 `src/tools/el6_ci.py`）+ g++4.4.7 为准。
2. **Windows 的 asan/ubsan/asan-test/ubsan-test 由工具按平台 SKIPPED**；Windows 构建测试
   以 `scripts/win-build.sh` / cxx-ci（CMake+Ninja）为准。
3. **audit tidy 不读项目命名配置**（`config/clang-tidy` 只服务 standardize）；naming 报告看
   `cxx-standardize --check`。
4. **`--apply` 只应用 clang-format 排版**（`tidy_apply=false`）：`standardize.diff` 里
   tidy 的命名修正只是报告，不是 apply 的逐字预览。
5. **全量 clang-format 会改动手写代码的大量空白**（3.3 万行 diff）；语义不变，但 apply 后
   必须重跑三端门禁。
6. **pmd/Java**：本机已装（PMD 退出码 0、XML 解析成功），cpd 会真实执行而非 SKIPPED；
   缺 pmd 的机器上 cpd 记 SKIPPED（属正常）。
7. **构建目录污染**：`build/audit-*` 残留旧树构建产物会让 asan-test 报 ASan 链接顺序错误；
   审计前 `rm -rf build/audit-*` 或依赖 `db_stale_policy`/clean 阶段。
8. **el6 共享机器**：`src/tools/el6_ci.py` 默认输出目录 `/tmp/el6-ci-<cc>` 会与其他 agent
   并发冲突，复跑用 `--out /tmp/el6-ci-toolsmith-<cc>`。

## 10. 维护记录

| 时间 | 变更 |
|---|---|
| 2026-11-27 | 接入 cxx_tools：config/ 五文件 + ci-el6 适配器；包装脚本入 `~/桌面/cxx14-work/bin` 与 `scripts/tools/`；三端实测；本文件 |
| 2026-11-27 | 修正 clang-tidy `IgnoredRegex`→`IgnoredRegexp`（19 处，之前静默失效）；standardize 排除 negative/diff/cross；audit `fail_on_warnings=false`（全开组必然有告警） |
