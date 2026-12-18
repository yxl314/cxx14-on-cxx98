# 1.1.1 functional —— const / volatile / mutable 属性审查与修复

> 版本主题：**const / volatile / mutable**（`docs/1.1.1计划书.md`）
> 模块：`functional`（`include/cxx14/functional/**`、`tests/unit/functional/**`）
> 基线：1.1.0（`11c465f3`）；worktree：`/home/wpx/桌面/tmp/cxx14-111-worktrees/func-error-var`；分支：`ver111/func-error-var`
> 审查清单：`/home/wpx/桌面/tmp/cxx14-on-cxx98/接口属性审查范围.md`（§3 const 专项、§5 判级）
> C++14 参考：`third_party/gcc-6.4/include/c++/6/functional`（C++14 分支）+ 本机 libstdc++ `-std=c++14`

## 0. 结论摘要

| 判级 | 数量 | 内容 |
|---|---:|---|
| **P0** | **1** | `_Bind` / `_Bind_result` 的 const `operator()` 用 `const_cast<__self_type*>(this)` 转发到非 const 版本：真 const 绑定对象上调用非 const 可调用体是 **UB**，并与 C++14 libstdc++ const 档可调用面不一致（含同时提供 const/非 const `operator()` 目标时选错重载）。**已修复**（const 调用路径，162 个 const 重载）。 |
| P1 | 3 | ① const 档 SFINAE 形态（修复后为函数体内硬错误，std 为无候选；可调用面一致）；② `_Bind`/`_Bind_result` 缺 `volatile` / `const volatile` `operator()`（libstdc++ 参考有，C++98 可表达，但 `std::bind` 返回类型标准未指定）；③ 既有 B 边界复核：const 绑定对象调用实参须左值、`mem_fn` 临时对象边界。均登记 B，不升 A。 |
| P2 | 2 | 契约 #30 的 `const_cast` 措辞待文档轮更新；新增 `tests/unit/functional/const_test.cpp`（7 TEST）并修正 `bind_test.cpp` 过期注释。 |

- **const 对象可用性专项：未发现"const 对象不能调用本应可用 API / const 重载缺失"类缺陷**（`function`、`reference_wrapper`、`_Mem_fn`、函数对象、`invoke` 的全部 const 面编译+运行通过，见 §2 矩阵）。
- 本版改动：`include/cxx14/functional/bind.hpp`（P0 修复）、`tests/unit/functional/const_test.cpp`（新增回归）、`tests/unit/functional/bind_test.cpp`（过期注释）；未改其它模块。

## 1. 审查方法与探针

| 手段 | 说明 | 探针/命令 |
|---|---|---|
| const 对象编译+运行矩阵 | C++98 模式（`g++ -std=c++98 -Wall -Wextra -I include`）对 const 对象/const 引用逐 API 调用并断言 | `/home/wpx/桌面/tmp/func-111-probes/const_probe.cpp`（`ALL PASS`） |
| C++14 std 对拍 | 同一段 C++14 探测代码分别对 `std` 与 `cxx14` 编译，diff `key=value` 输出 | `/home/wpx/桌面/tmp/func-111-probes/attr_const_probe.cpp`、`cv_probe.cpp` |
| P0 行为探针 | 同时提供 const/非 const `operator()` 的目标：const 绑定对象必须选 const 版本（修复前选非 const） | `/home/wpx/桌面/tmp/func-111-probes/verify_fix3.cpp`（`both=2`）、`verify_p0b.cpp`（必须编译失败） |
| 项目门禁 | 契约引用、测试纯净度 | `tools/check_contract_refs.py`、`tools/test_purity.py` |
| 全量测试 | 本机 Ubuntu26 简单验证（`-j4`） | `cmake --build build -j4` + `ctest --test-dir build -j4` |

## 2. const 对象 / const 成员编译矩阵（C++14 属性 ↔ C++98 现状）

### 2.1 `function<R(Args...)>`（`function.hpp`）

