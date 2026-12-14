# functional —— API 差分与模拟

| 项 | 内容 |
|---|---|
| 模块 | `include/cxx14/functional/`（聚合头 `functional.hpp`；`function.hpp`、`bind.hpp`、`function_objects.hpp`、`invoke.hpp`） |
| 标准头 | `<functional>` |
| 差分口径 | C++11 计入 C++14；C++17 及以后排除 |
| 判定档位 | A 可模拟 / B 有边界 / C 不可诚实模拟（不提供）/ D 废弃（不模拟） |
| 契约 | [functional.md](../test-contract/functional.md) |
| 来源 | 原五域文档中的本模块部分（已按模块拆分、校正） |

## 1 差分（C++14 相对 C++98）

- C++11 新增：`function`、`bind`/`placeholders`、`mem_fn`、`reference_wrapper`/`ref`/`cref`、`hash`、`bit_and/bit_or/bit_xor`、`bad_function_call`、`is_bind_expression`/`is_placeholder`。
- C++11 废弃：`bind1st`/`bind2nd`/`ptr_fun`/`mem_fun`/`mem_fun_ref`/`not1`/`not2`/`unary_function`/`binary_function`（C++17 移除）；`invoke` 是 C++17 名字，本库作为 INVOKE 语义的**公开扩展**提供（`functional/invoke.hpp`）。
- C++14 对 `<functional>` 无新增接口（透明函数对象 `less<>` 等属 C++14，按 C++98 可表达性提供）。
- **废弃（D）**：上述 C++11 废弃族不模拟。

## 2 模拟判定与边界

| 组 | 判定 | 说明 / 边界 |
|---|---|---|
| `function` | **B** | 自研类型擦除（小对象优化/堆分配）；可调用体拷贝/移动语义与标准一致；目标为空时 `bad_function_call` |
| `bind` / `placeholders` | **B** | 变参上限 **0~8**；嵌套 bind 与占位符替换按标准；超出需显式 lambda 形态（C++98 无 lambda，用函数对象） |
| `mem_fn` / `_Mem_fn` | **A（B：SFINAE 边界）** | A5 已修复 SFINAE 友好性：实参不匹配时检测表达式按 SFINAE 失败（与 std 一致），false positive 16→0；0~8 元与 cv/volatile 形态按能力分档 |
| `reference_wrapper`/`ref`/`cref` | **A** | 纯包装；绑定到临时量的 const 限制按标准 |
| `hash`、`bit_and/or/xor`、`less` 等函数对象 | **A** | 纯模板/平凡实现 |
| `invoke`（C++17 名字） | **A（公开扩展）** | 为 `function`/`bind`/`mem_fn` 的 INVOKE 语义提供公开入口，不计入 C++14 等价条目 |
| `bind1st` 等废弃族 | **D** | 不模拟 |

## 3 实现要点

- **必须自研**：`function`（类型擦除）、`bind`（占位符展开）、`reference_wrapper`、`mem_fn`；`bind` 用 0~8 元重载生成。
- **必须复用**：C++98 的 `unary_function`/`binary_function` 形态（公开面不导出）、宿主 `std::hash` 可复用处。
- `mem_fn` 的检测探针在 C++14 标准模式使用 `sizeof(decltype(...))` 规避 MSVC 依赖表达式替换限制（b9 探针先例）；旧 GCC 4.4 走保守 CV/实参类型级判据。
- `invoke` 作为公开扩展，不放进 C++14 差分等价清单。

## 4 已知边界与校验

- 契约：`functional.md`；单测 `tests/unit/functional/`、回归 `hunt_ex_a5_mem_fn_sfinae_test.cpp`。
- 已知边界：`bind` 0~8 元上限；`mem_fn` 在旧编译器（GCC4.4/clang3.4/3.8）的保守档（能力宏分档）；函数对象 const/volatile 组合按能力分档。
- `function` 的目标对象要求可拷贝（C++11 标准要求）；move-only 可调用体不在 A 类承诺内。
