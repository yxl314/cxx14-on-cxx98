# functional —— 1.1.2 ref 限定属性审查与修复

| 项 | 内容 |
|---|---|
| 版本/轮次 | 1.1.2 / 第一轮（属性族：**ref 限定**：`&`/`&&` 成员、左右值调用边界） |
| 模块 | `functional`（`include/cxx14/functional/**`、`tests/unit/functional/**`） |
| 工作区 | worktree `/home/wpx/桌面/tmp/cxx14-112-worktrees/func-error-var`，分支 `ver112/func-error-var`，基线 `b232d8dd`（1.1.1 集成，tag `1.1.1`） |
| 审查清单 | `接口属性审查范围.md` §2.2（ref 限定）/§2.12（返回类型）/§5；`docs/1.1.2计划书.md` 风险项：“右值对象错误调用非 ref 重载；const 左值/右值边界错误；ref 限定被完全忽略” |
| C++14 参照 | `third_party/gcc-6.4/include/c++/6/functional`（C++14 分支）+ 本机 libstdc++ `-std=c++14` |
| 被测侧 | g++ 15.2.0 `-std=c++98 -I include`（项目 C++98 单一口径）；探针另用 Clang 交叉验证 |
| 结论 | **P0 = 2（均已修复）**：`_Bind`/`_Bind_result` 与 `reference_wrapper` 的 `operator()` 只有 `_A&` 实参族，C++14 合法的**右值实参/const 左值实参调用被拒绝**；已补 `const _A&` 实参族（C++98 无转发引用，const& 近似，移动语义不模拟）。P1/B 4 项、P2 2 项登记。 |

---

## 0. C++14 参照事实（先固定属性面）

对照 GCC 6.4 `<functional>`（C++14 分支）：

- `function::operator()`、`function::operator bool`、`target/target_type`：**无 ref 限定符**（`const` 限定；右值对象可调用）；
- `reference_wrapper::get()/operator T&()/operator()`：**无 ref 限定符**（`operator()` 为 `const`，右值 wrapper/右值实参均可用）；
- `_Bind`/`_Bind_result` 的 `operator()`：**无 ref 限定符**，为 non-const / const / volatile / const volatile **cv 限定**重载（GCC 6.4 `functional:989-1031` 等）；
- `_Mem_fn_base::operator()`：`const`，无 ref 限定；
- 比较/逻辑/算术/哈希函数对象的 `operator()`：`const`，无 ref 限定；
- 唯一与 ref 相关的是 **`_Mem_fn_traits` 对 `R (C::*)() &` / `&&` 成员函数指针类型**的专门支持（`functional:549-573`），属 C++11 语言特性（成员函数 ref-qualifier）。

**结论：C++14 functional 公开面没有任何 `&`/`&&` ref-qualified 成员函数。** 因此本模块 ref 属性族的实质差异只可能在“左右值调用边界”（C++14 以转发引用接受右值实参；C++98 以引用族近似），而不是“ref 限定被忽略”。

## 1. P0 判定与修复

### P0-1 `_Bind` / `_Bind_result::operator()` 仅 `_A&` 实参族 → 右值实参调用被拒绝

- **C++14 要求**：`std::bind(f, _1)(42)`、`std::bind(f, _1, _2)(1, 2)`、`std::bind<R>(f, _1)(42)`、const 绑定对象 `b(42)` 均为合法调用（转发引用接受右值/const 左值实参）。
- **修复前 cxx14**：`_Bind` / `_Bind_result` 的 0~8 元 `operator()` 实参一律 `_A1& ...`；右值实参无法绑定、显式 `const` 左值实参虽有 lvalue 族可推导但无 `const&` 族语义。C++14 合法程序 → `no matching function for call to operator()(int)`。
- **修复**（`bind.hpp`）：
  - 每个 `_Bind` / `_Bind_result` 偏特化 × 非 const/const 对象档 × 元数 1~8，在既有 `_A&` 族之外新增 **`const _A&` 实参族**（共 **288 个** operator()），函数体与 `_A&` 族逐字相同；
  - 返回类型中的调用实参 typelist 写 `typelist<const _A1, ...>`，使成员数据指针等弱结果类型的引用 const 性正确（const 对象 → `const R&`）；
  - 嵌套 bind 补 **32 个** `_bind_mu(_Bind<_Sig>& / const _Bind<_Sig>& / _Bind_result<_R,_Sig>& / const …&, const _A&...)` 重载（0~8 元），const 实参经嵌套 binder 按 const 调用实参转发；
  - 过载选择：**非 const 左值实参仍选 `_A&` 族**（保持可写引用语义），右值/const 左值实参落 `const _A&` 族（部分排序：`const _A&` 更特化，`_A&` 对非 const 实参无资格转换占优，二者不歧义——探针验证 `x(i)=_A&`、`x(ci)=const&`、`x(42)=const&`）。
