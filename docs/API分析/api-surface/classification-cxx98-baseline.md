# C++98 继承面基线：4001 条公开面差异的 inherited/delta 标注

> 由 `tools/api_surface.py --classify-cxx98` 生成；勿手工编辑。

## 1. 目的与口径

- 本仓定位：**C++98 基线 + C++14 补丁**，不是完整 C++14 实现。
- 1.0.3 A/B/C/D 仍覆盖「本库公开面（cxx14）vs GCC 6.4 C++14」的完整 4001 条差异，本报告**不重分类**、不改 A/B/C/D 计数。
- 本报告补 inherited/delta 维度：inherited = GCC 6.4 `-std=c++98` 参考面已直接提供、可用 using/别名转发；delta = C++14 相对 C++98 的增量，需要本库在 `cxx14` 命名空间实现。
- 1.0.4 范围由 `A实现 102` 收缩为 **delta A 37 行**；error 65 行走 C++98 异常族转发，计 inherited。

## 2. 总计数

| 指标 | 行数 |
|---|---:|
| 差异行总数 | 4001 |
| inherited（C++98 可直接使用/转发） | 522 |
| delta（C++14 增量，需本库实现） | 3479 |

## 3. A/B/C/D × inherited/delta

| 类 | inherited | delta | 合计 |
|---|---|---|---|
| A | 413 | 1059 | 1472 |
| B | 4 | 1576 | 1580 |
| C | 0 | 297 | 297 |
| D | 105 | 547 | 652 |

说明：B/C/D 中的 inherited 多为 **C++98 std 已有**、但本库按 1.0.3 政策不提供/仅近似的设施（如 D 类的 `std::auto_ptr`、`std::unary_function`、`std::random_shuffle`，B/C 类的若干边界项）；标 inherited 表示它们属于 C++98 基线、1.0.4 不需要实现。delta 才是需要本库在 cxx14 命名空间补的 C++14 增量。

## 4. 按模块 inherited/delta

| module | inherited | delta | 合计 |
|---|---|---|---|
| algorithm | 98 | 34 | 132 |
| atomic | 0 | 373 | 373 |
| bitset | 12 | 6 | 18 |
| chrono | 0 | 114 | 114 |
| concurrency | 0 | 366 | 366 |
| container | 73 | 904 | 977 |
| cstddef | 4 | 2 | 6 |
| cstdint | 85 | 0 | 85 |
| detail | 0 | 68 | 68 |
| error | 80 | 112 | 192 |
| functional | 92 | 343 | 435 |
| iterator | 12 | 77 | 89 |
| memory | 39 | 89 | 128 |
| move | 0 | 136 | 136 |
| smart_ptr | 16 | 141 | 157 |
| tuple | 11 | 242 | 253 |
| type_traits | 0 | 251 | 251 |
| typeindex | 0 | 9 | 9 |
| utility | 0 | 46 | 46 |
| variadic | 0 | 159 | 159 |
| version | 0 | 7 | 7 |

## 5. 1.0.4 A 实现 102 行的 inherited/delta 拆分

A 实现集合口径：`class == A` 且 action 明确含 1.0.4 实现语义（排除“1.0.4 无需改”），或 action 写明“实现 allocator 扩展构造”（container kind_mismatch 1 行）。

| 批次（§4.2） | 模块 | 行数 | inherited | delta |
|---|---|---|---|---|
| A-5 | concurrency | 12 | 0 | 12 |
| A-1/A-2/A-3 | container | 23 | 0 | 23 |
| A-4 | error | 65 | 65 | 0 |
| A-6 | functional | 2 | 0 | 2 |

| 核对项 | 期望 | 实测 | 结论 |
|---|---:|---:|---|
| C++98 转发（inherited） | 65 | 65 | PASS |
| C++14 delta | 37 | 37 | PASS |

