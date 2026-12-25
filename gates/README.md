# gates/ —— 门禁（gate）工具框架

本目录是仓库的机器门禁集合：全部为 **Python 3 纯标准库** 脚本，可由 CTest
直接调用（`tests/CMakeLists.txt`），也可单独手工运行。

> **运行要求（强制）**：Python **>= 3.11**。门禁只在现代机器上运行；老旧工具链
> （老 Python / 老编译器）只要求 ctest 通过，不注册门禁、不提供兼容垫片。
> Python < 3.11 时顶层 CMake 打印 STATUS 并跳过门禁注册。

## 目录结构

```
gates/
├── source_cross_platform/   源码跨平台模块（platform_guard / probe_std_deps）
│   └── config/msvc_header_evidence.json
├── test_cross_platform/     测试跨平台模块（test_purity / run_negative_tests /
│                            check_contract_refs）
├── header_invocation/       头文件调用模块（check_layout / check_test_includes /
│   │                        layer_guard / api_guard / api_inventory / api_diff /
│   │                        api_surface / api_surface_diff）
│   ├── api_surface_lib/     api_surface 实现包
│   └── config/              api_rules / api_inventory / api_surface / layer_rules
├── anti_fake_green/         防测试假绿模块（fake_green_guard）
├── license_and_legal/       协议与法律模块（check_license_headers / license_audit /
│                            install_export_guard）
├── coverage/                覆盖率模块（coverage_report）
└── common/                  公共模块
    ├── gate/                共享框架层（通用，零项目专有名词）
    │   ├── layout.py        仓库布局定位（新布局 include/<pkg>、旧布局 src/include/<pkg>）
    │   ├── source.py        源码文本处理（strip 注释/字符串、include 正则、文件遍历/写文件）
    │   ├── configio.py      规则 JSON 定位/读取/字段校验
    │   ├── results.py       结果登记：Results（PASS/FAIL 行 + A/B/C 分类小结）、Checker
    │   ├── markdown.py      markdown 表格解析（契约/文档类门禁共用）
    │   ├── proc.py          子进程执行、可执行文件查找、cmake 版本/configure 兼容
    │   ├── cli.py           Guard 型工具（fake_green/install_export）共享 main 骨架
    │   ├── console.py       控制台输出编码安全
    │   ├── profile.py       项目档案装载（项目事实的唯一入口）
    │   ├── selftest.py      --selftest 公共断言收集器
    │   └── profiles/cxx14.json  本项目档案
    ├── config/tools_audit.json  门禁自身质量审计配置
    ├── gate_skip.py / tools_audit.py / strip_comments.py
    └── tests/               门禁 pytest 测试套件（unit / integration / support）
```

## 工具一览（新测试架构：tests/unit + tests/integration + tests/regression + tests/negative + tests/cxx14）

