# 1.1.11 负向测试修订 · cstddef 模块报告

| 项 | 内容 |
|---|---|
| 版本 / 属性族 | 1.1.11 负向测试修订（N1/N2/N3 重分类） |
| 模块 | `cstddef`（`cxx14/cstddef.hpp`，类型/宏公开面） |
| 任务 | task-271 |
| 分支 / 基线 | `ver1111/integration`，1.1.10 发布后基线 `40de7fe5` |
| 参考 | C++14 N4140（`[support.types]`、`[class]`、`[expr.dynamic.cast]`、`[expr.sizeof]`、`[expr.add]`）；GCC 6.4 `third_party/gcc-6.4/`（`include/c++/6/cstddef`、`include/aarch64-linux-gnu/c++/6/bits/c++config.h`）；宿主 g++ 15.2.0 / clang++ 22.1.2 `-std=c++14` |
| 结论 | 负向 **10 条 → 9 条**；N1 **8 条**、N2 **1 条**、**N3 清零**（删 1 条实现假设）；库源码零改动 |
| 改动 | `tests/negative/cstddef/` 3 条注释复核；`tests/negative/cxx14/neg_cstddef_*.cpp` 6 条保留并改注释（byte 补 `NEG-STD: c++14`）+ 删除 1 条 N3；本报告 |
| 状态 | **完成**（已实测回填；共享契约 `cxx14.md` 增量见 §6，由 task-278 串行合并） |

## 0. 结论摘要

- 对 cstddef 全部 10 条负向逐条作 N1/N2/N3 判定（规则见 `docs/1.1.11计划书.md` §3）：**N1 = 8 条，N2 = 1 条，N3 = 1 条**。
- **N3 清零**：删除 `tests/negative/cxx14/neg_cstddef_max_align_t_no_parenthesized_ctor.cpp`。该用例以“`max_align_t` 为聚合、无用户声明 4 参构造函数”为 C++14 强制要求，但 C++14 [support.types]/8 只要求 `max_align_t` 是 **POD 类型**；POD = trivial + standard-layout，**不禁止**非默认的用户构造函数（`M() = default; M(4 args);` 仍 `is_pod` 为真，本机 g++/clang++ 复核通过）。该负向锁定的是 GCC 6.4 `stddef.h` 4 成员聚合实现形状（B-16），非 C++14 可观察属性，故删。
- **N1 补依据**：`max_align_t` 对齐不弱于 `long double`/`void*`/`long long` 三条由 [support.types]/8 “alignment requirement is at least as great as that of every scalar type” 直接支持；`not_polymorphic` 由 POD → [class]/7 standard-layout 无虚函数 + [expr.dynamic.cast]/6 推出；`byte` 是 C++17 新增名、C++14 Table 30 无此名（C++17 名归 N1，照 container 口径）；`offsetof` 由 [support.types]/1 Table 30 列为**宏**、/4 宏语义推出（宏非命名空间实体），B-13 仍登记为“仅转发宿主宏、不包装”的实现边界；`size_t`/`ptrdiff_t` 同型由 [support.types]/6 + [expr.sizeof]/1 与 [support.types]/5 + [expr.add]/6 推出（`sizeof`/指针差结果类型即实现唯一 `size_t`/`ptrdiff_t`）。
- **N2 保留**：`neg_cstddef_nullptr_t_not_exported.cpp`（C++11+ 的 `nullptr_t`/`nullptr`/`decltype` 无法在纯 C++98 表达，库 C class 明确不提供）→ 保留，补写替代写法（`decltype(nullptr)` / 宿主 `std::nullptr_t`）；无需 `NEG-STD`（默认 C++98 模式即证 C++98 不可用）。
- 计数口径说明：任务书/回复写“共 9 条（3 目录 + 6 池）”，实测 1.1.10 发布基线为 **10 条（3 + 7）**（池内 `byte`、`max_align_t_no_parenthesized_ctor`、`max_align_t_not_polymorphic`、`max_align_t_not_weaker_than_long_long`、`nullptr_t`、`ptrdiff_t`、`size_t` 共 7 条；`1.1.8` 2 条 + `1.1.9` 1 条 + `1.1.10` 4 条见 `docs/验证/1.1.10/cstddef.md`）；`docs/验证/1.1.11/README.md` 基线表亦记 cstddef **10（目录 3 + 池 7）**、全仓 527 条。删 1 条 N3 后为 **9 条（3 + 6）**，与任务书数字一致；即任务书数字对应“修订后”，基线为 10，详见 §8。
- 未发现“本应支持的 C++14 接口被负向误锁”：`max_align_t` 的 4 参括号构造并非 C++14 要求；其实现形状锁定保留在正测 `cstddef_cxx14_type_attrs_test.cpp`（`!is_constructible<CxMaxAlign, 4 args>`，与宿主 `std::max_align_t` 对拍），属 GCC 6.4/宿主实现定义项（B-16），不再作为 C++14 标准强制项表述。
- 库源码/正测零改动；`git diff --check` rc=0；仅动写域内 10 个负向文件（9 改 1 删）与本报告。

