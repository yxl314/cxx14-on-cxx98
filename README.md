# cxx14_on_cxx98 —— 在纯 C++98 上提供 C++14 的智能指针

把 **GCC 6.4 libstdc++ 的智能指针源码逐条改造**成纯 C++98，并配套四个自研基础模块。
目标不是"重写一个玩具"，而是尽量逐字保留 GCC 的实现结构（类名、私有成员、控制流、
注释），只替换 C++98 里根本不存在的设施，换来与原版最大的行为一致性。

## 成果

| 项 | 状态 |
|---|---|
| 命名空间 | 全部为 `cxx14::`（源自 GCC 源码的 `std` → `cxx14`） |
| 编译器要求 | 只需支持 **C++98** 的编译器（g++ / clang++ 双验证） |
| 库形态 | header-only + 一个版本标识 TU，无第三方依赖 |
| 头文件布局 | **模块化两级公开面**：伞头 `<cxx14/cxx14.hpp>` → 5 个模块聚合头（`<cxx14/<模块>/<模块>.hpp>`）→ 细头 / `<cxx14/detail/>`；`check_layout.py` 机器守卫（ctest `layout_guard`） |
| 自研模块 | 类型萃取（**不用编译器内建 trait**，对齐 C++14 `<type_traits>`：59 个公开名等价/近似实现、62 项明确不模拟）、移动语义（tag/rvalue **就地存储载体** + move_traits 定制点 + `move()` 多入口分派/异常兜底/over-aligned≤128 + **C++14 移动语义能力**：const/volatile 降级、move_if_noexcept、fwd/forward、move 感知 swap、exchange）、可变参数（typelist 算法 + 0~8 元构造 + `CXX14_TYPELIST(...)` 计数入口）、原子锁（GCC/Clang 内建 + 锁退化，对齐 C++14 `<atomic>`：atomic<T>/<T*>/atomic_flag、37 别名、10 个锁宏、全部自由函数） |
| 智能指针 | `unique_ptr`（含数组/引用删除器）、`shared_ptr`、`weak_ptr`、`enable_shared_from_this`、别名构造、转型、`make_shared`/`allocate_shared`、原子自由函数 |
| 保真度审计 | 逐字保留率 60.5%~84.3%，结构覆盖 4/4 OK（`python3 src/tools/port_audit.py`） |
| GCC 原生测试 | 137 个测试：**PASS 68 / FAIL-LIB 0** / SKIP（测试源码 C++11）35 / SKIP（硬边界）34 |
| 本项目自测 | `ctest` **17/17 通过**（14 个自测 + GCC 测试集 gate + 负向测试 gate + 布局守卫 gate） |
| 复杂场景 | 多态菱形继承（虚继承）+ FILE*/socketpair/池化缓冲区等复杂资源专项：`diamond_resource_test`，63 项检查 |
| 负向测试 | `src/tests/negative/` **48** 个「必须编译失败」用例，GCC 4.4.7 / GCC 15 / Clang 22 三端全过，见 [`docs/负向测试.md`](docs/负向测试.md) |
| C++14 公开接口对齐 | `type_traits` / `atomic` / `move` 三模块按 GCC 6.4 C++14 公开面逐项对齐（可模拟的等价/近似实现，不可模拟的显式记录），见 [`docs/类型萃取_C++14对齐.md`](docs/类型萃取_C++14对齐.md)、[`docs/原子模块_C++14对齐.md`](docs/原子模块_C++14对齐.md)、[`docs/移动语义_C++14能力对齐.md`](docs/移动语义_C++14能力对齐.md) |
| 参考对照 | 深读参考工程 `libs` 的移动语义 / 可变参数模块并落地优化（对照结论与三端实测见 [`docs/参考移动模块分析.md`](docs/参考移动模块分析.md)、[`docs/参考可变参数模块分析.md`](docs/参考可变参数模块分析.md)） |
| 旧编译器 | **GCC 4.4.7 / CentOS 6.10** 实测：14 个测试程序全过、**0 警告**、valgrind 无泄漏、GCC 原生测试重放 **68/68**、负向测试 48/48，见 [`docs/el6_gcc44验证.md`](docs/el6_gcc44验证.md) |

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
ctest --test-dir build --output-on-failure        # 17/17
python3 src/tools/port_audit.py                   # 保真度审计
python3 src/tools/run_gcc_tests.py --profile cxx98 --jobs 8   # GCC 原生测试集
python3 src/tools/run_negative_tests.py --repo src --cxx g++  # 负向测试（必须编译失败）
python3 src/tools/check_layout.py --repo src                  # 公开面布局守卫
```

编译选项 `-std=c++98 -Wall -Wextra -pedantic` 由库的 INTERFACE 属性带出，
使用者只需 `target_link_libraries(app cxx14::smart_ptr)`。

## C++14 公开接口对齐（type_traits / atomic / move）

三个基础模块按 **GCC 6.4 libstdc++ 的 C++14 公开头**逐项对齐；原则是"能等价
则等价、只能近似则写清差异、C++98 根本不可模拟的名字显式记录不模拟"，不以
假实现充数：

| 模块 | 对齐对象 | 规模与结果 | 文档 |
|---|---|---|---|
| `type_traits` | `include/c++/6/type_traits`（C++14） | 704 → 1667 行；**59 个公开名**等价/近似实现（新增 31 个），**62 项不模拟**并逐项写因（`is_trivially_*`/`is_nothrow_*`/`_t` 别名等）；新增测试 165 条编译期断言、负向 +4 | [`docs/类型萃取_C++14对齐.md`](docs/类型萃取_C++14对齐.md) |
| `atomic` | `include/c++/6/atomic` + `bits/atomic_base.h` + `bits/atomic_lockfree_defines.h` | 1229 → 2566 行；**62 等价 + 25 近似 + 5 不模拟**（92 行矩阵）；补齐 `atomic<T>/<T*>` 全部成员、4 形 CAS、fetch 族、37 个类型别名、10 个锁宏、全部自由函数/栅栏；新增测试 314 checks、负向 +9 | [`docs/原子模块_C++14对齐.md`](docs/原子模块_C++14对齐.md) |
| `move` | `<bits/move.h>` / `<utility>` 的移动语义设施 | 565 → 838 行；新增 const/volatile 左值降级、`move_if_noexcept`、受限 `fwd/forward`、move 感知 `swap`（含数组）、`exchange` 两入口；`move_test` 96 → 104 CHECK，新增 37 checks、负向 +3（2 例语义同步收紧） | [`docs/移动语义_C++14能力对齐.md`](docs/移动语义_C++14能力对齐.md) |

三模块保持既有严格契约与门禁：`port_audit` 指标不变（60.5/69.2/66.3/84.3%）、
GCC 原生测试仍 68/68、负向 32 → **48** 例、布局守卫与三端 0 警告保持。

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

实测（el6，GCC 4.4.7，`-std=c++98 -O2 -Wall -Wextra -pedantic`）：14 个测试程序
**0 警告**通过，`diamond_resource_test` 在 `-O0/-O1/-O2/-O3` 各 3 轮均通过，
valgrind 0 error/0 leak，GCC 原生测试重放 68/68，负向测试 48/48。

## 工作流约定

- **唯一真实源**：`honor` 主机上的本仓库；所有代码与提交都在那里。
- **验证在本机**：编译、运行、测试在开发机（g++ 15.2 / clang++ 22.1.2 / cmake 4.2）完成，
  通过 `rsync`（排除 `.git`/`build`）同步源码到本机验证，结果汇总回 honor。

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
