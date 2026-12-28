# cxx14_on_cxx98 —— 纯 C++98 的 C++14 标准库子集

[![Version](https://img.shields.io/badge/version-2.0.0-blue.svg)](include/cxx14/version.hpp)
[![C++98](https://img.shields.io/badge/C%2B%2B-98-lightgrey.svg)](tests/README.md)
![Platforms](https://img.shields.io/badge/platforms-linux%20%7C%20macOS%20%7C%20Windows-brightgreen.svg)

把 GCC 6.4 libstdc++ 的 C++14 设施逐条改造成**纯 C++98**：构建与运行只需要支持 C++98 的编译器，
不依赖 `<bits/*>`、`_GLIBCXX_*`、`__gnu_cxx::*` 等 libstdc++ 内部头与符号。

> **当前发布：2.0.0（2026-12-28）** —— 纯 C++98 收敛版本：全库非 C++98 语言模式分支清零（`__cplusplus` / `_MSVC_LANG` 探测、constexpr/noexcept 声明修饰宏层、标准档位宏全部移除），库只承诺 **`-std=c++98`** 编译面；`tests/cxx14/`（159→142 TU）与 `tests/negative/`（473→446）收窄为**运行时效果一致性对拍**，不再对拍 constexpr / noexcept / `=delete` / override / final / alignas 等编译期属性；API 声明形态工具族与契约门禁删除。版本 `2.0.0` / `20000`。本机终验：构建 FAILED=0、ctest **493/493**（含 conformance 50 case）、负向门禁 **446 项 0 FAIL**、门禁 pytest **749 passed**；变更与破坏性清单见 [CHANGELOG.md](CHANGELOG.md)。
>
> **下一步（P5）** —— 三机（`centos6` / `win11` / `macos`）复验 2.0.0（含负向诊断措辞跨编译器矩阵）；`docs/九机验证报告.md` 仅总收口时更新。当前版本号单一事实源为 `include/cxx14/version.hpp`（`2.0.0` / `20000`）。

能力判定分四类，逐条登记、**不提供假实现**：

| 判定 | 含义 | 交付方式 |
|---|---|---|
| **A** | 可等价实现 | 同名接口，语义一致 |
| **B** | 有边界实现 | 提供但带边界（元数/平台/性能），头注释写明 |
| **C** | 不可诚实模拟 | **不提供**，负向测试固化「不存在」 |
| **D** | 废弃/移除 | **不提供**（P6 红线） |

A/B/C/D 明细见 [docs/API分析/api-comparison/README.md](docs/API分析/api-comparison/README.md)，
逐条证据见对应模块头注释与 `tests/` 用例。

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

库主体为 header-only，`src/libs.cpp` 是唯一实现 TU，提供全库版本标识
`cxx14::cxx14_module_version()`（1.x 历史名 `cxx14::smart_ptr_module_version()`
保留为恒转发）与标准要求的 `cxx14::placeholders::_1.._29`
外部链接定义（使用 placeholders 的下游须链接库目标，如 `cxx14::cxx14`）；
17 个模块各导出接口目标 `cxx14::<module>`（单库多模块头，不拆二进制）。

## 目录布局

```text
include/cxx14/       伞头 cxx14.hpp、version.hpp、17 个公开模块、detail/ 内部实现层
src/                 唯一 TU libs.cpp（版本标识 + placeholders 外部定义；库目标 cxx14_smart_ptr，导出名 cxx14::cxx14）
tests/               全部测试与门禁：unit/<module>/、integration/、negative/、cxx14/ 对拍、conformance/
gates/               Python 门禁/探针（按模块分目录，无编译依赖）：
                     source_cross_platform/ test_cross_platform/ header_invocation/
                     anti_fake_green/ license_and_legal/ coverage/ common/
example/             三个开源项目的移植验证基线（不参与本仓构建）
cmake/               模块/安装/包配置助手（兼容 CMake 2.8.12）
third_party/         vendored：GCC 6.4 基线参考、googletest 1.8.1
docs/                验证报告与计划文档
```

## 包含方式（两级公开面）

```cpp
#include <cxx14/cxx14.hpp>                // 伞头：推荐入口（全部模块）

// 或按模块只包含模块聚合头（任意顺序、单头自足、自动带入前置模块）：
#include <cxx14/smart_ptr/smart_ptr.hpp>
#include <cxx14/container/container.hpp>
```

**不要**直接包含细头（如 `<cxx14/container/vector.hpp>`）或 `detail/` 实现头：它们不承诺兼容。
该纪律由 `gates/header_invocation/check_layout.py` 机器校验。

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
- **C++14 标准模式测试**：`tests/cxx14/`（源文件级 `-std=c++14`；与宿主 std 的
  运行时效果一致性对拍；不再对拍 constexpr/noexcept/=delete/override/final/alignas
  等编译期属性（2.0.0 起）；构建层语言能力门不过时不注册）；

测试由 `BUILD_TESTING` 控制（默认开）；`-DCXX14_ENABLE_INFRA_TESTS=ON` 追加 11 项 INFRA 门禁
（**门禁要求 Python >= 3.11**，且只在现代机器上运行；老旧工具链只要求 ctest 通过，不注册门禁、
不做兼容垫片；Python < 3.11 时 configure 会打印明确 STATUS 并不注册门禁）
（布局/包含粒度/纯净度/反假绿/平台/layer/标准库依赖/安装包/负向/门禁审计；
**1.1.10 发布口径**：ctest 509（292 unit + 17 integration + 41 regression + 159 C++14 标准模式）+ 14 infra = 523（本机 `cxx14-1110-final` 实测 523/523 项、55.39 s；三机 8 配置合计 3754 项次，0 failed），coverage 独立配置本轮未执行；旧编译器 350 = 509 − 159 个 C++14 TU；**1.1.9 历史口径**：ctest 477（283 unit + 17 integration + 41 regression + 136 C++14 标准模式）+ 14 infra = 491（本机实测 491/491 全部通过，50.86 s；三机 8 配置合计 3544 项次，0 failed），coverage 独立配置本轮未执行；旧编译器 341 = 477 − 136 个 C++14 TU；**1.1.8 历史口径**：ctest 447（273 unit + 17 integration + 41 regression + 116 C++14）+ 13 infra = 460（本机 459 通过 + 1 skipped；三机 3344 项次）；**1.1.7 历史口径**：ctest 427（273 unit + 17 integration + 41 regression + 96 C++14）+ 13 infra = 440（三机 3224 项次）；**1.1.6 历史口径**：ctest 403（269 unit + 17 integration + 41 regression + 76 C++14）+ 13 infra = 416；**1.1.5 历史口径**：ctest 382（含 55 项 C++14）+ 13 infra = 395），`-DCXX14_ENABLE_COVERAGE=ON` 追加覆盖率门禁。门禁脚本用法见
`gates/README.md` 与各脚本 `--help`。

## 平台与编译器

| 平台 | 工具链 | 线程/时钟 |
|---|---|---|
| Linux | GCC ≥ 4.4.7 / Clang | pthread；`gettimeofday` + `CLOCK_MONOTONIC` |
| Windows | MSVC 19.5x / MSYS2 | winpthreads/原生；`GetSystemTimeAsFileTime` + QPC |
| macOS | AppleClang | pthread；`exception_ptr` 需 `-lc++abi`（CMake 自动处理） |

32 位 i386 目标使用 8 字节原子需 `-latomic`（CMake 自动探测并给测试目标链接；
消费者需自行链接）。MSVC 请在自己的 target 上加 `/EHsc /std:c++14`（`/utf-8` 由库目标传播）。
「未实测」= 未确认。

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
| [CHANGELOG.md](CHANGELOG.md) | 版本变更史（2.0.0 条目含破坏性变更与验证口径） |
| [docs/2.0.0任务计划书.md](docs/2.0.0任务计划书.md) | 2.0.0 纯 C++98 收敛计划书（背景、决策 D1–D5、验收判据） |
| [tests/README.md](tests/README.md) | 测试树总览：unit / integration / regression / negative / 对拍口径 |
| [tests/cxx14/README.md](tests/cxx14/README.md) | tests/cxx14/ 运行时对拍口径与允许/禁止调用形态表 |
| [tests/conformance/README.md](tests/conformance/README.md) | conformance 目录、case 元数据、runner 与 CMake 用法 |
| [tests/conformance/MIGRATION.md](tests/conformance/MIGRATION.md) | 1.1.12 与既有对拍测试的迁移/保留清单（历史） |
| [docs/九机验证报告.md](docs/九机验证报告.md) | 1.1.0 快照：九机 64 位 / 五机 32 位严格档、Sanitizer、门禁与覆盖率（历史） |
| [docs/未来计划.md](docs/未来计划.md) | 未来计划记录（历史） |
| [gates/README.md](gates/README.md) | 门禁/探针脚本文档 |

## 许可与溯源

全库按单一许可单元授权：**GPLv3（或更新版本）+ GCC Runtime Library Exception v3.1**。
`include/cxx14/**` 的每个头首部都有 `SPDX-License-Identifier:
GPL-3.0-or-later WITH GCC-exception-3.1` 行；派生文件保留 GCC 版权行与 RLE 声明，
自研文件署名 `yxl <yxl3.14@qq.com>`。再分发必须随附 [COPYING3](COPYING3)（GPLv3 全文）
与 [COPYING.RUNTIME](COPYING.RUNTIME)（GCC RLE v3.1）。派生/自研清单与下游使用条件见
[LICENSE](LICENSE)。逐文件许可声明由 `gates/license_and_legal/check_license_headers.py` 校验。版本号单一事实源为 `include/cxx14/version.hpp`。
