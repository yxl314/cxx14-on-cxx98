# 1.1.11 负向测试修订 · functional 模块报告

| 项 | 内容 |
|---|---|
| 版本 / 属性族 | 1.1.11 负向测试修订（N1/N2/N3 重分类） |
| 模块 | `functional`（`<cxx14/functional/functional.hpp>` 聚合） |
| 任务 | task-265（worker w118b-7） |
| 分支 / 基线 | `ver1111/integration`（1.1.10 已发布：tag `1.1.10`，main `7660218f`；本任务基线 `40de7fe5` 后续未提交工作树） |
| 参考 | GCC 6.4 `third_party/gcc-6.4/include/c++/6/`（唯一基线）；宿主 `::std`（g++ 15.2.0 / clang++ 22.1.2，`-std=c++14`）仅作标准强制可观察语义对照 |
| 结论 | 34 条 → **28 条**；**N1 21 条 / N2 7 条 / N3 6 条（全部删除）**；N3 中 3 条转释放条目 **R-1**（透明算术/位运算/`bit_not<void>`，P0 候选移交 1.1.12）、3 条为 `hash` 禁用声明面实现细节删除（不释放接口）；**P0=0（1.1.11 不改库源码）** |
| 改动 | `docs/test-contract/functional.md`；`tests/negative/functional/`（删 6 文件，其余 28 文件内容未改并重编号）；本报告 `docs/验证/1.1.11/functional.md`；**未改 `include/**`、`src/**`、既有正测、`tests/cxx14/functional/**`** |
| 验证 | 负向 28/28 PASS（g++、clang++）；契约检查 5/5（A/B 61 行、208 标记/24 文件、无幽灵）；purity 16/16；includes PASS（1615 条/21 头）；独立构建 ctest functional 30/31（1 项 Not Run，见 §8）；`git diff --check` 无本模块问题 |
| 状态 | **完成**（分类、删除、契约、报告、验证已实跑；未 commit） |

## 0. 结论摘要

- 34 条逐条判定：N1 21、N2 7、N3 6；删除 6 条 N3 → 保留 28 条（N1 21 + N2 7，N3 清零）。
- **释放条目 R-1**（N3，P0 待 1.1.12）：C++14 标准强制但本库未实现的透明算术/位运算族——`plus/minus/multiplies/divides/modulus/negate<void>`（旧 #33）、`bit_and/bit_or/bit_xor/bit_not<void>`（旧 #34 + 旧 #16 的 `bit_not<void>` 部分）。1.1.11 不改库，故释放负向并在契约 #66 登记为 R 行；1.1.12 实现后改判 A 并补正测。
- **N3 实现细节删除**（不释放接口）：旧 #25/#26/#27 `hash_disabled_*` 锁的是 GCC 6.4 `__hash_enum<T,false>` 私有移动构造/析构这一**实现定义声明面**，标准只要求禁用特化不被启用；按 lead 裁定取消负向锁定，契约 #60 改为“GCC 6.4 实现定义，1.1.11 取消负向锁定（N3）”。
- 其余 28 条全部保留为 N1/N2（见 §2/§4/§5）；未修改任何负向文件内容，仅删除 6 文件并重编号。
- 验证：负向 28/28 PASS ×2 编译器；契约 5/5；purity 16/16；includes PASS；ctest functional 30/31（`functional_cxx14_decl_link_test` 链接失败属跨模块遗留，见 §8）。
- 未执行：三机 8 配置与 centos6 GCC 4.4.7/Clang 3.4.2 实机、全量 ctest、commit——由 lead 统一收口（§9）。

## 1. 判定规则（口径）

