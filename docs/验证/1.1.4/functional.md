# functional —— 1.1.4 explicit / safe-bool / 隐式转换 / move-only 审查与修复

| 项 | 内容 |
|---|---|
| 版本/轮次 | 1.1.4 / 第一轮（属性族：**explicit / safe-bool / 隐式转换 / move-only**） |
| 模块 | `functional`（`include/cxx14/functional/**`、`tests/unit/functional/**`） |
| 工作区 | worktree `/home/wpx/桌面/tmp/cxx14-114-worktrees/func-error-var`，分支 `ver114/func-error-var`，基线 `4a0f6002`（1.1.3 集成，tag `1.1.3`） |
| 审查清单 | `接口属性审查范围.md` §2.4（转换与 explicit：explicit 构造、`explicit operator bool`、隐式转换、safe-bool 实测口径）/§5；`docs/1.1.4计划书.md` |
| C++14 参照 | `third_party/gcc-6.4/include/c++/6/functional`（`function` 1868/1961/2042/2193-2217；`_Bind` 968/973；`_Bind_result` 1144/1149；`_Mem_fn_base` 595/620/1368 与 `_Mem_fn` 继承；`reference_wrapper` 443/447/483/486）+ 本机 libstdc++ `-std=c++14` 对拍 |
| 被测侧 | g++ 15.2.0 `-std=c++98 -I include`；C++14 模式探针与 `std` 同源双编译对拍 |
| 结论 | **P0 = 4（均已修复）**：① `function::operator bool` 为普通 `operator bool`（非 safe-bool）→ `int i = f`/`f + 1`/`f == 1`/`f == true` 可编译，且 `f == nullptr`（C++14 模式）不可用；改安全 bool（成员函数指针）后全部对齐（仅 `bool b = f` 保留 B）。② `_Bind`/`_Bind_result` 取值构造与 tag 可调用体构造非 explicit → 改为 explicit（18+9 处）。③ `_Mem_fn` 构造非 explicit → 改为 explicit（成员函数/成员数据指针 2 形态）。④ `reference_wrapper` 缺「包装到包装」隐式转换（`reference_wrapper<const T> r = ref(x)`、`reference_wrapper<Base> r = ref(derived)` 等 11 类 C++14 合法转换被拒）→ 补转换构造。P1/B 5 项、P2 3 项登记。 |

---

## 0. C++14 参照事实（explicit / safe-bool / 隐式转换 / move-only）

GCC 6.4 `<functional>`（C++14 分支）：

- `function`：`function(nullptr_t)`（1868，非 explicit）、`operator=(nullptr_t)`（1961）、**`explicit operator bool() const noexcept`**（2042）、`operator==/!=(function, nullptr_t)` 双向（2193-2217）；模板构造/赋值非 explicit；可调用体须 CopyConstructible。
- `_Bind`：**`explicit _Bind(const _Functor&, ...)` / `explicit _Bind(_Functor&&, ...)`**（968/973）；move ctor 非 explicit；拷贝赋值因 move ctor 隐式删除（1.1.3 已对齐）。
- `_Bind_result`：`explicit _Bind_result(...)`（1144/1149）。
- `_Mem_fn`：`_Mem_fn<_Res _Class::*>` 继承 `_Mem_fn_base` 的 **`explicit` 构造**（595/620/1368；成员函数指针与成员数据指针同）。
- `reference_wrapper`：非 explicit 的 `reference_wrapper(_Tp&)`（443）、`reference_wrapper(_Tp&&) = delete`（447）、隐式 `operator _Tp&() const`；`ref(const _Tp&&) = delete`、`cref(const _Tp&&) = delete`（483/486）。由此 C++14 允许「包装到包装」隐式转换：`reference_wrapper<const T> r = ref(x);`（`operator T&()` → 绑定 `const T&`）、`reference_wrapper<Base> r = ref(derived);`、`reference_wrapper<const Base> r = ref(derived);` 等（一次用户定义转换 + 标准转换）。

## 1. P0 修复（4 项）

