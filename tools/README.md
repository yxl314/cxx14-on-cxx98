# tools/ —— 门禁（gate）工具框架

本目录是仓库的机器门禁集合：全部为 **Python 3 纯标准库** 脚本，可由 CTest
直接调用（`tests/CMakeLists.txt`），也可单独手工运行。

> **运行要求（强制）**：Python **>= 3.11**。门禁只在现代机器上运行；老旧工具链
> （老 Python / 老编译器）只要求 ctest 通过，不注册门禁、不提供兼容垫片。
> Python < 3.11 时顶层 CMake 打印 STATUS 并跳过门禁注册。

## 目录结构

```
tools/
├── gate/                 共享框架层（通用，零项目专有名词）
│   ├── layout.py         仓库布局定位（新布局 include/<pkg>、旧布局 src/include/<pkg>）
│   ├── source.py         源码文本处理（strip 注释/字符串、include 正则、文件遍历/写文件）
│   ├── configio.py       规则 JSON 定位/读取/字段校验
│   ├── results.py        结果登记：Results（PASS/FAIL 行 + A/B/C 分类小结）、Checker
│   ├── markdown.py       markdown 表格解析（契约/文档类门禁共用）
│   ├── proc.py           子进程执行、可执行文件查找、cmake 版本/configure 兼容
│   ├── cli.py            Guard 型工具（fake_green/install_export）共享 main 骨架
│   ├── console.py        控制台输出编码安全（GBK 终端不因非本编码字符崩溃）
│   ├── profile.py        项目档案装载（项目事实的唯一入口）
│   ├── selftest.py       --selftest 公共断言收集器（SelfChecks：PASS/FAIL + 退出码）
│   └── profiles/
│       └── cxx14.json    本项目档案（模块清单/目录/测试命名前缀等）
├── config/               规则数据（api_rules / layer_rules / msvc_header_evidence /
│                         tools_audit 可审计例外）
└── *.py                  各门禁入口脚本（CLI 与退出码是对 CTest 的稳定契约）
```

## 工具一览（新测试架构：tests/unit + tests/integration + tests/regression + tests/negative + tests/cxx14）

| 脚本 | 检查 | 常用调用 |
|---|---|---|
| `tools_audit.py` | tools/ 自身质量：CPD 重复代码（jscpd/pmd cpd）+ PMD-lite（函数长度/复杂度/嵌套/裸 except/eval/通配 import/重复函数体/超长行）。CPD 外部工具缺失时显式 SKIP（退出 77，不判失败；`--cpd-missing-ok` 改为 0，供旧 CTest）；工具存在时严格判 FAIL。`--profile tests` 对 `tools/tests` 使用同阈值、无例外 | `--repo . --gate [--profile gate|report|tests] [--cpd-missing-ok] [--selftest]` |
| `test_purity.py` | 测试纯净度（新规范机器化）：R1 只许伞头/模块聚合头、R2 无平台/编译器/标准分支（唯一例外：`#if defined(<能力宏>) && <能力宏>` 精确形态，宏名由 profile `test.purity_capability_guards` 声明）、R3 无系统/平台头、R4 无相对/绝对 include、R5 gtest 纪律（无 main/跳过/恒真断言）、R6 非空测试、R7 负向用例 NEG-EXPECT/NEG-LINE 措辞无关、R8 不引用已删资产。扫描范围含 `tests/unit`、`tests/integration`、`tests/regression`（profile `test.regression_dir`）、`tests/cxx14`（profile `test.std14_dir`，C++14 标准模式目录，同一 R1–R8 纪律、不放宽）与 `tests/negative` | `--repo . --gate [--module m] [--selftest]` |
| `check_contract_refs.py` | 契约覆盖对账：`docs/test-contract/*.md` §1 的 A/B 契约行 ↔ `tests/unit/**`、`tests/integration/**` 的 `// CONTRACT: <stem>:<row>` 标记（未覆盖行/幽灵标记/无 TEST 标记载体均 FAIL）。**刻意不扫** `tests/regression`：回归用例用 `// REGRESSION:` 标记，不参与契约行覆盖统计 | `--repo . [--module m] [--json] [--selftest]` |
| `fake_green_guard.py` | 反假绿：构建目录 CTest 登记集合 ↔ `tests/unit|integration|regression/**/*_test.cpp` 期望集合（源未登记/幽灵登记/infra 门禁未登记均 FAIL；回归目录不是对账盲区；不再做 oracle 真编译）。`tests/cxx14/**` 按构建目录内部 cache `CXX14_STD14_TESTS_ENABLED` **条件对账**（C++14 不支持时源存在但未注册不算漏登记，注册了却未登记/不支持却登记均 FAIL）。`--exclude <TU>` 与 `CXX14_SANITIZER_SAFE=ON` 的注册层排除同步（只排除显式登记项，不掩盖其它未登记） | `--repo . --build-dir <dir> --cxx <c++> --gate [--exclude <TU>] [--no-compile] [--selftest]` |
| `probe_std_deps.py` | S1–S12 标准库依赖/纯净度总扫。S7（`nm -u`）区分真实宿主符号泄漏（`__gnu_cxx`/`_GLIBCXX` 专有扩展，任何平台 FAIL[A]）与 MinGW 宿主 libstdc++ 实现差异（登记 FAIL[C] 未验证、默认不计 FAIL）；`--strict-c` 恢复 C 类计 FAIL | `--repo . [--strict-c] [--selftest]` |
| `run_negative_tests.py` | 负向用例：必须编译失败 + `NEG-EXPECT`/`NEG-LINE`/`NEG-ALLOW-LINE` 规格。编译用 `-c -o <devnull>`（不是 `-fsyntax-only`）：老 GCC（4.4/5.4）的 `-fsyntax-only` 不实例化函数模板体，会把模板体内约束失败误判为 COMPILED | `--repo . --cxx <c++> --jobs N [--gate] [--selftest]` |
| `layer_guard.py` | 头文件分层依赖规则（tools/config/layer_rules.json） | `--repo . --gate` |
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
> 手工用法：`python3 tools/api_guard.py --repo . [--selftest]`。
>
> `api_inventory.py` + `api_diff.py`（API 清单对账）本身是手工工具：
> 需要本机 `clang` 与 `libclang` Python 绑定（`pip install --user libclang`）。
> 用法：
>
> ```bash
> python3 tools/api_inventory.py --repo .            # 提取全部模块的 reference/target 符号 JSON
> python3 tools/api_inventory.py --repo . --module atomic
> python3 tools/api_diff.py --repo .                 # 表格摘要 + 生成 docs/API分析/api-inventory-report.md
> python3 tools/api_diff.py --repo . --module atomic --json
> python3 tools/api_diff.py --repo . --gate          # 门禁模式（未登记顶层 missing FAIL）
> python3 tools/api_diff.py --repo . --gate --strict-extra --strict-mismatch
> python3 tools/api_diff.py --repo . --check-report  # 校验已提交报告不陈旧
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
> PYTHONPATH=<libclang 绑定目录> python3 tools/api_inventory_gate.py --repo . --out-dir <tmp>
> ```
>
> `docs/API分析/api-inventory-report.md` 基线由 **libclang 18.1.1**（`pip install
> libclang==18.1.1`）生成：`clang_getTypeSpelling` 对模板参数的拼写随 libclang 版本
> 变化（如 `_Res` vs `type-parameter-0-0`），换版本后 `--check-report` 会因这类
> 纯拼写差异报陈旧，需用同一 libclang 重生成报告（实质门禁 `--gate` 不受影响）。
> `tools/api_inventory.py` 默认优先加载 libclang 18；可用环境变量
> `CXX14_LIBCLANG=<path>` 显式指定绑定库。
>
> 口径：reference = 仓库内 vendored GCC 6.4 头（C++14 严格面；按模块标准头/文件正则过滤，libstdc++ 扩展名剔除），
> target = `cxx14` 公开头；v1 门禁默认只判**顶层 missing**；`--strict-extra` /
> `--strict-mismatch` 可把顶层 extra / 签名 mismatch 也纳入 FAIL；类成员级
> （继承/using 展开）仅报告。预期差异用 `tools/config/api_inventory.json` 的
> `exempt_missing`/`allowed_extra` 显式登记。生成的 `data/api/*.json` 已被
> `.gitignore` 忽略，报告随仓库提交便于复核。
>
> `api_surface.py` 是 1.0.2 的离线公开面抽取工具（不注册为强制门禁）：复用
> libclang 解析 reference/target，宏用 clang 预处理器 `-dM/-dD`；输出
> `docs/API分析/api-surface/{reference,target}.csv`、分模块 Markdown 和摘要。
> 用法：`python3 tools/api_surface.py --repo . --surface all --selftest`。
>
> 门禁注册：`api_inventory_guard`（INFRA 组）跑 `tools/api_inventory_gate.py`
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