- **N1**：C++14 标准明确禁止 / 无匹配 / 明确不提供，且 GCC 6.4 有对应行为或诊断；保留负向并重编号。
- **N2**：C++14 合法但 C++98 不可表达、或仅 C++11+ 设施且库明确不提供（对应契约 B/C/D 行）；保留并在 §5 登记替代写法。
- **N3**：旧契约/旧分类/实现细节推导，不再把“本库未实现的标准接口”或“实现定义的私有声明面”当负向固化；删除。
- **R 行**：沿用 concurrency 模块 1.1.11 先例（contract #4/#23/#40）——对 C++14 标准要求、本库当前未实现/实现偏差且 1.1.11 不改库的条目，负向释放，契约记 **R**（不计 A/B/C/D），P0 候选移交 1.1.12。
- 依据顺序：C++14 标准条款 + GCC 6.4 源码/行为锚点 + 本库实现/正测现状；`::std` 仅作标准语义对拍，不作实现定义基线。

## 2. 34 条分类总表（旧 # → 结论 → 新 #/处置）

| 旧 # | 负向文件 | 结论 | 依据/契约点 | 新 # / 处置 |
|---|---|---|---|---|
| 1 | `neg_functional_not_fn_absent.cpp` | N1 | `not_fn` C++17；契约 #54 D | 1 |
| 2 | `neg_functional_searcher_absent.cpp` | N1 | `default_searcher` C++17；契约 #54 D | 2 |
| 3 | `neg_functional_ref_rvalue.cpp` | N1 | `ref(T&&)` 被删；契约 #16 | 3 |
| 4 | `neg_functional_invoke_arity.cpp` | N1 | `invoke` 0~8 元定长；契约 #6 | 4 |
| 5 | `neg_functional_bind_zero_args.cpp` | N1 | `bind` 0~8 元绑定实参；契约 #28 | 5 |
| 6 | `neg_functional_bind_nine_args.cpp` | N2 | 9 元绑定实参（C++98 定长 0~8）；契约 #28 B | 6 |
| 7 | `neg_functional_function_noncallable.cpp` | N1 | `function` 不可调用体构造门禁；契约 #33/#44/#56 | 7 |
| 8 | `neg_functional_mem_fn_arity.cpp` | N1 | `mem_fn` 0~8 元；契约 #20/#22 | 8 |
| 9 | `neg_functional_result_of_no_type.cpp` | N2 | 弱结果类型无 `::type` 边界；契约 #51/#52 B | 9 |
| 10 | `neg_functional_invoke_public_alias_absent.cpp` | N1 | `__invoke` 仅内部 C 类公开面；契约 #14 | 10 |
| 11 | `neg_functional_result_of_t_absent.cpp` | N2 | `result_of_t` 为 C++14 别名模板，C++98 无；契约 #53 | 11 |
| 12 | `neg_functional_function_allocator_absent.cpp` | N2 | allocator 构造扩展未实现（C++14 已弃用）；契约 #50 D | 12 |
| 13 | `neg_functional_bind_moveonly_copy.cpp` | N1 | 仅移动可调用体在绑定/拷贝处的约束；契约 #10/#28/#30 | 13 |
| 14 | `neg_functional_nullptr_t_absent.cpp` | N2 | 本库不提供 `cxx14::nullptr_t`（cstddef 模块 1.1.11 登记）；契约 #49 C | 14 |
| 15 | `neg_functional_ref_const_lvalue.cpp` | N1 | `ref(const T&)` 不可绑定临时；契约 #16 | 15 |
| 16 | `neg_functional_bit_not_transparent_absent.cpp` | **N3 → R-1c** | C++14 强制透明 `bit_not<void>`，本库未实现；契约 #66 R | 删除（释放） |
| 17 | `neg_functional_function_nine_arguments.cpp` | N2 | 9 元签名超出 0~8 元定长档；契约 #33 B | 16 |
| 18 | `neg_functional_refwrap_nine_args.cpp` | N2 | `reference_wrapper::operator()` 9 元；契约 #17 B | 17 |
| 19 | `neg_functional_function_refwrap_assign_noncallable.cpp` | N1 | 不可调用体赋值门禁；契约 #39/#40/#44 | 18 |
| 20 | `neg_functional_function_refwrap_assign_wrong_arity.cpp` | N1 | 参数数不匹配的可调用体赋值门禁；契约 #33/#44 | 19 |
| 21 | `neg_functional_bad_function_call_looser_noexcept.cpp` | N1 | `bad_function_call` 契约 #32（不承诺更宽 `noexcept`） | 20 |
| 22 | `neg_functional_overaligned_private_copy.cpp` | N1 | over-aligned 可调用体须可拷贝；契约 #33/#56 | 21 |
| 23 | `neg_functional_overaligned_callable_required.cpp` | N1 | over-aligned 可调用体存储的编译期约束（A 类约束）；契约 #33/#44 | 22 |
| 24 | `neg_functional_hash_const_int_not_constructible.cpp` | N1 | cv 整型不启用 hash 特化；契约 #59/#60 | 23 |
| 25 | `neg_functional_hash_disabled_copy_constructible.cpp` | **N3（实现细节）** | GCC 6.4 `__hash_enum<T,false>` 私有移动构造实现定义；契约 #60 改注 | 删除 |
| 26 | `neg_functional_hash_disabled_default_constructible.cpp` | **N3（实现细节）** | 同上（私有默认构造） | 删除 |
| 27 | `neg_functional_hash_disabled_destructible.cpp` | **N3（实现细节）** | 同上（私有析构） | 删除 |
| 28 | `neg_functional_cref_rvalue_deleted.cpp` | N1 | `cref(const T&&)` 被删；契约 #16 | 24 |
| 29 | `neg_functional_ref_rvalue_deleted.cpp` | N1 | `ref(T&&)` 被删；契约 #16 | 25 |
| 30 | `neg_functional_function_typedef_absent.cpp` | N1 | `function` 成员 typedef 面（契约 #48/#61） | 26 |
| 31 | `neg_functional_refwrap_typedef_absent.cpp` | N1 | `reference_wrapper` 成员 typedef 面（契约 #62） | 27 |
| 32 | `neg_functional_mem_fn_typedef_absent.cpp` | N1 | `mem_fn` 结果对象 typedef 面（契约 #63/#65） | 28 |
| 33 | `neg_functional_transparent_arithmetic_absent.cpp` | **N3 → R-1a** | C++14 强制透明算术族，本库未实现；契约 #66 R | 删除（释放） |
| 34 | `neg_functional_transparent_bitwise_absent.cpp` | **N3 → R-1b** | C++14 强制透明位运算族，本库未实现；契约 #66 R | 删除（释放） |