## 1. 判定规则（口径）

| 类 | 含义 | 处理 |
|---|---|---|
| N1 | C++14 明确禁止（ill-formed/deleted/无匹配/明确不提供）；GCC 6.4 与宿主 std（`-std=c++14`）同样拒绝 | 保留；补 C++14 条款/源码锚点 + 真实诊断 |
| N2 | C++14 合法但 C++98 不可表达，或仅 C++11+ 设施且库明确不提供 | 保留；登记为 B/C 并写清替代写法 |
| N3 | 旧契约/旧分类/实现细节推导，不是标准要求 | 删除或改写；本轮 N3 清零 |

- `NEG-STD` 规则：C++14 用例带 `// NEG-STD: c++14`；C++98 用例不带（默认 `-std=c++98`）。本轮为 `neg_cstddef_byte_not_exported.cpp` 补 `NEG-STD: c++14`（原无标记、按 c++98 跑；其口径是“C++14 也不提供 C++17 名”，改在 C++14 模式下验证更准确）。
- 依据顺序：C++14 标准条款（N4140 在线草案 + 本地 GCC 6.4 对照）→ GCC 6.4 源码锚点 → 真实编译诊断。`docs/1.1.10/cstddef.md` 中“聚合、无用户构造函数、非多态”均列为“标准强制项”的旧表述本次按条款更正（非多态确为 POD 推论；聚合/无 4 参构造仅是实现形状，见 §3）。

## 2. 10 条分类总表

