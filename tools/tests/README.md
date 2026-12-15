# tools/tests

`tools/` 的 pytest 测试套件。

## 目录

- `unit/`：直接导入 `tools/*.py`、`tools/gate/`、`tools/api_surface_lib/`，单函数/单规则级测试。
- `integration/`：通过 CLI / CTest 风格入口执行完整门禁，使用临时仓库 fixture。
- `fixtures/`：合成仓库/测试数据。

## 运行

```bash
python3 -m pytest tools/tests -q
python3 -m pytest tools/tests \
  --cov=tools --cov-branch --cov-report=term-missing \
  --cov-config=tools/tests/coverage.ini --cov-fail-under=100
```

覆盖口径：`tools/` 下所有 Python 源（不含 `tools/tests/`）；要求公开接口行覆盖与分支覆盖 100%。

当前基线：**1179 个测试**，`6732` statements / `2686` branches，行/分支均 **100%**。

## 约定

- 不修改 `include/`、`src/`、`tests/` 的库语义；工具测试只使用临时目录。
- 外部依赖（clang/clang-query/lcov/jscpd/pmd/cmake）用 monkeypatch/fake executable 隔离；
  需要真实工具的测试放 `integration/` 并显式标记 `@pytest.mark.external`。
- 每个测试文件归属一个工具的职责范围，避免跨文件共享可变全局状态。
