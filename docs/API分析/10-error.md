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
- **不提供（C）**：C++17 的 `uncaught_exceptions()`（C++14 口径外）。
- **废弃（D）**：`uncaught_exception()`、`unexpected` 族、`copy_exception` 不模拟。

## 2 模拟判定与边界

| 组 | 判定 | 说明 / 边界 |
|---|---|---|
| `exception_ptr`/`current_exception`/`rethrow_exception`/`make_exception_ptr` | **A（B：ABI 边界）** | 唯一公共壳在 `error/exception.hpp`；所有操作经 `exception_ptr_ops<platform_id>` 分派；Itanium 路径委托宿主 libstdc++ C++11 ABI 入口（CXXABI_1.3.3），libc++abi 用 `__cxa_*` 引用计数原语，MSVC 走 vcruntime `__ExceptionPtr*` |
| `nested_exception`/`throw_with_nested`/`rethrow_if_nested` | **A** | 基于 `exception_ptr` 实现 |
| `error_code`/`error_condition`/`error_category`/`system_error` | **A** | 纯值类型；与 C++14 语义一致 |
| 旧 GCC 4.4.7 运行库的 terminate 行为 | **B** | `error#13` 已登记：老运行库的 terminate 路径差异，契约写明 |
| `uncaught_exception()`/`unexpected*`/`copy_exception` | **D** | 标准已废弃，不模拟 |
| `uncaught_exceptions()` | **C** | C++17 名字，C++14 口径外 |

## 3 实现要点

- **唯一公共壳**：`error/exception.hpp`；`detail/platform/abi/{itanium,libcpp,msvc}.hpp` 只保留 ABI 原语，不定义公开类。
- Itanium ABI 不自管异常对象布局：命令式调用宿主 libstdc++ 的 C++11 ABI 入口（`_ZSt17current_exceptionv` 等），老运行库/现代运行库都可用（el6 GCC4.4.7 实测跨线程 + valgrind 0 错误）。
- `system_error` 为纯值类型；`error_category` 的虚函数按标准语义实现；`errno` 常量来自宿主 `<cerrno>` 映射。
- MSVC 原语层走 vcruntime；`-DCXX14_ABI_GNU_HOST_EP=0` 的研究回退保留但默认不用（老运行库不安全）。

## 4 已知边界与校验

- 契约：`error.md`；单测 `tests/unit/error/`、集成 `integration/error_future_test.cpp`。
- 平台边界：`exception_ptr` ABI 依赖平台；老 libstdc++（4.4.7）terminate 路径、无 CXXABI 入口的极老运行库按 B 类登记；不支持跨 DSO 的异常对象身份承诺。
- `nested_exception` 的 `dynamic_cast` 依赖 RTTI（本库默认开 RTTI；`-fno-rtti` 不在承诺面）。
