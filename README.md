# cxx14_on_cxx98 —— 纯 C++98 的 C++14 标准库子集（标准模块化布局）

把 GCC 6.4 libstdc++ 的 C++14 设施**逐条改造**成纯 C++98，并配套自研基础模块：
构建与运行只需要一个支持 **C++98** 的编译器，不需要 C++11 及以上标准，也不依赖
libstdc++ 内部头文件（不使用 `<bits/*>`、`_GLIBCXX_*`、`__gnu_cxx::*`）。

- **17 个公开模块**：`type_traits`、`move`、`variadic`、`atomic`、`smart_ptr`、
  `container`、`iterator`、`algorithm`、`functional`、`concurrency`、`tuple`、
  `chrono`、`error`、`bitset`、`typeindex`、`utility`、`memory`；
- **两级公开面**：伞头 `<cxx14/cxx14.hpp>` → 模块聚合头 `<cxx14/<module>/<module>.hpp>`
  → 模块细头 / `detail/` 内部实现（不承诺兼容）；
- **诚实降级口径**：A（可等价实现）/ B（带边界提供）/ C（不可诚实模拟 → 不提供）/
  D（已废弃 → 不提供）逐条登记，C/D 类由负向测试固化「真的没有」。

## 目录布局（标准模块化）

目录即模块：每个模块目录自带 `CMakeLists.txt`，顶层只做聚合；测试只有一个
`tests/CMakeLists.txt`。

```text
cxx14-on-cxx98/
├── CMakeLists.txt                 顶层入口：版本/选项/子目录/install-export
├── cmake/                         构建助手（compat / module / install / 包配置模板）
├── include/
│   ├── CMakeLists.txt             公开头树聚合（add_subdirectory 各模块）
│   └── cxx14/
│       ├── cxx14.hpp              伞头（唯一推荐入口）
│       ├── version.hpp            版本标识（CMake 版本号事实源）
│       ├── <module>/              17 个公开模块：<module>.hpp + 细头 + CMakeLists.txt
│       └── detail/                内部实现层（平台/ABI/编译器适配；带 CMakeLists.txt）
├── src/                           库实现（header-only 主体 + 唯一 TU libs.cpp）
│   ├── CMakeLists.txt             库目标 cxx14_smart_ptr（导出名 cxx14::cxx14）
│   └── libs.cpp
├── tests/                         全部测试与门禁（唯一 tests/CMakeLists.txt）
│   ├── unit/<module>/             单元测试（GLOB 自动注册；oracle/ 双标准差分）
│   ├── integration/               集成/复合测试（phase2、composite、cross 探针）
│   ├── negative/<module>/         「必须编译失败」负向用例
│   ├── gcc/fail_lib_repros/       GCC 6.4 缺陷最小复现
│   ├── msvc/  win32/              平台专用资产
│   └── README.md
├── third_party/                   vendored：googletest 1.8.1、GCC 6.4 基线/参考/测试集
├── tools/                         门禁/探针/矩阵脚本（Python，无编译依赖）
├── config/                        cxx_tools 配置（ci / audit / standardize）
├── example/taskforge/             完整业务示例（同一份源码支持 C++14 std 与 C++98 cxx14 双构建）
├── docs/                          API 差分/模拟分析、兼容说明、测试规范、契约文档
├── COPYING3 / COPYING.RUNTIME / LICENSE   再分发许可（GPLv3 + GCC RLE）
```

## 包含方式（两级公开面）

```cpp statement
#include <cxx14/cxx14.hpp>                // 伞头：推荐入口（全部模块）

// 按模块只包含模块聚合头（任意顺序、单头自足）：
#include <cxx14/smart_ptr/smart_ptr.hpp>  // 智能指针（自动引入前置模块）
#include <cxx14/container/container.hpp>
#include <cxx14/type_traits/type_traits.hpp>
```

**不要**直接包含细头（如 `<cxx14/container/vector.hpp>`）或 `detail/` 实现头——
它们不承诺兼容；该纪律由 `tools/check_layout.py`（ctest 用例 `layout_guard`）
机器校验。测试自身同样只允许包含伞头/模块聚合头（`test_include_guard`）。