重编号映射：旧 1–15 → 新 1–15；旧 17–24 → 新 16–23；旧 28–32 → 新 24–28。删除：旧 16、25、26、27、33、34。

## 3. N3 删除/改写清单

### 3.1 释放条目 R-1（P0 待 1.1.12）

| 释放条目 | 删除负向 | 依据 | 现状与处置 |
|---|---|---|---|
| **R-1a 透明算术** | 旧 #33 `neg_functional_transparent_arithmetic_absent.cpp` | C++14 [arithmetic.operations]：`template<class T = void>` 主模板，`<>` 须可用且 `plus<>` 等 6 族透明；GCC 6.4 `bits/stl_function.h:147-245`（`#if __cplusplus > 201103L`）提供 | 本库 `detail/container/functional.hpp` 中 `plus/minus/multiplies/divides/modulus/negate` 主模板无 `= void`、无 `<void>` 特化 → 标准要求未实现；1.1.11 不改库，负向释放；契约 #66 R；**P0 候选移交 1.1.12** |
| **R-1b 透明位运算** | 旧 #34 `neg_functional_transparent_bitwise_absent.cpp` | C++14 [bitwise.operations]；GCC 6.4 `bits/stl_function.h:595-720`（`bit_and/or/xor/not<void>`） | `bit_and/bit_or/bit_xor` 主模板无 `= void`、无 `<void>` 特化；同上（P0 待 1.1.12） |
| **R-1c 透明 `bit_not<void>`** | 旧 #16 `neg_functional_bit_not_transparent_absent.cpp` | C++14 [bitwise.operations] p4；GCC 6.4 `bit_not<void>` | 本库 `bit_not` 仅非透明 `<T>`；原契约 #58 的 `bit_not<void>` C 注已移除并并入 #66 R；非透明 `bit_not<T>` 仍为 #58 A（正测覆盖） |

