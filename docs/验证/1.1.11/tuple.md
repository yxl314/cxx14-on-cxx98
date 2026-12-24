# 1.1.11 负向测试修订 · tuple 模块报告

| 项 | 内容 |
|---|---|
| 版本 / 属性族 | 1.1.11 负向测试修订（N1/N2/N3 重分类） |
| 模块 | `tuple`（`include/cxx14/tuple/tuple.hpp`） |
| 任务 | task-268（原 owner w118b-4，QUOTA 后由 lead 收口） |
| 分支 / 基线 | `ver1111/integration`，1.1.10 发布后基线 `40de7fe5` |
| 参考 | C++14 N4140 `[tuple]`/`[tuple.elem]`/`[tuple.rel]`/`[tuple.helper]`/`[tuple.cnstr]`；GCC 6.4 `third_party/gcc-6.4/include/c++/6/tuple`；宿主 g++ 15.2.0 / clang++ 22.1.2 `-std=c++14` |
| 结论 | 负向 **30 条 → 30 条**（无删除）；N1 **19 条**、N2 **11 条**、**N3 0 条**；库/正测/CMake 零改动 |
| 改动 | 30 条补 `1.1.11 N1/N2 依据` 注释；`docs/test-contract/tuple.md` §18；本报告 |
| 状态 | **完成**（已实测回填） |

## 0. 结论摘要

- 对 tuple 全部 30 条负向逐条判定：**N1 19、N2 11、N3 0**；N3 本身为零，无删除。
- **N2 11 条**：C++11/17 设施或 C++98 载体边界——`allocator_extended_ctor`、`apply`、`initializer_list_ctor`、`piecewise_pair_ctor`（C++11+ 设施，C++98 不可表达/D 类）；`arity9_tuple`、`make_tuple_arity9`、`forward_as_tuple_rvalue`、`tuple_cat_rvalue_source`、`tuple_cat_three_sources`、`tuple_cat_total_arity9`（变参/右值上限）；`get_type_on_tag_tuple_not_provided`（tag 载体 B 边界）。
- **N1 19 条**：`get` 越界/歧义/缺失/空 tuple、元数不匹配/引用元素/void/显式构造、`compare` 元数、`tuple_element` 越界、`final` 继承、EBO 回归、over-aligned 保留、`piecewise_construct`/`tuple_size::value` 只读、`tuple_cat`/默认构造/`{}` 约束 P0 回归、`tuple_cat` 空花括号等。
- 契约 A/B 行不变；负向总数保持 30。
- 库源码/正测/CMake 0 改动；`git diff --check` rc=0；仅动负向、契约与本报告。

## 1. 判定规则（口径）

| 类 | 含义 | 处理 |
|---|---|---|
| N1 | C++14 明确禁止/标准行为；GCC 6.4 与宿主 std（`-std=c++14`）同样拒绝 | 保留；补 C++14 条款/源码锚点 + 真实诊断 |
| N2 | C++14 合法但 C++98 不可表达，或 B 类载体/能力边界 | 保留；登记替代/边界 |
| N3 | 锁内部名/私有访问/本应支持的合法接口 | 删除/改写 |

- `NEG-STD`：保留项中 `NEG-STD: c++14`/`c++98` 保持不变。
- 依据顺序：C++14 条款 → GCC 6.4 源码锚点/公开面 → 宿主 std 探针 → 真实编译诊断。

## 2. N2 11 条

| # | 用例文件 | 依据 / 处理 |
|---|---|---|
| 1 | `neg_allocator_extended_ctor_not_provided.cpp` | C++11 uses_allocator 设施；C++98 不可表达，C 类不提供 allocator_arg 构造 |
| 2 | `neg_apply_not_provided.cpp` | C++17 `[tuple.apply]`；C++14 不要求、C++98 不可表达，D 类不提供 |
| 3 | `neg_initializer_list_ctor_not_provided.cpp` | C++11 `initializer_list` 设施；C++98 不可表达，D 类不提供 |
| 4 | `neg_piecewise_pair_ctor_not_provided.cpp` | C++11 `piecewise_construct` 的 pair 构造属 utility 边界；C++98 不可表达，D 类不提供 |
| 5 | `neg_arity9_tuple.cpp` | B 类：变参模拟上限 0..8 元，9 元 tuple 硬错 |
| 6 | `neg_make_tuple_arity9.cpp` | B 类：`make_tuple` 上限 8 元，9 实参无重载 |
| 7 | `neg_forward_as_tuple_rvalue.cpp` | B 类：C++98 无右值引用，形参 `T&`，右值实参硬错 |
| 8 | `neg_tuple_cat_rvalue_source.cpp` | B 类：`tuple_cat` 仅接受 const tuple&，右值源硬错 |
| 9 | `neg_tuple_cat_three_sources.cpp` | B 类：`tuple_cat` 仅 1~2 源，3 源硬错 |
| 10 | `neg_tuple_cat_total_arity9.cpp` | B 类：`tuple_cat` 结果上限 8 元，8+1=9 无重载 |
| 11 | `neg_get_type_on_tag_tuple_not_provided.cpp` | B 类：`get<T>(tag<tuple>)` 未提供，替代 `get<I>` + move |

## 3. N1 19 条

