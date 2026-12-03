# 测试布局与约定

本目录的运行时测试以 **GoogleTest 1.8.1**（`src/third_party/googletest`，最后一个支持
C++98 的版本）为主，由 CMake 编译、CTest 逐文件驱动；负向用例、`composite/cross` 对抗探针、
`gcc/fail_lib_repros`、`win32/`、`msvc/` 等按各自约定保留非 gtest 形态。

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
   文件必须命名为 `*_cxx14_diff_test.cpp`，仅在现代 CMake 且编译器支持 `cxx_std_14`
   时由 CMake 注册；旧 CMake/编译器直接跳过，不进入 C++98 门禁。
4. 不依赖 sleep 作同步：并发用例用 mutex/condvar/atomic 握手；timeout 只作 hang guard。
5. 负向用例保留 `NEG-EXPECT`/`NEG-LINE` 注解，由 `src/tools/run_negative_tests.py`
   驱动，不做 gtest 化（必须编译失败）。

## 本地验证

```bash
mkdir -p build && cd build
cmake ..
cmake --build . -j
ctest --output-on-failure
```

CMake 最低版本 **2.8.12**；老 CMake 不支持 `cmake -S/-B`，必须使用上面的 `cmake ..` 写法。
C++14 差分用例在旧 CMake 或编译器不支持 C++14 时由 CMake 跳过注册；C++98 门禁不包含它们。

## 验证口径（最终验收后）

> 当前 main 已完成全设备有效矩阵 **96/96 PASS**（每组 86/86，C++98 用例）
> 与 Win11 MSVC 独立 2 组 **172/172**；POSIX `run_all.py` 为 **PASS 8 / FAIL 1**，
> 唯一 FAIL 是 `api_guard` 的 Windows 专属规则在 POSIX 上“未覆盖”（跨平台正确判定），
> Windows 真机 PASS、违规 0、未覆盖 0。无 allowlist/baseline/waiver。
> 当前 `docs/` 只保留差分、兼容分析、模拟分析三类文档；历史报告/证据可在 git 历史中查阅。

## 测试范围与 detail 依赖审计（零容忍）

机器校验（三条，基线实测全部 PASS）：

```bash
python3 src/tools/check_layout.py --repo src
python3 src/tools/check_test_includes.py --repo src
python3 src/tools/test_scope_matrix.py --repo src --gate
```

- `check_layout`：两级公开面完整（伞头 → 17 个模块聚合头 / 18 个聚合入口 → 细头/detail），PASS；
- `check_test_includes`：377 条测试 include 全部是伞头或模块聚合头，
  0 条细粒度/detail include、0 个 detail 测试目录，PASS；
- `test_scope_matrix --gate`：93 个公开测试源映射到 18 个公开模块（每个模块 ≥1），
  86 个 C++98 矩阵用例 + 7 个 `*_cxx14_diff` 差分用例；无 detail 测试、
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


el6（CentOS 6.10）最终矩阵已完成 **16/16 PASS**（C++98 口径；C++14 差分在 el6 跳过）；
el6 门禁入口仍为 `src/tools/el6_ci.py`，历史结果仅作追溯，当前结论以最终矩阵/门禁报告为准。
