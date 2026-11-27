# cxx14_on_cxx98 —— 在纯 C++98 上提供 C++14 的智能指针

把 **GCC 6.4 libstdc++ 的智能指针源码逐条改造**成纯 C++98，并配套四个自研基础模块。
目标不是"重写一个玩具"，而是尽量逐字保留 GCC 的实现结构（类名、私有成员、控制流、
注释），只替换 C++98 里根本不存在的设施，换来与原版最大的行为一致性。

## 成果

| 项 | 状态 |
|---|---|
| 命名空间 | 全部为 `cxx14::`（源自 GCC 源码的 `std` → `cxx14`） |
| 编译器要求 | 只需支持 **C++98** 的编译器；el6 真机双编译器验证：**GCC 4.4.7**（`__sync` 后端）与 **GCC 9.1.1**（`__atomic` 后端），均 0 警告 |
| 库形态 | header-only + 一个版本标识 TU，无第三方依赖 |
| 头文件布局 | **模块化两级公开面**：伞头 `<cxx14/cxx14.hpp>` → 5 个模块聚合头（`<cxx14/<模块>/<模块>.hpp>`）→ 细头 / `<cxx14/detail/>`；`check_layout.py` 机器守卫（ctest `layout_guard`） |
| 自研模块 | 类型萃取（**不用编译器内建 trait**，对齐 C++14 `<type_traits>`：59 个公开名等价/近似实现、62 项明确不模拟）、移动语义（tag/rvalue **就地存储载体** + move_traits 定制点 + `move()` 多入口分派/异常兜底/over-aligned≤128 + **C++14 移动语义能力**：const/volatile 降级、move_if_noexcept、fwd/forward、move 感知 swap、exchange）、可变参数（typelist 算法 + 0~8 元构造 + `CXX14_TYPELIST(...)` 计数入口）、原子锁（GCC/Clang 内建 + 锁退化，对齐 C++14 `<atomic>`：atomic<T>/<T*>/atomic_flag、37 别名、10 个锁宏、全部自由函数） |
| 智能指针 | `unique_ptr`（含数组/引用删除器）、`shared_ptr`、`weak_ptr`、`enable_shared_from_this`、别名构造、转型、`make_shared`/`allocate_shared`、原子自由函数 |
| 保真度审计 | 逐字保留率 59.7%~84.3%，结构覆盖 4/4 OK（`python3 src/tools/port_audit.py`） |
| GCC 原生测试 | 137 个测试：**PASS 72 / FAIL-LIB 0** / SKIP（测试源码 C++11）32 / SKIP（硬边界）33；el6 上 g++ 4.4.7 与 g++-9.1.1 **各 72/72 通过** |
| 本项目自测 | **38 个自测 TU**（CMake 构建下 `ctest` **41/41**：38 自测 + GCC 测试集 + 负向 + 布局 4 个 gate）；el6 无 CMake，用 `src/tools/el6_ci.py` 做等价门禁 |
| 复杂场景 | 多态菱形继承（虚继承）+ FILE*/socketpair/池化缓冲区等复杂资源专项：`diamond_resource_test`，63 项检查 |
| 负向测试 | `src/tests/negative/` **57** 个「必须编译失败」用例（加固版：`NEG-EXPECT` + `NEG-LINE` 定位），el6 上 GCC 4.4.7 / GCC 9.1.1 **57/57** 全过，见 [`docs/负向测试.md`](docs/负向测试.md) |
| 深度缺陷排查（第三轮） | 7 个并行对抗性任务（类型萃取/原子/移动/可变参数/unique_ptr/shared_ptr/跨模块探针）共修复 **26 个真实缺陷** + 12 项跨模块缺口/假 SKIP/工具缺陷；新增 26 个回归测试 TU、9 个负向用例、7 份缺陷报告，见 [`docs/缺陷排查与修复_汇总.md`](docs/缺陷排查与修复_汇总.md) |
| C++14 公开接口对齐 | `type_traits` / `atomic` / `move` 三模块按 GCC 6.4 C++14 公开面逐项对齐（可模拟的等价/近似实现，不可模拟的显式记录），见 [`docs/类型萃取_C++14对齐.md`](docs/类型萃取_C++14对齐.md)、[`docs/原子模块_C++14对齐.md`](docs/原子模块_C++14对齐.md)、[`docs/移动语义_C++14能力对齐.md`](docs/移动语义_C++14能力对齐.md) |
| 参考对照 | 深读参考工程 `libs` 的移动语义 / 可变参数模块并落地优化（对照结论与三端实测见 [`docs/参考移动模块分析.md`](docs/参考移动模块分析.md)、[`docs/参考可变参数模块分析.md`](docs/参考可变参数模块分析.md)） |
| 老/新编译器矩阵 | **el6（CentOS 6.10）单机双编译器**：GCC 4.4.7（真实老后端）+ GCC 9.1.1（现代前端/`__atomic`）。38 个自测 TU 全过、**0 警告**、valgrind 无泄漏、GCC 原生套件 **72/72**、负向 57/57，见 [`docs/el6_gcc44验证.md`](docs/el6_gcc44验证.md) |