| API | C++14 属性 | cxx14 现状 | 判级 | 证据 |
|---|---|---|---|---|
| `operator()(Args...)` | `const`（[func.wrap.func.inv]） | `const`，0~8 元 9 档 | — | const 对象 0~8 元全部可调用（const_probe §1；const_test `ConstFunctionCallOperator`） |
| `operator bool()` | `const noexcept` | `const`（无 `throw()`；隐式转换属 1.1.4 族） | —（本版） | `const function` 判空/`!f`/`static_cast<bool>` 通过 |
| `target_type()` | `const noexcept` | `const`，空 → `typeid(void)` | — | const_test `ConstFunctionTargetQuery`、`EmptyConstTargetMatrix` |
| `target<T>()` const/non-const 重载对 | `const T*` / `T*` | 成对存在，const 返回 `const T*` | — | C++14 对拍 `fn.const-target=1` ≡ std |
| `result_type` | 公开 typedef | 存在 | — | `same_type` 断言 |
| const function 包非 const 目标 | 允许（目标对象非 const，libstdc++ 语义） | 允许（同 libstdc++） | — | const_test：`MutableTarget` 递增 1→2 |

### 2.2 `reference_wrapper<T>` / `ref` / `cref`（`reference_wrapper.hpp`）

| API | C++14 属性 | cxx14 现状 | 判级 | 证据 |
|---|---|---|---|---|
| `get()` | `const noexcept` 返回 `T&` | `const` 返回 `T&`（不因 wrapper const 降为 `const T&`） | — | `ref_probe(wrapper.get())==0`、`ref_probe(cref.get())==1` |
| `operator T&()` | `const noexcept` | `const` | — | const 引用绑定 + 写回原对象 |
| `operator()(Args...)` | `const` | `const`，0~8 元 | — | const wrapper 调用 const/非 const 目标（目标按 `T&`） |
| `ref` / `cref` | `noexcept` | 无 `throw()`（异常规范 1.1.5 族） | —（本版） | const_probe §4 |
| 构造：拒绝右值 | `reference_wrapper(T&&)=delete` 语义 | 模板 `_Up&` + cv 门禁，等价拒绝 | — | 1.1.0 既有负向口径 |

### 2.3 `_Mem_fn` / `mem_fn`（`mem_fn.hpp`）

| API | C++14 属性 | cxx14 现状 | 判级 | 证据 |
|---|---|---|---|---|
| `operator()` | `const`（0~8 元 + 对象/指针/refwrap/cv 形态） | `const` 全覆盖 | — | const `_Mem_fn` 调用 pmf（const/非 const/volatile/const volatile）、pmd、`C&`/`C*`/`const C&`/临时/refwrap（const_probe §5、const_test `ConstMemFnCall`） |
| pmd 返回类型 | 对象 cv 合并：`R&`/`const R&`/`volatile R&`/`const volatile R&` | 一致（C++14 对拍 `memfn.data-*-return=1` ≡ std） | — | `cv_probe` |
| `result_type` | 成员函数档存在；成员数据档 std 无 | 成员函数档存在；成员数据档保留 `R&`（BUG-FUNCTIONAL-009，弱结果类型支撑 bind） | — | C++14 对拍 `memfn.const-result-type-md`：std 0 / cxx14 1（既有 B 登记） |
| 临时对象（非 const 成员函数） | C++14 允许 `mem_fn(&C::f)(C())` | C++98 无法区分 const 左值/右值 → 不提供 | **P1（既有 B）** | `attr_const_probe`：`memfn.const-call-rvalobj` std 1 / cxx14 0（`mem_fn.hpp` 头注释已登记） |

### 2.4 `_Bind` / `_Bind_result`（`bind.hpp`）—— 本版 P0 所在