| 用例文件 | 依据 / 锁定 |
|---|---|
| `neg_compare_arity_mismatch.cpp` | `[tuple.rel]` 比较要求元素个数相同 |
| `neg_cxx14_piecewise_construct_read_only.cpp` | 1.1.9 K15：`piecewise_construct` 是命名空间作用域 const 对象，不可赋值 |
| `neg_cxx14_tuple_cat_empty_brace_ctor_pass.cpp` | 1.1.10 P0-1：`tuple_cat(t1,t2,{})` 的 `{}` 不得填入尾部 `__tuple_ctor_pass` |
| `neg_cxx14_tuple_default_ctor_unconstrained.cpp` | 1.1.10 P0-2：`tuple<NoDef>` 默认构造按元素 `is_default_constructible` 约束 |
| `neg_cxx14_tuple_empty_brace_ctor_pass.cpp` | 1.1.10 P0-1：多传 `{}` 不得被尾部 `__tuple_ctor_pass` 吸收 |
| `neg_cxx14_tuple_explicit_default_ctor_copy_init.cpp` | 1.1.10 P0-2：仅显式默认可构造元素时零参构造 explicit |
| `neg_cxx14_tuple_size_value_read_only.cpp` | 1.1.9 K14/K15：`tuple_size::value` 只读静态成员，唯一类外定义 |
| `neg_elementwise_ctor_not_implicit.cpp` | `[tuple.tuple]` 元数不匹配隐式构造拒绝 |
| `neg_final_class_inheritance_rejected.cpp` | `[class.derived]` final 不可作基类；1.1.7 EBO P0 回归 |
| `neg_get_empty_tuple.cpp` | `[tuple.elem]` 空 tuple 无 `get<0>` |
| `neg_get_index_out_of_bounds.cpp` | `[tuple.elem]` `get<I>` 越界硬错 |
| `neg_get_type_ambiguous.cpp` | `[tuple.elem]` `get<T>` 要求 T 恰出现一次 |
| `neg_get_type_missing.cpp` | `[tuple.elem]` `get<T>` T 缺失硬错 |
| `neg_reference_element_from_rvalue.cpp` | 引用元素不能绑右值临时量 |
| `neg_tuple_ebo_regressed.cpp` | 1.1.8 K11：非 final 空元素 EBO 为契约，尺寸退化即硬错 |
| `neg_tuple_element_out_of_bounds.cpp` | `[tuple.helper]` `tuple_element<I>` 越界硬错 |
| `neg_tuple_explicit_element_ctor_not_provided.cpp` | 1.1.4：元素仅显式转换时 tuple 转换构造的条件 explicit |
| `neg_tuple_overaligned_not_weakened.cpp` | 1.1.8 K11：over-aligned 元素对齐不得弱化 |
| `neg_void_element.cpp` | `[tuple]` 元素不能是 void |

## 4. N3 删除清单（0 条）

- 逐条核对未发现锁内部名/私有访问/本应支持的合法接口缺口；原 30 条均为标准约束或 C++98 载体/能力边界，N3 为 0，无需删除/改写。

## 5. 写域与零改动声明

- 写域：`tests/negative/tuple/**`、`docs/test-contract/tuple.md`、`docs/验证/1.1.11/tuple.md`。
- **未改**：`include/cxx14/tuple/**`、`tests/unit/tuple/**`、`tests/cxx14/tuple/**`、`tests/CMakeLists.txt`、`tools/**`、其它模块文件。
- 30 条保留项只加首部 `1.1.11 N1/N2 依据` 注释，未改 `NEG-STD`/`NEG-EXPECT`/`NEG-LINE`/断言行。

## 6. 验证记录

| 项 | 命令 | 结果 |
|---|---|---|
| 负向 g++ | `python3 tools/run_negative_tests.py --repo . --module tuple --cxx g++` | **30/30 PASS**，FAIL 0 |
| 负向 clang++ | `... --cxx clang++` | **30/30 PASS**，FAIL 0 |
| 契约 | `python3 tools/check_contract_refs.py --repo . --module tuple` | **5/5 PASS** |
| 纯净度 | `python3 tools/test_purity.py --repo . --module tuple --gate` | **16/16 PASS** |
| ctest | `ctest --test-dir /home/wpx/桌面/tmp/cxx14-1111-build-w118b-3 -R tuple` | **30/30 PASS** |
| diff 卫生 | `git diff --check` | rc=0 |

## 7. 未执行声明

- 独立三机（centos6/win11/macos）未在模块任务内执行；按 1.1.11 发布口径在全部模块收口后统一跑 8 配置。
- 1.1.0–1.1.10 历史轮次未复跑；库源码/正测/CMake 零改动，不适用历史回归。
- 覆盖率门禁未重跑（负向文件不参与覆盖统计；tuple 库零改动）。

## 8. 问题与备注

- 原 owner w118b-4 在 QUOTA 中断前未动 tuple 负向；本报告由 lead 从 1.1.10 基线逐条判定并实测。
- N3=0 是本模块结论，不代表其它模块；保留项数量仍为 30，全仓负向总数相应不变。
- `get<T>(tag<tuple>)`、`tuple_cat` 多源/右值等 B 边界维持 1.1.9/1.1.10 政策，不扩展实现。

## 9. 结论

tuple 模块 30 条不变，N3 为 0（N1 19/N2 11），保留项全部有依据/替代写法，双编译器负向、契约、纯度、ctest 全过；库源码、正测、CMake 零改动。**完成**。