- **证据**：`rv_matrix.py` case `rv_bind_arg / rv_bind_arg2 / rv_bind_obj / rv_bind_result_arg / rv_bind_const_arg / rv_bindmp_obj`：修复前 cxx14 全部 REJECT（std ACCEPT），修复后全部 ACCEPT；语义探针 `sem_probe.cpp` 第 1~7 项 ALL PASS；新增回归 `tests/unit/functional/rvalue_call_test.cpp`（`BindRvalueCallArguments` 0~8 元全档、`BindResultRvalueCallArguments`、`ConstBindObjectRvalueArguments`、`BindRvalueObjectCall`、`BindMixedLvalueRvalueArguments`、`BindNestedRvalueArguments`、`BindMemberDataConstObject`）。

### P0-2 `reference_wrapper::operator()` 仅 `_A&` 实参族 → 右值实参调用被拒绝

- **C++14 要求**：`std::ref(f)(42)`、`std::ref(f)(1, 2)`、const wrapper `w(42)` 合法（其 `operator()` 为 `const` 且无 ref 限定，实参转发引用）。
- **修复前 cxx14**：`reference_wrapper::operator()` 0~8 元只接受 `_A&`；右值实参 → 无匹配。
- **修复**（`reference_wrapper.hpp` + `detail/arity_macros.hpp`）：新增 `CXX14_FUNCTIONAL_CONSTREF_PARAMS_1..8` 宏与 **8 个 `const _A&` 实参族** `operator()`；返回类型用 `_Refwrap_result<remove_cv<_Tp>::type, const _A1>`，使成员数据指针元素对 const 实参返回 `const R&`。非 const 左值实参保持 `_A&` 族可写引用语义。
- **证据**：`rv_matrix.py` case `rv_refwrap_arg / rv_refwrap_arg_clv / rv_refwrap_obj`：修复前 REJECT，修复后 ACCEPT；`sem_probe.cpp` 第 8~10 项 ALL PASS；回归 `ReferenceWrapperRvalueArguments`（0~8 元）、`ConstReferenceWrapperRvalueArguments`、`ReferenceWrapperNonConstLvalueMutable`（非 const 左值写穿回归锁）、`ReferenceWrapperMemberDataConst`（`const&` 族 const 引用传播）。

## 2. 左右值调用矩阵（C++14 std vs cxx14 C++98）

探针 `/home/wpx/桌面/tmp/func-112-probes/rv_matrix.py`（16 case，std `-std=c++14` / cxx14 `-std=c++98` 同源双编译）：