## 深度缺陷排查与修复（第三轮，7 个并行任务）

在 C++14 公开接口对齐之后，又用 7 个并行对抗性任务对 18 个公开头 + 智能指针做了
一轮"挖 bug"（差分测试、随机操作序列、并发压力、valgrind、编译矩阵、跨模块探针），
共修复 **26 个真实缺陷**、12 项跨模块缺口/假 SKIP/工具缺陷：

| # | 任务 | 真 bug | 新增测试 | 负向 | 缺陷报告 |
|---|---|---|---|---|---|
| 1 | `type_traits`（std 差分 5236 项） | 6（`is_signed` 浮点、混合省略号/cv 函数类型、`decay` 硬错误、`extent` 无界数组、`wchar_t` 映射） | 差分 TU + 68 断言 | +2 | [`docs/类型萃取_C++14对齐.md`](docs/类型萃取_C++14对齐.md) |
| 2 | `atomic`（指针算术/签名/锁路 CAS） | 1（函数指针/不完整类型指针算术被 GCC 静默放行） | 7 TU + 压力 | +3 | [`docs/原子模块_C++14对齐.md`](docs/原子模块_C++14对齐.md) |
| 3 | `move`（载体生命周期/swap/随机序列） | 7（枚举/成员指针/函数左值 move、空载体 release、二次 destroy、数组/const swap、自交换 exchange） | 4 TU（含 24000 步随机序列） | +3 | [`docs/移动语义_C++14能力对齐.md`](docs/移动语义_C++14能力对齐.md) |
| 4 | `variadic`（typelist/tuple/construct） | 6（`index_of` 惰性、cv 查询、引用折叠、tuple 引用成员 swap、9 元负例假通过） | 6 TU | — | [`docs/可变参数模块_缺陷排查.md`](docs/可变参数模块_缺陷排查.md) |
| 5 | `unique_ptr`（花式指针/异常安全） | 3（类花式指针不可析构、移动构造删除器抛出泄漏、g++9 `nullptr` 告警） | 3 TU + C++14 差分 | — | [`docs/unique_ptr_缺陷排查.md`](docs/unique_ptr_缺陷排查.md) |
| 6 | `shared_ptr`（并发/异常/对齐/引用删除器） | 3+1（over-aligned `make_shared` 错位、引用删除器转发、`binary_function` 弃用告警、`shared_ptr<void>` 负向缺口） | 5 TU（含 6 线程×3 万次压力） | +1 | [`docs/shared_ptr_缺陷排查.md`](docs/shared_ptr_缺陷排查.md) |
| 7 | 跨模块探针（头自足/包含顺序/ODR/模式/消毒器/平台/假 SKIP） | 修复 F1/F2 交给 owner、F3–F8 运行器/宏 hygiene、F13 记录为已知边界 | `tests/cross/` 探针 + `tools/probe/` 8 脚本 | — | [`docs/跨模块_adversarial_探测报告.md`](docs/跨模块_adversarial_探测报告.md) |

**已知边界（不是移植 bug）**：`atomic<带 padding 类型>`（如 `long double`）在锁路
`compare_exchange` 按对象表示 `memcmp`，会读取未初始化 padding——这与 GCC 6.4 参考实现
行为一致（C++17/GCC 12 才用 `__builtin_clear_padding` 修复），el6 valgrind 可见
uninitialised 提示；已记录在汇总文档 §5，按"完全对齐参考实现"保留。**over-aligned
`make_shared` 对齐**一项则是对参考实现的增强（GCC 6.4 该场景本身 UB），文档已写明。

## 目录