| # | 用例文件 | 原契约点 | 判定 | 依据 / 处理 |
|---|---|---|---|---|
| 1 | `tests/negative/cstddef/neg_cstddef_max_align_t_not_weaker_than_long_double.cpp` | cxx14 #19 / B-10 | **N1** | C++14 [support.types]/8：`alignof(max_align_t) >= alignof(long double)`（`long double` 属 scalar type）；GCC 6.4 x86_64 对齐 16（1.1.10 基线）；诊断 `static assertion failed`（行 25）。补条款依据，保留 |
| 2 | `tests/negative/cstddef/neg_cstddef_max_align_t_not_weaker_than_pointer.cpp` | cxx14 #19 / B-10 | **N1** | C++14 [support.types]/8：对象指针属 scalar type，`alignof(max_align_t) >= alignof(void*)`；GCC 6.4 x86_64 对齐 8；诊断行 26。补条款依据，保留 |
| 3 | `tests/negative/cstddef/neg_cstddef_offsetof_not_namespaced.cpp` | cxx14 #19 / B-13 | **N1** | C++14 [support.types]/1 Table 30 把 `offsetof` 列为宏（`Macros: NULL, offsetof`），/4 为宏语义；宏不入命名空间，C++14 不声明 `std::offsetof`/`cxx14::offsetof` 实体；GCC 6.4 `cstddef:49` 仅 `#include <stddef.h>` 转发宏；诊断 `expected unqualified-id before ‘__builtin_offsetof’`（行 29）。B-13 保留为公开面边界；补 Table 30 依据 |
| 4 | `tests/negative/cxx14/neg_cstddef_byte_not_exported.cpp` | cxx14 #20 / C class | **N1** | C++17 才把 `std::byte` 加入 `<cstddef>`；C++14 [support.types]/1 Table 30 无 `byte` 名；GCC 6.4 `cstddef` 无 `byte`；诊断 `‘byte’ is not a member of ‘cxx14’`（行 21）。补 C++14 依据并加 `NEG-STD: c++14`，保留 |
| 5 | `tests/negative/cxx14/neg_cstddef_max_align_t_no_parenthesized_ctor.cpp` | cxx14 #19 / B-11 | **N3 → 删除** | 锁定“聚合、无用户 4 参构造”实现形状；C++14 只要求 max_align_t 为 POD，不禁止非默认用户构造（反例探针 `struct M { long double a; long long b; void *c; void (*d)(); M() = default; M(long double, long long, void*, void(*)()); };` 在 g++/clang++ `-std=c++14` 下 `is_pod/is_trivial/is_standard_layout` 全真且 4 参括号构造合法）。属 GCC 6.4 形状（B-16），非标准属性，删 |
| 6 | `tests/negative/cxx14/neg_cstddef_max_align_t_not_polymorphic.cpp` | cxx14 #19 / 1.1.7 | **N1** | C++14 [support.types]/8 要求 POD；[class]/7 standard-layout 无虚函数/虚基类；[expr.dynamic.cast]/6 源类型须多态 → `dynamic_cast<void*>(max_align_t*)` 必 ill-formed；GCC 6.4 `max_align_t` 无虚函数；诊断 `source type is not polymorphic`（行 26）。补 POD 推导依据，保留 |
| 7 | `tests/negative/cxx14/neg_cstddef_max_align_t_not_weaker_than_long_long.cpp` | cxx14 #19 / B-11 | **N1** | C++14 [support.types]/8：`long long` 属 scalar type，`alignof(max_align_t) >= alignof(long long)`；GCC 6.4 x86_64 标量对齐 ≤16；诊断行 27。补条款依据，保留 |
| 8 | `tests/negative/cxx14/neg_cstddef_nullptr_t_not_exported.cpp` | cxx14 #20 / C class | **N2** | C++14 [support.types]/9 有 `nullptr_t = decltype(nullptr)`，但 `nullptr` 关键字与 `decltype` 为 C++11 起才可用，纯 C++98 不可表达；库 C class 明确不提供，C++11+ 用宿主 `std::nullptr_t`/`decltype(nullptr)`；默认 C++98 模式诊断 `‘nullptr_t’ is not a member of ‘cxx14’`（行 21）。保留并登记替代写法 |
| 9 | `tests/negative/cxx14/neg_cstddef_ptrdiff_t_not_distinct_type.cpp` | cxx14 #19 | **N1** | C++14 [support.types]/5：`ptrdiff_t` 为实现定义有符号整型；[expr.add]/6：同数组两指针相减结果类型为 `ptrdiff_t` → `decltype((int*)0-(int*)0)` 即实现唯一 `ptrdiff_t`；GCC 6.4 `c++config.h:202` `typedef __PTRDIFF_TYPE__ ptrdiff_t;`；诊断行 45。补条款依据，保留 |
| 10 | `tests/negative/cxx14/neg_cstddef_size_t_not_distinct_type.cpp` | cxx14 #19 | **N1** | C++14 [support.types]/6：`size_t` 为实现定义无符号整型；[expr.sizeof]/1：`sizeof` 结果类型即 `size_t` → `decltype(sizeof(0))` 即实现唯一 `size_t`；GCC 6.4 `c++config.h:201` `typedef __SIZE_TYPE__ size_t;`；诊断行 43。补条款依据，保留 |

