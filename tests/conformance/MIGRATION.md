# 1.1.12 conformance 迁移清单

本清单记录 `tests/conformance/` 与既有对拍测试的关系。1.1.12 的目标是建立**统一、可移植的** std↔cxx14 对照矩阵；既有 `tests/cxx14/**` 的 159 个 C++14 标准模式 TU 覆盖更细的模块行为与历史边界，**全部保留**，不在本轮删除（删除会损失覆盖率，且部分测试依赖模块内部 helper）。

## 新矩阵覆盖

| 模块 | conformance case | 说明 |
|---|---|---|
| algorithm | `lower_bound`, `reverse_rotate`, `sort_find` | 同一表达式/API 的 std oracle vs C++98+cxx14 |
| atomic | `compare_exchange`, `int_ops` | 同一表达式/API 的 std oracle vs C++98+cxx14 |
| bitset | `ops`, `string` | 同一表达式/API 的 std oracle vs C++98+cxx14 |
| chrono | `duration`, `ratio`, `time_point` | 同一表达式/API 的 std oracle vs C++98+cxx14 |
| concurrency | `future`, `mutex_lock`, `thread_atomic` | 同一表达式/API 的 std oracle vs C++98+cxx14 |
| container | `map_set`, `priority_queue`, `reject_emplace_args`, `vector_basic` | 同一表达式/API 的 std oracle vs C++98+cxx14 |
| cstddef | `max_align`, `offsetof`, `size_align` | 同一表达式/API 的 std oracle vs C++98+cxx14 |
| cstdint | `limits`, `max`, `sizes` | 同一表达式/API 的 std oracle vs C++98+cxx14 |
| error | `exception_catch`, `nested_exception` | 同一表达式/API 的 std oracle vs C++98+cxx14 |
| functional | `function_bind`, `hash` | 同一表达式/API 的 std oracle vs C++98+cxx14 |
| iterator | `advance_distance`, `insert_iterator`, `reverse` | 同一表达式/API 的 std oracle vs C++98+cxx14 |
| memory | `addressof`, `allocator` | 同一表达式/API 的 std oracle vs C++98+cxx14 |
| move | `move_forward` | 同一表达式/API 的 std oracle vs C++98+cxx14 |
| smart_ptr | `reject_unique_copy`, `shared`, `unique` | 同一表达式/API 的 std oracle vs C++98+cxx14 |
| tuple | `get_size`, `tie`, `tuple_cat` | 同一表达式/API 的 std oracle vs C++98+cxx14 |
| type_traits | `align`, `constructible`, `traits` | 同一表达式/API 的 std oracle vs C++98+cxx14 |
| typeindex | `hash`, `type_index` | 同一表达式/API 的 std oracle vs C++98+cxx14 |
| umbrella-version | `version` | 同一表达式/API 的 std oracle vs C++98+cxx14 |
| utility | `declval`, `pair`, `reject_pair_convert`, `swap` | 同一表达式/API 的 std oracle vs C++98+cxx14 |
| variadic | `typelist_size` | 同一表达式/API 的 std oracle vs C++98+cxx14 |

## 既有对拍测试处置

- `tests/cxx14/**`（159 TU）：C++14 标准模式对拍，保留为模块级详细测试；不搬入 conformance，避免丢失历史边界/内部 helper 断言。
- `tests/unit/**`（292 TU）：模块业务行为/契约测试，保留。
- `tests/regression/**`（41 TU）：历史缺陷回归，保留。
- `tests/integration/**`（17 TU）：跨模块集成，保留。
- `tests/negative/**`（473 条）：负向编译测试，保留；conformance 的 reject case 只做“std 与 cxx14 都拒绝”的独立对拍，不替代负向套件。

## 未迁移/不纳入的已知差异

- 1.1.11 契约登记的 R 类释放条目（透明算术/位运算 `<void>`、`thread::id` 流输出/限定比较、`set_value_at_thread_exit` 族）：本库当前未实现，不写“std 接受/本库拒绝”的 conformance case 伪装覆盖；留 1.1.13+ 实现。
- `cxx14::swap` 标量/指针重载（B 边界 K3：避免与宿主 `std::swap` 二义）：不纳入 both case；类/联合 swap 纳入。
- C++98 不可表达的语言特性（lambda、`auto`、变参模板、`decltype`、右值引用）不能作为 target 侧 case；相关能力用模块正测/负向测试覆盖。
