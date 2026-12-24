# 1.1.11 负向测试修订 · move 模块报告

| 项 | 内容 |
|---|---|
| 版本 / 属性族 | 1.1.11 负向测试修订（N1/N2/N3 重分类） |
| 模块 | `move`（单头 `include/cxx14/move/move.hpp`，1,457 行；C++98 移动语义载体） |
| 任务 | task-274 |
| 分支 / 基线 | `ver1111/integration`，1.1.10 发布后基线 `40de7fe5`（工作树 `/home/wpx/桌面/tmp/cxx14-111-base`） |
| 参考 | C++14 N4140（`[class.conv.ctor]`、`[dcl.init.ref]`、`[expr.dynamic.cast]`、`[utility.swap]`、`[utility.exchange]`、`[forward]`、`[swappable.requirements]`、`[utility.arg.requirements]`）；GCC 6.4 `third_party/gcc-6.4/`（`include/c++/6/utility:252-256`、`include/c++/6/bits/move.h:139-148`）；宿主 g++ 15.2.0 / clang++ 22.1.2 `-std=c++14` 对拍探针 |
| 结论 | 负向 **24 条 → 23 条**；N1 **13 条**、N2 **10 条**、**N3 清零**（删 #15 实现/访问控制形状锁定）；库源码与正测零改动 |
| 改动 | 删 `tests/negative/move/neg_move_tag_void_ctor_private.cpp`；改 `tests/negative/move/` 其余 23 条（仅增 `1.1.11 N1/N2 依据` 注释、行号顺延）；改 `docs/test-contract/move.md`（§0、§3、§7、§15）；新增本报告 |
| 状态 | **完成**（已实测回填；共享契约 `docs/test-contract/cxx14.md` 由 task-278 串行合并，增量建议见 §6） |

## 0. 结论摘要

- 对 move 全部 24 条既有负向逐条作 N1/N2/N3 判定（规则见 `docs/1.1.11计划书.md` §2.1）：**N1 = 13 条，N2 = 10 条，N3 = 1 条**。
- **N3 清零（删 1 条）**：删除 `tests/negative/move/neg_move_tag_void_ctor_private.cpp`（旧 §3 #15）。该用例仅锁定 `tag<void>` 私有默认构造的访问控制路径：`tag<void>` 的“不可默认构造”是本库 1.1.7 引入的**访问控制形状**，C++14 无 `tag<void>` 对象，无标准强制面；同类断言已由正测 `tests/cxx14/move/move_cxx14_virtual_final_test.cpp:214`（`EXPECT_FALSE(is_default_constructible<tag<void>>::value)` 等）与 `tests/cxx14/move/move_cxx14_link_odr_test.cpp:126-130` 静态断言锁定，删除负向后该属性仍被锁。编号不重排（#15 空缺，其余沿用）。
- **N1 = 13 条**：`#4`、`#5`、`#7`、`#10`、`#13`、`#14`、`#18`、`#19`、`#20`、`#21`、`#22`、`#23`、`#24`。均满足“C++14 明确禁止/无匹配/不提供，且 GCC 6.4 与宿主 std 同样拒绝”：std 对拍探针全 rc=1（见 §4、§7），并有 C++14 条款/源码锚点。
- **N2 = 10 条**：`#1`、`#2`、`#3`、`#6`、`#8`、`#9`、`#11`、`#12`、`#16`、`#17`。均满足“C++14 合法，但本库为 C++98 载体/交付形态边界”：std 对拍探针全 rc=0（`p_tls_const` 见下），并给出替代写法（见 §5）。
- **判断修正**：`#17`（`thread_local const T` 不可被 `rvalue` 窃取）按 **N2** 而非 N1——C++14 `std::move(const thread_local T&)` 对可拷贝类型合法走拷贝（`p_tls_const` clang rc=0；g++ 仅 `-Werror=redundant-move`，去 `-Werror` rc=0），本库载体只接受非 const 窃取入口且不做 `const_cast`，替代为直接拷贝/传 const 引用；`#8/#9/#11` 同属 N2（std 对拍 rc=0）；`#16` `alignas(512)` 超 256 对齐桶按 N2（C++14 栈对象合法 rc=0，本库为 C98 对齐桶上限的设计边界，§6.5）。
- 未发现“本应支持的 C++14 接口被负向误锁”（无 N3 之外的误锁）；1.1.10 P0（`exchange` 泛型入口）与 `tag<void>` 拷贝/赋值私有补齐不回退。
- 契约 `docs/test-contract/move.md` 315 行；`check_contract_refs --module move` **5/5 PASS**（A/B 31、B 边界 4、标记 148/20 文件，与改前一致）；`test_purity --module move --gate` **16/16 PASS**；两编译器负向各 **23/23 PASS**；`git diff --check` 仅全仓命中并行 worker 的 `docs/test-contract/algorithm.md` 尾空行，本模块文件 rc=0。
- **库源码 0 改动**（`include/cxx14/move/move.hpp` 1457 行未动）；正测 0 改动；仅动写域内 23 个负向文件（+1 删除）、`docs/test-contract/move.md`、本报告。