小计：10 条 = N1 8（#1 #2 #3 #4 #6 #7 #9 #10）+ N2 1（#8）+ N3 1（#5）；删除后 9 条 = N1 8 + N2 1，N3 0。目录分布：`tests/negative/cstddef/` 3 条（#1–#3，全 N1）；池内 `tests/negative/cxx14/neg_cstddef_*.cpp` 7→6 条（N1 5 + N2 1）。

## 3. N3 删除/改写清单

| 文件 | 处置 | 理由 | 契约同步 |
|---|---|---|---|
| `tests/negative/cxx14/neg_cstddef_max_align_t_no_parenthesized_ctor.cpp` | **删除**（`git rm` 未执行，普通删除即可；工作树中已不存在） | 原注释称“C++14 [dcl.init.aggr] 下聚合只能用花括号初始化；max_align_t 为聚合、无用户构造函数”为 1.1.10 属 B-11 的强制项。核对：C++14 [support.types]/8 只要求 POD（trivial + standard-layout）；[class]/6、/7、/10 不含“聚合”或“禁止非默认用户构造”要求；探针证明带 `M() = default;` 与 4 参用户构造的类仍为 POD 且可括号 4 参构造（g++/clang++ rc=0）。故本负向锁定 GCC 6.4 的 4 成员聚合形状（实现形状，B-16），非 C++14 反例，按 N3 删除。**实现形状的锁定不丢**：正测 `cxx14/cstddef/cstddef_cxx14_type_attrs_test.cpp` 仍断言 `!is_constructible<CxMaxAlign, 4 args>` 并与宿主 `std::max_align_t` 对拍（属 B-16 实现定义项），不再称其为 C++14 强制要求。 | §6 增量建议：§1 #19 表述拆分、§4 删该行并改计数、§7 B-16 注明“聚合/无 4 参构造属实现形状非标准强制”、§14 追加 1.1.11 记录 |

无改写（N3 仅 1 条，直接删除）；无其它负向因 N3 被改写。

## 4. 保留的 N1 清单与 C++14 依据

| 文件 | C++14 条款依据 | GCC 6.4 / 宿主锚点 | 本轮实测诊断（g++ 15.2.0，`-std=c++14`） |
|---|---|---|---|
| `cstddef/neg_cstddef_max_align_t_not_weaker_than_long_double.cpp` | [support.types]/8（POD；align ≥ every scalar type） | `include/c++/6/cstddef:56` `using ::max_align_t;`；x86_64 对齐 16（1.1.10 报告基线） | `:25:43: error: static assertion failed: max_align_t must be at least as aligned as long double` |
| `cstddef/neg_cstddef_max_align_t_not_weaker_than_pointer.cpp` | [support.types]/8（scalar type 含指针） | 同上；`void*` 对齐 8 | `:26:43: error: static assertion failed: max_align_t must be at least as aligned as void*` |
| `cstddef/neg_cstddef_offsetof_not_namespaced.cpp` | [support.types]/1 Table 30（`offsetof` 为宏）、/4（宏语义） | GCC 6.4 `cstddef:49` `#include <stddef.h>`（仅转发宿主宏） | `:29:12: error: expected unqualified-id before ‘__builtin_offsetof’` |
| `cxx14/neg_cstddef_byte_not_exported.cpp` | C++14 [support.types]/1 Table 30 无 `byte`（C++17 新增） | GCC 6.4 `cstddef` 无 `byte`；宿主 `-std=c++14` 同样无 `std::byte`（1.1.10 基线） | `:21:16: error: ‘byte’ is not a member of ‘cxx14’` |
| `cxx14/neg_cstddef_max_align_t_not_polymorphic.cpp` | [support.types]/8（POD）+ [class]/7（无虚函数）+ [expr.dynamic.cast]/6（源须多态） | GCC 6.4 `max_align_t` 4 标量成员，无虚函数/虚基类 | `:26:9: error: cannot ‘dynamic_cast’ ‘& value’ (of type ‘struct cxx14::detail::max_align_t*’) to type ‘void*’ (source type is not polymorphic)` |
| `cxx14/neg_cstddef_max_align_t_not_weaker_than_long_long.cpp` | [support.types]/8 | GCC 6.4 x86_64 标量对齐 ≤16（1.1.10 基线） | `:27:43: error: static assertion failed: max_align_t must be at least as aligned as long long` |
| `cxx14/neg_cstddef_ptrdiff_t_not_distinct_type.cpp` | [support.types]/5 + [expr.add]/6 | GCC 6.4 `include/aarch64-linux-gnu/c++/6/bits/c++config.h:202` `typedef __PTRDIFF_TYPE__ ptrdiff_t;` | `:45:15: error: static assertion failed: cxx14::ptrdiff_t must name the host ptrdiff_t type` |
| `cxx14/neg_cstddef_size_t_not_distinct_type.cpp` | [support.types]/6 + [expr.sizeof]/1 | GCC 6.4 `c++config.h:201` `typedef __SIZE_TYPE__ size_t;` | `:43:15: error: static assertion failed: cxx14::size_t must name the host size_t type` |