- 正测现状：`tests/cxx14/functional/functional_cxx14_type_member_attrs_test.cpp` 中 `PlaceholderAndTransparentAttributes` 仍以“std 有/本库无”记录该缺口（未改正测）；1.1.12 实现后应改判 A 并恢复/新增正向锁定。
- 原 1.1.10 `docs/验证/1.1.10/functional.md` 的 B-64 登记与 `1.1.6 P1-B-2` 历史结论保留不改；本报告为 1.1.11 重新分类。

### 3.2 `hash` 禁用声明面（N3 实现细节，不释放接口）

| 删除负向 | 原契约点 | 理由 |
|---|---|---|
| 旧 #25 `neg_functional_hash_disabled_copy_constructible.cpp` | #60 | 锁 GCC 6.4 `__hash_enum<T,false>` 私有移动构造（`bits/functional_hash.h:58-100`，注释 “Private rather than deleted to be non-trivially-copyable”）为实现定义声明面 |
| 旧 #26 `neg_functional_hash_disabled_default_constructible.cpp` | #60 | 同上（私有默认构造） |
| 旧 #27 `neg_functional_hash_disabled_destructible.cpp` | #60 | 同上（私有析构） |

- 标准只要求非整型/非枚举等不启用 `hash` 特化（无 `operator()`/无 `typedef`）；`hash<const int>` 不启用仍由 `neg_functional_hash_const_int_not_constructible.cpp`（新 #23，N1）锁定。
- 当前声明面行为仍由正测 `tests/cxx14/functional/functional_cxx14_decl_link_test.cpp:TEST(FunctionalCxx14DeclLink, DisabledHashDeclarationSurfaceLockedToGcc64)` 记录并与 GCC 6.4 对拍；若未来实现调整该声明面，只需复核该正测，而不再有负向锁定。
- 契约 #60 保持 A，备注改为“GCC 6.4 实现定义项：禁用声明面仅作基准记录；1.1.11 取消负向锁定（N3，见 §15.3）；C++98 见 §8 #16”。

## 4. 保留 N1 清单与 C++14 依据（21 条）