## 1. 判定规则（口径）

| 类 | 含义 | 处理 |
|---|---|---|
| N1 | C++14 明确禁止（ill-formed/deleted/无匹配/明确不提供）；GCC 6.4 与宿主 std（`-std=c++14`）同样拒绝 | 保留；补 C++14 条款/源码锚点 + std 对拍拒绝证据 + 真实诊断 |
| N2 | C++14 合法但 C++98 不可表达，或本库 C++98 载体/交付形态的已登记边界 | 保留；登记 N2/既有 B/C，写清 C++14 合法面与替代写法 |
| N3 | 旧契约/旧分类/实现细节推导，不是标准要求，也不是已登记的语义边界 | 删除或改写；本轮 N3 清零 |

- `NEG-STD` 规则：C++14 用例带 `// NEG-STD: c++14`；C++98 用例不带（默认 `-std=c++98`）。本轮既有 17 条 C++98 口径（#1–#17 中除 #13–#17 外的 12 条；#13–#17 为 C++14）不变；`#18–#24` 均 `NEG-STD: c++14`。删除的 #15 原为 C++14 口径。
- 依据顺序：C++14 标准条款 → GCC 6.4 源码锚点 → 宿主 std 对拍（`-std=c++14` 同档真实编译结果，错误形态可不同）→ 本库负向诊断。
- “std 对拍”不要求诊断措辞一致（负向用 `NEG-EXPECT` 措辞无关）；N1 只要求 std 同档拒绝（rc≠0），N2 要求 std 同档接受（rc=0）且本库按已登记边界拒绝。

## 2. 24 条分类总表