对拍方法：`/home/wpx/桌面/tmp/func-114-probes/matrix.py`（56 case）与 `extra.py`（18 case），同一段 C++14 探测代码分别对 `std` 与 `cxx14` 编译，按「可编译/拒绝」逐项 diff；修复前（1.1.3 头）与修复后各跑一次。**修复前差异 17 + 7 项 → 修复后 2 + 1 项**，其中真实差异仅剩 `bool b = f`（B 类，见 §3），`bind.ctor.tag_move` 为探针伪差异（std 无 `tag`；语义等价由 `bind.copy.move` std/cxx14 均通过验证）。

### P0-1 `function::operator bool` 普通 bool → 安全 bool（9 个元数特化）

- **位置**：`include/cxx14/functional/function.hpp` 全部 9 个 `function<_Res(...)>` 偏特化（`operator bool() const { return !this->_M_empty(); }`）。
- **缺陷**：普通 `operator bool` 允许任意隐式转换：`int i = f;`、`f + 1`、`f == 1`、`f == true` 在 cxx14 编译通过（C++14 `explicit operator bool` 全部拒绝）；且 C++14 的 `f == nullptr`（经 `operator==(function, nullptr_t)`）在 cxx14 拒绝。
- **修复**：改为安全 bool 惯用法（与 error/smart_ptr 等模块同口径）：
  ```cpp
  typedef void (function::*_Bool_type)() const;
  void _Bool_dummy() const { }
  operator _Bool_type() const
  { return !this->_M_empty() ? &function::_Bool_dummy : 0; }
  ```
- **证据**（修复前 → 修复后）：
  - `fn.bool.int`（`int i = f`）：T → **F**（≡ std F）；`fn.bool.add`（`f + 1`）：T → **F**；`fn.bool.eq1`：T → **F**；`fn.bool.eqtrue`：T → **F**；`fn.bool.eqnullptr`（C++14 模式 `f == nullptr`）：F → **T**（≡ std T）。
  - 保持可用：`if (f)`、`!f`、`static_cast<bool>(f)`、`f == 0`、`0 == f`、`f != 0`、`f == NULL`、`NULL == f`、条件表达式、`&&`/`||`、`bool b = f`（B）。
  - trait：`is_convertible<function, bool>` = 1（B 载体语义）、`<function,int/char/double/void*>` = 0（≡ std 不可隐式转换）。
  - C++98 运行探针：空/非空函数在 `if`/`!`/`==0`/`==NULL`/`!=0`/`static_cast<bool>` 下语义正确；`function_lifecycle_test`（`f == 0` 断言）等既有测试全 PASS。

### P0-2 `_Bind` / `_Bind_result` 构造 explicit（9 + 9 + 9 处）

- **位置**：`include/cxx14/functional/bind.hpp`：`_Bind(_Functor __f, ...)`（0~8 元 9 处）、`_Bind(const cxx14::tag<_Functor>&, ...)`（0~8 元 9 处）、`_Bind_result(_Functor __f, ...)`（0~8 元 9 处）全部补 `explicit`。
- **修复**：对齐 GCC 6.4 `explicit _Bind(...)`/`explicit _Bind_result(...)`；保留拷贝构造与 `tag<__self_type>` 移动载体构造非 explicit（对齐 C++14 非 explicit move ctor）。`bind()`/`bind<R>()` 内部 direct-init 构造不受影响。
- **证据**：`bind.ctor.functor`（`_Bind<Nullary()> b = Nullary();`）std F / 修复前 T → **F**；`bind_result.ctor.functor` T → **F**；`bind.ctor.tag_functor`（`_Bind b = tag<Nullary>(n)`）T → **F**；`bind.copy.move`、`bind.copy.lvalue`、`bind.copy.bind`、`bind_result.copy.bind` 前后均 T（≡ std）；`pos.bind.tag_move` 通过；`bind_test` 全 PASS。

### P0-3 `_Mem_fn` 构造 explicit（成员函数指针 + 成员数据指针）

- **位置**：`include/cxx14/functional/mem_fn.hpp` `_Mem_fn<_Res _Class::*>` 构造（`_Mem_fn(_Res _Class::*__pm)`）补 `explicit`。
- **修复**：对齐 C++14 `_Mem_fn` 继承 `_Mem_fn_base` 的 explicit 构造；`mem_fn(pm)` 内部 direct-init、拷贝/移动不变。
- **证据**：`memfn.ctor.pmf`（`_Mem_fn<int (C::*)() const> m = &C::read_const;`）std F / 修复前 T → **F**；`memfn.ctor.pmd`（`_Mem_fn<int C::*> m = &C::value;`）T → **F**；`memfn.copy.memfn/lvalue/move` 前后均 T（≡ std）；`mem_fn_test` 全 PASS。

