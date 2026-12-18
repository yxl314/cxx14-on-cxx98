# smart_ptr —— 1.1.1 第一轮属性验证（const / volatile / mutable）

| 项 | 内容 |
|---|---|
| 版本/轮次 | 1.1.1 / 第一轮（属性族：**const · volatile · mutable**） |
| 模块 | `smart_ptr`（`include/cxx14/smart_ptr/**`；`tests/unit/smart_ptr/**`） |
| 工作区 | worktree `/home/wpx/桌面/tmp/cxx14-111-worktrees/smart-move`，分支 `ver111/smart-move`，基线 `11c465f3`（1.1.0） |
| C++14 参考 | `third_party/gcc-6.4/include/c++/6/bits/{unique_ptr,shared_ptr,shared_ptr_base,shared_ptr_atomic}.h` + 本机 g++ 15.2 `-std=c++14` 标准库 |
| 被测侧 | g++ 15.2.0 `-std=c++98 -I include`（项目 C++98 单一口径） |
| 审计性质 | 声明级接口属性（修饰词/限定符/访问控制/特殊成员），不做行为/性能/ABI 审查 |
| 结论 | **P0 = 0**；const 对象 API、const/non-const 重载、mutable 与 C++14 一致；本轮**无库源码改动**；新增 12 条 const/volatile 回归 TEST |
| 证据 | 探针 `/home/wpx/桌面/tmp/cxx14-111-probes-smart/run_const_probes.py`（18 项 PASS 18）；新增测试 `tests/unit/smart_ptr/const_volatile_test.cpp`（12 TEST）；`ctest -R smart_ptr` 15/15；负向 24/24 |

---

## 1. 范围与方法

- 审计对象：`include/cxx14/smart_ptr/**` 的公开面（`unique_ptr`/`unique_ptr<T[]>`/`default_delete`/`make_unique`、`shared_ptr`/`weak_ptr`/`bad_weak_ptr`/`enable_shared_from_this`/`owner_less`/cast/`get_deleter`/`make_shared`/`allocate_shared`/原子自由函数），以及 `tests/unit/smart_ptr/**` 的 const 使用面。
- 三类证据：
  1. **声明级矩阵**：逐接口对照 C++14 声明（含 `const`/`noexcept`/`explicit`/访问控制/`mutable`）；
  2. **const 对象/const 引用编译矩阵**：所有 C++14 要求 const 可用的接口，用 `const T`/`const T&` 实编译（cxx14 侧与 std C++14 侧同源对拍）；
  3. **负向编译矩阵**：const 对象调用修改器、`enable_shared_from_this` 直接实例化、`const shared_ptr<const T>` 写穿等，cxx14 与 std 必须同样拒绝。
- 判级沿用《接口属性审查范围》（桌面 tmp 审计基线 `cxx14-on-cxx98/接口属性审查范围.md`）§5：P0 = C++14 要求 const 可用而 cxx14 不可用 / move-only 变可拷贝 / `=delete` 失效 / trait 与声明矛盾；P1 = 属性近似（noexcept/constexpr/ref 限定等）；P2 = 测试/文档/诊断缺口。**本轮只修 P0。**

复现命令：

```bash
# const/volatile/mutable 探针矩阵（cxx14 C++98 vs std C++14）
python3 /home/wpx/桌面/tmp/cxx14-111-probes-smart/run_const_probes.py
# 模块单测（含新增 const/volatile 测试）
cmake -S <worktree> -B /home/wpx/桌面/tmp/cxx14-111-build-smart -DBUILD_TESTING=ON
cmake --build /home/wpx/桌面/tmp/cxx14-111-build-smart -j4
ctest --test-dir /home/wpx/桌面/tmp/cxx14-111-build-smart -R smart_ptr -j4
# 负向用例
python3 tools/run_negative_tests.py --repo . --module smart_ptr --jobs 4
# 测试纯净性 / 契约对账
python3 tools/test_purity.py --repo . --module smart_ptr
python3 tools/check_contract_refs.py --repo . --module smart_ptr
```