| # | 用例文件 | 原契约点（§3） | 判定 | 依据 / 处理 |
|---|---|---|---|---|
| 1 | `tests/negative/move/neg_move_literal_rejected.cpp` | C 类：裸字面量作 move 实参不提供 | **N2** | C++14 `std::move(42)` 合法（`p_move_literal` std rc=0）；本库 `move(T&)` 不接受右值/字面量，C++98 载体边界；替代：`cxx14::rvalue<int>`/`tag<int>` 显式构造或直接值 |
| 2 | `tests/negative/move/neg_move_temp_object_rejected.cpp` | C 类：类临时量作 move 实参不提供 | **N2** | C++14 `std::move(T())` 合法（`p_move_temp` std rc=0）；C++98 无右值引用/临时量绑定；替代：具名对象 + `tag`/`rvalue` |
| 3 | `tests/negative/move/neg_rvalue_reference_not_provided.cpp` | C 类：`rvalue<T&>` 引用载体不提供 | **N2** | C++14 无 `rvalue<T&>` 类型；引用载体在 C++98 无对齐存储可持有；替代：`tag<T&>`（引用打标）/裸左值 |
| 4 | `tests/negative/move/neg_tag_implicit_conversion.cpp` | A 约束：tag 构造 explicit（普通左值不能隐式移动） | **N1** | `[class.conv.ctor]`/`[dcl.init.ref]`：显式构造不得隐式转换；std 参照 `int&& r = lvalue` 拒绝（`p_implicit_rvref` g++/clang++ rc=1）；本库 `tag<T>` 构造 explicit，左值不自动变标签 |
| 5 | `tests/negative/move/neg_swap_const_rejected.cpp` | C 标准约束：const 对象不可 swap | **N1** | `[swappable.requirements]`/`[utility.swap]`：`swap(T&,T&)` 不可绑定 const；`std::swap(const&,const&)` 拒绝（`p_swap_const` rc=1） |
| 6 | `tests/negative/move/neg_swap_scalar_rejected.cpp` | C 边界：`cxx14::swap` 不覆盖标量（用 std::swap） | **N2** | C++14 `std::swap(int&,int&)` 合法（`p_swap_scalar` std rc=0）；本库 swap 只面向类类型以避开与 std 重载/标量特化歧义；替代：`std::swap`/手动临时量 |
| 7 | `tests/negative/move/neg_swap_nocopy_nomove.cpp` | A 约束：既无 tag 入口又不可拷贝的类型不可 swap | **N1** | `[utility.swap]` 要求 MoveConstructible + MoveAssignable（GCC 6.4 `bits/move.h` 同）；无 tag 入口且拷贝不可访问 → 无匹配；`p_swap_nocopy` std rc=1 |
| 8 | `tests/negative/move/neg_move_purecopy_consume.cpp` | B 边界：纯拷贝类型无 tag 消费入口（不静默拷贝） | **N2** | C++14 `T y(std::move(x))` 对纯拷贝类型合法走拷贝（`p_purecopy_consume` std rc=0）；本库移动消费要求 tag 构造入口（不静默拷贝）；替代：直接拷贝 `T y(x)`/传 `const T&` |
| 9 | `tests/negative/move/neg_exchange_purecopy_tag_entry.cpp` | B 边界：纯拷贝类型不能用 exchange tag 入口 | **N2** | C++14 `std::exchange(a, std::move(b))` 对纯拷贝类型合法（`p_exchange_purecopy_tag` std rc=0）；本库 tag 入口要求 tag 移动赋值（`rvalue<T>` 消费）；替代：拷贝入口 `cxx14::exchange(a, b)` |
| 10 | `tests/negative/move/neg_volatile_class_consume.cpp` | B 边界：volatile 结果不可被正常消费 | **N1** | `[dcl.init.ref]` 限定符丢弃禁止；`std::move(volatile T&)` 后构造/绑定 `T&&` 在 std 同样失败（`p_volatile` std rc=1）；本库 `move(volatile T&)` 返回 `volatile tag<T>`，无法被非 volatile 消费入口接受 |
| 11 | `tests/negative/move/neg_move_if_noexcept_moveonly_copyfallback.cpp` | B 边界：move-only + nothrow_move=0 的拷贝回退不可消费 | **N2** | C++14 对显式 `noexcept` 移动的类型 `move_if_noexcept` 返回 `T&&`，move-only 可构造（`p_move_if_noexcept_moveonly` std rc=0）；本库 `nothrow_move` 为公开申报位（默认 `has_tag_ctor`），未声明则回退 `const T&`；替代：特化 `move_traits<T>::nothrow_move=1`/`move_traits_base` 或直接 `tag` 载体 |
| 12 | `tests/negative/move/neg_forward_perfect_forwarding_not_provided.cpp` | C 类：#26 `forward<T>` 任意显式模板实参完美转发不提供（引用折叠形态） | **N2** | C++14 `std::forward<int&>(i)` 等引用折叠合法（`p_forward_intref` std rc=0）；C++98 无引用折叠/右值引用，本库无该形态；替代：`tag<T>`/`rvalue<T>` 载体或裸左值/`const T&` |
| 13 | `tests/negative/move/neg_move_tag_not_polymorphic.cpp` | 1.1.7 无多态证据：`tag<int>` 非多态 | **N1** | `[expr.dynamic.cast]`/6：`dynamic_cast` 源须多态；std 非多态 `dynamic_cast<void*>` 拒绝（`p_nonpoly` rc=1） |
| 14 | `tests/negative/move/neg_move_rvalue_not_polymorphic.cpp` | 1.1.7 无多态证据：`rvalue<int>` 非多态 | **N1** | 同上（`rvalue<T>` 公开派生 `tag<T>`，无虚函数） |
| 15 | `tests/negative/move/neg_move_tag_void_ctor_private.cpp` | 1.1.7 访问控制证据：`tag<void>` 不可默认构造 | **N3 → 删除** | 仅锁访问控制形状；C++14 无 `tag<void>` 对象，“不可构造/可拷贝/可赋值”由正测 `move_cxx14_virtual_final_test.cpp:214`、`move_cxx14_link_odr_test.cpp:126-130` 锁定；见 §3 |
| 16 | `tests/negative/move/neg_move_rvalue_align_over_256_bucket.cpp` | 1.1.8 对齐证据：`rvalue<T>` 对齐桶上限 256，`alignas(512)` 实例化期拒绝 | **N2** | C++14 `alignas(512)` 栈对象合法（`p_align_over256` std rc=0）；本库 C++98 对齐存储/载体桶上限 256（§6.5、B-11），超桶不静默截断；替代：堆对象/直接对齐存储/`aligned_storage` 拆持有 |
| 17 | `tests/negative/move/neg_move_tls_const_not_movable.cpp` | 1.1.8 TLS 证据：`thread_local const T` 不可被 `rvalue<T>` 窃取 | **N2** | C++14 `T y(std::move(c))` 对可拷贝类型合法走拷贝（`p_tls_const` clang rc=0；g++ 仅 `-Werror=redundant-move`，去 `-Werror` rc=0）；本库载体只接受非 const 窃取且不做 `const_cast`；替代：直接拷贝 `T copy(c)`/传 const 引用；`T&& r = std::move(c)` 为 N1 式拒绝（`p_tls_const_ref` rc=1），但本用例锁的是“载体窃取 const TLS”这一 N2 面 |
| 18 | `tests/negative/move/neg_move_tag_convert_extra_arg.cpp` | 1.1.9 A 约束：`tag<Base>(tag<Derived>(d), 0)` 越权第二实参 | **N1** | C++14 参照式 `Base&& r(std::move(d), 0)` 无匹配（`p_tag_convert_extra` std rc=1）；本库 `__tag_ctor_pass` 类类型默认实参拒绝；P0 锁定 |
| 19 | `tests/negative/move/neg_move_tag_convert_brace_arg.cpp` | 1.1.9 A 约束：`(..., {})` 不得借私有默认构造通过 | **N1** | C++14 参照式 `Base&& r(std::move(d), {})` 无匹配（`p_tag_convert_brace` std rc=1）；本库命中私有默认构造/无匹配；P0 锁定 |
| 20 | `tests/negative/move/neg_move_tag_convert_nullptr_arg.cpp` | 1.1.9 A 约束：`nullptr` 第二实参不得被默认实参吸收 | **N1** | C++14 参照式 `Base&& r(std::move(d), nullptr)` 无匹配（`p_tag_convert_nullptr` std rc=1）；本库拒绝；P0 锁定 |
| 21 | `tests/negative/move/neg_move_tag_convert_not_convertible.cpp` | 1.1.9 B 边界：无继承关系 `tag<Other>` 不得转 `tag<Base>` | **N1** | C++14 参照式 `Base&& r(std::move(o))` 无匹配（`p_tag_convert_notconv` std rc=1）；本库 SFINAE/无匹配拒绝（原登记 B 边界；按 1.1.11 口径 std 同拒 → N1） |
| 22 | `tests/negative/move/neg_exchange_null_pointer_literal.cpp` | 1.1.10 B 边界：`0` 不冒充空指针常量 | **N1** | `std::exchange(p, 0)` 无匹配（`p_exchange0` std rc=1；`bits/move.h:139-148`）；本库泛型入口 `U&&` 不把 `0` 转成 `int*`；空指针写 `nullptr` |
| 23 | `tests/negative/move/neg_exchange_heterogeneous_not_assignable.cpp` | 1.1.10 B 边界：异型 `U&&` 不解救不可赋值目标 | **N1** | `std::exchange(target, 5)` 无匹配（`p_exchange_hetero` std rc=1）；`[utility.exchange]` 要求新值可赋给目标；本库同样拒绝 |
| 24 | `tests/negative/move/neg_exchange_mismatched_tag_rejected.cpp` | 1.1.10 B 边界：错配 tag 被泛型入口排除 | **N1** | `[utility.exchange]` 新值类型须可赋值给 `T`；std 对拍 `p_exchange_mismatch` rc=1（新值类型不可赋值）；本库泛型入口排除 tag/rvalue，错配 tag 无匹配 |