| 新 # | 旧 # | 负向 | C++14 / 契约依据 |
|---|---|---|---|
| 1 | 1 | `not_fn_absent` | `not_fn` 为 C++17（[func.not_fn]）；契约 #54 |
| 2 | 2 | `searcher_absent` | `default_searcher` 等为 C++17（[default.searcher]）；契约 #54 |
| 3 | 3 | `ref_rvalue` | [refwrap] `ref(T&)`/`cref(const T&)` 仅左值；`ref(T&&)` 被删 |
| 4 | 4 | `invoke_arity` | [func.require] `invoke` 契约为 0~8 元定长档；契约 #6 |
| 5 | 5 | `bind_zero_args` | [func.bind] 定长绑定实参 0~8；契约 #28 |
| 7 | 7 | `function_noncallable` | [func.wrap.func] 不可调用体不得构造；Lvalue-Callable 门禁（#33/#56） |
| 8 | 8 | `mem_fn_arity` | [func.memfn] 0~8 元定长；契约 #20/#22 |
| 10 | 10 | `invoke_public_alias_absent` | GCC 6.4 `std::__invoke` 为公开面内部名（C 类）；契约 #14 |
| 13 | 13 | `bind_moveonly_copy` | 绑定表达式须存储/拷贝可调用体；仅移动类型越界（#28/#30） |
| 15 | 15 | `ref_const_lvalue` | `ref(const T&)`/`cref` 返回类型折叠约束；契约 #16 |
| 19 | 19 | `function_refwrap_assign_noncallable` | 赋值门禁：不可调用体不得赋值；契约 #39/#40/#44 |
| 20 | 20 | `function_refwrap_assign_wrong_arity` | 赋值门禁：参数数不匹配不得赋值；契约 #33/#44 |
| 21 | 21 | `bad_function_call_looser_noexcept` | `bad_function_call` 派生 `std::exception`，不承诺更宽 `noexcept`；契约 #32 |
| 22 | 22 | `overaligned_private_copy` | over-aligned 可调用体仍须 CopyConstructible；私有拷贝不可构造 |
| 23 | 23 | `overaligned_callable_required` | `function` 存储 over-aligned 可调用体的编译期约束（A 类约束） |
| 24 | 24 | `hash_const_int_not_constructible` | cv 限定整型无 `hash` 特化（禁用主模板）；标准仅对整型（非 cv）启用 |
| 28 | 28 | `cref_rvalue_deleted` | [refwrap] `cref(const T&&)` 被删 |
| 29 | 29 | `ref_rvalue_deleted` | [refwrap] `ref(T&&)` 被删 |
| 30 | 30 | `function_typedef_absent` | `function` 成员 typedef 面按契约 #48/#61；缺失形态不得存在 |
| 31 | 31 | `refwrap_typedef_absent` | `reference_wrapper` 成员 typedef 面按 #62 |
| 32 | 32 | `mem_fn_typedef_absent` | `mem_fn` 结果对象 typedef 面按 #63/#65 |

> 实测诊断：`g++` 首错误（非注释）与 `clang++` 对照已采集（§7；逐文件首错误见 `/tmp/w118b7-10/logs/diag_gpp.txt`）。

## 5. N2 登记与替代写法（7 条）

| 新 # | 旧 # | 负向 | 边界 | 替代写法 |
|---|---|---|---|---|
| 6 | 6 | `bind_nine_args` | 绑定实参 9 元超出 0~8 元定长展开（契约 #28 B） | 改用 0~8 元 `bind`，或嵌套 `bind`/lambda（C++11+） |
| 9 | 9 | `result_of_no_type` | 弱结果类型无 `::type`（契约 #51/#52 B） | 为可调用体补 `result_type`/显式结果类型；C++14 档用 `result_of<F(Args...)>::type`/`decltype` |
| 11 | 11 | `result_of_t_absent` | `result_of_t` 为 C++14 别名模板（C++98 无别名模板；契约 #53） | `typename result_of<F(Args...)>::type`（或 `decltype`） |
| 12 | 12 | `function_allocator_absent` | allocator 构造扩展未实现（C++14 已弃用；契约 #50 D） | 不使用 allocator 构造；用普通构造/`swap` |
| 14 | 14 | `nullptr_t_absent` | 本库不提供 `cxx14::nullptr_t`（cstddef 模块 1.1.11 登记；契约 #49 C） | 使用 `0`/`NULL` 或宿主 `std::nullptr_t`（C++11+）；库头不保证 `cxx14::nullptr_t` |
| 16 | 17 | `function_nine_arguments` | 9 元签名超出 0~8 元定长档（契约 #33 B） | 使用 0~8 元签名，实参用结构体打包/绑定器 |
| 17 | 18 | `refwrap_nine_args` | `reference_wrapper::operator()` 9 元（契约 #17 B） | 0~8 元调用，或 `std::bind`/lambda 适配 |

## 6. 契约更新清单（`docs/test-contract/functional.md`；已落盘）

