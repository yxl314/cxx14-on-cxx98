# 贡献指南（Contributing）

感谢参与 **cxx14_on_cxx98**（纯 C++98 语法提供 C++14 标准库子集，header-only）。
本仓库是"逐行改造"型项目：所有实现源自 GCC 6.4 libstdc++，以 C++98 语法重写，
**禁止**使用 C++11 及以后语法（语言层）、`<bits/*>`、`_GLIBCXX_*` 与
`__gnu_cxx::*` 内部实现。

## 1. 环境要求（硬约束）

| 项 | 要求 |
|---|---|
| C++ 标准 | **仅 C++98**（`-std=c++98` 编译通过；C++11/14/17/20 编译器可包含本库，语义仍为 C++98） |
| CMake | **≥ 2.8.12**（el6 现场；5 版本矩阵见 CI） |
| 编译器 | g++ 4.4.7 / 5.4 / 11 / 15、clang++、MSVC（`/utf-8 /EHsc /std:c++14`） |
| Python | 3.x（仅门禁/探针脚本使用） |

## 2. 快速开始

```bash
# 构建 + 全量测试（375 项：public 319 + integration 11 + infra 45；
# 默认构建 330 项 = 319 + 11；-DCXX14_ENABLE_COVERAGE=ON 为 376（+1 覆盖率门禁）；
# -DCXX14_BUILD_EXAMPLES=ON 再 +5 = 380）
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DCXX14_ENABLE_INFRA_TESTS=ON
cmake --build build -j2
ctest --test-dir build -j2 --output-on-failure

# 只跑公开集
ctest --test-dir build -L cxx14_public

# 门禁（零容忍，不可放行）
python3 tools/guards/run_all.py --repo .
```

## 3. 代码风格

- 权威格式配置：`config/clang-format`（GNU 基础、2 空格、80 列）；
  `clang-format -i --style=file:config/clang-format <file>` 后提交。
- 每行 ≤80 列；注释写"为什么"，公开头写"契约"（见 `docs/test-contract/`）。
- 头文件 guard 用 `CXX14_<PATH>_HPP` 形式（**禁止** `_CXX14_*` 保留标识符）。
- 公开头只允许包含伞头/模块聚合头（`check_layout.py` L6）；实现细节放
  `include/cxx14/detail/`（跨模块共享实现放 `detail/platform/support/` 或顶层
  `detail/<module>/`）。

## 4. 提交规范

- Conventional Commits：`feat|fix|refactor|test|docs|build|ci|chore(scope): 摘要`，
  摘要用中文动词短语，正文写"事实—验证—影响面"。
- 每个提交必须可独立构建：`cmake --build build -j2` 0 warning、相关 ctest 通过。
- 禁止提交构建产物（`build*/`、`*.o`、`*.a` 已 gitignore）。
- 禁止 git push --force 到 `main`；禁止移动已发布 tag（`docs/VERSIONING.md` §3）。

## 5. PR 检查单

- [ ] `ctest` 375/375 PASS（`-DCXX14_ENABLE_INFRA_TESTS=ON`；默认构建 330/330；或说明改动范围与理由）
- [ ] `python3 tools/guards/run_all.py --repo .` 16/16 PASS、违规 0
- [ ] 新增公开 API：同步 `docs/test-contract/<module>.md` 契约（A/B/C/D 分类）
  + 负向用例（`tests/negative/`，`NEG-EXPECT` 正则）
- [ ] 新增模块：`include/cxx14/<module>/` 目录 + 聚合头 + `CMakeLists.txt` +
  `tests/unit/<module>/`（见 `tests/README.md`）
- [ ] 0 warning（`-Wall -Wextra -pedantic`，MSVC `/W4`）
- [ ] 未引入 allowlist/baseline/skip 等放行机制（项目宪法禁止）
- [ ] 文档同步：README / `docs/` 中受影响计数与路径

## 6. 行为准则

参与本项目即表示同意遵守 [CODE_OF_CONDUCT.md](CODE_OF_CONDUCT.md)；
安全相关问题请按 [SECURITY.md](SECURITY.md) 私下报告。
