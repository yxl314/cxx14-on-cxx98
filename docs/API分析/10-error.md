# error —— API 差分与模拟

| 项 | 内容 |
|---|---|
| 模块 | `include/cxx14/error/`（聚合头 `error.hpp`；`exception.hpp`、`system_error.hpp`） |
| 标准头 | `<exception>`、`<system_error>` |
| 差分口径 | C++11 计入 C++14；C++17 及以后排除 |
| 判定档位 | A 可模拟 / B 有边界 / C 不可诚实模拟（不提供）/ D 废弃（不模拟） |
| 契约 | [error.md](../test-contract/error.md) |
| 来源 | 原五域文档中的本模块部分（已按模块拆分、校正） |

## 1 差分（C++14 相对 C++98）

- C++11 新增：`exception_ptr`、`current_exception`、`rethrow_exception`、`make_exception_ptr`、`nested_exception`/`throw_with_nested`/`rethrow_if_nested`、`exception_ptr` 比较；`<system_error>`：`error_code`/`error_condition`/`error_category`/`system_error`/`system_category`/`generic_category`/`errno` 常量/`is_error_code_enum`。
- C++11 废弃：`unexpected`/`unexpected_handler`/`set_unexpected`、`copy_exception`；C++17 废弃 `uncaught_exception()`、后续 `uncaught_exceptions()`。
- **不提供（C）**：`get_terminate()`（#31）、`hash<error_code>` 特化（#32）、`get_new_handler()`（#51）、`type_info::hash_code()`（#52）；C++17 的 `uncaught_exceptions()` 属 C++14 口径外（文档登记，不占契约行）。
- **废弃/政策 D（不提供）**：`uncaught_exception()`（#28）、`unexpected` 族（#29）、`copy_exception`（#30）、`bad_array_new_length`（#53，C++11 新增但按政策 D 不提供）不模拟。
- C++14 对 `<exception>`/`<system_error>` 无新增接口；1.1.8 补 `[[noreturn]]` 消费点（`rethrow_exception` 为 `[[noreturn]]` 且**非** `noexcept`）、`error_code` 对齐与抽象 `error_category` TLS 边界登记（P0=0、B6/C4；见 §4）。

## 2 模拟判定与边界

| 组 | 判定 | 说明 / 边界 |
|---|---|---|
| `exception_ptr`/`current_exception`/`rethrow_exception`/`make_exception_ptr` | **A（B：ABI 边界）** | 唯一公共壳在 `error/exception.hpp`；所有操作经 `exception_ptr_ops<platform_id>` 分派；Itanium 路径委托宿主 libstdc++ C++11 ABI 入口（CXXABI_1.3.3），libc++abi 用 `__cxa_*` 引用计数原语，MSVC 走 vcruntime `__ExceptionPtr*` |
| `nested_exception`/`throw_with_nested`/`rethrow_if_nested` | **A** | 基于 `exception_ptr` 实现 |
| `error_code`/`error_condition`/`error_category`/`system_error` | **A** | 纯值类型；与 C++14 语义一致 |
| 旧 GCC 4.4.7 运行库的 terminate 行为 | **B** | `error#13` 已登记：老运行库的 terminate 路径差异，契约写明 |
| `uncaught_exception()`/`unexpected*`/`copy_exception` | **D** | 标准已废弃，不模拟 |
| `bad_array_new_length`（#53） | **D** | C++11 新增但按政策 D 不提供（`error` 只 using 宿主 C++98 `<new>` 公开面） |
| `get_terminate()` / `hash<error_code>` / `get_new_handler()` / `type_info::hash_code()`（#31/#32/#51/#52） | **C** | 不提供：C++11 新增查询/哈希入口在 C++98 宿主无等价物，负向锁定 |
| `uncaught_exceptions()`（C++17） | 不提供（C++14 口径外） | 不占契约行 |
| 标准属性/对齐/TLS 边界（#21–#23 负向锁定） | **B** | `rethrow_exception` 的 `[[noreturn]]` 不可误加 `noexcept`；`error_code` 自然对齐不弱于指针；抽象 `error_category` 不可 `thread_local` 定义 |

## 3 实现要点

- **唯一公共壳**：`error/exception.hpp`；`detail/platform/abi/{itanium,libcpp,msvc}.hpp` 只保留 ABI 原语，不定义公开类。
- Itanium ABI 不自管异常对象布局：命令式调用宿主 libstdc++ 的 C++11 ABI 入口（`_ZSt17current_exceptionv` 等），老运行库/现代运行库都可用（el6 GCC4.4.7 实测跨线程 + valgrind 0 错误）。
- `system_error` 为纯值类型；`error_category` 的虚函数按标准语义实现；`errno` 常量来自宿主 `<cerrno>` 映射。
- MSVC 原语层走 vcruntime；`-DCXX14_ABI_GNU_HOST_EP=0` 的研究回退保留但默认不用（老运行库不安全）。

## 4 已知边界与校验

- 契约：`error.md` 共 53 行（A 39 / B 6 / C 4 / D 4）；单测 `tests/unit/error/` 12 TU / 106 TEST；`tests/cxx14/error/` 4 TU / 23 TEST；负向 23 条（含 1.1.8 新增 3 条）；集成 `integration/error_future_test.cpp`；1.1.8 复核报告 `docs/验证/1.1.8/error.md`（P0=0、B6/C4）。
- 平台边界：`exception_ptr` ABI 依赖平台；老 libstdc++（4.4.7）terminate 路径、无 CXXABI 入口的极老运行库按 B 类登记；不支持跨 DSO 的异常对象身份承诺。
- `nested_exception` 的 `dynamic_cast` 依赖 RTTI（本库默认开 RTTI；`-fno-rtti` 不在承诺面）。