> 计数：24 条 = N1 13（#4/#5/#7/#10/#13/#14/#18–#21/#22–#24）+ N2 10（#1/#2/#3/#6/#8/#9/#11/#12/#16/#17）+ N3 1（#15，删除）。删除后 **23 条 = N1 13 + N2 10 + N3 0**。

## 3. N3 删除/改写清单

| 旧 # | 用例文件 | 旧口径 | 处理 | 理由 | 替代锁定 |
|---|---|---|---|---|---|
| 15 | `tests/negative/move/neg_move_tag_void_ctor_private.cpp` | 1.1.7 访问控制证据：`tag<void>` 默认构造私有、不可构造 | **删除文件**（`rm`，未 `git rm`）；契约 §3 行删除；编号不重排 | 仅锁 `tag<void>` 私有默认构造的访问控制路径；C++14 无 `tag<void>` 对象，无标准强制面；属实现/访问控制形状锁定（N3） | 正测 `tests/cxx14/move/move_cxx14_virtual_final_test.cpp:214`（`is_default_constructible<tag<void>>` 等为 false）与 `tests/cxx14/move/move_cxx14_link_odr_test.cpp:126-130` 静态断言；`tag<void>` 空类/不可构造/不可拷贝/不可赋值语义不变 |

- 本轮无其他删除/改写断言；其余 23 条仅新增 `1.1.11 N1/N2 依据` 注释（在 `// NEG-STD` 前或首个 `#include` 前插入 1 行，未改 `NEG-EXPECT`/`NEG-LINE` 值，行号顺延后 NEG-LINE 仍命中；实测 23/23 PASS）。
- `tag<void>` 私有拷贝/赋值（1.1.10 P2）与 `__tag_ctor_pass`（1.1.9 P0）实现未改；`tag<void>` 常量/属性由正测 `move_cxx14_type_member_attrs_test.cpp` 与上述链路继续锁定。

