# functional —— 1.1.3 特殊成员 / delete / default / 访问控制 审查与修复

| 项 | 内容 |
|---|---|
| 版本/轮次 | 1.1.3 / 第一轮（属性族：**特殊成员 / delete / default / 访问控制**） |
| 模块 | `functional`（`include/cxx14/functional/**`、`tests/unit/functional/**`） |
| 工作区 | worktree `/home/wpx/桌面/tmp/cxx14-113-worktrees/func-error-var`，分支 `ver113/func-error-var`，基线 `53e99d18`（1.1.2 集成，tag `1.1.2`） |
| 审查清单 | `接口属性审查范围.md` §2.3（特殊成员）/§2.8（访问控制）/§5；`docs/1.1.3计划书.md` 风险项：“删除接口公开可调用；move-only 可拷贝；default 改变 trivial/aggregate；访问控制失效” |
| C++14 参照 | `third_party/gcc-6.4/include/c++/6/functional`（`class _Bind` / `class reference_wrapper` / `= delete` / `= default`）+ 本机 libstdc++ `-std=c++14` |
| 被测侧 | g++ 15.2.0 `-std=c++98 -I include`；C++14 模式探针用于特殊成员/trivial 对拍 |
| 结论 | **P0 = 3（均已修复）**：① `reference_wrapper` 手写拷贝构造/赋值 → C++14 的 `= default`/平凡拷贝属性丢失；② `_Bind`/`_Bind_result` 数据成员公开（C++14 私有）→ 访问控制失效；③ `_Bind`/`_Bind_result` 可拷贝赋值（C++14 因 move 构造而隐式删除）。P1/B 5 项、P2 3 项登记。 |

---

## 0. C++14 参照事实（先固定特殊成员/访问面）

GCC 6.4 `<functional>`（C++14 分支）：

- `class reference_wrapper`：`_M_data` **私有**；`reference_wrapper(_Tp&)`、`reference_wrapper(const reference_wrapper&) = default`、`operator=(const reference_wrapper&) = default`、`reference_wrapper(_Tp&&) = delete`；`ref(const _Tp&&) = delete`、`cref(const _Tp&&) = delete`；无默认构造；
- `class _Bind` / `class _Bind_result`（`functional:918`、`1044`）：`_M_f` / `_M_bound_args` **私有**（class 默认访问级别）；`_Bind(const _Bind&) = default`、**`_Bind(_Bind&&)` 用户声明** → 拷贝赋值被**隐式删除**；无默认构造；
- `class _Function_base`/`function`：`function` 默认/拷贝/移动构造与赋值齐备；`function(nullptr_t)`、allocator 构造在 C++14 存在；
- `_Mem_fn`：由成员指针构造（explicit），无默认构造；拷贝隐式；
- `bad_function_call`：默认/拷贝构造隐式可用，虚析构/`what()` 虚函数。

本模块为 `struct` 实现，需逐项核对默认访问级别、`=default`/`=delete` 近似与拷贝语义。

## 1. P0 修复（3 项）

### P0-1 `reference_wrapper` 手写拷贝构造/拷贝赋值 → 非平凡拷贝（C++14 `= default`）

- **位置**：`include/cxx14/functional/reference_wrapper.hpp`。
- **缺陷**：手写 `reference_wrapper(const reference_wrapper&)` 与 `operator=` 使拷贝**非平凡**；C++14 二者为 `= default` → `is_trivially_copyable<reference_wrapper<T>>` 为真。C++14 模式探针（`probe1.cpp`）修复前：`trivially_copyable=0 / copy_ctor=0 / copy_assign=0`（std 均为 1）。
- **修复**：删除两个手写定义，改由**隐式特殊成员**承担（C++98 无 `= default` 语法；类仅一个指针成员，隐式逐成员拷贝即 `= default` 语义）。模板构造不抑制隐式拷贝构造/赋值；语义不变。
- **证据**：修复后 C++14 模式对拍 `refwrap.trivially_copyable=1 / trivially_copy_ctor=1 / trivially_copy_assign=1`（≡ std）；C++98 档 `cxx14::is_trivially_copyable/…` 全 1；既有 `reference_wrapper_test`（拷贝/赋值引用语义）全 PASS；`special_members_test.cpp:ReferenceWrapperTrivialCopy`。