- 标准文本核对来源：`https://timsong-cpp.github.io/cppwp/n4140/support.types`（N4140 C++14，[support.types]/1、/4、/5、/6、/8、/9；Table 30）；`[class]/6 /7 /10` 取自 N4140 class 草案页；`[expr.dynamic.cast]/6`、`[expr.sizeof]/1`、`[expr.add]/6` 为 C++14 常规条款（1.1.8/1.1.10 报告同口径）。草案页 `eel.is/c++draft/support.types.layout` 为 C++26 现行文本（`trivially copyable standard-layout` + `is_trivially_default_constructible` 等新措辞），**不**作为 C++14 依据。
- `max_align_t` 三对齐负向按“标量类型”逐一覆盖（`long double`/`void*`/`long long`）；`[support.types]/8` 的 “every scalar type” 已在 C++14 文本中，无“受支持”限定（1.1.10 报告与旧注释的“受支持标量”措辞为兼容性口径，标准原文见上）。
- 说明：N1 证据链为“C++14 条款 + GCC 6.4 锚点 + 真实诊断”，宿主 `std::` 对拍在 1.1.10 正测（`cstddef_cxx14_type_attrs_test.cpp` 的 parity 断言）与 1.1.10 报告中已有基线；本轮未新增 `std::` 对照 probe（避免重复，见 §9）。

## 5. N2 登记与替代写法

| 文件 | 属性 / 原分类 | N2 理由 | 替代写法 | 契约建议 |
|---|---|---|---|---|
| `cxx14/neg_cstddef_nullptr_t_not_exported.cpp` | cstddef #20 / C class | `nullptr_t` 是 C++11 设施：C++14 [support.types]/9 定义 `nullptr_t = decltype(nullptr)`；`nullptr` 关键字与 `decltype` 在纯 C++98 不可用，无法在 C++98 基线表达；库 C class 明确不提供 `cxx14::nullptr_t` | C++11+ 用户直接使用宿主 `std::nullptr_t` 或 `decltype(nullptr)`；C++98 用 `0`/空指针常量（库内 `cxx14::nullptr_t` 不提供） | cxx14 #20 行保持 C class，补“N2：C++98 语言边界，替代 `decltype(nullptr)` / 宿主 `std::nullptr_t`” |

- 该用例无 `NEG-STD` 标记，按默认 `-std=c++98` 运行：在 C++98 模式下 `cxx14::nullptr_t` 不存在（诊断行 21 `‘nullptr_t’ is not a member of ‘cxx14’`）。在 C++14 模式下亦不提供（C class 收缩，1.1.10 基线已证）；本轮未改其运行模式。
- 替代写法说明：`decltype(nullptr)` 自 C++11 起可用；C++98 无 `nullptr` 字面量，空指针用 `0`。本库不因 C++11/14 宿主可用而把 `cxx14::nullptr_t` 加入 C++98 公开面（C class 决策）。