## 4. 保留的 N1 清单与 C++14 依据

| # | 用例 | C++14 依据 / GCC 6.4 锚点 | 宿主 std 对拍（`-std=c++14`） | 本库诊断/断言 |
|---|---|---|---|---|
| 4 | tag 构造 explicit，左值不隐式移动 | `[class.conv.ctor]`、`[dcl.init.ref]`；GCC 6.4 `bits/move.h:78-123` `move` 为显式函数 | `p_implicit_rvref`：`int&& r = lvalue` → g++/clang++ rc=1 | `tag<T>` explicit 构造；负向命中 `no match for`/`cannot convert`/`explicit` |
| 5 | const 对象不可 swap | `[swappable.requirements]`、`[utility.swap]` | `p_swap_const`：`std::swap(const&,const&)` → rc=1 | 拒绝绑定 const |
| 7 | 无 tag 入口且不可拷贝不可 swap | `[utility.swap]`/`[utility.arg.requirements]` | `p_swap_nocopy`：`std::swap(a,b)` → rc=1 | 无匹配/删除访问 |
| 10 | volatile 结果不可消费 | `[dcl.init.ref]` 限定符丢弃禁止；`std::move` 返回 `volatile T&&` | `p_volatile`：`T y(std::move(vx))` → rc=1 | 本库 `move(volatile T&)` 返回 `volatile tag<T>`，无消费入口匹配 |
| 13/14 | 非多态 `tag`/`rvalue` 不能 `dynamic_cast` | `[expr.dynamic.cast]`/6（源类型须多态） | `p_nonpoly`：`dynamic_cast<void*>(&s)` → rc=1 | 负向命中 `not polymorphic` |
| 18 | `tag` 转换额外实参 `0` | `[dcl.init.ref]`、`[over.match]`；参照式 `Base&& r(std::move(d), 0)` 无匹配 | `p_tag_convert_extra` → rc=1 | 命中 `no matching function`/`no matching constructor` |
| 19 | 额外实参 `{}` | 同上（`{}` 不能构造第二形参） | `p_tag_convert_brace` → rc=1 | 命中私有构造/无匹配 |
| 20 | 额外实参 `nullptr` | 同上 | `p_tag_convert_nullptr` → rc=1 | 无匹配 |
| 21 | 非派生 `tag<Other>` → `tag<Base>` | `[dcl.init.ref]`/`[over.match]` 无转换路径 | `p_tag_convert_notconv` → rc=1 | SFINAE/无匹配 |
| 22 | `exchange(p, 0)` 不把 `0` 当空指针 | `[utility.exchange]`、`[conv.ptr]`；`std::exchange(p, 0)` 无匹配（GCC 6.4 `bits/move.h:139-148`） | `p_exchange0` → rc=1 | 命中 `invalid conversion`/`incompatible integer`/`no matching` |
| 23 | 异型不可赋值 `exchange(target, 5)` | `[utility.exchange]`：新值须可赋给 `T` | `p_exchange_hetero` → rc=1 | 命中 `no match for`/`no viable overloaded` |
| 24 | 错配 tag 被泛型 `exchange` 排除 | `[utility.exchange]` 可赋值要求；tag 新值由载体入口同 `T` 承担 | `p_exchange_mismatch` → rc=1 | 命中 `no matching function`/`no match for` |