---

## 2. const 对象 API —— 逐接口矩阵

`const` 列判定依据：C++14 该成员带 `const`（[unique.ptr.single.observers]/[util.smartptr.shared.obs]/[util.smartptr.weak.obs]）⇒ cxx14 必须同样带 `const`，且 const 对象实编译可用。**本矩阵行全部 P0=0**（无缺失）。

| # | 接口（cxx14 位置） | C++14 属性 | cxx14 现状 | 差异/映射 | 判级 | 证据 |
|---|---|---|---|---|---|---|
| 1 | `unique_ptr<T>::get()` `unique_ptr.hpp:600` | `const noexcept` | `const`，无 `throw()` | 属性近似：noexcept 缺（全模块统一策略，见 §5） | P1(noexcept) | `ConstVolatile.UniquePtrConstObjectObservers` |
| 2 | `unique_ptr<T>::operator*()` `unique_ptr.hpp:585` | `const`（返回 `T&`，浅 const） | 同（`add_lvalue_reference<element_type>::type`） | 一致；const 对象可写穿被指对象 | — | 同上（`*up = 8`） |
| 3 | `unique_ptr<T>::operator->()` `unique_ptr.hpp:593` | `const noexcept` | `const` | noexcept 缺 | P1(noexcept) | 同上 |
| 4 | `unique_ptr<T>::operator bool` 载体 `unique_ptr.hpp:617` | `explicit const noexcept` | 安全布尔 `operator _UnspecifiedBoolType() const`（成员函数指针，非 explicit） | safe-bool 是 C++98 近似：`bool b = u` 允许、`int i = u` 拒绝（B/P1，范围 §2.4 明确规定不得写 A） | P1(B) | 见 §6 说明与风险 |
| 5 | `unique_ptr<T>::get_deleter()` 非 const / const 对 `unique_ptr.hpp:605/610` | `D&` / `const D&` | `add_lvalue_reference<D>` / `_Const_deleter_ref<D>`（引用折叠等价）；引用删除器 `D&` 两侧均返回 `D&` | 一致 | — | `UniquePtrGetDeleterConstOverloadPair` |
| 6 | `unique_ptr<T[]>::get()` `unique_ptr.hpp:898`、`operator[]` `:890`、`operator bool` `:914`、`get_deleter()` const `:909` | 均 `const`（`operator[]` 返回元素 `T&`） | 同 | 一致 | — | `UniquePtrConstArrayObservers` |
| 7 | `shared_ptr<T>::get()` `shared_ptr_base.hpp:1451` | `const noexcept` | `const` | noexcept 缺 | P1(noexcept) | `SharedPtrConstObjectObservers` |
| 8 | `shared_ptr<T>::operator*()` `:1439`、`operator->()` `:1445` | `const`（`element_type&`/`element_type*`，浅 const） | 同 | 一致；`const shared_ptr<T>` 可写穿、`const shared_ptr<const T>` 返回 const 引用 | — | 同上（`*sp = 33`） |
| 9 | `shared_ptr<T>::operator bool` `:1454-1460` | `explicit const noexcept` | 安全布尔 `const`（成员函数指针） | 同 #4：B/P1 近似 | P1(B) | 同上 |
| 10 | `shared_ptr<T>::use_count()` `:1467` | `const noexcept` | `const`（`long`） | noexcept 缺 | P1(noexcept) | 同上 |
| 11 | `shared_ptr<T>::owner_before(shared/weak) const` `:1478-1486`、`shared_ptr.hpp:203/208` | `const noexcept` | `const`（转发基类） | noexcept 缺 | P1(noexcept) | 同上 |
| 12 | `shared_ptr<T>::swap(shared_ptr&)` `:1471` | 非 const（标准如此） | 非 const | 一致（const 对象不可 swap，负向锁定） | — | 探针 N-04 |
| 13 | `weak_ptr<T>::lock()` `shared_ptr.hpp:689`、`expired/use_count/owner_before` `shared_ptr_base.hpp:2006/2010/2014/2019/2024` | 均 `const`（`lock` 返回 `shared_ptr<T>`） | 同 | 一致 | — | `WeakPtrConstObjectObservers` |
| 14 | `enable_shared_from_this<T>::shared_from_this() const` `shared_ptr.hpp:739` | `const`（返回 `shared_ptr<const T>`） | 同 | 一致；非 const 重载返回 `shared_ptr<T>` | — | `EnableSharedFromThisConstOverloads` |
| 15 | `bad_weak_ptr::what()` `shared_ptr_base.hpp:306` | `const noexcept`（`override`） | `const throw()`（virtual） | 行为等价；C++98 无 `override` | P2(override) | `ConstDefaultDeleteAndBadWeakPtr` |
| 16 | `default_delete<T>::operator()` `detail/default_delete.hpp:74`、`<T[]>` `:114` | `const`（C++14 无 noexcept 规格） | `const` | 一致 | — | `ConstDefaultDeleteAndBadWeakPtr` |
| 17 | `hash<shared_ptr>::operator()` `shared_ptr.hpp:923`、`hash<__shared_ptr>` `shared_ptr_base.hpp:2253`、`less<_Sp>` `:1862`、`owner_less` `:2069/2073/2077` | `const`（hash 且 `noexcept`） | `const` | noexcept 缺 | P1(noexcept) | 同上 + 探针 P1 |
| 18 | 原子自由函数 `atomic_is_lock_free`/`atomic_load` 的 const 形参 `shared_ptr_atomic.hpp:172/184` | `const shared_ptr<T>*` | 同 | 一致；`store/exchange/cas` 的指针形参按标准非 const | — | `SharedPtrConstAtomicFreeFunctions` |
| 19 | 工厂 `make_shared`/`allocate_shared` `shared_ptr.hpp:780/852`、`make_unique` `unique_ptr.hpp:1122` | 实参 `const&`（C++98 无完美转发） | `const&`；`ref/cref` 解包 | 一致（完美转发为已登记 B 类边界） | — | `FactoriesAcceptConstArguments` |
| 20 | const/volatile **元素类型** `unique_ptr<const T>/<volatile T>/<const volatile T>`、`shared_ptr<const T>/<void>/<const void>` | 返回类型保持元素 cv | `add_lvalue_reference<element_type>`/`element_type*` 保 cv | 一致 | — | `UniquePtrConstVolatileElementTypes`、`SharedPtrConstElementTypes` |
| 21 | `shared_ptr::unique() const`（C++14 存在；C++17 废弃/C++20 移除） | `const noexcept` | **按项目 D 政策不提供**（`shared_ptr_base.hpp:1462` 注释；负向 `neg_smart_ptr_unique.cpp` 锁定） | 政策差异，非本族缺陷；严格 C++14 口径记为接口缺失 | P2(政策) | 负向套件 24/24 |
| 22 | ref-qualified 成员（`&`/`&&`） | C++14 smart_ptr 全部成员**无** ref 限定符 | — | 无此属性面（登记 N/A） | — | 对照 GCC 6.4 声明 |
| 23 | `constexpr` 构造（`shared_ptr()`、`shared_ptr(nullptr_t)`、`unique_ptr()`、`weak_ptr()` 等） | `constexpr` | 无（C++98 不可表达） | 已登记 B 类；非 P0 | P2(B) | 声明对照 |