### P0-4 `reference_wrapper` 包装到包装隐式转换缺失

- **位置**：`include/cxx14/functional/reference_wrapper.hpp`。
- **缺陷**：`_Up&` 模板构造只精确演绎实参类型，看不到 C++14 经 `operator _Up&()` 的转换路径；以下 C++14 合法隐式转换在 1.1.3 全部被拒（std T / cxx14 F）：
  `reference_wrapper<const int> r = ref(x);`、`reference_wrapper<Base> r = ref(derived);`、`reference_wrapper<const Base> r = ref(derived);`、`reference_wrapper<const int> r = reference_wrapper<int>(x);`、`reference_wrapper<const volatile int> r = ref(volatile_int);`；以及赋值 `r = ref(y)`、`r = y`、`r = cref(y)`、派生/const 组合与链式拷贝（`extra.py` 6 项）。
- **修复**：补转换构造（门禁复用左值构造的 `_Refwrap_ctor_ok`：同型或派生 + cv 只增不减；同型时非模板拷贝构造优先）：
  ```cpp
  template <typename _Up>
  reference_wrapper(const reference_wrapper<_Up>& __other,
      typename enable_if<detail::functional::_Refwrap_ctor_ok<_Tp, _Up>::value,
                         int>::type = 0)
      : _M_data(detail::functional::_Refwrap_addressof<_Tp>::get(__other.get()))
  { }
  ```
- **证据**：上述 5 项 + 6 项赋值/链式转换修复后全部 T（≡ std）；负向保持拒绝（std F / cxx14 F）：`reference_wrapper<int> r = cref(x)`、`reference_wrapper<int> r = ref(const_x)`、`reference_wrapper<const int> r = 5`、`reference_wrapper<Base> r = ref(base)`（向下转换）、`reference_wrapper<const int> r = ref(volatile_int)`；运行探针验证转换后指向同一对象、写穿可见、`r2 = ref(y)` 改指向。
- **trait 对拍**：`is_convertible<reference_wrapper<int>, reference_wrapper<const int>>` = 1、反向 = 0、`Derived→Base` = 1、反向 = 0、`volatile int→const volatile int` = 1、`volatile int→const int` = 0（全部 ≡ std）。

## 2. move-only 矩阵

探针 `/home/wpx/桌面/tmp/func-114-probes/moveonly.py`（C++14 模式；`MoveOnly`/`MoveOnlyConst` 删除拷贝、保留移动）：

| 场景 | std | cxx14 | 判级 |
|---|---|---|---|
| `function<int()> f = MoveOnly();`（左值/右值/const 右值/直接初始化/赋值） | F | F | —（C++14 要求 CopyConstructible；parity） |
| `function<int()> f; f = MoveOnly();` | F | F | — |
| `function<int()>` 拷贝构造 | T | T | — |
| `bind(MoveOnly())`（右值可调用体） | **T** | **F** | P1/B：C++98 无移动构造；经 `bind(tag<MO>)` 载体入口可用（运行探针：调用返回 7、源被搬空） |
| `bind(move_only_lvalue)` | F | F | — |
| `bind(g, MoveOnly())`（move-only 绑定实参） | **T** | **F** | P1/B：契约 §2 差异 #9 已登记「绑定实参无 tag/移动入口」 |
| `bind(MoveOnly())` 结果的拷贝性 trait | T | T | B（§2 #10：C++98 隐式拷贝 trait 假阳性） |
| `reference_wrapper<MoveOnly> r = ref(m)` / `cref(m)` | T | T | —（不复制对象；运行探针验证地址同一） |
| `reference_wrapper<MoveOnly> r = MoveOnly();` | F | F | — |
| `mem_fn(&MoveOnly::v)` / `mem_fn` 成员 | T | T | — |
| `function<int(MoveOnly*)> f = mem_fn(&C::f);` | F | F | —（与对象类型无关的签名不匹配） |

## 3. P1 登记（B 类边界，本版不修）