- 对拍探针目录：`/home/wpx/桌面/tmp/cxx14-110b-8/probe/move_1111/`（`p_*.cpp` + `run.sh`；严格档 `-std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -pthread`；结果 `run_results.txt`）。
- 说明：`#21` 原契约登记为 B 边界（1.1.9）；按 1.1.11 口径“std 同档同样拒绝（rc≠0）”归 **N1**（保留 B1/B4 对构造形状的登记，不矛盾：B 登记本库约束载体，N 分类按标准可观察面）。`#22–#24` 原为 1.1.10 B4 边界锁定，std 同档拒绝（`0` 不转指针、异型不可赋值、错配 tag 无匹配）→ N1。
- 诊断均为本机两编译器真实负向输出（见 §7 日志）；`NEG-EXPECT` 保持措辞无关，未因分类改断言或期望。

## 5. N2 登记与替代写法

| # | 用例 | C++14 合法面（std 对拍） | 本库边界（B/C 登记） | 替代写法 |
|---|---|---|---|---|
| 1 | 裸字面量 move | `std::move(42)` 合法（`p_move_literal` rc=0） | C++98 无右值引用/字面量绑定（C 类不提供） | 具名变量 + `tag`/`rvalue`；或直接值传递 |
| 2 | 类临时量 move | `std::move(T())` 合法（`p_move_temp` rc=0） | 同上 | 具名对象 + `tag`/`rvalue` |
| 3 | `rvalue<T&>` 引用载体 | C++14 无该载体类型（`std::move` 对左值返回 `T&`） | 引用不可持有对齐存储（C 类不提供） | `tag<T&>` 或裸左值 |
| 6 | 标量 swap | `std::swap(int&,int&)` 合法（`p_swap_scalar` rc=0） | 本库 swap 仅类类型，避免标量重载/特化歧义（C 边界） | `std::swap` / 手动临时量 |
| 8 | 纯拷贝类型 move 消费 | `T y(std::move(x))` 合法拷贝（`p_purecopy_consume` rc=0） | 消费点要求 tag 构造入口，不静默拷贝（B 边界） | 直接拷贝 `T y(x)` / `const T&` |
| 9 | 纯拷贝 exchange tag 入口 | `std::exchange(a, std::move(b))` 合法拷贝（`p_exchange_purecopy_tag` rc=0） | tag 入口要求 tag 移动赋值（B 边界） | 拷贝入口 `cxx14::exchange(a, b)` |
| 11 | `move_if_noexcept` + move-only | 显式 `noexcept` 移动返回 `T&&`（`p_move_if_noexcept_moveonly` rc=0） | `nothrow_move` 公开申报位制，默认 `has_tag_ctor`（B 边界 #32） | 特化 `move_traits<T>::nothrow_move=1`/`move_traits_base`，或直接 `tag` 载体 |
| 12 | `forward<int&>` 完美转发 | `std::forward<int&>` 合法（`p_forward_intref` rc=0） | C++98 无引用折叠（C 类 #26 不提供） | `tag<T>`/`rvalue<T>` 载体/裸左值 |
| 16 | `alignas(512)` 超对齐 | C++14 栈对象合法（`p_align_over256` rc=0） | `rvalue<T>` 对齐桶 1..256，超桶实例化拒绝（B-11/§6.5） | 堆分配/直接对象/`aligned_storage` 拆持有 |
| 17 | `thread_local const T` 载体窃取 | `T y(std::move(c))` 合法拷贝（`p_tls_const` clang rc=0；g++ 仅 `-Werror=redundant-move`） | 载体只接受非 const 窃取，不做 `const_cast`（B 边界） | 直接拷贝 `T copy(c)` / 传 `const T&`；不窃取 TLS 常量 |