```
.
├── src/                        库主体（唯一需要构建的工程）
│   ├── include/cxx14/          模块化头文件树（两级公开面）
│   │   ├── cxx14.hpp           伞头（唯一推荐入口）
│   │   ├── version.hpp         版本标识声明
│   │   ├── type_traits/type_traits.hpp    类型萃取模块聚合头
│   │   ├── move/move.hpp                  移动语义模块聚合头
│   │   ├── variadic/{typelist.hpp, variadic.hpp}          可变参数模块（细头 + 聚合头）
│   │   ├── atomic/atomic.hpp              原子与锁模块聚合头
│   │   ├── smart_ptr/{smart_ptr.hpp, unique_ptr.hpp,
│   │   │              shared_ptr_base.hpp, shared_ptr.hpp,
│   │   │              shared_ptr_atomic.hpp}              智能指针模块（聚合头 + 细头）
│   │   └── detail/            libstdc++ 兼容层 / 兼容垫片（内部实现，不承诺兼容）
│   ├── src/libs.cpp            版本标识
│   ├── tests/                  自测 TU + negative/（必须编译失败的负向用例）
│   ├── tools/                  port_audit.py / run_gcc_tests.py / run_negative_tests.py /
│   │                           replay_adapted_tests.py / check_layout.py
│   └── third_party/gcc-6.4/    原始基线头文件树、C++14 参考源码（reference/）、GCC 测试集
├── docs/                       设计文档（早期设计稿 + 移植说明）
└── 参考/                       外部参考项目（gitignore，不入库）
```

## 构建与测试

```bash
cmake -S src -B build
cmake --build build -j
ctest --test-dir build --output-on-failure        # 41/41（CMake 用户）
python3 src/tools/port_audit.py                   # 保真度审计
python3 src/tools/run_gcc_tests.py --profile cxx98 --jobs 8   # GCC 原生测试集
python3 src/tools/run_negative_tests.py --repo src --cxx g++  # 负向测试（必须编译失败）
python3 src/tools/check_layout.py --repo src                  # 公开面布局守卫

# el6（CentOS 6.10，无 CMake）上的统一门禁：等价 ctest（38 自测 + 负向 + 布局 + 审计）
python3.11 src/tools/el6_ci.py --repo . --cxx g++                            # GCC 4.4.7
python3.11 src/tools/el6_ci.py --repo . --cxx /usr/local/bin/g++-9          # GCC 9.1.1
```

编译选项 `-std=c++98 -Wall -Wextra -pedantic` 由库的 INTERFACE 属性带出，
使用者只需 `target_link_libraries(app cxx14::smart_ptr)`。

## C++14 公开接口对齐（type_traits / atomic / move）

三个基础模块按 **GCC 6.4 libstdc++ 的 C++14 公开头**逐项对齐；原则是"能等价
则等价、只能近似则写清差异、C++98 根本不可模拟的名字显式记录不模拟"，不以
假实现充数：

| 模块 | 对齐对象 | 规模与结果 | 文档 |
|---|---|---|---|
| `type_traits` | `include/c++/6/type_traits`（C++14） | 704 → 1853 行；**59 个公开名**等价/近似实现（新增 31 个），**62 项不模拟**并逐项写因（`is_trivially_*`/`is_nothrow_*`/`_t` 别名等）；新增测试 165 条编译期断言、负向 +4 | [`docs/类型萃取_C++14对齐.md`](docs/类型萃取_C++14对齐.md) |
| `atomic` | `include/c++/6/atomic` + `bits/atomic_base.h` + `bits/atomic_lockfree_defines.h` | 1229 → 2586 行；**62 等价 + 25 近似 + 5 不模拟**（92 行矩阵）；补齐 `atomic<T>/<T*>` 全部成员、4 形 CAS、fetch 族、37 个类型别名、10 个锁宏、全部自由函数/栅栏；新增测试 314 checks、负向 +9 | [`docs/原子模块_C++14对齐.md`](docs/原子模块_C++14对齐.md) |
| `move` | `<bits/move.h>` / `<utility>` 的移动语义设施 | 565 → 954 行；新增 const/volatile 左值降级、`move_if_noexcept`、受限 `fwd/forward`、move 感知 `swap`（含数组）、`exchange` 两入口；`move_test` 96 → 104 CHECK，新增 37 checks、负向 +3（2 例语义同步收紧） | [`docs/移动语义_C++14能力对齐.md`](docs/移动语义_C++14能力对齐.md) |