### P0-2 `_Bind` / `_Bind_result` 数据成员公开（C++14 私有）→ 访问控制失效

- **位置**：`include/cxx14/functional/bind.hpp` 的 9 个 `_Bind` 偏特化与 9 个 `_Bind_result` 偏特化（共 18 个）。
- **缺陷**：本库用 `struct` 声明，`_Functor _M_f; _B0 _M_b0; …` 位于默认 `public` 区；用户可读写绑定对象内部状态（`b._M_f = …`）。C++14 libstdc++ 用 `class` 声明 → 成员私有。探针（C++14 模式）修复前 `bind._M_f.public=1 / _M_b0.public=1 / bind_result._M_f.public=1`（std 均为 0）。
- **修复**：每个偏特化在成员声明前插入 `private:`；成员仍由本类模板自身（含 tag 移动构造中对 `__o.get()._M_f` 的访问）使用，无需 friend。
- **证据**：修复后对拍 `bind._M_f.public=0 / _M_b0.public=0 / bind_result._M_f.public=0`（≡ std）；负向探针 `neg_access.cpp`：`(void)b._M_f;` → `error: '_M_f' is private within this context`（修复前编译通过）。

### P0-3 `_Bind` / `_Bind_result` 可拷贝赋值（C++14 隐式删除）

- **缺陷**：C++14 libstdc++ `_Bind`/`_Bind_result` 声明 move 构造 → 拷贝赋值被隐式删除（`is_copy_assignable` 为假）；本库无 move 构造 → 隐式拷贝赋值存在，`b1 = b2` 可编译。探针修复前 `bind.copy_assign=1 / bind_result.copy_assign=1`（std 均为 0）。
- **修复**：每个偏特化在 `private:` 区加 `__self_type& operator=(const __self_type&);` **私有未定义声明**（C++98 的 `=delete` 近似）；拷贝构造保持隐式可用（与 C++14 一致）。
- **证据**：修复后对拍 `bind.copy_assign=0 / bind_result.copy_assign=0`（≡ std）；`cxx14::is_copy_assignable<B>` 均为假；负向探针 `neg_assign.cpp`：`a = b;` → `error: … operator=(const __self_type&) is private within this context`（修复前编译通过）。
- **错误形态差异（P2 登记）**：C++14 的隐式删除诊断是 “use of deleted function”，C++98 private 未定义声明是访问错误；两者都编译期拒绝，但诊断文本不同（plan §4 明确禁止把 private 当 `=delete` 完全等价而不测试错误形态——本轮已用负向探针固化“必须失败”）。

## 2. 特殊成员矩阵（C++14 ↔ cxx14）