- 上述 N2 均保留负向用例与 `1.1.11 N2 依据` 注释（写明 C++14 合法面 + 替代写法）；`#16/#17` 在 `docs/test-contract/move.md` §1.4/§6 已有边界登记，`#1/#2/#3/#6/#8/#9/#11/#12` 属既有 C 类/载体语义边界（§1 #24–#27、#29 等），本轮不改 B 行与 §1 分类，仅在 §3 注记与 §15 登记 N2。
- 未新增 B 边界（B1–B4 保持 4 条）；未新增 N1 负向（既有锁已足）；未改库/正测。

## 6. 契约更新

- 已改（本模块自有契约 `docs/test-contract/move.md`，300 → 315 行）：
  - §0：测试目录 `24 条` → `23 条（1.1.11 删 N3 #15 后 23 = N1 13 + N2 10 + N3 0）`；契约维护与完成状态追加 1.1.11 修订（task-274，P0=0、库文件 0 改动、负向 23 条）；报告索引追加 `docs/验证/1.1.11/move.md`。
  - §3：标题 `24 条` → `23 条`；运行行 `24/24` → `23/23` 并保留 1.1.8/1.1.9/1.1.10 历史注记、追加 1.1.11 注记；删 #15 表行（编号不重排，表内 1–14、16–24 共 23 行）；更新行 #4/#5/#7/#10/#13/#14/#18–#21/#22–#24 的契约点口径按 N1，N2 行补“N2/C 边界”口径（表仍为 23 行）。
  - §7：追加 1.1.11 验收条目（P0=0、库 0 改动、负向 23/23 两编译器、contract 5/5、purity 16/16、标记 148/20）；保留 1.1.8–1.1.10 历史验收条目。
  - 新增 §15「1.1.11 负向测试分类修订」：结论、N1 13/N2 10/N3 1→0、逐类依据、std 对拍、删除清单、验证与未执行。
- 共享契约 `docs/test-contract/cxx14.md`（由 task-278 串行合并；本 worker 未改）：建议增量：§0 负向总数 527 → **526**（cstddef 10→9、cstdint 12→11、move 24→23 等由各模块回填后以全仓实测为准）；§4 负向清单 move 24 → 23 并删 #15 行/注明删 N3；1.1.11 备注记录 move 分类 N1 13/N2 10/N3 0；§7 B-10–B-18 不改（move #16/#17 仍为既有 B 边界，N2 分类与 B 登记并存）。
- 行号锚点：`move.hpp` 1457 行未动；B1 `:121-127`/`:483-490`、B2 `:259`/`:1103-1104`/`:127`/`:183`/`:1128`/`:513-520`、B4 `:1438-1450` 均与 1.1.10 版一致（本机 grep 复核）。

## 7. 负向计数与验证（真实执行）

- 负向计数：基线 **24 条**（`tests/negative/move/*.cpp` 24 文件）→ 删除 N3 后 **23 条**（23 文件；N1 13 + N2 10 + N3 0）。
- 运行（本机 g++ 15.2.0 / clang++ 22.1.2；日志 `/home/wpx/桌面/tmp/cxx14-110b-8/logs/`；命令均经 `flock /home/wpx/桌面/tmp/cxx14-build.lock`）：
  - `python3 tools/run_negative_tests.py --repo . --module move --cxx g++` → **23 项，PASS 23 / FAIL 0**（A 违规 0、C 未验证 0、B 收口 0），rc=0；日志 `neg_move_gcc_1111.log`。
  - `python3 tools/run_negative_tests.py --repo . --module move --cxx clang++` → **23 项，PASS 23 / FAIL 0**，rc=0；日志 `neg_move_clang_1111.log`。
  - 既有 24 条中 #17 `neg_move_tls_const_not_movable` 等 N2 仍 PASS；删除 #15 后无幽灵标记/无遗漏。