| 脚本 | 检查 | 常用调用 |
|---|---|---|
| `tools_audit.py` | gates/ 自身质量：CPD 重复代码（jscpd/pmd cpd）+ PMD-lite（函数长度/复杂度/嵌套/裸 except/eval/通配 import/重复函数体/超长行）。CPD 外部工具缺失时显式 SKIP（退出 77，不判失败；`--cpd-missing-ok` 改为 0，供旧 CTest）；工具存在时严格判 FAIL。`--profile tests` 对 `gates/common/tests` 使用同阈值、无例外 | `--repo . --gate [--profile gate|report|tests] [--cpd-missing-ok] [--selftest]` |
| `test_purity.py` | 测试纯净度（铁面规则机器化，详见 `docs/铁面测试规范.md` 与 `tests/README.md`）：R1 include 白名单（公开聚合头/标准头/gtest/本地 helper；`tests/support` 仅档案白名单）；R2 禁条件编译（仅 include guard 形态与 `allocator_replacement_spec.hpp` 固定 `_MSC_VER` 分配器兼容分支豁免）、`#pragma` 与平台/编译器/标准探测标识符；R3 禁系统/平台头；R4 禁相对/绝对 include；R5 gtest 纪律（无 main/跳过/恒真恒假断言）；R6 每个 gtest TU 至少 1 个 TEST 且每个 TEST 体内至少 1 条断言（直接断言或经本地无条件断言 helper 传递）；R7 负向用例 NEG-EXPECT/NEG-LINE 措辞无关；R8 禁已删资产；R9 禁测试侧分档/能力/配置宏与静默弱化（常量条件、弱化布尔、空断言/空操作宏、宏内条件/跳过/提前 return、TEST 内提前 return；无条件断言 helper 合法）；R10 非 `tests/cxx14` 断言禁 `std::` oracle（仅数据/异常类型白名单）；R11 非 `tests/cxx14` 禁 oracle 标准头；R12 using 规则；R13 测试 README 禁残留旧规则词；R14 禁内部实现引用（`CXX14_DETAIL_*`/`cxx14::detail::`）；R15 `tests/CMakeLists.txt` 禁编译器/平台条件、测试专用旗标/宏注入、探测辅助命令与已废裁剪开关，profile 禁旧键；R16 构建层测试参数：`cmake/cxx14_cmake_compat.cmake` 禁测试目标基线告警/优化/位宽旗标与测试侧宏注入。扫描 `tests/**/*.cpp`、`tests/**/*.hpp`（含 support/本地 helper）、`tests/unit|integration|regression|cxx14|negative`、`tests/CMakeLists.txt`、`tests/README.md`、`tests/cxx14/README.md`、compat helper 与 profile | `--repo . --gate [--module m] [--json] [--selftest]` |
| `check_contract_refs.py` | 契约覆盖对账：`docs/test-contract/*.md` §1 的 A/B 契约行 ↔ `tests/unit/**`、`tests/integration/**`、`tests/cxx14/**` 的 `// CONTRACT: <stem>:<row>` 标记（未覆盖行/幽灵标记/无 TEST 的标记载体均 FAIL）。**刻意不扫** `tests/regression`：回归用例用 `// REGRESSION:` 标记，不参与契约行覆盖统计；`tests/cxx14/**` 标记可覆盖真实 A/B 行（C++14 标准模式对拍证据） | `--repo . [--module m] [--json] [--selftest]` |
| `fake_green_guard.py` | 反假绿：构建目录 CTest 登记 ↔ 测试源预期集合（A 构建目录/登记数；B 源未登记 FAIL；C 幽灵登记 FAIL；D infra 门禁未登记 FAIL；E 源全归属——unit/integration/regression（及 C++14 启用时 cxx14）每个 `.cpp` 必须归属测试目标或同目录 `<stem>_test.cpp` 辅助 TU，孤立源 FAIL；F CMakeCache 禁 `CXX14_TEST_*`/`CXX14_TT_*`/`CXX14_EXPECT_TRAIT_*`/`CXX14_STD14_A*`/`MOVE_*`/`NOTHROW_*`/`VALUE_*`/`CXX14_CHRONO_HAS_*`/`CXX14_HAS_*`/`CXX14_GTHREAD_*` 测试侧注入；G 不再有 `--exclude`/按 sanitizer/编译器裁剪，不做 oracle 配对或真编译）。`tests/cxx14/**` 按构建目录内部 cache `CXX14_STD14_TESTS_ENABLED` **条件对账**（C++14 未启用时源存在不要求登记；启用时一对一，注册不一致均 FAIL） | `--repo . --build-dir <dir> --cxx <c++> --gate [--no-compile] [--selftest]` |
| `probe_std_deps.py` | S1–S12 标准库依赖/纯净度总扫。S7（`nm -u`）区分真实宿主符号泄漏（`__gnu_cxx`/`_GLIBCXX` 专有扩展，任何平台 FAIL[A]）与 MinGW 宿主 libstdc++ 实现差异（登记 FAIL[C] 未验证、默认不计 FAIL）；`--strict-c` 恢复 C 类计 FAIL | `--repo . [--strict-c] [--selftest]` |
| `run_negative_tests.py` | 负向用例：必须编译失败 + `NEG-EXPECT`/`NEG-LINE`/`NEG-ALLOW-LINE` 规格；可选 `// NEG-STD: c++14` 选择 C++14 档（仅 c++98/c++14，默认 c++98；多条/非法值判 MISCONFIG）。编译用 `-c -o <devnull>`（不是 `-fsyntax-only`）：老 GCC（4.4/5.4）的 `-fsyntax-only` 不实例化函数模板体，会把模板体内约束失败误判为 COMPILED | `--repo . --cxx <c++> --jobs N [--gate] [--selftest]` |
| `layer_guard.py` | 头文件分层依赖规则（gates/header_invocation/config/layer_rules.json） | `--repo . --gate` |
| `platform_guard.py` | 平台层 owner/宏/后端矩阵。R5 语言标准版本分支默认全仓零容忍；**政策例外**（用户裁决 A1/A2/A3/A4/B5）只放行 type_traits 的 platform 专属文件 `cxx14/detail/platform/compiler/type_traits_language.hpp`（owner zone `tt_language`，精确到单文件），detect/其它后端轴/业务头仍 FAIL；`--selftest` 含该档正/负例 | `--repo . --gate` |
| `api_guard.py` | 底层 API 调用层（clang-query AST 规则；查询超时/解析失败硬 FAIL） | `--repo . [--selftest]` |
| `api_surface.py` | 公开面抽取：reference（GCC 6.4）/ target（cxx14）声明+重载+模板/约束+多态+宏，生成 CSV/JSONL/Markdown | `--repo . [--surface reference|target|all] [--selftest]` |
| `check_layout.py` | 公开面两级布局（伞头→模块聚合头→细头；顶层基础公开头 `top_allowed_files`（version.hpp / cstdint.hpp / cstddef.hpp）与伞头同级；消费者扫描 `consumer_dirs`=tests/src，含 regression） | `--repo .` / `--selftest` |
| `check_test_includes.py` | 测试只允许包含伞头/顶层基础公开头/模块聚合头（扫描整棵 `tests/**`，含 regression） | `--repo .` |
| `coverage_report.py` | 公开接口行/分支覆盖率报表与 100% 门禁 | `--repo . --build-dir <cov>` |
| `install_export_guard.py` | install/export 包端到端（下游 find_package 真编译） | `--repo . --gate` |
| `gate_skip.py` | 显式 SKIP 占位（固定退出 77 = CTest SKIP） | `--reason ... --gate <id>` |

