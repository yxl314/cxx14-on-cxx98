# 测试布局与约定

本目录的运行时测试统一使用 **GoogleTest 1.8.1**（`src/third_party/googletest`，
最后一个支持 C++98 的版本），由 CMake 编译、CTest 逐文件驱动。

```
src/tests/
├── unit/<模块>/*_test.cpp           单元测试：只针对一个模块的公开 API
├── integration/<模块>/*_test.cpp    集成测试：模块组合/跨模块行为
│   ├── composite/*_test.cpp         复合场景（平台、资源、标准库互操作等）
│   ├── composite/cross/             多 TU / ODR / 编译成功或失败对抗探针（非 gtest，保原语义）
│   └── <模块>/*_cxx14_diff_test.cpp C++14 差分对照（开发机 C++14 构建，不进 C++98/el6）
├── negative/                        必须编译失败的负向用例（negative_tests gate）
├── gcc/fail_lib_repros/             GCC 6.4 库差异最小回归用例（真实测试；infra 启用后注册为 ctest，失败即库缺陷）
├── win32/、msvc/                    Windows 平台专属独立测试/兼容层（不进 Linux CMake 发现）
└── unit/smoke/gtest_smoke_test.cpp  框架自检
```

## 硬性约定

1. **包含粒度**：测试只允许
   `#include <cxx14/cxx14.hpp>`（伞头）或
   `#include <cxx14/<模块>/<模块>.hpp>`（模块聚合头）；
   **禁止**更细的 `<cxx14/<模块>/<细头>.hpp>` 与 `<cxx14/detail/...>`。
   由 `tools/check_test_includes.py`（CTest `test_include_guard`）机器校验，**禁止任何例外**；
   历史 detail 例外（`integration/composite/cross/repro_ext_shim_first`）已随该 detail 测试删除而
   取消，不得再以“已知例外/白名单”放行。
2. 每个 `*_test.cpp` 是一个独立 CTest 用例；测试内部写一个或多个 `TEST()`。
3. C++98 口径：测试 TU 用 `-std=c++98`，库只暴露 C++98 可表达接口；C++14 差分
   文件必须命名为 `*_cxx14_diff_test.cpp`，由 CMake 单独设 `CXX_STANDARD 14`。
4. 不依赖 sleep 作同步：并发用例用 mutex/condvar/atomic 握手；timeout 只作 hang guard。
5. 负向用例保留 `NEG-EXPECT`/`NEG-LINE` 注解，由 `src/tools/run_negative_tests.py`
   驱动，不做 gtest 化（必须编译失败）。

## 本地验证

```bash
cmake -S . -B build && cmake --build build -j
ctest --test-dir build --output-on-failure
```

C++14 差分用例如本机编译器不支持 C++14 会被 CMake 直接拒绝；C++98 门禁不包含它们。

## 验证口径（零容忍整改期，非当前基线）

> 仓库当前处于零容忍整改期：白名单/allowlist/跳过/已知差异/detail 例外等放行机制已全部删除，
> 不存在“可放过”的测试或例外；历史测试/门禁 PASS 数字仅作历史证据，不得引用为“已通过/可放行”。
> 当前门禁在违规清零前应 FAIL，测试与 92+2 组矩阵尚未按当前基线重跑；验证结论以当前 main 重跑为准。
> 统一历史口径见 [`docs/历史文档索引.md`](../../docs/历史文档索引.md)。

## 测试范围与 detail 依赖审计（零容忍）

机器校验（三条，基线实测全部 PASS）：

```bash
python3 src/tools/check_layout.py --repo src
python3 src/tools/check_test_includes.py --repo src
python3 src/tools/test_scope_matrix.py --repo src --gate
```

- `check_layout`：两级公开面（伞头 → 18 模块聚合头 → 细头/detail）完整，PASS；
- `check_test_includes`：375 条测试 include 全部是伞头或模块聚合头，
  0 条细粒度/detail include、0 个 detail 测试目录，PASS；
- `test_scope_matrix --gate`：91 个公开测试源映射到 18 个公开模块（每个模块 ≥1），
  84 个 C++98 矩阵用例 + 7 个 `*_cxx14_diff` 差分用例；无 detail 测试、
  无未分类目录、无未注册公开测试，PASS。

本轮清理的真实缺口（均属测试层，无库代码改动）：

1. 删除“运行时跳过 = 通过”路径：
   - `unit/atomic/atomic_std_diff_test.cpp` 在 C++98 档原来打印 SKIP 并返回 0，
     在 C++98 矩阵里等于一条从未执行的 PASS；现改为对 `cxx14::atomic` 默认
     操作的确定性语义断言（C++11+ 档继续做与真实 `std::atomic` 的逐项差分）。
   - `unit/move/move_exception_test.cpp`、`unit/move/move_align_test.cpp` 的
     SKIP 分支改为“缺能力即显式构建失败”，不再静默跳过。
2. 负向用例 `negative/neg_move_swap_refmember.cpp` 的说明文字曾被误识别为第二个
   `// NEG-LINE` 标记，导致出错行扫描位置漂移；`run_negative_tests.py` 现强制
   `NEG-LINE` 唯一（多标记 = MISCONFIG），用例注释同步修正。
3. 删除已不存在的“测试白名单/豁免”口径注释（`atomic_futex_test`、
   `concurrency_gthread_test` 等）；历史 `*_skip_adapted_test.cpp` 更名为
   `*_adapted_test.cpp`（测试本身从不跳过，只是 GCC 6.4 原生用例的 C++98 改写）。
4. `test_scope_matrix.py` 加固：公开模块目录只允许顶层 `*_test.cpp`（子目录/其它
   文件即 FAIL，防未注册测试资产）、每个公开测试源必须有 `TEST()/TEST_F()` 且不得
   自带 `main()`（防空测试假绿）、不得打印运行时跳过文案。

边界（Windows 专属测试资产，不在 Linux/公开矩阵口径内）：

- `src/tests/msvc/`（`pthread.h` / `sys/time.h` 兼容层 + 4 个 standalone 自测）与
  `src/tests/win32/`（`win32_thread_test.cpp` + bat）是平台专属、不进 Linux CMake
  发现；`win32-emulation` 单列标记与真实执行已接入（CMake 标签 `cxx14_win32_emulation`，
  矩阵 native 76 / emulation 10，`public_matrix_pass` 只算 native），
  emulation 结果**不得**计入 POSIX/公开模块矩阵通过数。
- 包含粒度以公开头为准：不存在 detail 目录/detail include。个别模块测试经公开
  聚合头传递使用 detail 符号做白盒断言（如 `atomic_futex` / `concurrency_gthread`），
  不构成 detail 测试资产，也不作为独立矩阵项。