| # | 类型/成员 | C++14 属性 | cxx14 现状 | 判级 | 证据 |
|---|---|---|---|---|---|
| 1 | `reference_wrapper` 拷贝构造/赋值 | `= default`（平凡拷贝） | 隐式特殊成员（1.1.3 修复）→ 平凡 | **P0 已修** | C++14 对拍 + C++98 trait |
| 2 | `reference_wrapper` 默认构造 | 无（不可默认构造） | 无 | — | `is_default_constructible=0` 两端 |
| 3 | `reference_wrapper(_Tp&&) = delete` | 右值构造被拒绝 | 模板 `_Up&` 演绎失败（无匹配） | B（错误形态 P2） | `T()`/const rvalue 构造两端均拒绝（探针 `rvref_matrix.py`，修正 vexing parse 后） |
| 4 | `ref(const _Tp&&) = delete` | `ref(rvalue)` 拒绝 | `ref(_Tp&)` 无匹配 → 拒绝 | B（错误形态 P2） | `ref(3)`/`ref(move)` 两端拒绝 |
| 5 | `cref(const _Tp&&) = delete` | `cref(rvalue)` **拒绝** | `cref(const T&)` **接受**右值 | **P1-B（不可表达）** | `cref(3)` std 拒绝 / cxx14 接受；C++98 无法区分 const 左值/右值 |
| 6 | `reference_wrapper` 析构 | 隐式平凡 | 隐式平凡 | — | `is_trivially_destructible=1` 两端 |
| 7 | `_Bind`/`_Bind_result` 数据成员访问 | 私有 | 1.1.3 起私有 | **P0 已修** | 上节 |
| 8 | `_Bind` 拷贝构造 | `= default`（可拷贝） | 隐式（可拷贝） | — | `is_copy_constructible=1` 两端 |
| 9 | `_Bind` 拷贝赋值 | 隐式删除 | private 未定义（拒绝） | **P0 已修** | 上节 |
| 10 | `_Bind` move 构造 | 用户声明（可用） | 无 move；tag 构造载体（`_Bind(const tag<__self_type>&)`） | P1-B | 契约 #36/#41 既有登记 |
| 11 | `_Bind` 默认构造 | 无 | 无 | — | `is_default_constructible=0` 两端 |
| 12 | `_Bind`/`_Bind_result` trivial 性 | 非平凡（tuple 存储） | 修复后 C++14 模式 `trivially_copyable=0` ≡ std（private 拷贝赋值所致；成员直接存储仍是表示差异） | P2-B | C++14 对拍 |
| 13 | `function` 默认/拷贝构造/赋值 | 齐备 | 齐备 | — | `function_*` 探针 + 单测 |
| 14 | `function` move 构造/赋值 | 可用（noexcept，源未指定） | 无 move；tag 载体（源变空） | P1-B | 契约 #36/#41 |
| 15 | `function(nullptr_t)` / `operator=(nullptr_t)` / allocator 构造 | C++14 存在 | 不提供（C++98 无 nullptr/allocator 接口） | C 类（1.1.0 既有） | 契约 #49 |
| 16 | `_Mem_fn` 拷贝构造/赋值 | 隐式 | 隐式 | — | `is_copy_constructible/assignable=1` |
| 17 | `_Mem_fn` 默认构造 | 由 pmf 构造（无默认） | 无默认 | — | `is_default_constructible=0` |
| 18 | `_Mem_fn`/`_Bind` 构造 explicit | GCC `_Mem_fn_base(_MemFnPtr)` / `_Bind(...)` 为 explicit | 非 explicit | **1.1.4 登记 P2** | 见 §4 |
| 19 | `bad_function_call` 默认/拷贝构造、虚析构、`what()` | 隐式可用；virtual | 同 | — | `special_members_test` |
| 20 | `_Function_base` 成员访问 | GCC 亦为 public 内部面（`function` 私有继承隔离） | 同（`function : private _Function_base`） | — | 源码对照 |
| 21 | 聚合性 | 各类型均非聚合（有用户构造/基类） | 同 | — | 对照声明 |
| 22 | `reference_wrapper` 内部 const 左值构造 + `friend variadic::construct` | C++14 无此入口 | private + friend（内部生路，删/私有近似） | P2-B | 源码 + 既有文档 |

## 3. P1 登记（B 类边界，本版不修）

1. **`cref(rvalue)` 被接受（C++14 `cref(const _Tp&&)=delete`）**：C++98 无右值引用，`const T&` 无法区分 const 左值与右值 → 无法拒绝 `cref(3)`（会创建指向临时量的 wrapper，C++14 明令禁止）。负向无法在 C++98 档复刻 → B，报告固化。
2. **`=delete` 的错误形态**：`reference_wrapper(_Tp&&)`/`ref(const _Tp&&)` 用“模板演绎失败/无匹配”近似，`_Bind` 拷贝赋值用 private 未定义近似 → 拒绝行为一致、诊断不同（deleted function vs no match / access error）→ P2。
3. **move 构造/赋值**：`function`、`_Bind`、`_Bind_result` 在 C++14 有 move 特殊成员；C++98 无移动语义，以 `tag<T>` 载体近似（源变空/被接管，契约 #36/#41 既有 B）→ 本版不重复修。
4. **`reference_wrapper` 的 `= delete` 载体语义**：`reference_wrapper<const T>` 从右值在 C++14 亦被 deleted 重载拒绝；本库由模板 `_Up&` 演绎失败拒绝（探针两端均拒绝）→ B。
5. **`_Bind`/`_Bind_result` trivial 性/表示**：C++14 用 `tuple` 存储绑定实参（非平凡拷贝），本库直接成员存储；修复后 `is_trivially_copyable` 对拍一致（均为假，因拷贝赋值不可用），但副本表示差异保留 B。

## 4. P2