## 6. 契约更新（增量建议；`docs/test-contract/cxx14.md` 由 task-278 串行合并）

按 1.1.11 计划，cstddef/cstdint worker 不直接改共享 `docs/test-contract/cxx14.md`，以下增量交 umbrella-version（task-278）：

1. **§0 计数**：`tests/negative/cxx14/` 30 → **29**（删 1 条 N3）；`tests/negative/cstddef/` 保持 3；池内 cstddef 7 → 6；全仓负向计数按计划汇总口径由 task-278 统一回填（本模块 -1）。公开头行数（`cstddef.hpp` 52 行等）无变化。
2. **§1 行 #19（`cxx14/cstddef.hpp` 公开面）**：正文把“标准强制”与“GCC 6.4 实现形状锁定”拆开：
   - 标准强制：C++14 [support.types]/8 `max_align_t` 为 POD 且对齐 ≥ 任何标量类型（⇒ 非多态、trivial、standard-layout）；/1/4 `offsetof` 为宏；/5 `ptrdiff_t`、/6 `size_t` 为实现定义整型；`size_t`/`ptrdiff_t` 与宿主同型（转发 typedef）；/9 `nullptr_t` 为 C++11+ 设施（C class 不提供）。
   - 实现形状/GCC 6.4 锁定（B-16）：4 个公开标量成员、无用户声明 4 参构造、聚合可花括号初始化、`sizeof/alignof` 尺寸（48/16 x86_64 等）；正测 parity 断言保留，**不再**把“聚合、无用户构造函数”写成 C++14 强制项。
   - `byte` 保持 C class（C++17 新增名，C++14 不提供）。
3. **§4 负向表**：删除 `#19 neg_cstddef_max_align_t_no_parenthesized_ctor.cpp` 行；其后行号与说明顺延/注明；§4 说明段由“cxx14 30 条（1.1.10 新增 14：cstddef 4 #17–#20…）”改为“29 条（1.1.10 新增 14；1.1.11 删 1 条 N3：cstddef `no_parenthesized_ctor`）”。`neg_cstddef_byte_not_exported.cpp` 标注补 `NEG-STD: c++14`。
4. **§7（B 边界）**：B-10 对齐保证保持（补 [support.types]/8 条款）；B-11 保留“聚合/4 成员形状”但明确为实现形状锁定/宿主 ABI 边界（非 C++14 强制）；B-13 `offsetof` 宏边界保留（补 Table 30 依据、N1）；B-16 保留 GCC 6.4 形状/尺寸基线；#20 `nullptr_t` 标 N2 + 替代写法。
5. **§14**：追加“1.1.11 负向测试修订（cstddef）”小节：10→9、N1 8、N2 1、N3 1 删除、验证结果（见 §7）、共享契约增量来源本报告 §6。无 1.1.11 库改动（P0=0/P1=0/P2=0 本轮仅负向修订）。
6. 若 task-278 需要 N1 逐条依据表，可直接引用本报告 §2/§4；N2 表引用 §5。

## 7. 负向计数与验证（真实执行）

环境：`/home/wpx/桌面/tmp/cxx14-111-base`（分支 `ver1111/integration`，HEAD `40de7fe5`，1.1.10 tag 已发布）；g++ `15.2.0-16ubuntu1`、clang++ `22.1.2 (1ubuntu1)`、cmake 4.2.3、ninja 1.13.2。所有编译/负向/构建命令经 `flock /home/wpx/桌面/tmp/cxx14-build.lock` 串行化，输出目录 `/home/wpx/桌面/tmp/cxx14-110b-8/`（`logs/`、`bin2/`），独立 CMake 构建 `/home/wpx/桌面/tmp/cxx14-110b-cmake-cstddef`。