**小结**：C++14 要求 `const` 可用的接口在 cxx14 全部存在且 const 对象实编译可用（矩阵 #1–#20），无 P0。非 P0 差异只有两类：`noexcept` 缺失（P1，属性近似）与 safe-bool/constexpr/override/政策删除（P1/P2，已登记项）。

---

## 3. const 对象 / const 引用编译矩阵（cxx14 vs std C++14 对拍）

探针 `p_const_api_cxx14.cpp`（`-std=c++98`，cxx14）与 `p_const_api_std.cpp`（`-std=c++14`，std）内容一一对应，共 2 个正向组；结果：**两侧均 PASS**。

| 组 | 覆盖内容 | cxx14(C++98) | std(C++14) |
|---|---|---|---|
| P1 | const `unique_ptr`（get/`*`/`->`/bool/比较/get_deleter）、const `unique_ptr<T[]>`（get/`[]`/bool/get_deleter）、const/volatile 元素类型返回 cv、const/非 const `get_deleter` 对、const `shared_ptr`（get/`*`/`->`/bool/use_count/owner_before/比较/拷贝/hash/less/owner_less/ostream/别名+cast/get_deleter/weak owner_before）、const `weak_ptr`（lock/expired/use_count/owner_before）、`enable_shared_from_this` 的 const 重载、const `default_delete` 调用、const `bad_weak_ptr::what()`、const `shared_ptr*` 原子自由函数 | PASS | PASS |