## 模块

| 模块 | 公开头 | 内容 |
|---|---|---|
| `type_traits` | `type_traits/type_traits.hpp` | 类别/变换/关系/常量 trait、`declval`、静态断言（优先编译器内建、无内建回退近似） |
| `move` | `move/move.hpp` | `tag<T>` 调用点标记、`rvalue<T>` 持有式载体、`move`/`fwd`/`swap`/`exchange`/`move_if_noexcept` |
| `variadic` | `variadic/variadic.hpp` | `typelist` 算法、`variadic::construct`（0~8 元）、`CXX14_TYPELIST(...)` 宏 |
| `atomic` | `atomic/atomic.hpp` | `atomic<T>`/`atomic_flag`/`memory_order`/自旋锁（后端 `__atomic_*`→`__sync_*`→锁自动降级） |
| `smart_ptr` | `smart_ptr/smart_ptr.hpp` | `unique_ptr`/`shared_ptr`/`weak_ptr`/`enable_shared_from_this`/`make_unique`/`make_shared` |
| `container` | `container/container.hpp` | `vector`/`deque`/`list`/`forward_list`/`map`/`set`/`unordered_*`/`stack`/`queue`/`priority_queue`/`array` |
| `iterator` | `iterator/iterator.hpp` | `iterator_traits`、各类迭代器、`begin/end/next/prev/distance/advance` |
| `algorithm` | `algorithm/algorithm.hpp` | 排序/堆/查找/修改序列/数值（move-only 元素支持） |
| `functional` | `functional/functional.hpp` | `function`/`bind`/`mem_fn`/`ref`/`hash`/函数对象 |
| `concurrency` | `concurrency/concurrency.hpp` | `thread`/`mutex` 四族/`condition_variable`/`future`/`promise`/`packaged_task`/`async`/`shared_mutex` |
| `tuple` | `tuple/tuple.hpp` | 0~8 元 `tuple`/`get`/`make_tuple`/`tie`/`apply` 语义 |
| `chrono` | `chrono/chrono.hpp` | `duration`/`time_point`/`ratio`/系统钟/单调钟/高精度钟 |
| `error` | `error/error.hpp` | `error_code`/`error_category`/`system_error`/`exception_ptr`/`nested_exception` |
| `bitset` | `bitset/bitset.hpp` | 定长位集（位运算/字符串互转） |
| `typeindex` | `typeindex/typeindex.hpp` | `type_index`（委托宿主 `type_info`，可作有序/无序容器键） |
| `utility` | `utility/utility.hpp` | `pair`/`make_pair`/`index_sequence`/`exchange` |
| `memory` | `memory/memory.hpp` | `allocator` 支撑层（与容器共用唯一实现） |

17 个模块均为 header-only；`src/libs.cpp` 只是版本标识 TU（`cxx14::smart_ptr_module_version()`）。

## 构建与测试

三种入口等价（CMake 最低 **2.8.12**，CentOS6/老环境可用）：

```bash
# 现代 CMake（3.13+）
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
ctest --test-dir build --output-on-failure

# 老 CMake（2.8.12，无 -S/-B）
mkdir -p build && cd build
cmake .. -DCMAKE_BUILD_TYPE=Release
make -j2
ctest --output-on-failure

# 旧入口（重构前写法，仍可用：src 独立配置时自举仓库根）
mkdir -p build && cd build
cmake ../src && make -j2 && ctest
```

常用开关：

| 选项 | 默认 | 说明 |
|---|---|---|
| `CXX14_BUILD_TESTS` | 顶层 ON / 子工程 OFF | 构建并注册测试与门禁 |
| `CXX14_ENABLE_INFRA_TESTS` | OFF | 注册 infra 单列组（负向/对抗探针/脚本门禁/GCC 原生套件） |
| `CXX14_ENABLE_COVERAGE` | OFF | `--coverage -O0` 构建 + `coverage_gate`（公开接口 line/branch 100%） |
| `CXX14_ENABLE_INSTALL` | ON | 生成 install/export 包（`find_package(cxx14)`） |
| `CXX14_REQUIRE_MODULE_TESTS` | OFF | `test_scope_guard` 严格模式（每模块 ≥1 测试） |
| `CXX14_ENABLE_API_GUARD` | OFF | Clang AST 调用层守卫（需 clang-query） |