1. **`bool b = f;` 仍可编译（safe-bool 残差）**：C++98 无 explicit 转换函数，safe-bool 成员指针 → bool 的标准转换无法禁止；`is_convertible<function,bool>` = 1（std 为 0）。已按 §2.4 口径实测并登记 B（契约 #43）；非 bool 目标（int/char/double/void*）与算术/比较运算已全部拒绝。
2. **move-only 可调用体与绑定实参**：C++98 无移动构造，`bind(MoveOnly())` 右值被拒；可调用体经 `bind(tag<F>)` 载体入口（运行验证通过）；绑定实参无 tag 入口（契约 §2 #9 既有 B）；`bind<R>(tag<F>)` 无专用入口（见 §4 P2）。
3. **`function` 的 `nullptr_t` 构造/赋值/比较**：C++14 `function(nullptr_t)`/`operator=(nullptr_t)`/`operator==(nullptr_t)`（#49 C 类）不提供；但 `function f = 0;`、`f = 0;`、`f == 0`/`NULL` 经函数指针构造/安全 bool 可用（矩阵 `fn.ctor.zero/nullptr` 与 `fn.bool.eq0/NULL` 均与 std 同结果）；C++14 模式 `f == nullptr` 修复后亦可编译（成员指针与 nullptr 比较）。
4. **`cref(rvalue)` 被接受**（1.1.3 P1/B）：C++14 `cref(const T&&)=delete`；C++98 无法区分 const 左值/右值；`reference_wrapper<const T>` 从右值仍被拒（模板构造演绎失败）。
5. **`function` 弱结果 / 无 `result_type` 可调用体**：`bind` 对无 `result_type` 可调用体返回 void（1.0.8 B，契约 §7-5(b)）；`is_convertible<MoveOnlyCallable, function>` 只反映 Lvalue-Callable SFINAE（std 亦为真），实际构造在拷贝处失败。

## 4. P2

1. **测试入库**：新增 `tests/unit/functional/explicit_safe_bool_test.cpp`（8 TEST）：
   - `FunctionSafeBoolContexts`：if/!/static_cast/`==0`/`==NULL`/条件/逻辑/`bool b = f`（B）/调用；
   - `FunctionSafeBoolTraitBoundaries`：`is_convertible` 到 bool/int/char/double/void* 矩阵；
   - `BindConstructorExplicit`：`_Bind`/`_Bind_result` 取值与 tag 可调用体 explicit、拷贝/移动载体非 explicit；
   - `BindCopyInitAndMoveStillWork`：`bind`/`bind<R>` 返回、tag 移动、调用；
   - `MemFnConstructorExplicit`：pmf/pmd 隐式转换拒绝、构造/拷贝/mem_fn 返回/调用；
   - `ReferenceWrapperConvertingConstructor`：包装到包装转换、赋值、trait 矩阵；
   - `FunctionImplicitConversions`：functor/bind/ref/mem_fn → function 隐式转换与模板赋值、不兼容实参拒绝；
   - `MoveOnlyCarrierBoundaries`：`bind(tag<move-only>)` 搬空+调用、`reference_wrapper` 包装 move-only。
   functional 单元测试由 **12 TU / 97 TEST** 增至 **13 TU / 105 TEST**。
2. **契约/文档建议（契约文件不在本轮写作用域）**：`docs/test-contract/functional.md` #43 措辞由「隐式 `operator bool`」改为「安全 bool（成员指针）近似：`bool b = f` 仍可编译（B）；`int i = f`/`f == 1`/`f + 1` 等非 bool 上下文拒绝；`f == nullptr`（C++14 模式）可编译」；#15/#16 补「包装到包装隐式转换（`reference_wrapper<const T> r = ref(x)`、`Base`/`const Base` 派生转换）」；#37/#40 与 #28/#29 补「`_Bind`/`_Bind_result`/`_Mem_fn` 构造 explicit，拷贝/tag 移动载体非 explicit」；§7-4(f) 同步。
3. **负向用例建议（tests/negative 不在写作用域）**：`neg_functional_function_bool_int.cpp`（`int i = f`）、`neg_functional_bind_ctor_explicit.cpp`、`neg_functional_memfn_ctor_explicit.cpp`、`neg_functional_moveonly_callable.cpp`（`function f = MoveOnly()`）；`bind<R>(tag<F>)` 无专用移动入口（当前按普通 functor 存 tag，调用不可用）建议在契约 §2 差异 #9 补一句。

