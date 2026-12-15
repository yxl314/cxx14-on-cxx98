# cxx14_on_cxx98 —— 纯 C++98 的 C++14 标准库子集

[![Version](https://img.shields.io/badge/version-1.0.8-blue.svg)](include/cxx14/version.hpp)
[![C++98](https://img.shields.io/badge/C%2B%2B-98-lightgrey.svg)](docs/cxx14兼容说明.md)
![Platforms](https://img.shields.io/badge/platforms-linux%20%7C%20macOS%20%7C%20Windows-brightgreen.svg)

把 GCC 6.4 libstdc++ 的 C++14 设施逐条改造成**纯 C++98**：构建与运行只需要支持 C++98 的编译器，
不依赖 `<bits/*>`、`_GLIBCXX_*`、`__gnu_cxx::*` 等 libstdc++ 内部头与符号。

能力判定分四类，逐条登记、**不提供假实现**：

| 判定 | 含义 | 交付方式 |
|---|---|---|
| **A** | 可等价实现 | 同名接口，语义一致 |
| **B** | 有边界实现 | 提供但带边界（元数/平台/性能），头注释写明 |
| **C** | 不可诚实模拟 | **不提供**，负向测试固化「不存在」 |
| **D** | 废弃/移除 | **不提供**（P6 红线） |

A/B/C/D 明细见 [docs/cxx14与std的能力对照表.md](docs/cxx14与std的能力对照表.md)，
逐条证据见 [docs/test-contract/](docs/test-contract/)。

## 快速开始

```bash
# 现代 CMake（3.13+）
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
ctest --test-dir build --output-on-failure

# 老 CMake（2.8.12，CentOS6/Ubuntu14）
mkdir -p build && cd build && cmake .. && make -j2 && ctest

# 安装与下游使用
cmake --install build --prefix /your/prefix
```

```cmake
find_package(cxx14 CONFIG REQUIRED)
target_link_libraries(app PRIVATE cxx14::cxx14)     # 整库；或按模块 cxx14::container
```

库为 header-only，`src/libs.cpp` 只是版本标识 TU（`cxx14::smart_ptr_module_version()`）；
17 个模块各导出接口目标 `cxx14::<module>`（单库多模块头，不拆二进制）。

## 目录布局

```text
include/cxx14/       伞头 cxx14.hpp、version.hpp、17 个公开模块、detail/ 内部实现层
src/                 唯一 TU libs.cpp（库目标 cxx14_smart_ptr，导出名 cxx14::cxx14）
tests/               全部测试与门禁：unit/<module>/、integration/、negative/、oracle 差分资产
tools/               Python 门禁/探针（无编译依赖）：layout、层叠、平台、API、覆盖率、反假绿…
config/              cxx_tools 配置（ci/audit/standardize）与 clang-format/clang-tidy
cmake/               模块/安装/包配置助手（兼容 CMake 2.8.12）
third_party/         vendored：GCC 6.4 基线参考、googletest 1.8.1
docs/                兼容说明、能力对照表、API 差分/模拟分析、测试规范与逐模块契约
```

## 包含方式（两级公开面）

```cpp
#include <cxx14/cxx14.hpp>                // 伞头：推荐入口（全部模块）

// 或按模块只包含模块聚合头（任意顺序、单头自足、自动带入前置模块）：
#include <cxx14/smart_ptr/smart_ptr.hpp>
#include <cxx14/container/container.hpp>
```

**不要**直接包含细头（如 `<cxx14/container/vector.hpp>`）或 `detail/` 实现头：它们不承诺兼容。
该纪律由 `tools/check_layout.py` 机器校验。

## 模块

| 模块 | 公开头 | 内容 |
|---|---|---|
| `type_traits` | `type_traits/type_traits.hpp` | 类别/变换/关系/常量 trait、`declval`、静态断言 |
| `move` | `move/move.hpp` | `tag<T>` 调用点标记、`rvalue<T>` 载体、`move`/`fwd`/`swap`/`exchange` |
| `variadic` | `variadic/variadic.hpp` | `typelist` 算法、`variadic::construct`（0~8 元）、`CXX14_TYPELIST(...)` |
| `atomic` | `atomic/atomic.hpp` | `atomic<T>`/`atomic_flag`/自旋锁（单一 seq_cst；整型/指针/bool 专用） |
| `smart_ptr` | `smart_ptr/smart_ptr.hpp` | `unique_ptr`/`shared_ptr`/`weak_ptr`/`enable_shared_from_this`/`make_*` |
| `container` | `container/container.hpp` | 序列/关联/无序容器 + `array`/`stack`/`queue`/`priority_queue` |
| `iterator` | `iterator/iterator.hpp` | `iterator_traits`、各类迭代器、`begin/end/next/prev/distance/advance` |
| `algorithm` | `algorithm/algorithm.hpp` | 排序/堆/查找/修改序列/数值（支持 move-only 元素） |
| `functional` | `functional/functional.hpp` | `function`/`bind`/`mem_fn`/`ref`/`hash`/函数对象 |
| `concurrency` | `concurrency/concurrency.hpp` | `thread`/mutex 四族/条件变量/future/promise/async/`shared_mutex` |
| `tuple` | `tuple/tuple.hpp` | 0~8 元 `tuple`/`get`/`make_tuple`/`tie` |
| `chrono` | `chrono/chrono.hpp` | `duration`/`time_point`/`ratio`/系统钟/单调钟/高精度钟 |
| `error` | `error/error.hpp` | `error_code`/`error_category`/`system_error`/`exception_ptr`/`nested_exception` |
| `bitset` | `bitset/bitset.hpp` | 定长位集（位运算/字符串互转） |
| `typeindex` | `typeindex/typeindex.hpp` | `type_index`（委托宿主 `type_info`，可作容器键） |
| `utility` | `utility/utility.hpp` | `pair`/`make_pair`/`index_sequence`/`exchange` |
| `memory` | `memory/memory.hpp` | allocator 支撑层（与容器共用唯一实现） |

## 测试与门禁

- **公开矩阵**：`tests/unit/<module>/*_test.cpp`（18 个目录，含伞头），每个 TU 一个 CTest 用例；
- **集成测试**：`tests/integration/`（跨模块调用线与日常场景）；
- **回归测试**：`tests/regression/<module>/`（历史缺陷/宏白名单回归，`// REGRESSION:` 标记）；
- **负向用例**：`tests/negative/<module>/`，规格是「必须编译失败」且诊断命中 `NEG-EXPECT` 正则；
- **C++14 标准模式测试**：`tests/cxx14/`（源文件级 `-std=c++14`，仅 type_traits 标准版本分支；
  旧编译器自动不注册）；
- **契约覆盖对账**：`docs/test-contract/<module>.md` §1 的 A/B 契约行由测试中的
  `// CONTRACT: <契约文件 stem>:<行号>` 标记覆盖（`tools/check_contract_refs.py`）。

测试由 `BUILD_TESTING` 控制（默认开）；`-DCXX14_ENABLE_INFRA_TESTS=ON` 追加 12 项 INFRA 门禁
（**门禁要求 Python >= 3.11**，且只在现代机器上运行；老旧工具链只要求 ctest 通过，不注册门禁、
不做兼容垫片；Python < 3.11 时 configure 会打印明确 STATUS 并不注册门禁）
（布局/包含粒度/纯净度/契约/反假绿/平台/layer/标准库依赖/安装包/负向/tools 审计/API 清单；新编译器参考
237 公开 + 12 infra = 249），`-DCXX14_ENABLE_COVERAGE=ON` 追加覆盖率门禁。门禁脚本用法见
`tools/README.md` 与各脚本 `--help`。

## 平台与编译器

| 平台 | 工具链 | 线程/时钟 |
|---|---|---|
| Linux | GCC ≥ 4.4.7 / Clang | pthread；`gettimeofday` + `CLOCK_MONOTONIC` |
| Windows | MSVC 19.5x / MSYS2 | winpthreads/原生；`GetSystemTimeAsFileTime` + QPC |
| macOS | AppleClang | pthread；`exception_ptr` 需 `-lc++abi`（CMake 自动处理） |

32 位 i386 目标使用 8 字节原子需 `-latomic`（CMake 自动探测并给测试目标链接；
消费者需自行链接）。MSVC 请在自己的 target 上加 `/EHsc /std:c++14`（`/utf-8` 由库目标传播）。
平台特性宏与编译器开关边界见 [docs/cxx14兼容说明.md](docs/cxx14兼容说明.md) §10。「未实测」= 未确认。

## 已知边界（摘要）

| 边界 | 摘要 |
|---|---|
| 变参模拟 | 0~8 元定长特化；无变参模板/完美转发；`const A&` 转发（拷贝次数与 std 不同） |
| 移动语义 | `tag<T>` 载体替代右值引用；跨 std/ABI 不承诺；`move(x)` 对平凡类型为 no-op |
| 类型表元数 | `typelist` 本身无上限；受定长展开限制的是 construct/tuple/function/bind 等（0~8） |
| 平台后端 | 单线程退化不伪造超时/单调时钟；MSVC 函数局部类 `type_index` 为 B 类 |
| 语言标准 | 库只承诺 C++98；C++11+ 编译器可编译本库，但不提供 C++11 精确语义 |

## 文档

| 文档 | 内容 |
|---|---|
| [docs/cxx14兼容说明.md](docs/cxx14兼容说明.md) | 原本写法 ↔ 兼容写法对照（语言特性/移动/STL/智能指针/并发/时间/平台） |
| [docs/cxx14与std的能力对照表.md](docs/cxx14与std的能力对照表.md) | 17 模块能力与边界总表（A/B/C/D） |
| [docs/API分析/](docs/API分析/) | 20 模块差分与模拟分析（每模块一篇） |
| [docs/release-plan-1.0.1.md](docs/release-plan-1.0.1.md) | 1.0.1 版本计划（ARM64 补测、门禁稳定、发布工程） |
| [docs/1.0.2计划书.md](docs/1.0.2计划书.md) | 1.0.2 版本计划（API 公开面抽取、两份表单、tools 测试/质量收口） |
| [docs/1.0.3-1.0.8路线图.md](docs/1.0.3-1.0.8路线图.md) | 1.0.3–1.0.8 路线图（API 对齐、A/B 实现、模块对照表、A 复审、B 收口） |
| [docs/1.0.3计划书.md](docs/1.0.3计划书.md) | 1.0.3 API 公开面对齐 GCC6.4、差量/剔除/A-B-C-D 分类 |
| [docs/1.0.3计划书.md](docs/1.0.3计划书.md) | 1.0.3 API 公开面对齐 GCC6.4、差量/剔除/A-B-C-D 分类 |
| [docs/1.0.4计划书.md](docs/1.0.4计划书.md) | 1.0.4 实现 A 类 + 三机验证 |
| [docs/1.0.5计划书.md](docs/1.0.5计划书.md) | 1.0.5 处理 B 类边界 |
| [docs/1.0.6计划书.md](docs/1.0.6计划书.md) | 1.0.6 每模块 API 对照表 |
| [docs/1.0.7计划书.md](docs/1.0.7计划书.md) | 1.0.7 A 类复审与 bug 修复 + 三机验证 |
| [docs/1.0.8计划书.md](docs/1.0.8计划书.md) | 1.0.8 B 类边界处理与收口 + 三机验证 |
| [docs/API分析/api-surface/classification-cxx98-baseline.md](docs/API分析/api-surface/classification-cxx98-baseline.md) | C++98 可直接使用/转发面清单（A/B/C/D 完整口径的补充） |
| [docs/API分析/api-comparison/README.md](docs/API分析/api-comparison/README.md) | 1.0.6 逐模块 API 对照表（A/B/C/D） |
| [docs/九机验证报告.md](docs/九机验证报告.md) | 九机严格档验证报告（macarm / pad / aarch64 Kylin / 六机，含 PAD 修复、负向/时序/探针、ASan/UBSan） |
| [docs/test-contract/](docs/test-contract/) | 逐模块契约、证据锚点与覆盖率例外登记 |
| [tools/README.md](tools/README.md) | 门禁/探针脚本文档 |

## 许可与溯源

`include/cxx14/smart_ptr/*`、`container/*` 等由 GCC 6.4 libstdc++ 逐条改造而来，
保留 GCC 版权头与 Runtime Library Exception。再分发必须随附
[COPYING3](COPYING3)（GPLv3 全文）与 [COPYING.RUNTIME](COPYING.RUNTIME)（GCC RLE v3.1）；
派生清单与来源声明见 [LICENSE](LICENSE)。版本号单一事实源为 `include/cxx14/version.hpp`。