| 项 | 命令 | 真实结果 | 日志 |
|---|---|---|---|
| 负向（cstddef 全集 9 条，g++） | `python3 tools/run_negative_tests.py --repo . --filter cstddef --cxx g++` | **9 项，PASS 9，FAIL 0**（A 0/C 0/B 0），rc=0 | `/home/wpx/桌面/tmp/cxx14-110b-8/logs/neg_cstddef_all_gcc.log` |
| 负向（cstddef 全集 9 条，clang++） | `... --filter cstddef --cxx clang++` | **9 项，PASS 9，FAIL 0**，rc=0 | `.../neg_cstddef_all_clang.log` |
| 负向（目录 3 条，g++/clang++） | `... --module cstddef --cxx g++` / `clang++` | 3/3 PASS ×2（`--module` 仅选 `tests/negative/cstddef/`；9 条全集用 `--filter cstddef`） | `.../neg_cstddef_gcc.log`、`neg_cstddef_clang.log` |
| 真实诊断对拍 | 逐条 `g++ -std=c++{98,14} -c -o /dev/null -Iinclude <file>` | 9 条均命中预期诊断（见 §4 表；byte 为 `NEG-STD` 后 c++14；nullptr_t 为 c++98） | `.../cstddef_neg_diag.log` |
| 测试纯净度（全仓 gate） | `python3 tools/test_purity.py --repo . --gate` | **16/16 PASS**（R1–R16 全 0；扫描 1149 个测试源，负向 519 个；`--module cstddef` 非有效模块名，故跑全仓门禁） | `.../purity_full.log` |
| 契约覆盖（cxx14，未更新共享契约前） | `python3 tools/check_contract_refs.py --repo . --module cxx14` | **5/5 PASS**（A/B 18 行、B 边界 0、标记 173 个/41 文件）；删 N3 不产生幽灵标记；`cxx14.md` 待 task-278 合并后需复跑 | `.../contract_cxx14.log` |
| 严格档 C++98（unit cstddef 7 目标） | `g++/clang++ -std=c++98 -O2 -Wall -Wextra -Werror -pedantic-errors -pthread -Iinclude -Itests` + gtest98 静态对象，逐目标链接运行 | **14/14 PASS**（7 目标 × 2 编译器；含 `cstddef_test` 的 2 个 include 顺序辅助 TU、`odr_link` 2-TU） | `.../logs/cstddef_strict_all.log`、`cstddef_strict_*.err`、`cstddef_unit98_*.out` |
| 严格档 C++14（cxx14 cstddef 6 目标） | `g++/clang++ -std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -pthread -Iinclude -Itests` + gtest 静态对象 | **12/12 PASS**（6 目标 × 2 编译器；含 `odr_link` 2-TU） | 同上 `cstddef_strict_all.log` |
| 独立 CMake 构建 + ctest | `cmake -S . -B /home/wpx/桌面/tmp/cxx14-110b-cmake-cstddef -G Ninja -DCMAKE_BUILD_TYPE=Release`；`ninja` 13 个 cstddef 目标；`ctest -R cstddef --output-on-failure` | configure rc=0；build rc=0；**13/13 tests passed**（`cxx14_module_cstddef` 6 + `cxx14_module_cxx14` 7；总耗时 0.12s） | `.../cmake_cstddef_configure.log`、`cmake_cstddef_build.log`、`ctest_cstddef.log` |
| 空白检查 | `git diff --check` | rc=0 | — |

- 严格档 26 项（7 unit ×2 + 6 cxx14 ×2，含 2-TU 链）无警告无错误（`-Werror -pedantic-errors`）；`cxx14` 测试的 C++14 标准旗标由显式 `-std=c++14` 覆盖。
- 负向运行器 `--filter cstddef` 同时覆盖 `tests/negative/cstddef/` 3 条与 `tests/negative/cxx14/neg_cstddef_*.cpp` 6 条；`--module cstddef` 仅目录 3 条（runner 语义）。
- 未改库源码与正测，故 1.1.10 的正测结论/计数不回退；本次正测运行仅作严格档与 ctest 回归确认。