- 门禁（`/home/wpx/桌面/tmp/cxx14-110b-8/logs/gates_move_1111.log`）：
  - `python3 tools/check_contract_refs.py --repo . --module move` → **5/5 PASS**；A/B 31、B 边界 4、标记 148（20 文件）。
  - `python3 tools/test_purity.py --repo . --module move --gate` → **16/16 PASS**（FAIL 0）。
  - `python3 tools/check_test_includes.py --repo .` → PASS（1601 条 cxx14 include / 21 允许头 / 0 违规）。
  - `python3 tools/check_license_headers.py --repo .` → total=1278 derived=68 self=1210 bad=0。
  - `python3 tools/layer_guard.py --repo .` → PASS（头 162，违规 0，悬空 0；owner 路径内部委派 7）。
  - `python3 tools/platform_guard.py --repo .` → 10/10 PASS。
  - `git diff --check` 全仓：仅 `docs/test-contract/algorithm.md:580: new blank line at EOF.`（并行 worker 文件，非本模块）；`git diff --check -- docs/test-contract/move.md tests/negative/move` → **rc=0**。
- std 对拍：`probe/move_1111/run.sh` 严格档两编译器全部 N1 探针 rc=1、N2 探针 rc=0（`p_tls_const` clang rc=0；g++ 仅 `-Werror=redundant-move`，去 `-Werror` rc=0）；结果 `probe/move_1111/run_results.txt`。
- 未改测试 TU/库头，故未重跑全量 ctest/严格档正测（沿用 1.1.10 基线：ctest move 21/21、cxx14 8 TU+1 辅助/33 TEST、unit 13 TU+2 辅助+1 共享头/117 TEST 双编译器全 PASS）；本轮仅改 23 条负向注释+删 1 条负向+文档，负向/契约/purity 全量实跑见上。
- 写域核对：仅动 `tests/negative/move/`（23 改 1 删）、`docs/test-contract/move.md`、`docs/验证/1.1.11/move.md`；`git status --short` 中本模块仅此三项（其余改动属并行 worker）。

## 8. 跨模块登记 / 遗留

- 跨模块：无新增跨模块断言/负向；move 的 C++14 对拍探针在 `/home/wpx/桌面/tmp/cxx14-110b-8/probe/move_1111/`（scratch，未入库）；未动 `functional/bind.hpp`、`src/libs.cpp`、`function_objects.hpp`、`detail/container/functional.hpp`。
- 共享契约 `docs/test-contract/cxx14.md` 增量由 task-278 串行合并（见 §6）；`docs/验证/1.1.11/README.md` 索引由 lead 收口，本 worker 未改。
- 遗留/观察（非 1.1.11 缺陷，不修）：
  - N2 边界 #1/#2/#3/#6/#8/#9/#11/#12 为设计边界（C++98 载体），沿用 1.1.10 结论；若后续版本引入 C++11+ 档原生 `T&&` 入口，可再评估升级，但会破坏 C++98 单头契约，不在本轮范围。
  - 宿主 GCC 15 `std::hash<const int>` 等实现细节与 `__hash_enum` 的平凡性差异属其他模块，不涉及 move。
  - `tests/cxx14/atomic/` 两条许可头缺失为并行 worker 文件，全局 license 已核实 bad=0（本轮快照 self=1210）。

## 9. 未执行声明

- 未执行：全仓全量 ctest、三机矩阵（GCC 4.4.7 / Clang 3.4 / MSVC）、GCC 6.4 实机、ASan/UBSan/valgrind、`-m32`、`-fno-exceptions`、覆盖率的全仓重算（`tools/coverage_report.py --module move --gate`；本轮未改库/正测，沿用 1.1.10 记录）；链接期 ODR 冲突负向（负向仅 `-c`；2-TU 链接成功为 ODR 正向证据）。
- 未在本轮重跑：严格档全量正测/CMake ctest（未改测试 TU/库头，见 §7）；如 lead 要求可补跑（命令见 `docs/验证/1.1.10/move.md` 与 `docs/1.1.11计划书.md`）。
- 未执行项均不影响本轮“负向分类/删 N3/契约与报告”结论；所有声称的 PASS/rc 均来自本机真实命令输出（日志路径见 §7）。