**1.0.4 delta A = 37 行**（container allocator-aware 23 + concurrency allocator-aware 12 + functional bit_not 2）；error 65 行属 C++98 std 异常族，**inherited（用 using 转发）**。

## 6. error 65 行：C++98 std 异常族转发证据（inherited）

按 C++98 对应声明所属设施分组；`cxx98_basis` 为该行匹配依据，`来源` 为 GCC 6.4 头 source_file:line。

| C++98 设施 | 行数 | 匹配依据 | GCC 6.4 来源 |
|---|---|---|---|
| std::bad_alloc | 4 | same_name_kind/signature | third_party/gcc-6.4/include/c++/6/new:54, third_party/gcc-6.4/include/c++/6/new:57, third_party/gcc-6.4/inclu… |
| std::bad_cast | 4 | same_name_kind/signature | third_party/gcc-6.4/include/c++/6/typeinfo:187, third_party/gcc-6.4/include/c++/6/typeinfo:190, third_party/g… |
| std::bad_typeid | 4 | same_name_kind/signature | third_party/gcc-6.4/include/c++/6/typeinfo:204, third_party/gcc-6.4/include/c++/6/typeinfo:207, third_party/g… |
| std::domain_error | 4 | implicit_conversion/same_name_kind/signature | third_party/gcc-6.4/include/c++/6/stdexcept:147, third_party/gcc-6.4/include/c++/6/stdexcept:150, third_party… |
| std::invalid_argument | 4 | implicit_conversion/same_name_kind/signature | third_party/gcc-6.4/include/c++/6/stdexcept:158, third_party/gcc-6.4/include/c++/6/stdexcept:161, third_party… |
| std::length_error | 4 | implicit_conversion/same_name_kind/signature | third_party/gcc-6.4/include/c++/6/stdexcept:170, third_party/gcc-6.4/include/c++/6/stdexcept:173, third_party… |
| std::logic_error | 7 | implicit_conversion/same_name_kind/signature | third_party/gcc-6.4/include/c++/6/stdexcept:113, third_party/gcc-6.4/include/c++/6/stdexcept:120, third_party… |
| std::new_handler | 1 | declaration | third_party/gcc-6.4/include/c++/6/new:93 |
| std::nothrow | 1 | same_name_kind | third_party/gcc-6.4/include/c++/6/new:89 |
| std::nothrow_t | 2 | implicit_special_member/same_name_kind | third_party/gcc-6.4/include/c++/6/new:82 |
| std::out_of_range | 4 | implicit_conversion/same_name_kind/signature | third_party/gcc-6.4/include/c++/6/stdexcept:182, third_party/gcc-6.4/include/c++/6/stdexcept:185, third_party… |
| std::overflow_error | 4 | implicit_conversion/same_name_kind/signature | third_party/gcc-6.4/include/c++/6/stdexcept:241, third_party/gcc-6.4/include/c++/6/stdexcept:244, third_party… |
| std::range_error | 4 | implicit_conversion/same_name_kind/signature | third_party/gcc-6.4/include/c++/6/stdexcept:230, third_party/gcc-6.4/include/c++/6/stdexcept:233, third_party… |
| std::runtime_error | 7 | implicit_conversion/same_name_kind/signature | third_party/gcc-6.4/include/c++/6/stdexcept:197, third_party/gcc-6.4/include/c++/6/stdexcept:204, third_party… |
| std::set_new_handler | 1 | signature | third_party/gcc-6.4/include/c++/6/new:97 |
| std::type_info | 6 | same_name_kind/signature | third_party/gcc-6.4/include/c++/6/typeinfo:115, third_party/gcc-6.4/include/c++/6/typeinfo:120, third_party/g… |
| std::underflow_error | 4 | implicit_conversion/same_name_kind/signature | third_party/gcc-6.4/include/c++/6/stdexcept:252, third_party/gcc-6.4/include/c++/6/stdexcept:255, third_party… |

## 7. 1.0.4 delta A 清单（逐项）