`type_traits` 模块的**标准版本分支**（platform 层 `#if __cplusplus >= 201103L`；
旧 MSVC 配合 `_MSVC_LANG`）只在 C++14 标准模式下编译时生效，其测试单独放在
`tests/cxx14/`（源文件级 `-std=c++14` 覆盖全局 `-std=c++98`；旧编译器自动不注册）。
门禁侧需要知道的项目事实全部在 `tools/gate/profiles/cxx14.json`：

```json
"test": {
  "std14_dir": "tests/cxx14",
  "std14_cache_option": "CXX14_STD14_TESTS_ENABLED",
  "std14_labels": ["cxx14_public", "cxx14_std14"]
}
```

- `std14_dir`：`test_purity.py` 纳入扫描（R1–R8 同一纪律，**不因目录放宽规则**；
  标准档自检由 CMake 注入 `CXX14_TEST_STD_LEVEL`，测试源码不写
  `__cplusplus`/`_MSVC_LANG` 探测宏）；`fake_green_guard.py` 纳入条件对账。
- `std14_cache_option`：CMake 在 `tests/CMakeLists.txt` 给出的注册决策（INTERNAL
  cache），fake_green 据此决定是否要求 `tests/cxx14/**` 的源必须一对一登记。
- `std14_labels`：注册标签（`cxx14_public` 让覆盖率构建收进这些 TU）。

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
   `python3 tools/tools_audit.py --repo . --gate`；CPD 优先用外部 `jscpd`
   （缺失时 `pmd cpd`，都缺失显式 SKIP 不算 PASS），PMD-lite 阈值
   （函数 >80 行 / 复杂度 >12 / 嵌套 >4 / 行长 >100）对修订文件硬性生效；
   存量超标工具只能在 `tools/config/tools_audit.json` 按「文件+规则」登记
   可审计例外并写理由。

## 其他项目复用

1. 复制 `tools/gate/` 与需要的入口脚本；
2. 写一份 `tools/gate/profiles/<你的项目>.json`（参考 `cxx14.json`：
   `package`、`modules`、`umbrella`、`contract_dir`、`test.*` 等）；
3. 运行前设 `CXXGATE_PROFILE=<你的项目>`（或支持 `--profile` 的工具直接传入）。
   `config/` 下的规则 JSON 按各自工具语义重写（`--rules` 可显式指定）。