- 头部计数（§0，行 5/12/13/14/16）：66 行 = **A 44 / B 17 / C 2 / D 2 / R 1**（A/B 共 61 行）；标记 208 个/24 文件；负向 34 → **28**。
- 表内行：
  - **#58**（`bit_not<T>` 非透明）保留 A，移除 `bit_not<void>` C 注（并入 #66 R）。
  - **#60**（`hash` 禁用主模板）保留 A，备注改为“GCC 6.4 实现定义项：禁用声明面仅作基准记录；1.1.11 取消负向锁定（N3，见 §15.3）；C++98 见 §8 #16”。
  - **#64** 由 B 拆为 **A**：透明比较/逻辑透明特化的成员属性（主模板 `= void` 默认实参、`<void>` 只暴露 `is_transparent`；本库已提供，正测标记仍指 `functional:64`）。
  - 新增 **#66 R**：透明算术/位运算（`plus/minus/multiplies/divides/modulus/negate<void>`、`bit_and/bit_or/bit_xor/bit_not<void>`）与算术/位运算主模板 `= void` 默认实参——1.1.11 释放负向，P0 待 1.1.12（R 行不计 A/B/C/D）。
- 新增 **§15 1.1.11 负向测试修订（task-265）**：§15.1 判定口径与计数；§15.2 释放条目 R-1（R-1a/b/c）；§15.3 N3 实现假设删除（`hash_disabled_*`）；§15.4 N1 依据/N2 替代写法；§15.5 验证。
- §3 负向清单、§7 验证清单、§8 #18（C++98/`std::` 前缀与 `nullptr_t` 边界）、§14.2 历史段同步。
- `git diff --check`：本模块无告警（仅他人 `docs/test-contract/algorithm.md:580` EOF 空行告警）。

## 7. 验证（本机实跑，真实输出摘要）

| 验证项 | 命令 | 结果 |
|---|---|---|
| 负向 g++ | `python3 tools/run_negative_tests.py --repo . --module functional --cxx g++` | `小结：28 项，FAIL 0 项`（PASS 28；日志 `/tmp/w118b7-10/logs/neg_func_gpp.log`） |
| 负向 clang++ | `python3 tools/run_negative_tests.py --repo . --module functional --cxx clang++` | `小结：28 项，FAIL 0 项`（PASS 28；日志 `/tmp/w118b7-10/logs/neg_func_clang.log`） |
| 契约 | `python3 tools/check_contract_refs.py --repo . --module functional` | `小结：5 项，FAIL 0 项`；66 行 A44/B17/C2/D2/R1，A/B 61 行，208 标记/24 文件，无幽灵、无越界 |
| 负向文件数/标记 | `ls tests/negative/functional/ \| wc -l`；`grep -l 'NEG-STD: c++14'` | 28 个文件（删除 6 个后）；`NEG-STD: c++14` 保留集内 9 个（旧 15 个 − 删除 6 个带 c++14 标记），其余 19 个走默认 C++98 档；删除 6 文件经 `git status` 确认 `D` |
| purity | `python3 tools/test_purity.py --repo . --module functional --gate` | `小结：16 项，FAIL 0 项`（R1–R16 全过） |
| includes | `python3 tools/check_test_includes.py --repo .`（本模块部分） | PASS：1615 条/21 头，0 违规 |
| ctest | `/tmp/w118b7-11-build`：`cmake -G Ninja .. -DCXX14_ENABLE_INFRA_TESTS=OFF`；`ninja`；`ctest -R functional` | 31 项中 **30 PASS**、1 Not Run（`cxx14_test_cxx14_functional_functional_cxx14_decl_link_test`，链接失败，见 §8）；日志 `/tmp/w118b7-10/logs/ctest_functional_1111.log` |
| 其他 | `git diff --check`；`git status --short` | 本模块仅 `M docs/test-contract/functional.md`、`D` 6 个负向、`?? docs/验证/1.1.11/functional.md`；无 include/src/正测改动 |

- 负向首错误诊断（g++，节选；完整见 `/tmp/w118b7-10/logs/diag_gpp.txt`）：
  - `neg_functional_ref_rvalue.cpp` → `no matching function for call to 'ref(...)'`；
  - `neg_functional_not_fn_absent.cpp` → `'not_fn' is not a member of 'cxx14'`；
  - `neg_functional_hash_disabled_*`（已删）在删除前均为 `use of deleted/private` 类诊断；
  - `neg_functional_transparent_*`（已删）为 `no match for 'operator()'` / 无 `<>` 透明特化。