三模块保持既有严格契约与门禁：`port_audit` 结构覆盖 4/4 OK（保留率 59.7%~84.3%）、
GCC 原生测试 **72/72**（FAIL-LIB 0）、负向 32 → **57** 例、布局守卫通过、
两编译器（el6 g++4.4.7 / g++-9.1.1）0 警告保持。

## 包含方式（模块化两级公开面）

```cpp
#include <cxx14/cxx14.hpp>              // 伞头：唯一推荐入口（全部模块）

// 或按模块只包含模块聚合头：
#include <cxx14/smart_ptr/smart_ptr.hpp>   // 智能指针（自动引入依赖的 type_traits/move/variadic/atomic）
#include <cxx14/move/move.hpp>             // 移动语义
#include <cxx14/type_traits/type_traits.hpp>
#include <cxx14/variadic/variadic.hpp>
#include <cxx14/atomic/atomic.hpp>
```

纪律：**不要**直接包含细头（如 `variadic/typelist.hpp`）或 `detail/` 下的实现头——
它们不承诺兼容；该纪律由 `src/tools/check_layout.py` 机器校验（ctest `layout_guard`）。

## 老编译器兼容（GCC 4.4.7 / CentOS 6）

源码按 GCC 6.4 libstdc++ 改造，其中用到的 `__atomic_*`、`__is_final` 等
是 GCC 4.7 才引入的；为了在 CentOS 6 这类老环境可用，`src/include/cxx14/detail/`
提供 `pre47_compat.hpp`：

- 缺失时补 `__ATOMIC_*` 内存序常量（0..5，与 `cxx14::memory_order` 一致），
  原子语义由 `ext_shim.hpp` 的同名 C++98 包装走自研原子模块（`__sync_*` / 自旋锁）；
- 老 GCC 上 `__is_final(T)` 退化为 0；
- `#pragma GCC diagnostic push/pop`（GCC 4.6 才有）用 `CXX14_DIAG_*` 宏退化；
- 变参宏定义告警（GCC 4.4 无 `#pragma GCC diagnostic`）用 `#pragma GCC system_header`
  隔离到独立小头（`detail/ext_shim_variadic.hpp` / `detail/variadic_pp.hpp`）消除；
- `make_shared<const T>` 的 `std::allocator<const T>` 陷阱用 `remove_cv` 规避；
- 老 GCC 缺失的 `<ext/alloc_traits.h>` 由测试设施兼容头补齐（不改 GCC 测试源码），
  使两个 legacy 分配器测试也能在旧编译器上重放。

实测（el6，`-std=c++98 -O2 -pthread -Wall -Wextra -pedantic`，GCC 4.4.7 与
GCC 9.1.1 双编译器）：**38 个自测 TU 全部 0 警告通过**，`diamond_resource_test` 在
`-O0/-O1/-O2/-O3` 各 3 轮均通过，valgrind 0 error/0 leak，GCC 原生套件 72/72
（FAIL-LIB 0），负向测试 57/57。

## 工作流约定

- **唯一真实源**：`honor` 主机上的本仓库；所有代码与提交都在那里。
- **验证在 el6**：编译、运行、测试统一在 el6（CentOS 6.10，GCC 4.4.7 + GCC 9.1.1，
  `python3.11`，valgrind 3.8.1，无 CMake）完成；用 `src/tools/el6_ci.py` 做等价 ctest 门禁。
  honor 与开发机只做编辑/提交，不再编译运行（用户约定的 el6-only 流程）。

## 分支与提交

按模块分分支开发、完成后 rebase 到 `main` 再合并：

```
feat/traits       类型萃取（纯 C++98，不用内建）
feat/move         移动语义 tag/rvalue
feat/variadic     可变参数 typelist + 定元数构造
feat/atomic       原子锁（__atomic_*/__sync_* 三后端）
feat/smart-unique unique_ptr 改造（保真度 60.5%，可保留 8）
feat/smart-shared shared_ptr/weak_ptr 改造（保真度 69.2%/66.3%/84.3%）
feat/gcc-tests    GCC 6.4 测试集接入与四态运行器
```

## 溯源与许可

`src/include/cxx14/{unique_ptr,shared_ptr*}.hpp` 改造自 GCC 6.4 libstdc++
（`src/third_party/gcc-6.4/reference/`，GPLv3 + GCC Runtime Library Exception）；
原始 C++14 头文件与 `vendor.py` 生成脚本保留在 reference 目录供对照。