测试标签：`cxx14_public`（公开模块矩阵）、`cxx14_integration`、`cxx14_infra`、
`cxx14_module_<module>`、`cxx14_legacy_corpus`。

## 安装与下游使用

```bash
cmake --install build --prefix /your/prefix
```

```cmake
find_package(cxx14 8.1 CONFIG REQUIRED)
target_link_libraries(app PRIVATE cxx14::cxx14)              # 整库
# 或按模块：target_link_libraries(app PRIVATE cxx14::container)
```

安装包=`include/cxx14/**` 头树 + `lib/libcxx14_smart_ptr.a` + 许可文件 +
`lib/cmake/cxx14/{cxx14-config,cxx14Targets,cxx14-config-version}.cmake`；
17 个模块各导出 `cxx14::<module>` 接口目标（单库多模块头，不拆二进制）。

## 门禁（零容忍）

| 门禁 | 内容 |
|---|---|
| `layout_guard` | 两级公开面：伞头 → 聚合头 → 细头/detail，禁止消费者 include 细头 |
| `test_include_guard` / `test_purity_guard` | 测试只含公开头；黑盒铁律（无 detail/恒真断言/自带 main/运行时跳过） |
| `test_scope_guard` | 测试源 → 模块映射完整、无未登记资产 |
| `negative_tests` | 238 例负向用例必须编译失败且诊断命中措辞无关正则 |
| `platform_guard` / `layer_guard` / `std_deps_guard` | 平台抽象边界、include 层叠方向、仅依赖 C++98 标准库 |
| `license_guard` / `install_export_guard` / `fake_green_guard` / `doc_block_guard` | 许可合规、安装包真实可消费、反假绿、文档代码块可编译 |
| `coverage_gate` | 公开接口 line/branch 100%（例外逐条登记） |

聚合入口：`python3 tools/guards/run_all.py --repo .`；脚本约定 `--repo` 传**仓库根**
（脚本内部按 `include/cxx14`、`tests/`、`tools/` 定位，标准布局直接成立）。

## 文档

| 文档 | 内容 |
|---|---|
| [docs/cxx14兼容说明.md](docs/cxx14兼容说明.md) | 写法对照表（语言特性/移动语义/STL/智能指针/并发/时间）与判定口径 |
| [docs/API分析/](docs/API分析/) | 五域差分（C++14 新增/变更）与模拟分析（本库实现方式） |
| [docs/test-spec.md](docs/test-spec.md) | 测试契约式规范（黑盒铁律/oracle 双标准差分/负向/覆盖率/先红后绿） |
| [docs/test-contract/](docs/test-contract/) | 逐模块契约（A/B/C/D 分类、边界、测试证据） |
| [docs/平台能力矩阵.md](docs/平台能力矩阵.md)、[docs/cxx14与std的能力对照表.md](docs/cxx14与std的能力对照表.md) | 平台/能力矩阵 |
| [example/taskforge/](example/taskforge/) | 30+ 文件业务示例（线程池/DAG/背压/告警/配置中心），C++14 std 与 C++98 cxx14 双构建 |

## 溯源与许可

`include/cxx14/smart_ptr/*.hpp`、`container/*.hpp` 等由 GCC 6.4 libstdc++
（`third_party/gcc-6.4/reference/`、`third_party/gcc-6.4/include/`）逐条改造而来，
保留 GCC 版权头与 Runtime Library Exception。再分发必须随附
[COPYING3](COPYING3)（GPLv3 全文）与 [COPYING.RUNTIME](COPYING.RUNTIME)（GCC RLE v3.1）；
派生清单与来源声明见 [LICENSE](LICENSE)。