> `api_guard.py` **默认不注册**到 CTest；显式
> `-DCXX14_ENABLE_API_GUARD=ON` 会注册为 INFRA 测试 `api_guard`。开启后
> `clang-query` 是硬依赖：缺工具、查询超时、matcher/probe 解析失败均 FAIL
> （exit 1/2），**不静默 SKIP**；因此只应在确认装有 `clang-query` 的环境开启。
> 手工用法：`python3 gates/header_invocation/api_guard.py --repo . [--selftest]`。
>
> `api_inventory.py` + `api_diff.py`（API 清单对账）本身是手工工具：
> 需要本机 `clang` 与 `libclang` Python 绑定（`pip install --user libclang`）。
> 用法：
>
> ```bash
> python3 gates/header_invocation/api_inventory.py --repo .            # 提取全部模块的 reference/target 符号 JSON
> python3 gates/header_invocation/api_inventory.py --repo . --module atomic
> python3 gates/header_invocation/api_diff.py --repo .                 # 表格摘要 + 生成 docs/API分析/api-inventory-report.md
> python3 gates/header_invocation/api_diff.py --repo . --module atomic --json
> python3 gates/header_invocation/api_diff.py --repo . --gate          # 门禁模式（未登记顶层 missing FAIL）
> python3 gates/header_invocation/api_diff.py --repo . --gate --strict-extra --strict-mismatch
> python3 gates/header_invocation/api_diff.py --repo . --check-report  # 校验已提交报告不陈旧
> ```
>
> 跨平台参考面解析（macOS 门禁机等非 Linux 宿主）：vendored GCC 6.4 参考头依赖
> Linux glibc/内核头。可把 glibc 头目录（含 `features.h` shim）解包到工作目录，
> 用环境变量 `CXX14_API_REF_INCLUDES`（`:` 分隔，按 `shim -> usr/include ->
> usr/include/<arch>-linux-gnu` 顺序）注入；该变量**只**作用于 `gcc64` 参考面
> （追加在 vendored C++ 头之后，供 libstdc++ 的 `#include_next` 命中），目标面
> 仍用宿主 libc++/libstdc++。Linux 宿主留空即可。示例（macOS）：
>
> ```bash
> export CXX14_API_REF_INCLUDES="$PWD/../glibc-shim:$PWD/../sysroot/usr/include:$PWD/../sysroot/usr/include/x86_64-linux-gnu"
> PYTHONPATH=<libclang 绑定目录> python3 gates/header_invocation/api_inventory_gate.py --repo . --out-dir <tmp>
> ```
>
> `docs/API分析/api-inventory-report.md` 基线由 **libclang 18.1.1**（`pip install
> libclang==18.1.1`）生成：`clang_getTypeSpelling` 对模板参数的拼写随 libclang 版本
> 变化（如 `_Res` vs `type-parameter-0-0`），换版本后 `--check-report` 会因这类
> 纯拼写差异报陈旧，需用同一 libclang 重生成报告（实质门禁 `--gate` 不受影响）。
> `gates/header_invocation/api_inventory.py` 默认优先加载 libclang 18；可用环境变量
> `CXX14_LIBCLANG=<path>` 显式指定绑定库。
>
> 口径：reference = 仓库内 vendored GCC 6.4 头（C++14 严格面；按模块标准头/文件正则过滤，libstdc++ 扩展名剔除），
> target = `cxx14` 公开头；v1 门禁默认只判**顶层 missing**；`--strict-extra` /
> `--strict-mismatch` 可把顶层 extra / 签名 mismatch 也纳入 FAIL；类成员级
> （继承/using 展开）仅报告。预期差异用 `gates/header_invocation/config/api_inventory.json` 的
> `exempt_missing`/`allowed_extra` 显式登记。生成的 `data/api/*.json` 已被
> `.gitignore` 忽略，报告随仓库提交便于复核。
>
> `api_surface.py` 是离线公开面抽取工具（不注册为强制门禁；1.1.7 发布冻结时
> 已重生成快照：reference 3973 行 / target 4639 行，`version.md` 为 1.1.7；1.1.8 发布冻结后按最终源码再重生成）：复用 libclang 解析
> reference/target，宏用 clang 预处理器 `-dM/-dD`；输出
> `docs/API分析/api-surface/{reference,target}.csv`、分模块 Markdown 和摘要。
> 用法：`python3 gates/header_invocation/api_surface.py --repo . --surface all --selftest`。
>
> 门禁注册：`api_inventory_guard`（INFRA 组）跑 `gates/header_invocation/api_inventory_gate.py`
> （先刷新清单，校验参考面/目标面非空后再以伞头口径判未登记缺失，并用
> `--check-report` 校验 `docs/API分析/api-inventory-report.md` 不陈旧）；环境
> 依赖缺失时退出 77 → CTest Skipped，但工具逻辑/数据错误或报告过期按 FAIL
> （exit 2/1）处理。