负向矩阵（本应编译失败，两侧必须同样拒绝；8 组 × 2 侧 = 16 项）：

| # | 用例 | 期望错误 | cxx14 | std |
|---|---|---|---|---|
| N-01 | `const unique_ptr::release()` | 拒绝（const 对象调非 const 成员） | REJECT | REJECT |
| N-02 | `const unique_ptr::reset()` | 拒绝 | REJECT | REJECT |
| N-03 | `const shared_ptr::reset()` | 拒绝 | REJECT | REJECT |
| N-04 | `const shared_ptr::swap(...)` | 拒绝 | REJECT | REJECT |
| N-05 | `const weak_ptr::reset()` | 拒绝 | REJECT | REJECT |
| N-06 | 直接实例化 `enable_shared_from_this<T>` | 拒绝（protected 构造） | REJECT | REJECT |
| N-07 | `const shared_ptr<const T>` 经 `operator*` 写入 | 拒绝（返回 const 引用） | REJECT | REJECT |
| N-08 | `unique_ptr` 拷贝赋值封印 | 拒绝（C++14 deleted / C++98 private 未定义） | REJECT | REJECT |

合计 **18 项 PASS 18 / FAIL 0**（日志：`/home/wpx/桌面/tmp/cxx14-111-probes-smart/const_probe_matrix.log`）。

---

## 4. mutable 专项

- 全模块仅 2 处 `mutable`，与 GCC 6.4 参考**逐字一致**（位置、类型、语义均相同）：
  - `enable_shared_from_this<T>::_M_weak_this`（`shared_ptr.hpp:754`，`mutable weak_ptr<_Tp>`）；
  - `__enable_shared_from_this<T,Lp>::_M_weak_this`（`shared_ptr_base.hpp:2127`，`mutable __weak_ptr<_Tp,_Lp>`）。
- 用途正确：`shared_from_this() const` 是 const 成员，需要经 `mutable` 弱引用回填/读取既有控制块；`_M_weak_assign(...) const` 同样是 const，`_M_weak_this._M_assign(...)` 依赖 mutable（`shared_ptr.hpp:743-746`、`shared_ptr_base.hpp:2121-2124`）。
- mutable 未越界：绑定入口 `__weak_ptr::_M_assign` 带「`use_count()==0` 才绑定」守卫（`shared_ptr_base.hpp:2041-2048`），重复 const `shared_from_this()` 返回同一控制块、不重绑、不泄漏。新增 `MutableWeakThisBindingIsStable` 固化（3 个 owner 后精确回到 1）。

---

## 5. volatile 专项

