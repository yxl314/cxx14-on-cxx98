# gates/common/tests

`gates/` 的 pytest 测试套件。

## 目录

- `unit/`：直接导入 `gates/<module>/*.py`、`gates/common/gate/`、`gates/header_invocation/api_surface_lib/`，单函数/单规则级测试。
- `integration/`：通过 CLI / CTest 风格入口执行完整门禁，使用临时仓库 fixture。
- `support.py`：跨文件共享 helper（工具源码加载、`__main__` 执行、合成文件/JSON 写出、
  CLI selftest 断言），测试文件只 import，不再各抄一份 `_load_tool`/`_write`。
- `clang_fixture.py`：共享 fake libclang 对象；单元测试直接 import，
  `integration/test_api_inventory_cli.py` 把同一份源码写进临时 `clang/cindex.py`。

## 运行

```bash
python3 -m pytest gates/common/tests -q
python3 -m pytest gates/common/tests \
  --cov=gates --cov-branch --cov-report=term-missing \
  --cov-config=gates/common/tests/coverage.ini --cov-fail-under=100
python3 gates/common/tools_audit.py --repo . --profile tests --gate
```

覆盖口径：`gates/` 下所有 Python 源（不含 `gates/common/tests/`）；要求公开接口行覆盖与分支覆盖 100%。

当前基线：**1316 个测试**，`7940` statements / `2960` branches，行/分支均 **100%**。

此外测试代码本身与生产工具使用同一套 PMD/CPD 阈值（见下），由
`tools_audit --profile tests --gate` 门禁固化；CTest 为 `tools_tests_audit_guard`。

## 约定

- 不修改 `include/`、`src/`、`tests/` 的库语义；工具测试只使用临时目录。
- 外部依赖（clang/clang-query/lcov/jscpd/pmd/cmake）用 monkeypatch/fake executable 隔离；
  需要真实工具的测试放 `integration/` 并显式标记 `@pytest.mark.external`。
- 每个测试文件归属一个工具的职责范围，避免跨文件共享可变全局状态。
- 测试代码自身也须落到生产工具阈值内：函数 ≤80 行、复杂度 ≤12、嵌套 ≤4、
  行长 ≤100，且无 `eval()`/`exec()`、裸 `except:`、通配 import、跨文件同体函数；
  jscpd（`min-lines=8, min-tokens=100`）对 `gates/common/tests` 0 重复块。
  共享样板只能进 `support.py` / `clang_fixture.py`，不得复制粘贴；不得靠例外或
  `# noqa` / `# pragma` 变绿。
- 内部包（`gates/common/gate`、`gates/header_invocation/api_surface_lib`）严格遵守最小暴露：`__all__` 精确受控、
  包初始化不 import/re-export 实现模块；对仓库外部的唯一契约是入口脚本的 CLI。
  边界由 `unit/test_package_exposure.py` 固化，新增公开导出必须同步修改该文件的登记表。