37 行 = container 23（allocator-extended 构造 19 + uses_allocator 3 + kind 错位 1）+ concurrency 12（promise/packaged_task allocator-aware）+ functional 2（bit_not）。

| row_id | module | kind | qualname | 依据 | C++14 参考声明 |
|---|---|---|---|---|---|
| 291 | concurrency | class_partial_specialization | std::uses_allocator | no_cxx98_counterpart | template<typename _Res, typename _Alloc> struct uses_allocator<packaged_task<_Res>, _Allo… |
| 292 | concurrency | class_partial_specialization | std::uses_allocator | no_cxx98_counterpart | template<typename _Res, typename _Alloc> struct uses_allocator<promise<_Res>, _Alloc> : p… |
| 340 | concurrency | function_template | std::packaged_task::packaged_task<type-parameter-0-0 (type-parameter-… | no_cxx98_counterpart | template<typename _Allocator> packaged_task(allocator_arg_t, const _Allocator&, const pac… |
| 341 | concurrency | function_template | std::packaged_task::packaged_task<type-parameter-0-0 (type-parameter-… | no_cxx98_counterpart | template<typename _Allocator> packaged_task(allocator_arg_t, const _Allocator&, packaged_… |
| 342 | concurrency | function_template | std::packaged_task::packaged_task<type-parameter-0-0 (type-parameter-… | no_cxx98_counterpart | template<typename _Allocator> packaged_task(allocator_arg_t, const _Allocator& __a) noexc… |
| 343 | concurrency | function_template | std::packaged_task::packaged_task<type-parameter-0-0 (type-parameter-… | no_cxx98_counterpart | template<typename _Fn, typename _Alloc, typename = typename __constrain_pkgdtask<packaged… |
| 345 | concurrency | function_template | std::promise::promise | no_cxx98_counterpart | template<typename _Allocator> promise(allocator_arg_t, const _Allocator&, promise&& __rhs) |
| 346 | concurrency | function_template | std::promise::promise | no_cxx98_counterpart | template<typename _Allocator> promise(allocator_arg_t, const _Allocator& __a) |
| 347 | concurrency | function_template | std::promise::promise<_Res> | no_cxx98_counterpart | template<typename _Allocator> promise(allocator_arg_t, const _Allocator&, promise&& __rhs) |
| 348 | concurrency | function_template | std::promise::promise<_Res> | no_cxx98_counterpart | template<typename _Allocator> promise(allocator_arg_t, const _Allocator& __a) |
| 349 | concurrency | function_template | std::promise::promise<type-parameter-0-0 &> | no_cxx98_counterpart | template<typename _Allocator> promise(allocator_arg_t, const _Allocator&, promise&& __rhs) |
| 350 | concurrency | function_template | std::promise::promise<type-parameter-0-0 &> | no_cxx98_counterpart | template<typename _Allocator> promise(allocator_arg_t, const _Allocator& __a) |
| 397 | container | class_partial_specialization | std::uses_allocator | no_cxx98_counterpart | template<typename _Tp, typename _Seq, typename _Alloc> struct uses_allocator<queue<_Tp, _… |
| 398 | container | class_partial_specialization | std::uses_allocator | no_cxx98_counterpart | template<typename _Tp, typename _Seq, typename _Alloc> struct uses_allocator<stack<_Tp, _… |
| 399 | container | class_partial_specialization | std::uses_allocator | no_cxx98_counterpart | template<typename _Tp, typename _Sequence, typename _Compare, typename _Alloc> struct use… |
| 412 | container | constructor | std::unordered_map::unordered_map<_Key, _Tp, _Hash, _Pred, _Alloc> | no_cxx98_counterpart | unordered_map(size_type __n, const allocator_type& __a) |
| 413 | container | constructor | std::unordered_map::unordered_map<_Key, _Tp, _Hash, _Pred, _Alloc> | no_cxx98_counterpart | unordered_map(size_type __n, const hasher& __hf, const allocator_type& __a) |
| 417 | container | constructor | std::unordered_multimap::unordered_multimap<_Key, _Tp, _Hash, _Pred, … | no_cxx98_counterpart | unordered_multimap(size_type __n, const allocator_type& __a) |
| 418 | container | constructor | std::unordered_multimap::unordered_multimap<_Key, _Tp, _Hash, _Pred, … | no_cxx98_counterpart | unordered_multimap(size_type __n, const hasher& __hf, const allocator_type& __a) |
| 421 | container | constructor | std::unordered_multiset::unordered_multiset<_Value, _Hash, _Pred, _Al… | no_cxx98_counterpart | unordered_multiset(size_type __n, const allocator_type& __a) |
| 422 | container | constructor | std::unordered_multiset::unordered_multiset<_Value, _Hash, _Pred, _Al… | no_cxx98_counterpart | unordered_multiset(size_type __n, const hasher& __hf, const allocator_type& __a) |
| 425 | container | constructor | std::unordered_set::unordered_set<_Value, _Hash, _Pred, _Alloc> | no_cxx98_counterpart | unordered_set(size_type __n, const allocator_type& __a) |
| 426 | container | constructor | std::unordered_set::unordered_set<_Value, _Hash, _Pred, _Alloc> | no_cxx98_counterpart | unordered_set(size_type __n, const hasher& __hf, const allocator_type& __a) |
| 433 | container | function_template | std::map::map<_Key, _Tp, _Compare, _Alloc> | signature_delta | template<typename _InputIterator> map(_InputIterator __first, _InputIterator __last, cons… |
| 438 | container | function_template | std::multimap::multimap<_Key, _Tp, _Compare, _Alloc> | signature_delta | template<typename _InputIterator> multimap(_InputIterator __first, _InputIterator __last,… |
| 450 | container | function_template | std::priority_queue::priority_queue<_Tp, _Sequence, _Compare> | signature_delta | template<typename _Alloc, typename _Requires = _Uses<_Alloc>> priority_queue(const _Compa… |
| 451 | container | function_template | std::priority_queue::priority_queue<_Tp, _Sequence, _Compare> | signature_delta | template<typename _Alloc, typename _Requires = _Uses<_Alloc>> priority_queue(const _Compa… |
| 452 | container | function_template | std::priority_queue::priority_queue<_Tp, _Sequence, _Compare> | signature_delta | template<typename _Alloc, typename _Requires = _Uses<_Alloc>> priority_queue(const priori… |
| 454 | container | function_template | std::queue::queue<_Tp, _Sequence> | no_cxx98_counterpart | template<typename _Alloc, typename _Requires = _Uses<_Alloc>> explicit queue(const _Alloc… |
| 455 | container | function_template | std::queue::queue<_Tp, _Sequence> | no_cxx98_counterpart | template<typename _Alloc, typename _Requires = _Uses<_Alloc>> queue(const _Sequence& __c,… |
| 456 | container | function_template | std::queue::queue<_Tp, _Sequence> | no_cxx98_counterpart | template<typename _Alloc, typename _Requires = _Uses<_Alloc>> queue(const queue& __q, con… |
| 458 | container | function_template | std::stack::stack<_Tp, _Sequence> | no_cxx98_counterpart | template<typename _Alloc, typename _Requires = _Uses<_Alloc>> explicit stack(const _Alloc… |
| 459 | container | function_template | std::stack::stack<_Tp, _Sequence> | no_cxx98_counterpart | template<typename _Alloc, typename _Requires = _Uses<_Alloc>> stack(const _Sequence& __c,… |
| 460 | container | function_template | std::stack::stack<_Tp, _Sequence> | no_cxx98_counterpart | template<typename _Alloc, typename _Requires = _Uses<_Alloc>> stack(const stack& __q, con… |
| 747 | functional | class_template | std::bit_not | cxx14_standard_delta | template<typename _Tp> struct bit_not : public unary_function<_Tp, _Tp> { _GLIBCXX14_CONS… |
| 835 | functional | member_function | std::bit_not::operator() | cxx14_standard_delta | _GLIBCXX14_CONSTEXPR _Tp operator()(const _Tp& __x) const { return ~__x; } |
| 3960 | container | function_template | std::priority_queue::priority_queue<_Tp, _Sequence, _Compare> | signature_delta | template<typename _Alloc, typename _Requires = _Uses<_Alloc>> explicit priority_queue(con… |

## 8. 判定规则（重载/模板/表示差异）

1. **target_only**：差异只有目标面（C++14 参考面也没有）→ delta（目标面多余暴露，不属于 C++98 继承面）。
2. **函数类**（function / function_template / member_function / constructor / destructor / conversion_function）：按 `(signature, template_params, constraints)` 规范化后相等 → inherited；退化到整条声明规范化后相等 → inherited。重载按“存在性”匹配：同 kind + 同限定名的 C++98 重载集合里任一签名命中即视为该行可转发，不做一对一消耗。
3. **模板**：`template_params`/`constraints`（enable_if）参与签名键；C++14 新增的 `typename _Tp = void` 缺省模板实参、`initializer_list`/右值引用重载不会与 C++98 声明匹配 → delta。
4. **构造函数的 C++98 可直接使用形态**：`T(const char*)` 与 C++98 `T(const string&)` 隐式转换等价（`T("x")` 两处均合法）→ inherited（`implicit_conversion`）；`= default` 默认构造与 C++98 类隐式默认构造等价 → inherited（`implicit_special_member`）。
5. **表示差异**：`noexcept`/`noexcept(...)`/`throw()`、`constexpr`/`inline`/`explicit`/`virtual`/`static`、`= default`/`= delete`、`_GLIBCXX_*` 宏与空白在规范化中剔除，不作为 delta 依据。
6. **类/别名/变量/枚举/宏**：同 kind + 同限定名即 inherited；宏再比宏值、别名再比底层类型、变量再比类型（不同 → delta）。
7. **C++14 才入标准的设施**：即使 GCC 6.4 的 C++98 头以非标准扩展形式存在（如 `std::bit_not`），也不属于 C++98 std 继承面 → delta（`cxx14_standard_delta`）。
8. **同 kind + 同限定名但无可匹配签名** → delta（`signature_delta`：C++14 新增/变更重载）；C++98 面完全没有 → delta（`no_cxx98_counterpart`）。

## 9. 复现与稳定性

```bash
# 1) 生成 GCC 6.4 -std=c++98 参考面（输出 reference-cxx98.csv）
python3 tools/api_surface.py --repo . --reference-std c++98 --surface reference --formats csv
# 2) 标注 inherited/delta 并生成本报告
python3 tools/api_surface.py --repo . --classify-cxx98
# 3) 复核（两次重跑逐字节一致；工具 selftest）
python3 tools/api_surface.py --repo . --selftest
```

- 默认 C++14 抽取行为不变：`python3 tools/api_surface.py --repo .` 仍生成 reference/target；加 `--formats csv` 只为避免单面运行时重写 `summary.md`。

- C++98 参考面的头集合由工具动态探测（`-std=c++98` 可编译子集，字典序），并显式补入 C++98 异常族 `<new>/<stdexcept>/<typeinfo>` 与 C99 `<stdint.h>/<stddef.h>`，保证与 C++14 参考面同一列/同一模块映射、同一 `include_headers` 口径；宏抽取同样使用 `-std=c++98`。
- 输出按 differences.csv 行序 + 稳定排序生成，重复运行逐字节一致。
- 本报告只补 inherited/delta 维度：A/B/C/D 计数与 `classification/*.csv` 不变（4001 项保持完整公开面差）。