## 5. 文件与验证

| 文件 | 类型 | 说明 |
|---|---|---|
| `include/cxx14/functional/function.hpp` | 修改 | 9 个偏特化 `operator bool` → 安全 bool（`_Bool_type`/`_Bool_dummy`）；头注释 |
| `include/cxx14/functional/bind.hpp` | 修改 | `_Bind` 取值/tag 可调用体构造、`_Bind_result` 取值构造共 27 处 `explicit`；头注释 |
| `include/cxx14/functional/mem_fn.hpp` | 修改 | `_Mem_fn` 构造 `explicit`；头注释 |
| `include/cxx14/functional/reference_wrapper.hpp` | 修改 | 补包装到包装转换构造；头注释 |
| `tests/unit/functional/explicit_safe_bool_test.cpp` | 新增 | explicit/safe-bool/隐式转换/move-only 回归（8 TEST） |
| `docs/验证/1.1.4/functional.md` | 新增 | 本报告 |

验证（Ubuntu26 / GCC 15.2，`-j3` 串行）：

```text
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug -DCXX14_BUILD_TESTS=ON
cmake --build build -j3
ctest --test-dir build -j3
python3 tools/check_contract_refs.py --repo . --module functional   # 5 项 PASS
python3 tools/test_purity.py --repo . --module functional --gate    # 8 项 PASS
python3 tools/run_negative_tests.py --repo . --module functional --jobs 3   # 18/18 PASS
```

### 验证记录（2026-12-18，本机实际输出）

```text
$ cmake --build build -j3
[100%] Built target cxx14_test_cxx14_type_traits_type_traits_cxx14_transform_other_test

$ ctest --test-dir build -j3
100% tests passed, 0 tests failed out of 308
（含新增 cxx14_test_unit_functional_explicit_safe_bool_test #130）

$ ctest --test-dir build -R functional -j3
100% tests passed, 0 tests failed out of 19

$ python3 tools/check_contract_refs.py --repo . --module functional
小结：5 项，FAIL 0 项（A 真实违规 0 项、C 客观未验证 0 项、B 已按 owner 规则收口 0 项）

$ python3 tools/test_purity.py --repo . --module functional --gate
小结：8 项，FAIL 0 项（A 真实违规 0 项、C 客观未验证 0 项、B 已按 owner 规则收口 0 项）

$ python3 tools/run_negative_tests.py --repo . --module functional --jobs 3
小结：18 项，FAIL 0 项

# std 对拍（C++14 模式，修复前 → 修复后）
matrix.py（56 case）：差异 17 项 → 2 项（fn.bool.init = bool b = f 的 B 残差；
  bind.ctor.tag_move 为探针伪差异，std 无 tag；语义由 bind.copy.move 验证）
extra.py（18 case）：差异 7 项 → 1 项（fn.bool.boolinit，同一 B 残差）
moveonly.py（18 case）：差异 3 项（bind 右值 move-only 可调用体/绑定实参、
  function 拷贝性 trait）——均为已登记 B（tag 载体/契约 §2 #9/#10）

# 负向/正向编译探针（neg_probes.py，C++98）
20/20 OK：int i = f / f+1 / f==1 / f==true / _Bind=_Functor / _Bind=tag<F> /
  _Bind_result=_Functor / _Mem_fn=pmf / _Mem_fn=pmd / rw=cref / rw=rvalue /
  function=MoveOnly 均编译失败；bool b=f（B）、f==0、f==NULL、tag 移动、
  ref→cref/Base、mem_fn 返回、function 隐式转换均编译通过

# 探针目录：/home/wpx/桌面/tmp/func-114-probes/
#   matrix.py / extra.py / moveonly.py / neg_probes.py
#   out_before.txt / out_after.txt / extra_before.txt / extra_after.txt / neg_out.txt
```

functional 单元测试面：**13 TU / 105 TEST 全 PASS**（基线 1.1.3 为 12 TU / 97 TEST + 新增 `explicit_safe_bool_test.cpp` 8 TEST）；全库 ctest 308/308 通过；负向 18/18 PASS。