| API | C++14 属性 | 修复前 | 修复后 | 判级 |
|---|---|---|---|---|
| `operator()` non-const | 提供 | 提供 | 提供（未改语义） | — |
| `operator()` **const** | libstdc++ 参考：const 档按 `const F&` / const 绑定实参调用；非 const 可调用体在 const 对象上**不可调用** | `const_cast<__self_type*>(this)->operator()(...)`：const 对象调用**非 const** 目标 = **UB**；BothOps 目标选错（非 const 版本） | const 调用路径（`this->_M_f` 为 `const _Functor&`；普通绑定实参 const 左值；refwrap/占位符按值；嵌套 bind 走新增 const `_bind_mu`） | **P0（已修）** |
| `_Bind_result` const 档（宏 `CXX14_FUNCTIONAL_BIND_RESULT_CONST_OP`） | 同上 | 同上（宏生成 const_cast 转发） | 同 `_Bind`：`static_cast<_Result>(this->_M_f(...))` const 路径 | **P0（已修）** |
| `volatile` / `const volatile` `operator()` | libstdc++ 参考有（0~8 元） | 无 | 无 | **P1（登记 B）** |
| 调用实参左值 | C++14 转发引用接受右值 | 须左值（`_A1&`） | 不变 | P1（既有 B 边界） |

### 2.5 函数对象与 `invoke`（`function_objects.hpp` / `invoke.hpp`）

| API | C++14 属性 | cxx14 现状 | 判级 | 证据 |
|---|---|---|---|---|
| 比较/逻辑/算术/位运算/`hash` 的 `operator()` | `const` | `const` | — | const_test `ConstFunctionObjects`（less/less\<void\>/greater\<void\>/equal_to\<void\>/logical_and\<void\>/plus/hash） |
| `invoke` 的 const 可调用体族 | C++17 扩展（本库公开扩展） | `const _Fn&` 0~8 元重载族 | — | `invoke(const Nullary&)`、const 对象 pmf/pmd（const_test `ConstInvoke`） |
| `invoke(pmf_nonconst, const_obj)` | 不可调用（INVOKE 拒绝） | 重载决议接受、函数体内 `const C*`→`C*` 硬错误 | P2（诊断形态） | `cv_probe`：`invoke.pf-constobj-reject` std 0 / cxx14 1（签名级；见 §4 P2） |

## 3. P0 修复（唯一 P0）

### 3.1 缺陷

- **位置**：`include/cxx14/functional/bind.hpp`
  - `_Bind<_Functor(_B0...)>` 的 9 个偏特化 × 0~8 元 = **81 个** const `operator()`；
  - `_Bind_result<_Result, _Functor(_B0...)>` 的 9 个偏特化 × 0~8 元 = **81 个** const `operator()`（宏 `CXX14_FUNCTIONAL_BIND_RESULT_CONST_OP` 生成）。
- **修复前实现**：
  ```cpp
  // _Bind 各 const 档
  return const_cast<__self_type*>(this)->operator()(...);
  ```
  即 const 档把 `this` 的 const 去掉后调用**非 const** 版本。
- **为什么是 P0**（`接口属性审查范围.md` §3.3、§5）：
  1. `const auto b = cxx14::bind(MutableFunctor()); b();` 修复前**可编译**：经 `const_cast` 在真 const 对象上调用非 const `operator()`（写绑定实参/目标状态 = **UB**）；C++14 libstdc++ 参考实现对此是 no-match（不可调用）。
  2. 目标同时提供 `const` / 非 const `operator()` 时，修复前 const 档选中**非 const** 版本（可观察结果与 std 不同）。
  3. 普通绑定实参在 const 档应按 `const B&` 传递（C++14 `_Mu` const 路径），修复前按非 const 引用传递。

### 3.2 修复

`bind.hpp` 中 `_Bind` / `_Bind_result` 的 162 个 const 重载改为**真正的 const 调用路径**（不再 `const_cast`）：