- 说明：本 worker 的 ctest 仅覆盖 functional 子集；整体 1.1.11 回归/三机由 lead 统一执行（§9）。

## 8. 跨模块登记 / 遗留

1. **`functional_cxx14_decl_link_test.cpp` 在无优化构建下链接失败（跨模块；非 task-265 写域，未改动该文件）**
   - 现象：`/tmp/w118b7-11-build`（Ninja，`CMAKE_BUILD_TYPE` 与 `CMAKE_CXX_FLAGS` 为空 ⇒ 默认无优化）全量 `ninja` 在 `tests/cxx14_test_cxx14_functional_functional_cxx14_decl_link_test` 链接失败：匿名命名空间内 `static const bool value` 被 ODR-use 但无类外定义。
   - 位置：`tests/cxx14/functional/functional_cxx14_decl_link_test.cpp:89`（`has_result_type::value`）、`:99`（`has_argument_type::value`）、`:110`（`is_hash_callable::value`）；手动 `-O0` 链接复现 **57 个 undefined reference**，`-O2` 常量折叠可消除该类引用（手动 `-O2` 另因未链接 placeholders 伴随 TU 报 `cxx14::placeholders::_27`，非本问题）。
   - 同类先例：1.1.10 `tests/unit/functional/member_typedefs_test.cpp` 匿名命名空间 trait `static const bool value` 缺类外定义，由 lead 补定义修复。
   - 处置建议（lead/cxx14 测试 owner）：在该文件匿名命名空间补类外定义（`template <typename _Tp> const bool has_result_type<_Tp>::value;`、`has_argument_type`、`template <typename _Hash, typename _Arg> const bool is_hash_callable<_Hash, _Arg>::value;`），或 CI/发布构建固定 `-O2`；不属 1.1.11 负向修订范围，不阻塞本任务分类/契约/负向结论。
   - 证据：`ctest -R functional` → `30/31`、`decl_link` Not Run；该正测在 1.1.10 final8（`-O2` 严档）下通过。
2. **R-1（透明算术/位运算/`bit_not<void>`）**：1.1.11 按 lead 裁定不补库；P0 候选移交 1.1.12；当前 `functional_cxx14_type_member_attrs_test.cpp` 正测仍记录“std 有/本库无”，1.1.12 实现后需改判 A 并补正向锁定；本报告 §3.1 已列。
3. **hash 禁用声明面**：`#60` 的私有声明面为实现定义；正测 `DisabledHashDeclarationSurfaceLockedToGcc64` 仍与 GCC 6.4 对拍记录，若未来实现调整声明面须复核该正测（不再有负向锁定）。
4. **`nullptr_t`**：`neg_functional_nullptr_t_absent`（新 #14，N2）依赖 cstddef 模块对 `cxx14::nullptr_t` 的登记/释放口径；本报告已登记替代写法，未改 cstddef 侧文件。
5. **库源码/正测/跨模块文件**：本任务零改动（`include/**`、`src/**`、`tests/cxx14/**`、`tests/unit/**` 均未触碰）。

## 9. 未执行声明

- **三机 8 配置**（含 centos6 GCC 4.4.7 / Clang 3.4.2 实机、GCC 6.4 实机）未由本 worker 执行，由 lead 统一收口；本报告仅本机 g++ 15.2.0 / clang++ 22.1.2 `-std=c++14` 严格档结果。
- **全量 1.1.11 ctest / 全量正测回归**未由本 worker 执行；仅 `ctest -R functional`（30/31，见 §7/§8）与 28 条负向 ×2 编译器。
- **未 commit、未切分支、未 push**；工作树改动留待 lead 统一提交。
- 负向逐文件完整诊断输出仅部分本地归档（`/tmp/w118b7-10/logs/`），未纳入仓库；本报告引用的计数/结果均来自实跑输出。