## 8. 跨模块登记 / 遗留

- **基线计数口径**：任务描述 task-271 写“共 9 条（3 目录 + 6 池）”，实际 1.1.10 基线为 **10 条（3 + 7）**（`docs/验证/1.1.11/README.md` 基线表与 1.1.10 cstddef 报告一致）；本轮按 N3 删除 1 条后为 9 条（3 + 6），即任务数字对应修订后计数。`docs/验证/1.1.11/README.md` 的 cstddef 行“状态/分类/删除/报告”需按本报告回填（本任务写域未含 README，未改）。
- **共享契约增量**：`docs/test-contract/cxx14.md` 由 task-278（umbrella-version）串行合并；本模块增量见 §6。合并后需复跑 `check_contract_refs.py --module cxx14` 并更新标记/计数（cxx14 30→29；§4 #19 删除；§1 #19 表述拆分；§7 B-11/B-13/B-16；§14 追加）。
- **README 1.1.11 行**：`docs/验证/1.1.11/README.md` 中 cstddef 行状态/计数/报告链接需 lead 或 README 维护者按本报告回填（本任务写域未含 README，未改）。
- **正测实现形状锁定（B-16）**：`tests/cxx14/cstddef/cstddef_cxx14_type_attrs_test.cpp:388` 的 `!is_constructible<CxMaxAlign, 4 args>` 与 :169 的 4 成员/聚合断言保留为 GCC 6.4/宿主 parity（实现定义项）；本报告与契约增量建议已明确其非 C++14 强制，不再作为负向审查依据。若后续决定完全释放该实现形状（连正测 parity 一并放宽），属 1.1.11 之外的接口决策，不在本任务写域内。
- **C++98 模式 `nullptr_t`**：C class 不提供，C++11+ 宿主 `std::nullptr_t`/`decltype(nullptr)` 替代；`byte` 保持 C class；均无库源码改动。
- **未发现跨模块 P0/P1**：本轮仅负向测试修订；`offsetof`/`max_align_t` 相关公开面与 1.1.10 结论一致；未触碰 `include/`、`src/`、正测、CMake/profile 或其它模块文件。

## 9. 未执行声明

- 未执行三机 8 配置严格验证（`docs/验证/1.1.11-three-machine.md` 等属发布前/lead 统一执行）；未 bump 版本号、未打 tag、未 commit/切分支/push。
- 未执行全仓负向运行器（仅 `--filter cstddef` 9 条与 `--module cstddef` 3 条；其它模块由各自 worker 负责）；未执行全仓 ctest（仅 cstddef 13 项 + 严格档 26 项）。
- 未改 `docs/test-contract/cxx14.md`（共享契约，task-278 串行合并）；未改 `docs/验证/1.1.11/README.md`/`docs/验证/README.md`/CHANGELOG/版本号（写域外或 lead 维护）；未改 1.1.10 及更早历史报告（`docs/验证/1.1.10/cstddef.md` 中的旧表述在本报告 §2/§3 更正，历史报告保持发布快照）。
- 未新增 `std::` 对照探针（沿用 1.1.10 正测 parity 断言与报告基线）；未在 C++14 模式下单独重跑 `nullptr_t` 负向（只按默认 c++98，与 C class 决策一致）。
- 未执行远程机/ssh；所有本机命令经 `flock` 串行、输出位于 `/home/wpx/桌面/tmp/cxx14-110b-8` 与 `/home/wpx/桌面/tmp/cxx14-110b-cmake-cstddef`。
- 当前仅完成本模块 task-271 的报告/负向修订/验证；队列中其它 1.1.11 任务未领取（task-271 完成后按 lead 指令回报并继续队列）。