- 可调用体：const 成员中 `this->_M_f` 为 `const _Functor&`，只按 **const `operator()`** 调用（无 const 版本 → 编译期拒绝，不再 UB）；
- 普通绑定实参：`_M_b0.._M_b7` 在 const 成员中是 const 左值，现有 `_bind_mu(_B&)` 模板推导 `_B = const B`，以 `const B&` 传入；
- `reference_wrapper` / 占位符绑定实参：沿用按值 `_bind_mu` 重载（从 const 成员拷贝，语义不变：refwrap 仍按 `T&` 写回、占位符仍按调用实参引用传递）；
- 嵌套 bind 表达式：新增 18 个 `_bind_mu(const _Bind<_Sig>&, args...)` / `_bind_mu(const _Bind_result<_R, _Sig>&, args...)`（0~8 元），const 外层按 const 档调用内层。

### 3.3 证据

| 场景 | 修复前 | 修复后 | 期望（C++14 std 语义） |
|---|---|---|---|
| `const _Bind<MutableFn()> b = bind(MutableFn()); b();` | 编译通过（UB） | **编译失败**（`no match for call to (const MutableFn)()`，与 libstdc++ no-match 行为一致） | 不可调用 |
| `const _Bind<BothOps()> b; b()`（BothOps：`operator()()`→1，`operator()() const`→2） | **1**（选非 const） | **2**（选 const） | 2 |
| const 绑定 0~8 元（函数指针/const 可调用体） | 可调用 | 可调用（值不变） | 可调用 |
| const 绑定 + `ref(value)` 绑定实参 | 可调用（写回） | 可调用（写回，`value` 递增） | 可调用 |
| const 绑定 + 嵌套 bind（const 内层） | 可调用 | 可调用 | 可调用 |
| `const _Bind_result<long, Nullary()> b = bind<long>(Nullary())` | 可调用 | 可调用 | 可调用 |

- P0 正向回归：`tests/unit/functional/const_test.cpp` `ConstFunctional.ConstBindConstCallOperator`（BothOps 锁定 2；0~8 元、refwrap 写回、成员指针、嵌套 bind、`bind<R>` const、`result_type`）。
- P0 负向探针（不入库，桌面 tmp）：`/home/wpx/桌面/tmp/func-111-probes/verify_p0b.cpp` —— 修复前 `g++ -std=c++98 -c` 通过，修复后 exit 1。
- 既有回归全部通过：`hunt_r1_c6_02_test.cpp`（`_Bind_result` const 0~8 元 + `result_type`）、`bind_test.cpp:ConstCallOperator`（`_Bind` const 0~8 元）、`hunt_r1_c6_01/c6_03`、`hunt_ex_a5_mem_fn_sfinae`。
- 全库全量 ctest：见 §6。

## 4. P1 登记（B 类边界）

1. **const 档 SFINAE 形态（诊断差异）**：修复后非 const 可调用体的 const 调用在**成员函数体内**报硬错误（`no match for call to (const F)`）；C++14 libstdc++ 用返回类型表达式 SFINAE，重载决议期即无候选。可调用面一致（都被拒绝），差在错误形态与泛型检测（`is_callable<const B&>` 在 cxx14 侧为签名级真值）。C++98 要在 81 档上完整复刻表达式 SFINAE 成本高，按 B 登记。
   - 证据：C++14 对拍 `attr_const_probe`：`bind.const-call-mutablefunctor` std=0 / cxx14=1（签名级；实际调用编译失败）。
2. **`_Bind`/`_Bind_result` 缺 `volatile` / `const volatile` `operator()`**：libstdc++ 参考为每档 81×2 个 volatile 重载；C++98 可表达 `volatile` 成员函数，但 `std::bind` 返回类型在标准中未指定（实现类型），且 `volatile` 绑定对象调用属极边缘用法 → B（不升 P0/P1 修复项）。
3. **既有 B 边界复核（与本版正交）**：const 绑定对象/`reference_wrapper::operator()` 的调用实参须左值（C++98 无转发引用）；`mem_fn` 非 const 成员函数作用于临时对象不可用（C++98 无法区分 const 左值/右值）。本版 const 矩阵复核后维持 B。

## 5. P2