- C++14 `unique_ptr`/`shared_ptr`/`weak_ptr` 的**成员函数没有任何 `volatile` 限定**（C++14 不对 const/volatile 对象提供 volatile 成员 API）⇒ 本族无「volatile 成员函数」缺失项。
- **volatile 元素类型** `unique_ptr<volatile T>` / `shared_ptr<volatile T>` / `const volatile T`：`get()`/`operator*()`/`operator->()` 的返回类型保持 volatile 限定，const 对象与 const 元素同样可用（新增测试覆盖）。
- **volatile 原子重载**（`atomic_load(volatile shared_ptr<T>*)` 等）：C++14 标准的弃用面；**GCC 6.4 参考实现本身也不提供**（该参考头只有 `const shared_ptr<T>*` 形参），本库按 C/D 政策不提供并由负向用例 `tests/negative/smart_ptr/neg_smart_ptr_atomic_volatile.cpp` 锁定 ⇒ 与参考一致，非 P0；登记 P2/B。
- 结论：volatile 面 P0 = 0。

---

## 6. safe-bool 与 const 的边界（P1/B，登记不修）

`unique_ptr`/`shared_ptr` 的 `explicit operator bool() const` 在 C++98 用安全布尔（成员函数指针）近似：

- **const 对象可用**：`const T` 的 `if (p)`/`!p`/`&&`/`||`/`p == 0` 全部可用（#4/#9）；
- 近似边界（范围 §2.4 规定登记 B/P1，不写 A）：`bool b = p;` 在 cxx14 **可编译**、C++14 拒绝（explicit）；`int i = p;` 两侧都拒绝（用户定义转换后不允许两级标准转换）；
- 本轮不改变该设计（非 P0；且属 explicit 族，后续轮次处理）。

---

## 7. 其余属性（本轮不改，登记 P1/P2）

| 项 | C++14 属性 | cxx14 现状 | 判级 | 说明 |
|---|---|---|---|---|
| const 观察器异常规范 | `get`/`operator->`/`use_count`/`owner_before`/`hash`/`lock` 等 `noexcept` | 无 `noexcept`/`throw()`（仅 `bad_weak_ptr::what()/dtor` 用 `throw()`） | **P1** | C++98 可用 `throw()` 表达「不抛」，全模块统一未声明；行为不抛，属属性近似（B 类登记：契约 §0「无 noexcept，用文档化异常保证替代」） |
| `constexpr` 构造 | `shared_ptr()`/`shared_ptr(nullptr_t)`/`unique_ptr()`/`weak_ptr()` 等 `constexpr` | 无 | P2(B) | C++98 不可表达 |
| `override` | `bad_weak_ptr::what()` 为 `override` | `virtual`（C++98 无 override） | P2(B) | 行为等价，无多态缺陷 |
| `default_delete` 默认构造 trivial 性 | `constexpr default_delete() noexcept = default`（trivial） | 用户提供 `default_delete() { }`（`:54/:90`） | P2 | 特殊成员/triviality 族（非本轮 const 族）：`__has_trivial_constructor(default_delete<int>)` = 0 vs std `is_trivially_default_constructible` = 1（探针 `triv_probe.cpp`）；建议后续「特殊成员/triviality」轮次处理 |
| `shared_ptr::unique()` | C++14 `bool unique() const noexcept`（C++17 废弃/C++20 移除） | 按项目 D 政策不提供（负向锁定） | P2(政策) | 严格 C++14 口径为 const 成员缺失，但属登记在案的政策项；本轮不翻案（改回会破坏 D 分类与负向用例） |
| volatile 原子重载 | C++14 弃用面（GCC 6.4 参考无） | 不提供（负向锁定） | P2/B | 与参考实现一致，非缺陷 |

**P0/P1/P2 汇总：P0 = 0；P1 = 2 族（noexcept/throw() 缺失、safe-bool 非 explicit 近似）；P2 = 4 项（constexpr、override、default_delete triviality、`unique()`/volatile 政策面）。本轮按任务只修 P0 ⇒ 库实现 0 行改动。**

---

## 8. 测试补充（本轮的「补测试」交付）

