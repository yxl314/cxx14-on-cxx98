# tools/ —— 门禁（gate）工具框架

本目录是仓库的机器门禁集合：全部为 **Python 3 纯标准库** 脚本，可由 CTest
直接调用（`tests/CMakeLists.txt`），也可单独手工运行。

## 目录结构

```
tools/
├── gate/                 共享框架层（通用，零项目专有名词）
│   ├── layout.py         仓库布局定位（新布局 include/<pkg>、旧布局 src/include/<pkg>）
│   ├── source.py         源码文本处理（strip 注释/字符串、include 正则、文件遍历）
│   ├── configio.py       规则 JSON 定位/读取/字段校验
│   ├── results.py        结果登记：Results（PASS/FAIL 行 + A/B/C 分类小结）、Checker
│   ├── markdown.py       markdown 表格解析（契约/文档类门禁共用）
│   ├── proc.py           子进程执行、可执行文件查找、cmake 版本/configure 兼容
│   ├── cli.py            Guard 型工具（fake_green/install_export）共享 main 骨架
│   ├── profile.py        项目档案装载（项目事实的唯一入口）
│   └── profiles/
│       └── cxx14.json    本项目档案（模块清单/目录/测试命名前缀等）
├── config/               规则数据（api_rules / layer_rules / msvc_header_evidence）
└── *.py                  各门禁入口脚本（CLI 与退出码是对 CTest 的稳定契约）
```

## 工具一览

| 脚本 | 检查 | 常用调用 |
|---|---|---|
| `probe_std_deps.py` | S1–S12 标准库依赖/纯净度总扫 | `--repo . [--strict-c] [--selftest]` |
| `run_negative_tests.py` | 负向用例：必须编译失败 + `NEG-EXPECT`/`NEG-LINE`/`NEG-ALLOW-LINE` 规格 | `--repo . --cxx <c++> --jobs N [--gate] [--selftest]` |
| `test_purity.py` | 测试纯净度：黑盒/反恒真断言/无自带 main/无运行时跳过/无相对 include | `--repo . --gate [--selftest]` |
| `layer_guard.py` | 头文件分层依赖规则（tools/config/layer_rules.json） | `--repo . --gate` |
| `platform_guard.py` | 平台层 owner/宏/后端矩阵 | `--repo . --gate` |
| `api_guard.py` | 底层 API 调用层（clang-query AST 规则） | `--repo .` |
| `check_layout.py` | 公开面两级布局（伞头→模块聚合头→细头） | `--repo .` / `--selftest` |
| `check_test_includes.py` | 测试只允许包含伞头/模块聚合头 | `--repo .` |
| `conformance_guard.py` | 契约行 ↔ 编译期探针/负向用例配对 | `--repo . --gate` |
| `check_contract_refs.py` | 契约表占位符/引用/计数一致性 | `--repo .` |
| `coverage_report.py` | 公开接口行/分支覆盖率报表与 100% 门禁 | `--repo . --build-dir <cov>` |
| `fake_green_guard.py` | 反假绿：ctest 登记数 ↔ 测试源对账 + oracle 真编译 | `--repo . --gate` |
| `install_export_guard.py` | install/export 包端到端（下游 find_package 真编译） | `--repo . --gate` |
| `gate_skip.py` | 显式 SKIP 占位（固定退出 77 = CTest SKIP） | `--reason ... --gate <id>` |

退出码约定：`0` 通过 / `1` 违规 / `2` 用法或环境错误 / `77` 显式跳过。

## 设计约定（新增/修改工具时遵守）

1. **共享逻辑进 `gate/`，项目事实进 `gate/profiles/<name>.json`**。
   `gate/` 包内不允许出现项目专有字符串；模块清单、包名、目录名、测试命名
   前缀等一律 `profile.load()` 读取（环境变量 `CXXGATE_PROFILE` 或
   `--profile` 可切换）。
2. **单一实现口径**：去注释/字符串（`strip_code`）、PASS/FAIL 与 A/B/C 小结
   （`results.Results`）、markdown 表格（`markdown.split_cells`/`iter_tables`）、
   子进程（`proc.run`）只允许包内一份实现，禁止脚本内复制。
3. **仓库定位**统一走 `gate.layout.resolve_repo`（同时支持新旧布局）。
4. 每个工具保留 `--selftest`（合成树自证正/反例），入口脚本的 CLI 参数与
   退出码是对外契约，不得随意变更。

## 其他项目复用

1. 复制 `tools/gate/` 与需要的入口脚本；
2. 写一份 `tools/gate/profiles/<你的项目>.json`（参考 `cxx14.json`：
   `package`、`modules`、`umbrella`、`contract_dir`、`test.*` 等）；
3. 运行前设 `CXXGATE_PROFILE=<你的项目>`（或支持 `--profile` 的工具直接传入）。
   `config/` 下的规则 JSON 按各自工具语义重写（`--rules` 可显式指定）。
