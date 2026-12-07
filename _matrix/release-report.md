# 发布面验收报告（task-54 子项：安装+消费者 / 示例双模式 / 打包器）

- 分支/工作树：`_wt/rev-build-release`，`fix/release`（基于 main `906fb32`）；提交见 §8（**未 push**，lead 统一推送）
- 环境：Ubuntu 22.04；CMake 4.2.3；gcc 15.2.0 / gcc 11.4.0 / clang 22.1.2；Python 3.10
- 结论：**通过**。全量 343/343、run_all 14/14、安装树契约、消费者矩阵 15/15、示例双模式与集成示例全绿；
  过程中发现并修复 1 个**发布阻断缺陷**（§5，`da3c9f1`）。

## 1. 全量回归

| 项 | 命令 | 结果 |
|---|---|---|
| configure | `cmake -S . -B _rel/build -DCMAKE_BUILD_TYPE=Release -DCXX14_ENABLE_INFRA_TESTS=ON` | rc=0 |
| build | `cmake --build _rel/build -j2` | rc=0，**0 warning** |
| ctest | `ctest --test-dir _rel/build -j2` | **343/343 PASS，0 failed**（含 infra 单列） |
| 门禁 | `python3 tools/guards/run_all.py --repo .` | **14/14 PASS，违规 0** |

## 2. 安装包（`_rel/prefix`）

`cmake --install _rel/build --prefix _rel/prefix` → rc=0。

| 检查 | 结果 |
|---|---|
| `include/` 文件 | 181 个，全部 `.hpp`；**0** 个非头文件（无 CMakeLists.txt / README.md 混入） |
| 库 | `lib/libcxx14_smart_ptr.a`（版本 TU + header-only 主体） |
| CMake 包 | `lib/cmake/cxx14/{cxx14-config,cxx14-config-version,cxx14Targets,cxx14Targets-release}.cmake` |
| 版本文件 | `PACKAGE_VERSION "8.1.0"`；`find_package(cxx14 8.1.0 REQUIRED)` 真解析（§3） |
| 许可 | `share/cxx14/{COPYING3,COPYING.RUNTIME,LICENSE}` |
| `.pc` 污染 | 0 个（无 pkg-config 文件） |
| 与 `docs/source-distribution.md` 一致性 | 一致：§2 安装包契约逐项成立；§3 "打包器只搬 `cmake --install` 产物、不要直接 copy `include/`" 得到验证（直接 copy 会带入 19 个 CMakeLists + 2 个 README——本安装树已排除） |

## 3. 安装包消费者矩阵（C++98/11/14/17/20 × 3 编译器 × -Werror）

消费者工程只用安装包：`find_package(cxx14 8.1.0 REQUIRED CONFIG)` +
`target_link_libraries(app PRIVATE cxx14::cxx14)`，include 全部 17 个模块聚合头并
真实运行（smart_ptr/container/bitset/tuple/chrono/algorithm/concurrency/version…）。

命令模板（脚本 `_rel/consumer/run_matrix.sh`）：
```
cmake -S _rel/consumer -B b -DCMAKE_PREFIX_PATH=_rel/prefix \
  -DCMAKE_CXX_COMPILER=<g++|g++-11|clang++-22> \
  -DCMAKE_CXX_FLAGS="-std=c++<98|11|14|17|20> -Wall -Wextra -Werror -pedantic"
cmake --build b && ./b/consumer
```

| 编译器 \ 标准 | C++98 | C++11 | C++14 | C++17 | C++20 |
|---|---|---|---|---|---|
| gcc 15.2 | PASS | PASS | PASS | PASS | PASS |
| gcc 11.4 | PASS | PASS | PASS | PASS | PASS |
| clang 22.1 | PASS | PASS | PASS | PASS | PASS |

**15/15 PASS，0 warning**（`-Werror` 下 0 告警；每组合 `CONSUMER_OK cxx14=8.1.0 modules=17`）。

## 4. 示例双模式（example/taskforge）

