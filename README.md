# cxx14_on_cxx98 —— 纯 C++98 的 C++14 标准库子集（标准模块化布局）

[![Version](https://img.shields.io/badge/version-8.3.1-blue.svg)](docs/VERSIONING.md)
[![C++98](https://img.shields.io/badge/C%2B%2B-98-lightgrey.svg)](docs/cxx14兼容说明.md)
[![Platforms](https://img.shields.io/badge/platforms-linux%20%7C%20macOS%20%7C%20Windows-brightgreen.svg)](docs/平台能力矩阵.md)
[![Gates](https://img.shields.io/badge/gates-15%2F15%20PASS-brightgreen.svg)](tools/guards/run_all.py)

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
├── .gitattributes / .editorconfig 行尾与编辑器统一配置
├── .github/workflows/ci.yml       CI 矩阵（gcc/clang × ctest × 安装消费者 × 示例）
├── CONTRIBUTING.md / SECURITY.md / CODE_OF_CONDUCT.md   协作与安全入口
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
├── example/taskforge/             完整业务示例（同源对照演示：C++14 `std` 基线版 vs 纯 C++98 `cxx14` 库版，消费方标准可自选）
│   └── demo/ src/ include/ tests/ docs/   示例工程自身分层
├── docs/                          API 差分/模拟分析、兼容说明、测试规范、契约文档
│   ├── VERSIONING.md              版本策略 / tag 纪律 / 兼容承诺边界
│   └── source-distribution.md     源码分发 vs 安装包契约（打包器指引）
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

### 构建矩阵（真机实测）

> **验证口径（现行）**：每台系统只用**系统主版本 gcc**（系统有多个 gcc 时只用默认
> `g++`，不追多版本）＋**同时代 clang**（系统默认 `clang++`）；Windows 用系统主
> 编译器 MSVC ＋同时代 clang；macOS 用 AppleClang（系统 `clang++`）。历史多版本
> gcc 矩阵不再属于验证范围。

`install(TARGETS)` 已归位到目标定义目录（`src/CMakeLists.txt` 装库目标、
各 `include/cxx14/<module>/CMakeLists.txt` 装接口目标），因此 **CMake 3.1–3.12
也能 configure**（CMake < 3.13 的 `install(TARGETS)` 不允许跨目录安装目标）：

| CMake 版本 | configure | build | install | `find_package(cxx14)` 消费者 |
|---|---|---|---|---|
| 2.8.12.2（i386 二进制） | PASS | PASS | 按 `CXX14_OLD_CMAKE` 跳过（无 INTERFACE 导入目标；用 `add_subdirectory` 集成） | `add_subdirectory(<repo>)` PASS |
| 3.5.2 | PASS | PASS | PASS（`make install`） | PASS（编译 + 运行） |
| 3.12.4 | PASS | PASS | PASS | PASS |
| 3.13.5 | PASS | PASS | PASS | PASS |
| 4.2.3（本机） | PASS | PASS（330/330 ctest；`CXX14_ENABLE_INFRA_TESTS=ON` 375/375） | PASS | PASS |

`cmake --install <build> --prefix <p>` 需要 CMake ≥ 3.15；更老的版本用
`make install`（或 `cmake -DCMAKE_INSTALL_PREFIX=<p> -P cmake_install.cmake`）。

### 平台支持（v8.3.0 真机实测）

六机（本机 ubuntu26 / ubuntu22 / ubuntu16 / centos6 / win11 / macOS）实测汇总；
完整配置、逐项结果与 SKIP 审计见 [docs/平台能力矩阵.md](docs/平台能力矩阵.md) 与
`（已归档）`。**未测 = 未确认**，不把冒烟/推导当实测。

| 平台 | 工具链（实测） | 优化 × 位宽 | 实测结果 | 证据 |
|---|---|---|---|---|
| 本机 ubuntu26 | g++ 15.2 / clang++ 22.1 | Debug/O1/O2/O3 × 64/32 | **19 配置：16 PASS + 3 BLOCKED**（gcc11 × 32 位缺 multilib，环境阻塞、非产品失败；clang22 -m32 8 字节原子经 libatomic 探测后 PASS）；`375/375` ctest（infra ON）、0 warning | `（已归档）`、`（已归档）` |
| ubuntu22 | g++ 11.4 / clang++ 14.0 | O2 × 64（历史） | **INFRA-N/A**：发布复核时 22 端口不可达（环境问题，不是产品失败）；历史冒烟已记录（归档矩阵报告口径） | `（已归档）` |
| ubuntu16 | g++ 5.4 / clang++ 3.8 | Debug/O1/O2/O3 × 64/32 | **16/16 PASS**：gcc 8×`318/318`（0 warning）、clang 8×`318/318`（1–2 条既有 pragma 告警） | `（已归档）`、`（已归档）` |
| centos6 | g++ 4.4.7 / clang++ 3.4.2 | Debug/O1/O2/O3 × 64/32 | **16/16 PASS**：gcc 8×`281/281`（0 warning）、clang 8×`282/282`（11 条测试 pragma 告警，已版本门控） | `（已归档）`、`（已归档）` |
| win11 | MSVC 19.51（x64/x86） | Debug/O1/O2/O3 × x64/Win32（8 配置通道；MSVC 无 `/O3`，O3 映射 `/O2`） | **334/334 PASS**（`warning C` = 0；`gcc_tests`/`negative_tests`/`std_deps_guard` 等按平台明确 SKIP 占位、可审计） | `（已归档）` §6 |
| macOS | AppleClang 17.0 | O2 × 64 | **全量 ctest 0 failed**（`gcc_tests` 可审计 SKIP；`contract_refs`/`std_deps_guard` 实机复核 PASS；告警与既有基线一致）；32 位 = **D**（i386 SDK 已移除） | `（已归档）` §6、`（已归档）` 同源门禁报告 |

> 验收口径：`ctest` 全量 = 319 单元 TU + 11 集成 + 45 infra = **375**（`CXX14_ENABLE_INFRA_TESTS=ON`）；
> 默认构建（public + integration）= **330**；加 `-DCXX14_BUILD_EXAMPLES=ON` 再 +5 示例测试（默认 335 / infra ON 380）。
> 「0 warning」指项目自身构建（含测试目标）在 gcc/clang/MSVC 下无告警。
> `INFRA-N/A` 只表示该机当次不可达/不可执行，**不计 PASS 也不计 FAIL**，恢复后按实测补跑。
> 上表为 v8.3.0 六机历史实测记录（当时注册数口径），现行计数以本段验收口径为准。

### 已知边界（B 类摘要）

| 边界 | 摘要 | 详见 |
|---|---|---|
| 变参模拟 | 0~8 元定长特化；无变参模板/完美转发；`const A&` 转发（拷贝次数与 std 不同） | [docs/test-contract/variadic.md](docs/test-contract/variadic.md)、（已归档）（历史材料已归档，不入库） |
| 移动语义 | `tag<T>` 载体替代右值引用；跨 std/ABI 不承诺；`move(x)` 对平凡类型为 no-op | [docs/test-contract/move.md](docs/test-contract/move.md) |
| tuple 转换构造 | C++98 用「恒非 explicit」近似 C++14 条件 explicit；仅显式可转换元素（T-04）不可用（负向固化） | [docs/test-contract/tuple.md](docs/test-contract/tuple.md) §7.2 |
| 平台后端 | win11/MinGW 走 winpthreads；MSVC 局部类 `type_index` 为 B；macOS `exception_ptr` 需 `-lc++abi`；32 位 i386 的 8 字节原子经 libatomic 探测 | [docs/平台能力矩阵.md](docs/平台能力矩阵.md) |
| 定长上限 | `tuple`/`make_tuple`/`function`/`bind` 等 0~8 元（C++98 定长特化）；超限编译失败（负向固化） | 各模块契约 §1 |

### 平台时钟口径（真机实测，chrono 狩猎 + 修复）

`system_clock` / `steady_clock` 的具体时钟源属 C++ 标准规定的实现定义项
（契约 [docs/test-contract/chrono.md](docs/test-contract/chrono.md) #35/#36/#56），
本库各平台实测口径如下：

| 平台 | `system_clock::now()` 源 / 粒度 | `steady_clock::now()` 源 | `is_steady` | 备注 |
|---|---|---|---|---|
| Linux（glibc；本机/ubuntu16/ubuntu22/centos6） | `gettimeofday`，**µs**（ns 字段低 3 位十进制恒 0） | `syscall(clock_gettime, CLOCK_MONOTONIC)`，ns | false / true | libstdc++ 的 `std::chrono::system_clock` 为 ns，属 B 类实现定义差异 |
| macOS | `gettimeofday`，µs | libc `clock_gettime(CLOCK_MONOTONIC)`（底层 mach_absolute_time），ns | false / true | |
| Windows（MSVC） | `GetSystemTimeAsFileTime`，100ns | `QueryPerformanceCounter/Frequency`，ns | false / true | 实测最小 tick 100ns |
| 无单调源的 POSIX（`-DCXX14_DETAIL_POSIX_CLOCK_FORCE_GETTIMEOFDAY`） | `gettimeofday`，µs | **不提供**（`CXX14_CHRONO_HAS_STEADY_CLOCK=0`） | false / — | 不拿墙钟冒充单调时钟 |
| 单线程后端（`-DCXX14_GTHREAD_SINGLE`） | `time()`，秒 | **不提供** | false / — | |

- **毫秒以下计时请用 `steady_clock`**（`system_clock` 在 POSIX 上只有 µs 精度）；
- 单调时钟源取时失败（`CLOCK_MONOTONIC` 被 seccomp 拒绝等）时**fail-fast**
  （`abort()`），不会静默返回 0/倒退；QPC 频率异常同样 fail-fast（见契约 #36）。


### 源码分发与安装包

源码树 `include/` 内有 19 个 `CMakeLists.txt` 与 2 个 `README.md`（源码分发元数据，
CMake 2.8.12 同目录 install 约束所致）；**安装包只含头文件**——`cmake --install`
已显式排除，且由 `install_export_guard` 逐文件断言（出现非头文件即 FAIL）。
打包器（vcpkg/Conan/RPM/DEB）请只搬运 install 产物，勿直接复制 `include/`。
契约与指引见 [docs/source-distribution.md](docs/source-distribution.md)。

### 测试开关（CTest 惯例）

顶层 `include(CTest)`，测试由标准变量 **`BUILD_TESTING`** 控制：

| 写法 | 用例数 | 说明 |
|---|---|---|
| 默认（顶层） | 330 | `BUILD_TESTING=ON`（319 单元 TU + 11 集成） |
| `-DCXX14_ENABLE_INFRA_TESTS=ON` | 375 | +45 infra 门禁/脚本（发布验收口径） |
| `-DCXX14_ENABLE_COVERAGE=ON`（+INFRA） | 376 | 375 + 1 覆盖率门禁测试（`coverage_report`） |
| `-DCXX14_BUILD_EXAMPLES=ON` | 335 | 默认 + 5 示例测试（`cxx14_examples`） |
| `-DCXX14_ENABLE_INFRA_TESTS=ON` + `-DCXX14_BUILD_EXAMPLES=ON` | 380 | 发布验收口径 + 5 示例测试 |
| `-DBUILD_TESTING=OFF` | 0 | 只构建库，不注册任何测试 |
| `-DCXX14_BUILD_TESTS=OFF` | 0 | 历史选项兼容：显式设置时覆盖 `BUILD_TESTING`（打印 STATUS 提示） |
| `add_subdirectory(<repo>)` | 0 | 作为子工程集成时默认不注册测试（父工程显式 `-DBUILD_TESTING=ON` / `-DCXX14_BUILD_TESTS=ON` 才注册） |

`CXX14_BUILD_TESTS` 的 `-D` 值会进 CMake cache；要从「历史显式值」切回
`BUILD_TESTING` 惯例，用 `-UCXX14_BUILD_TESTS` 复位。

### 宿主语言标准（仅 C++98）

**库只承诺 C++98；C++11/14/17/20 编译器可编译本库（C++98 代码），但不提供
基于 C++11 的精确语义（B 类边界）。** 库以 `-std=c++98` 编译（`CXX_STANDARD 98` +
`CXX_EXTENSIONS OFF`），公开头与测试均按 C++98 口径交付，不存在按语言标准
切换实现的行为分支；右值引用/`decltype`/变参模板/`constexpr` 等 C++11 设施
不参与实现，与 `std` 的语义差异见
[`docs/cxx14兼容说明.md`](docs/cxx14兼容说明.md) §5/§7。早期多标准分支已删除，
历史归档说明见兼容说明 §12.1。

### MSVC 注意事项

- **`/utf-8` 由库目标以 INTERFACE 编译选项传播**（`cxx14Targets.cmake` 的
  `INTERFACE_COMPILE_OPTIONS` 含 `$<$<CXX_COMPILER_ID:MSVC>:/utf-8>`）：公开头
  注释是多字节 UTF-8，cl 默认按本地代码页（936）解码会拆坏注释（C4819 / 假
  语法错误），消费方链接 `cxx14::cxx14`（或任一 `cxx14::<module>`）即自动继承；
- **`/EHsc`、`/std:c++14` 由调用方工程负责**（不强行传播，避免覆盖使用者的异常/
  标准口径）：本库的并发/异常设施需要异常展开（`_CPPUNWIND`），而 cl 对
  `CXX_STANDARD 98` 不产生标准旗标 —— 请在自己的 target 上显式加
  `/EHsc /std:c++14`（`tools/msvc/run_one.bat` 是同一口径的参考写法）；
- `/W4` 只挂在库目标自身（cl 不认 `-Wall -Wextra -pedantic`，MSVC 走 `/W4`），
  不向消费者传播告警等级。

### 32 位 / i386 目标与 libatomic（L-14）

`cxx14::atomic` 对 8 字节类型（`long long` / `unsigned long long` / 8 字节 POD）
使用 GCC/clang 的 `__atomic_*` 内建。是否**内联**取决于目标架构：

- x86_64、i686+（有 `cmpxchg8b`）等有原生 RMW 的目标：内联，**无需**额外库；
- i386 等「无 486 RMW」目标（典型：`clang++ -m32` 默认 target）：8 字节
  `__atomic_compare_exchange_n` 会降级为 libatomic 的
  `__atomic_compare_exchange` 调用，**链接时必须加 `-latomic`**，否则报
  `undefined reference to '__atomic_compare_exchange'`（矩阵实测 clang22 -m32）。

本库自身测试的 CMake 会做**编译+链接探测**（`check_cxx_source_compiles` 跑真实
8 字节 CAS，继承 `-m32`/`-march` 等架构旗标）：不能内联时自动给测试目标链接
`libatomic`；能内联则完全不引入该依赖（不按编译器名/架构名硬编码）。configure
日志会打印 `8 字节 __atomic_* 不可内联（32 位目标）：测试目标链接 libatomic`。

**消费者**（`find_package(cxx14)` / `add_subdirectory`）在 32 位 i386 目标上需自行
给使用 8 字节原子的 target 加 `-latomic`：

```cmake
target_link_libraries(app PRIVATE cxx14::cxx14 atomic)
# 或：target_link_options(app PRIVATE -latomic)
```

文档/打包说明见 `docs/source-distribution.md` §3。

常用开关：

| 选项 | 默认 | 说明 |
|---|---|---|
| `BUILD_TESTING` | 顶层 ON / 子工程 OFF | CTest 惯例：构建并注册测试与门禁 |
| `CXX14_BUILD_TESTS` | 跟随 `BUILD_TESTING` | 历史选项（显式设置时覆盖 `BUILD_TESTING`） |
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
find_package(cxx14 8.2 CONFIG REQUIRED)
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
| [docs/VERSIONING.md](docs/VERSIONING.md) | 版本策略、tag 纪律、兼容承诺边界、发布检查清单 |
| [docs/source-distribution.md](docs/source-distribution.md) | 源码分发 vs 安装包契约（打包器指引） |
| [CONTRIBUTING.md](CONTRIBUTING.md)、[SECURITY.md](SECURITY.md)、[CODE_OF_CONDUCT.md](CODE_OF_CONDUCT.md) | 贡献指南、安全策略、行为准则 |
| [example/taskforge/](example/taskforge/) | 30+ 文件业务示例（线程池/DAG/背压/告警/配置中心）；同源对照演示：C++14 `std` 版 vs C++98 `cxx14` 版 |

## 溯源与许可

`include/cxx14/smart_ptr/*.hpp`、`container/*.hpp` 等由 GCC 6.4 libstdc++
（`third_party/gcc-6.4/reference/`、`third_party/gcc-6.4/include/`）逐条改造而来，
保留 GCC 版权头与 Runtime Library Exception。再分发必须随附
[COPYING3](COPYING3)（GPLv3 全文）与 [COPYING.RUNTIME](COPYING.RUNTIME)（GCC RLE v3.1）；
派生清单与来源声明见 [LICENSE](LICENSE)。
