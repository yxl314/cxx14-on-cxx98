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
   由 `tools/check_test_includes.py`（CTest `test_include_guard`）机器校验；
   `integration/composite/cross/` 的故意包含 detail 头的编译失败探针是唯一例外。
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