新增 `tests/unit/smart_ptr/const_volatile_test.cpp`（纯 C++98，只 include 公开聚合头 + 既有测试支持头；无平台/标准分支），**12 个 TEST**：

| TEST | 覆盖 |
|---|---|
| `UniquePtrConstObjectObservers` | const unique_ptr 观察器全表面 + 浅 const 写穿 + 安全布尔/比较 + const get_deleter |
| `UniquePtrConstArrayObservers` | const `unique_ptr<T[]>` get/`[]`/bool/比较/get_deleter |
| `UniquePtrConstVolatileElementTypes` | const/volatile/const volatile 元素类型返回 cv；const/volatile 元素数组 `operator[]` |
| `UniquePtrGetDeleterConstOverloadPair` | const/non-const `get_deleter` 重载对；函数指针删除器 `const D&`；引用删除器 `D&`；const 删除器可调用 |
| `SharedPtrConstObjectObservers` | const shared_ptr 观察器全表面 + const 源拷贝/赋值 + hash/less/owner_less + cast/别名 + get_deleter + weak owner_before + `ostream<<` |
| `SharedPtrConstElementTypes` | `shared_ptr<const T>`/`<void>`/`<const void>` 返回 cv 与 const 对象 |
| `WeakPtrConstObjectObservers` | const weak_ptr lock/expired/use_count/owner_before + 从 const shared/weak 构造赋值 |
| `EnableSharedFromThisConstOverloads` | const 重载返回 `shared_ptr<const T>`、非 const 返回 `shared_ptr<T>`、raw/make_shared 两路径共享控制块 |
| `MutableWeakThisBindingIsStable` | mutable `_M_weak_this` 只绑定一次、重复 const 调用同控制块、计数精确回收 |
| `SharedPtrConstAtomicFreeFunctions` | `atomic_is_lock_free`/`atomic_load` 的 const 形参；store/exchange/CAS 值语义 |
| `ConstDefaultDeleteAndBadWeakPtr` | const `default_delete<T>/<T[]>` 调用；const `bad_weak_ptr::what()`/异常捕获 |
| `FactoriesAcceptConstArguments` | `make_shared<const T>`、const 分配器、`ctor(const T&)`、`cref` 解包、`make_unique<const T>` |

验证结果：

```text
ctest -R smart_ptr -j4          → 15/15 PASS（含新增 const_volatile_test 12 TEST）
run_negative_tests.py --module smart_ptr → 24/24 PASS
test_purity.py --module smart_ptr        → 8 项全 PASS（R1–R8 = 0 违规）
check_contract_refs.py --module smart_ptr → 5 项全 PASS（契约标记无幽灵）
```

---

## 9. 后续轮次线索（本轮范围外，未修）

以下为审计中顺带确认、但**不属于 const/volatile/mutable 族**的候选缺陷，留待对应属性族轮次（不在本轮改动范围）：

1. `unique_ptr<T[]>` 模板裸指针构造把**非零 `int`/`long`** 也当空指针接受（`shared_ptr` 侧无此问题）：`unique_ptr<int[]> p(5)` 在 cxx14 可编译并得到空指针，C++14 拒绝（`neg`/探针已确认）——属显式转换/隐式转换族；
2. `shared_ptr` 转换构造缺 C++14 的 SFINAE 约束（`is_constructible<shared_ptr<int>, shared_ptr<const char>>` cxx14=true / C++14=false；GCC 6.4 用 `_Convertible<_Tp1*>` 约束）——trait 与声明矛盾候选；
3. `unique_ptr<T>` 主模板缺 `unique_ptr(nullptr_t)` 构造（C 类，`unique_ptr<int> p = 0` 失败；已登记 C2）；
4. `default_delete` 默认构造非 trivial（§7）；
5. 全模块 `noexcept`/`throw()` 缺省（P1，§7）。

以上均**未在本轮改动**；本 commit 只含新增 const/volatile 回归测试与本报告。