| # | 场景 | 修复前 | 修复后 | 结论 |
|---|---|---|---|---|
| 1 | `ref(f)(42)` 右值实参 | std ✓ / cxx14 ✗ | ✓ | P0-2 已修 |
| 2 | `ref(f)(const lvalue)` | std ✓ / cxx14 ✗ | ✓ | P0-2 已修 |
| 3 | `ref(f)(non-const lvalue)` | ✓ | ✓ | 写穿语义保持 |
| 4 | `ref(obj)`（prvalue wrapper）调用 | ✓ | ✓ | 无 ref 限定，一致 |
| 5 | `bind(f, _1)(42)` | std ✓ / cxx14 ✗ | ✓ | P0-1 已修 |
| 6 | `bind(f, _1, _2)(1, 2)` | std ✓ / cxx14 ✗ | ✓ | P0-1 已修 |
| 7 | `bind(f, _1)`（prvalue binder）调用 | std ✓ / cxx14 ✗ | ✓ | P0-1 已修 |
| 8 | `bind<R>(f, _1)(42)` | std ✓ / cxx14 ✗ | ✓ | P0-1 已修 |
| 9 | `const _Bind<…> b; b(42)` | std ✓ / cxx14 ✗ | ✓ | P0-1 已修（const 档 + const 实参族） |
| 10 | `function` + 右值实参 | ✓ | ✓ | 形参按声明类型接收，一致 |
| 11 | `function` 右值对象调用 | ✓ | ✓ | 无 ref 限定，一致 |
| 12 | `mem_fn(pmf)(obj, 42)` 右值实参 | ✓ | ✓ | 既有 const 引用族（1.1.0 前修复） |
| 13 | `mem_fn(pmf_nonconst)(C())` 临时对象 | std ✓ / cxx14 ✗ | ✗ | **P1-B**（见下，不可诚实模拟） |
| 14 | `mem_fn(pmf_const)(C(), 1)` 临时对象 + 右值实参 | ✓ | ✓ | const 对象可绑定 const& 族 |
| 15 | `bind(&C::m, _1)(C())` 成员数据 + 右值对象 | std ✓ / cxx14 ✗ | ✓（返回 `const int&` 近似 `int&&`） | P0-1 已修，返回值 cv 差异登记 B |
| 16 | `invoke(f)` 公开扩展 | N/A（C++14 无 invoke） | — | C++17 名扩展，见 P1-5 |

修复后 std-accept/cxx14-reject 仅剩 #13（见 P1-1）。语义探针 `sem_probe.cpp`（C++98 运行）12 项 ALL PASS：bind 0~8 元右值实参、`bind<R>`、const binder、嵌套 bind、成员数据 const 传播、refwrap 0~8 元、const wrapper、非 const 左值写穿。

## 3. P1 登记（B 类边界，本版不修）

1. **`mem_fn` 非 const 成员函数作用于临时对象**：C++14 `std::mem_fn(&C::f)(C())` 合法（INVOKE 以临时对象为右值，非 ref 限定成员函数可调用）；C++98 无法把右值绑定到非 const `_Obj&`，加 `const _Obj&` 重载则无法调用非 const 成员——语言不可诚实模拟，登记 B（`mem_fn.hpp` 头注释已登记，`rv_matrix.py` #13 锁定）。
2. **混合实参 + 非 const 引用目标形参**：`bind(f, _1, _2)(lvalue, rvalue)` 且 `f` 第一形参为 `T&` 时，C++14 转发（左值→T&、右值→T&&）可调用；本库 `const _A&` 族把左值也退化为 `const T&` → 拒绝。逐位置左右值重载族为 2^N（N≤8）不可行，登记 B（探针：`rv_edge.cpp -DCASE_REFWRAP_MIXED`：std ACCEPT / cxx14 REJECT）。
3. **右值引用目标形参（`T&&`）**：C++14 `bind`/`ref` 可把右值转发给 `T&&` 形参；C++98 连该类型都无法拼写/承载（无右值引用、无移动构造），登记 B（`CASE_RVREF`：std C++14 ACCEPT / cxx14 语言层不可表达）。
4. **ref-qualified 成员函数指针（`R (C::*)() &` / `&&`）**：GCC 6.4 `_Mem_fn_traits` 有 `&`/`&&` pmf 特化；C++98 语言不能声明 ref-qualified 成员函数（其指针类型也不可拼写），C++98 档不可达 → N/A/B，不提供伪实现。
5. **`invoke`（C++17 公开扩展）右值实参**：`cxx14::invoke(s, 42)` 无匹配（invoke 内部路径由调用方以 const 左值转交，bind/refwrap 修复不受影响）；`std::invoke` 属 C++17，C++14 口径外 → P1/B（不扩面，避免与 C++14 对齐目标混淆）。