| 模式 | 命令 | 结果 |
|---|---|---|
| 独立·std 别名（基线） | `cmake -S example/taskforge -B _rel/tf-std -DCMAKE_BUILD_TYPE=Release` + build + ctest | build rc=0，**0 warning**；ctest **5/5 PASS** |
| 独立·cxx14 库 | `... -B _rel/tf-cxx14 -DTASKFORGE_USE_CXX14_LIB=ON -DTASKFORGE_CXX14_ROOT=<repo>` | build rc=0，**0 warning**；ctest **5/5 PASS**（修复 §5 前为 BUILD-FAIL） |
| 顶层集成 | `cmake -S . -B _rel/build-examples -DCXX14_BUILD_EXAMPLES=ON -DBUILD_TESTING=ON` + `ctest -L cxx14_examples` | build rc=0，**0 warning**；ctest **5/5 PASS** |

## 5. 发现并修复的发布阻断缺陷（`da3c9f1`）

**现象**：taskforge 示例 cxx14 模式/顶层示例构建失败：
```
include/cxx14/concurrency/future.hpp:1187: error: no match for call to
  '(cxx14::detail::smart_ptr::_Ref_arg<taskforge::{anonymous}::FunctionTask>) ()'
```
**根因**：memory 修复 HUNT-MEMORY-REF-001（task-33）在 `allocate_shared`/`make_shared`
的 1 元重载中对**所有**非 const 左值实参包 `_Ref_arg`；`packaged_task` 的
`template<typename _Fn> explicit packaged_task(const _Fn&)` 会把 `_Ref_arg<F>`
当作 functor 存下并在 `_Task_functor::_M_call` 中调用它 → hard error。
`std::packaged_task`（C++14）按 `decay<F>` 拷贝，不会出现该形态。

**最小 repro**（安装包头，修复前 FAIL / 修复后 PASS）：
```cpp
struct F { typedef void result_type; void operator()() const {} };
F f;
cxx14::make_shared<cxx14::packaged_task<void()> >(f);   // 非 const 左值
```

**修复**（`include/cxx14/smart_ptr/shared_ptr.hpp`，2 个重载）：
```cpp
&& !cxx14::is_constructible<_Tp, const _A1&>::value
```
仅当目标构造函数**只能**由非 const 左值引用构造（`T(int&)`，HUNT-MEMORY-REF-001
的原始目标）时才走 `_Ref_arg` 承载；目标同时可由 `const _A1&` 构造时保持原
const& 语义（packaged_task 等）。

**回归**：最小 repro FAIL→PASS；全量 343/343、0 warning；memory 构造引用测试
（`memory_construct_ref_test`）随全量通过；示例双模式/集成示例全绿（§4）。

## 6. 失败清单 / 已知边界

- 本报告范围内：**修复后 0 失败**（修复前唯一失败项即 §5，已消除）。
- 打包器注意：仓库无 `single_include/` 产物（结构评审 P2-7，v9 规划），与
  `docs/source-distribution.md` §3 一致；32 位 i386 的 `-latomic` 消费者提示见
  README「32 位 / i386 目标」。
- 本报告未覆盖平台矩阵部分（6 平台 × 编译器 × 优化/位数由 lead 汇总的矩阵报告覆盖）。

## 7. 复现命令

```
cmake -S . -B _rel/build -DCMAKE_BUILD_TYPE=Release -DCXX14_ENABLE_INFRA_TESTS=ON
cmake --build _rel/build -j2
ctest --test-dir _rel/build -j2
cmake --install _rel/build --prefix _rel/prefix
bash _rel/consumer/run_matrix.sh _rel/prefix _rel/consumer-out2   # 15 组合
cmake -S example/taskforge -B _rel/tf-std && cmake --build _rel/tf-std -j2
ctest --test-dir _rel/tf-std --output-on-failure
cmake -S example/taskforge -B _rel/tf-cxx14 -DTASKFORGE_USE_CXX14_LIB=ON -DTASKFORGE_CXX14_ROOT="$PWD"
cmake --build _rel/tf-cxx14 -j2 && ctest --test-dir _rel/tf-cxx14 --output-on-failure
cmake -S . -B _rel/build-examples -DCXX14_BUILD_EXAMPLES=ON -DBUILD_TESTING=ON
cmake --build _rel/build-examples -j2
ctest --test-dir _rel/build-examples -L cxx14_examples --output-on-failure
python3 tools/guards/run_all.py --repo .
```

## 8. 提交清单（`fix/release`，基于 main 906fb32，未 push）

| 提交 | 内容 |
|---|---|
| `da3c9f1` | `fix(smart_ptr): 工厂 1 元引用转发仅对必须非 const 左值引用的目标生效`（§5） |
| 本文件所在提交 | `test(release): 发布面验收报告 + `_rel/` 忽略` |