>
> 旧的 `conformance_guard.py` 已删除：它依赖的 `tests/api_probe/conformance.hpp`、
> `// CONFORMANCE-ROW` 探针体系随测试重写一并移除；契约覆盖对账由
> `check_contract_refs.py` 的 `// CONTRACT:` 标记取代。

退出码约定：`0` 通过 / `1` 违规 / `2` 用法或环境错误 / `77` 显式跳过
（CTest SKIP；`gate_skip.py` 或缺少外部审计工具时使用）。

CTest 侧：CMake ≥ 3.9 用 `SKIP_RETURN_CODE 77` 把退出 77 记成 `Skipped`
（既不算 Passed 也不算 Failed）；CMake < 3.9（2.8/3.5 等）没有该属性，
`tests/CMakeLists.txt` 对 `tools_audit_guard` 传 `--cpd-missing-ok` 让它
在 CPD 工具缺失时退出 0（输出仍显式打印 SKIP 原因），避免把“工具缺失”记成
门禁失败（矩阵 C-4/R31）。

## C++14 标准模式测试（`tests/cxx14/`）的门禁事实

`tests/cxx14/**` 是唯一允许与 C++14 `std` 做精确对拍（`noexcept(...)`、
`std::is_nothrow_*`、trait/值/异常/hash/容器与算法结果等）的目录；`tests/unit`、
`tests/integration`、`tests/regression`（`-std=c++98`）的断言不得以 `std` 作 oracle
（`std` 只作输入数据/异常类型白名单）。`tests/cxx14/**` 只由构建层「编译器支持
C++14 标准模式」语言能力门决定是否注册：`-DCXX14_ENABLE_CXX14_TESTS=AUTO|ON|OFF`
（`AUTO` 默认；`ON` 探测失败配置期 FATAL_ERROR；`OFF` 不注册），探测函数为
`cmake/cxx14_cmake_compat.cmake` 的 `cxx14_detect_cxx14_language()`；不向测试源码
注入标准版本号/能力位/编译器信息，测试源码不得写条件分支适配。C++98 测试在五机
（含 centos6）全部注册；C++14 对拍在通过语言能力门的机器（ubuntu26/macOS/win11/pad）
注册并执行同一源码、同一断言集（centos6 不支持 C++14 不注册，而非跳过或弱化断言），
即全矩阵（五机）同源同断言（C++98 测试五机全量；C++14 对拍在支持 C++14 标准模式的
机器全量注册同一源码同一断言集）。

门禁侧需要知道的项目事实集中在 `gates/common/gate/profiles/cxx14.json` 的 `test` 段：