1. **explicit 构造（留 1.1.4）**：GCC 6.4 `_Bind`/`_Bind_result` 构造为 `explicit`、`_Mem_fn_base` 构造为 `explicit`；本库对应构造均非 explicit（本库 `_Bind`/`_Mem_fn` 是公开可命名类型）。属 explicit 属性族，登记 1.1.4，不改。
2. **契约/文档建议（契约文件不在本轮写作用域）**：`docs/test-contract/functional.md` #35 等应补「`_Bind`/`_Bind_result` 成员私有、拷贝赋值不可用（C++14 隐式删除）」；#17 补「`reference_wrapper` 拷贝为显式 `= default` → 平凡拷贝」；#49 保持 C 类。
3. **测试/注释**：
   - 新增 `tests/unit/functional/special_members_test.cpp`（5 TEST：refwrap 平凡拷贝与引用语义、bind 特殊成员与拷贝独立性、mem_fn 特殊成员、function 特殊成员、bad_function_call）；functional 单元测试 **11 TU/92 TEST → 12 TU/97 TEST**；
   - `reference_wrapper.hpp`/`bind.hpp` 头注释补 1.1.3 说明；
   - 负向探针（桌面 tmp）：`neg_access.cpp`（成员访问必须失败）、`neg_assign.cpp`（bind 拷贝赋值必须失败）。

## 5. 文件与验证

| 文件 | 类型 | 说明 |
|---|---|---|
| `include/cxx14/functional/reference_wrapper.hpp` | 修改 | 删除手写拷贝构造/赋值（隐式 `= default` 语义，恢复平凡拷贝）；头注释 |
| `include/cxx14/functional/bind.hpp` | 修改 | 18 个偏特化成员私有化 + 拷贝赋值 private 未定义；头注释 |
| `tests/unit/functional/special_members_test.cpp` | 新增 | 特殊成员/trivial/访问控制回归（5 TEST） |
| `docs/验证/1.1.3/functional.md` | 新增 | 本报告 |

验证（Ubuntu26 / GCC 15.2，`-j3` 串行）：

```text
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug -DCXX14_BUILD_TESTS=ON
cmake --build build -j3
ctest --test-dir build -j3
python3 tools/check_contract_refs.py --repo . --module functional   # 5 项 PASS
python3 tools/test_purity.py --repo . --module functional --gate    # 8 项 PASS
```

### 验证记录（2026-12-18，本机实际输出）

```text
$ cmake --build build -j3
[100%] Built target cxx14_test_cxx14_type_traits_type_traits_cxx14_transform_other_test

$ ctest --test-dir build -j3
100% tests passed, 0 tests failed out of 288
（含新增 cxx14_test_unit_functional_special_members_test #129）

$ python3 tools/check_contract_refs.py --repo . --module functional
小结：5 项，FAIL 0 项（A 真实违规 0 项、C 客观未验证 0 项、B 已按 owner 规则收口 0 项）

$ python3 tools/test_purity.py --repo . --module functional --gate
小结：8 项，FAIL 0 项（A 真实违规 0 项、C 客观未验证 0 项、B 已按 owner 规则收口 0 项）

# C++14 模式 std 对拍（probe1.cpp）：修复前 → 修复后
bind._M_f.public:      1 → 0（≡ std 0）
bind._M_b0.public:     1 → 0（≡ std 0）
bind_result._M_f.public: 1 → 0（≡ std 0）
refwrap.trivially_copyable/copy_ctor/copy_assign: 0/0/0 → 1/1/1（≡ std 1/1/1）
bind.copy_assign:      1 → 0（≡ std 0）
bind_result.copy_assign: 1 → 0（≡ std 0）
bind.trivially_copyable: 1 → 0（≡ std 0）

# 负向探针（C++98）：均以 "is private" 拒绝
neg_access.cpp（b._M_f）: 编译失败（private within this context）
neg_assign.cpp（a = b） : 编译失败（private within this context）

# C++98 档 trait（trait_cxx98.cpp）
refwrap.triv_copyable=1 triv_copy_ctor=1 triv_copy_assign=1 copy_ctor=1 copy_assign=1
bind.copy_ctor=1 copy_assign=0 default_ctor=0
bind_result.copy_ctor=1 copy_assign=0
```

functional 单元测试面：**12 TU / 97 TEST 全 PASS**（基线 1.1.2 为 11 TU / 92 TEST + 新增 `special_members_test.cpp` 5 TEST）；全库 ctest 288/288 通过（其它模块无回归）。