1. **契约措辞**：`docs/test-contract/functional.md` #30 仍写「const 版 const_cast 转发」；`bind.hpp` 实现已改 const 路径，契约文档轮需同步（本轮只写模块+验证报告，不改契约文件）。
2. **测试/注释**：
   - 新增 `tests/unit/functional/const_test.cpp`（7 TEST：`ConstFunctionCallOperator`、`ConstFunctionTargetQuery`、`ConstReferenceWrapper`、`ConstMemFnCall`、`ConstBindConstCallOperator`、`ConstFunctionObjects`、`ConstInvoke`）；
   - `tests/unit/functional/bind_test.cpp` 中「`_Bind_result` 只提供非 const operator()」的过期注释已修正；
   - `invoke(pmf_nonconst, const_obj)` 的签名级接受/体内硬错误（上表 2.5）登记 P2（诊断形态，C++14 语义拒绝）。
3. **未入库探针**：本版探针位于桌面 tmp（`/home/wpx/桌面/tmp/func-111-probes/`），关键片段已内联于本报告；按 1.1.1 计划，探针/测试统一入库在版本收口轮处理。

## 6. 验证

### 6.1 本机 Ubuntu26 简单验证（`-j4`）

```text
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug -DCXX14_BUILD_TESTS=ON
cmake --build build -j4
ctest --test-dir build -j4 --output-on-failure
```

结果（2026-12-18，Ubuntu26 / GCC 15.2 / `-j4` 串行命令）：

```text
cmake --build build -j4            -> exit 0（全量 248 项测试目标 + 176 单元 TU）
ctest --test-dir build -j4         -> 100% tests passed, 0 tests failed out of 248
                                       （含 cxx14_module_functional 15 项、新增 const_test 7 TEST）
```

### 6.2 门禁

```text
python3 tools/check_contract_refs.py --repo . --module functional   # 5 项 PASS
python3 tools/test_purity.py --repo . --module functional --gate    # 8 项 PASS
```

### 6.3 重点回归

```text
cxx14_test_unit_functional_const_test                        7 TEST PASS（新增）
cxx14_test_unit_functional_bind_test                         PASS
cxx14_test_unit_functional_function_{call,hash,lifecycle,objects}_test PASS
cxx14_test_unit_functional_{invoke,mem_fn,reference_wrapper,result_of}_test PASS
cxx14_test_regression_functional_hunt_{ex_a5_mem_fn_sfinae,r1_c6_01,r1_c6_02,r1_c6_03}_test PASS
cxx14_test_cxx14_functional_functional_cxx14_a_review_test  PASS
integration（daily_meta_config / daily_thread_pool / daily_pubsub / tuple_invoke / xintegration_functional_tuple） PASS
```

## 7. 改动文件

| 文件 | 改动 |
|---|---|
| `include/cxx14/functional/bind.hpp` | P0：`_Bind`/`_Bind_result` 162 个 const `operator()` 改 const 调用路径；新增 18 个嵌套 const `_bind_mu`；注释同步 |
| `tests/unit/functional/const_test.cpp` | 新增 const 属性回归（7 TEST，含 P0 行为锁） |
| `tests/unit/functional/bind_test.cpp` | 修正过期注释（`_Bind_result` const 已有） |

---

### 6.4 验证记录（本轮实际输出）

```text
$ python3 tools/check_contract_refs.py --repo . --module functional
functional A/B 接口契约行覆盖                    PASS
契约文档可解析（§1 接口契约表）                    PASS
契约标记指向真实 A/B 行（无幽灵标记）               PASS
契约标记所在文件含 TEST()/TEST_F()                PASS
契约标记格式合法                                PASS
小结：5 项，FAIL 0 项

$ python3 tools/test_purity.py --repo . --module functional --gate
R1..R8 全 PASS；小结：8 项，FAIL 0 项

$ cmake --build build -j4
[100%] Built target cxx14_test_cxx14_type_traits_type_traits_cxx14_transform_other_test

$ ctest --test-dir build -j4
100% tests passed, 0 tests failed out of 248
Total Test time (real) =   3.33 sec
```