```json
"test": {
  "std14_dir": "tests/cxx14",
  "std14_cache_option": "CXX14_STD14_TESTS_ENABLED",
  "std14_labels": ["cxx14_public", "cxx14_std14"],
  "support_allowed_headers": ["support/timing_handshake.hpp", "support/allocator_replacement_spec.hpp"],
  "oracle_headers": ["algorithm", "functional", "type_traits", "numeric", "..."],
  "std_oracle_allowlist": ["size_t", "string", "vector", "..."],
  "stale_doc_tokens": ["..."]
}
```

- `std14_dir`：`test_purity.py` 纳入 R1–R16 同一纪律扫描（仅 R10/R11/R12 因对拍
  目的放开 `std::` oracle 用法；条件分支、探测宏、测试侧宏、弱化、内部实现引用
  一视同仁，不因目录放宽）；`fake_green_guard.py` 纳入条件对账。
- `std14_cache_option`：CMake 在 `tests/CMakeLists.txt` 写出的注册决策（INTERNAL
  cache），fake_green 据此决定是否要求 `tests/cxx14/**` 的源必须一对一登记。
- `std14_labels`：注册标签（`cxx14_public` 让覆盖率构建收进这些 TU）。
- `support_allowed_headers`/`oracle_headers`/`std_oracle_allowlist`/
  `stale_doc_tokens`：`tests/support` 白名单、非 C++14 测试禁 include 的 oracle
  标准头、非 C++14 断言允许的 `std::` 数据/异常类型、旧规则词表（R13）。
- 语言能力门探针（`cxx14_detect_cxx14_language()`，位于构建层
  `cmake/cxx14_cmake_compat.cmake`）与 `tests/cxx14/**` 的源文件级 `-std=c++14`
  均由构建层 helper 施加；`tests/CMakeLists.txt` 只读取注册结果、GLOB 目标、标签
  与门禁，无编译器/平台条件、无测试侧宏注入（R15）。
- **R16 构建层测试参数**：`cmake/cxx14_cmake_compat.cmake` 不得为测试目标施加
  任何按编译器/版本的告警或优化基线旗标（`-Wno-*`、`/wd*`、`-fno-*`、
  `-m32/-m64`、测试侧宏注入、`apply_test_baseline` 基线钩子）。R16 门禁审该
  compat helper；测试 CMake、测试源码与 helper 零编译器/平台旗标。

## 设计约定（新增/修改工具时遵守）

1. **共享逻辑进 `gate/`，项目事实进 `gate/profiles/<name>.json`**。
   `gate/` 包内不允许出现项目专有字符串；模块清单、包名、目录名、测试命名
   前缀等一律 `profile.load()` 读取（环境变量 `CXXGATE_PROFILE` 或
   `--profile` 可切换）。
2. **单一实现口径**：去注释/字符串（`strip_code`）、PASS/FAIL 与 A/B/C 小结
   （`results.Results`）、markdown 表格（`markdown.split_cells`/`iter_tables`）、
   子进程（`proc.run`）、selftest 断言收集（`selftest.SelfChecks`）只允许包内
   一份实现，禁止脚本内复制。
3. **仓库定位**统一走 `gate.layout.resolve_repo`（同时支持新旧布局）。
4. 每个工具保留 `--selftest`（合成树自证正/反例），入口脚本的 CLI 参数与
   退出码是对外契约，不得随意变更。
5. **工具自身也受审**：新增/修改入口脚本后跑
   `python3 gates/common/tools_audit.py --repo . --gate`；CPD 优先用外部 `jscpd`
   （缺失时 `pmd cpd`，都缺失显式 SKIP 不算 PASS），PMD-lite 阈值
   （函数 >80 行 / 复杂度 >12 / 嵌套 >4 / 行长 >100）对修订文件硬性生效；
   存量超标工具只能在 `gates/common/config/tools_audit.json` 按「文件+规则」登记
   可审计例外并写理由。

## 其他项目复用

1. 复制 `gates/common/gate/` 与需要的入口脚本；
2. 写一份 `gates/common/gate/profiles/<你的项目>.json`（参考 `cxx14.json`：
   `package`、`modules`、`umbrella`、`contract_dir`、`test.*` 等）；
3. 运行前设 `CXXGATE_PROFILE=<你的项目>`（或支持 `--profile` 的工具直接传入）。
   `config/` 下的规则 JSON 按各自工具语义重写（`--rules` 可显式指定）。