## 4. P2

1. **测试入库**：新增 `tests/unit/functional/rvalue_call_test.cpp`（13 TEST）。functional 单元测试由 **10 TU/79 TEST** 增至 **11 TU/92 TEST**。
2. **文档/契约建议**（本轮只改模块 + 报告，不改契约/文档轮文件）：
   - `docs/test-contract/functional.md` #17/#28/#29 的“调用实参须左值”边界描述应更新为「右值/const 左值经 `const _A&` 族近似（不模拟移动）」；#30 的 const 档说明同步。
   - `reference_wrapper.hpp`/`bind.hpp` 头注释已补 1.1.2 说明（本轮已改）；`_Memo` 边界（#13）与混合实参（#2）建议补进契约 §7。
   - `detail/arity_macros.hpp` 新增 `CXX14_FUNCTIONAL_CONSTREF_PARAMS_1..8`（内部宏，无公开面变化）。

## 5. 文件与验证

| 文件 | 类型 | 说明 |
|---|---|---|
| `include/cxx14/functional/bind.hpp` | 修改 | `_Bind`/`_Bind_result` 288 个 `const _A&` 实参族 operator()；32 个嵌套 `_bind_mu` const 实参档；头注释 1.1.2 说明 |
| `include/cxx14/functional/reference_wrapper.hpp` | 修改 | 8 个 `const _A&` 实参族 operator()；头注释 1.1.2 说明 |
| `include/cxx14/functional/detail/arity_macros.hpp` | 修改 | 新增 `CXX14_FUNCTIONAL_CONSTREF_PARAMS_0..8` |
| `tests/unit/functional/rvalue_call_test.cpp` | 新增 | ref 左右值调用回归（13 TEST） |
| `docs/验证/1.1.2/functional.md` | 新增 | 本报告 |

验证命令（Ubuntu26 / GCC 15.2，`-j4` 串行）：

```text
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug -DCXX14_BUILD_TESTS=ON
cmake --build build -j4
ctest --test-dir build -j4
python3 tools/check_contract_refs.py --repo . --module functional   # 5 项 PASS
python3 tools/test_purity.py --repo . --module functional --gate    # 8 项 PASS
```

关键结果：

| 项 | 结果 |
|---|---|
| 新增 `cxx14_test_unit_functional_rvalue_call_test` | 13/13 TEST PASS |
| functional 既有单元测试（10 TU/79 TEST） | 全 PASS（无语义回归；`const_test`、`bind_test`、`reference_wrapper_test` 等） |
| std/cxx14 左右值矩阵（16 case） | 修复后仅 1 项已知 B 差异（mem_fn 临时对象 #13） |
| 语义探针 `sem_probe.cpp` | 12/12 ALL PASS |
| 全量 ctest | 见文末验证记录 |

### 验证记录（2026-12-18，本机实际输出）

```text
$ cmake --build build -j4
[100%] Built target cxx14_test_cxx14_type_traits_type_traits_cxx14_transform_other_test

$ ctest --test-dir build -j4
100% tests passed, 0 tests failed out of 268

$ python3 tools/check_contract_refs.py --repo . --module functional
小结：5 项，FAIL 0 项（A 真实违规 0 项、C 客观未验证 0 项、B 已按 owner 规则收口 0 项）

$ python3 tools/test_purity.py --repo . --module functional --gate
小结：8 项，FAIL 0 项（A 真实违规 0 项、C 客观未验证 0 项、B 已按 owner 规则收口 0 项）

$ python3 /home/wpx/桌面/tmp/func-112-probes/rv_matrix.py
std 接受 / cxx14 拒绝：1 项（rv_memfn_obj，P1-1 已登记 B）

$ g++ -std=c++98 -I <worktree>/include /home/wpx/桌面/tmp/func-112-probes/sem_probe.cpp && ./a.out
ALL PASS（12 项语义检查）
```

functional 单元测试面：**11 TU / 92 TEST 全 PASS**（基线 1.1.1 为 10 TU / 79 TEST + 新增 `rvalue_call_test.cpp` 13 TEST）。
