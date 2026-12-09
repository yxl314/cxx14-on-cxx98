# smart_ptr 模块测试契约（test-contract）

> 任务：task-58（Wave-1 测试重写，P0 模块）/ 分支 `feat/test-smart-ptr` / 基线 HEAD `1f937a2`
> 规格来源：C++14 标准 **[util.smartptr] / [unique.ptr]**（GCC 6.4 `bits/unique_ptr.h`、
> `bits/shared_ptr.h`、`bits/shared_ptr_base.h`、`bits/shared_ptr_atomic.h` 为对照实现），
> 期望值只从条款与公开行为导出，**不读实现写断言**；可观察语义以「计数/析构次数/
> use_count/返回指针/编译失败」为断言对象。
> 契约格式：`docs/test-contract/_TEMPLATE.md`；测试机制：`docs/test-spec.md`。

---

## §0 模块概述

公开头（`include/cxx14/smart_ptr/`）：

| 头文件 | 行数 | 内容 | 契约覆盖 |
|---|---|---|---|
| `smart_ptr.hpp` | 68 | 聚合头（include type_traits/move/variadic/atomic + 三个实体头） | 仅聚合转发（0 可执行行，见覆盖率说明） |
| `unique_ptr.hpp` | 1422 | `unique_ptr<T>` / `unique_ptr<T[]>` / `default_delete` / `make_unique` / 比较 | 本文 §1 U 组 |
| `shared_ptr_base.hpp` | 2248 | `bad_weak_ptr` / `__shared_ptr` / `__weak_ptr` / 控制块 / `__sp_array_delete` / `__make_shared` 族 | 本文 §1 S/B 组 |
| `shared_ptr.hpp` | 975 | `shared_ptr` / `weak_ptr` / `enable_shared_from_this` / `owner_less` / cast / make_shared / allocate_shared / hash / less | 本文 §1 S 组 |
| `shared_ptr_atomic.hpp` | 337 | shared_ptr 原子自由函数（load/store/exchange/compare_exchange_weak/strong + `_Sp_locker`） | 本文 §1 A 组 |

> 行数为本分支实测（`wc -l`）。`shared_ptr.hpp` 含 task-32 memory 修复
> `a98f746` 的工厂 1 元引用转发改动；T3 纯 C++98 改造后行数为本表实测值
> （unique_ptr 1422 / shared_ptr_base 2248 / shared_ptr 975 / atomic 337 / smart_ptr 68）。
>
> **纯 C++98 单一口径（T3，branch `pure98/t3-smart-ptr`）**：本模块头文件不再有
> 标准版本宏分档分支；`nullptr_t` 统一为
> `_Sp_nullptr_t*` 专用标记类型，GCC 原文的 `nullptr` token 改写为空指针常量 0 /
> `cxx14::null_ptr` 替身对象，`_Nullptr_obj` 仅保留 C++98 定义（删除
> `operator decltype(nullptr)`）；ext_shim 的 `binary_function` 改为无条件本地定义
> （不依赖宿主 `std::binary_function` 的弃用差异）。C++14 编译器可编译本库（语义仍
> C++98），且单头 `-std=c++14 -Wall -Wextra -pedantic -Werror` 零告警、无
> `nullptr`/`final` 宏泄漏（ext_shim 窗口配对 push/pop 恢复）。

A/B/C/D 分类（与 `docs/cxx14差分-03-智能指针.md` 一致）：

- **A（语义等价）**：`allocator_traits` / `pointer_traits` / `uses_allocator` / `allocator_arg` /
  `static|dynamic|const_pointer_cast` / `get_deleter` / `uninitialized_copy_n` / `owner_less` /
  `hash`/`less` 特化 / `swap`。
- **B（有界近似）**：`unique_ptr` / `shared_ptr` / `weak_ptr` / `bad_weak_ptr` /
  `enable_shared_from_this` 为 C++98 自实现；C++14 右值移动改用 `cxx14::tag<T>` 载体
  （`p = cxx14::move(q)`）；`make_shared`/`allocate_shared`/`make_unique` 变参展开为
  0~8 元固定重载（9 元起为负向用例）；无 `noexcept`（用文档化异常保证替代）。
- **C（本库不提供，负向固化）**：`memory_order` 形式原子函数（`atomic_load_explicit` 等）、
  `memory_order` 形参、volatile 重载；C++17 `weak_from_this`。
- **D（已删除/不提供，负向固化）**：`auto_ptr`、`get_temporary_buffer`/`return_temporary_buffer`、
  `raw_storage_iterator`、`shared_ptr::unique()`。

已知环境边界（**只登记不修**，见 `test-rewrite-smart_ptr.md`（git 历史归档）§未解决项）：

- `shared_ptr<void>` 的 `-m32` / GCC 5.4 行为差异（R4 已登记）；
- fancy pointer（自定义 `pointer` 类型）支持有界：仅 `pointer_traits` 不支持的形态；
- `weak_ptr` + `enable_shared_from_this` 的构造顺序边（未绑定 owner 时 `shared_from_this`
  抛 `bad_weak_ptr`，属标准行为而非缺陷）。

---

## §1 接口契约表

列说明：`#` 编号；`签名` 精简签名；`类` A/B/C/D；`条款` C++14 标准段；
`语义` 期望可观察行为；`边界/差异` 已知差异；`测试` 用例（`TEST(TU名, 用例名)` 简写）。
全部行为均已由黑盒 gtest TU 覆盖（23 个 TU / 118 条 TEST；`ctest -L cxx14_module_smart_ptr` 23 项，`ctest -R smart_ptr` 25 项含 selfsuff 与 phase2 集成）。

### U 组：`unique_ptr` / `default_delete` / `make_unique`（[unique.ptr]）

| # | 签名 | 类 | 条款 | 语义 | 边界/差异 | 测试 |
|---|---|---|---|---|---|---|
| U1 | `unique_ptr<T>::unique_ptr()` | B | [unique.ptr.single.ctor]/1 | 空指针；`get()==nullptr`；解引用/-> 前置条件非空 | `default_delete` 必须可默认构造 | `UniquePtr.default_construct`、`SmartPtrCoverageInstantiations.UniquePtrBoolAndDeref` |
| U2 | `unique_ptr<T>::unique_ptr(pointer)` | B | /2 | 接管指针；`*p` 为所接管值；`operator bool` 真 | 不放宽到 `T*`→`unique_ptr` 隐式转换（负向 NEG-03） | `UniquePtr.pointer_construct_and_observers` |
| U3 | `unique_ptr(pointer, D)` | B | /3 | 接管 + 删除器；析构调用删除器恰好 1 次 | 删除器拷贝不得抛（异常安全例外） | `SmartPtrCoverageInstantiations.UniquePtrBoolAndDeref`（StateDel 计数）、`UniquePtrBugExceptionSafety` |
| U4 | `unique_ptr(tag<unique_ptr>&&)` | B | /4 | 移动后源为空、目标保留指针/删除器 | C++98 载体 `cxx14::move`；删除器拷贝抛时源不被改动 | `UniquePtr.move_construct_and_assign`、`UniquePtrBugExceptionSafety.move_ctor_deleter_throws` |
| U5 | `unique_ptr(tag<unique_ptr<Up,Ep>>&&)` | B | /5 | 派生→基转换移动（删器可转换）；源空 | 数组→单对象转换必须被拒绝（负向） | `UniquePtr.converting_move`、`SmartPtrCoverageInstantiations.UniquePtrConversions` |
| U6 | `~unique_ptr()` | B | /6 | 非空则删除器调用；不泄漏 | 删除器不得抛 | 全部 TU（计数断言） |
| U7 | `operator=(tag<unique_ptr>)` / 转换赋值 | B | [unique.ptr.single.asgn] | 先删除旧值再接管；源空；转换赋值支持派生→基 | 同 U5 边界 | `UniquePtr.move_construct_and_assign`、`UniquePtr.converting_move` |
| U8 | `reset(pointer)` / `reset(nullptr_t)` | B | [unique.ptr.single.modifiers]/1-2 | 释放旧值、接管新值；`reset()` 置空 | 删除器抛异常时对象已释放、异常传播 | `UniquePtr.release_reset_swap`、`SmartPtrExceptionPaths.UniquePtrThrowingDeleterPropagates` |
| U9 | `release()` | B | /3 | 返回裸指针并置空，不删除 | — | `UniquePtr.release_reset_swap` |
| U10 | `get()` / `get_deleter()` | B | /4-5 | 返回存储指针/删除器引用 | 删除器类型匹配 | `UniquePtr.get_deleter`、`UniquePtrBugFancyPointer` |
| U11 | `operator*` / `operator->` / `operator bool` | B | [unique.ptr.single.observers] | 解引用；安全布尔（if/!/&& 上下文） | 空解引用为 UB（断言失败臂登记为防御性不可达） | `UniquePtr.pointer_construct_and_observers`、`SmartPtrCoverageInstantiations.UniquePtrBoolAndDeref` |
| U12 | `swap(unique_ptr&)` | B | [unique.ptr.single.modifiers]/4 | 交换指针+删除器 | — | `UniquePtr.release_reset_swap`、`SmartPtrCoverageInstantiations.UniquePtrBoolAndDeref` |
| U13 | 6 种比较（含 nullptr 两侧） | B | [unique.ptr.single.asgn]/1-13 | 与 `get()` 的内建指针比较一致；空=空 | C++98 侧用统一指针比较实现 | `UniquePtr.comparisons`、`UniquePtrBugGccAdapted.dr1401_*`、`SmartPtrCoverageInstantiations.UniquePtrBoolAndDeref` |
| U14 | `unique_ptr<T[]>` 全部成员 | B | [unique.ptr.runtime] | 数组元素析构 `delete[]`；`operator[]`；`operator bool`；转换移动 | `unique_ptr<T[N]>`（已知边界）不提供（负向 NEG-11） | `UniquePtr.array`、`UniquePtrLayoutBoundary.array_conversion_and_delete_count`、`SmartPtrCoverageInstantiations.UniquePtrBoolAndDeref` |
| U15 | `default_delete<T>` / `default_delete<T[]>` | B | [unique.ptr.dltr] | 单对象 `delete`；数组 `delete[]`；可转换构造 | 函数指针删除器静态断言（负向） | `UniquePtr.default_delete_conversion` |
| U16 | `make_unique<T>(args...)` 0~8 元 | B | [unique.ptr.create] | 构造 `unique_ptr<T>`；0 元值初始化；抛出时 new 表达式回滚；**v8.1：`cxx14::ref(x)`/`cref(x)` 实参解包**（支持 `ctor(T&)`），0~8 元均生效 | 9 元起不提供（负向 NEG-10）；非 wrapper 实参仍按 `const&` 转发；tag<T> 载体原样透传 | `UniquePtr.make_unique`、`SmartPtrExceptionPaths.MakeUniqueArrayCtorThrow`、`SmartPtrExceptionPaths.MakeUniqueArrayAllocFailure`、`FactoryRefUnwrap.MakeUniqueUnpacksRefToMutableLvalue` |
| U17 | `make_unique<T[]>(n)` | B | /2 | `new T[n]()` 值初始化数组 | 已知边界数组 `T[N]` 禁用（负向） | `SmartPtrCoverageInstantiations.MakeUniqueArities` |
| U18 | 成员 `unique_ptr<T,D>::get_deleter()`（成员函数，非自由函数） | B | [unique.ptr.single.observers]/5 | 删除器类型匹配时返回成员删除器地址（`D` 为引用/函数指针删除器见 §1 边界）；C++14 `std::get_deleter` 亦只对 `shared_ptr` 提供自由函数，`std::unique_ptr` 无同名自由函数 | — | `UniquePtr.get_deleter` |

### S 组：`shared_ptr` / `weak_ptr` / `enable_shared_from_this` / 创建（[util.smartptr]）

| # | 签名 | 类 | 条款 | 语义 | 边界/差异 | 测试 |
|---|---|---|---|---|---|---|
| S1 | `shared_ptr()` | B | [util.smartptr.shared.const]/1 | 空、`use_count()==0`、`!p` | — | `SharedPtr.basic`、`SharedPtrBugNullptrDeleter.empty_shared_ptr_use_count` |
| S2 | `shared_ptr(Y*)` / `shared_ptr(nullptr_t)` | B | /2, /8 | 新建控制块、`use_count==1`；`T` 可为 `void`；`T[]` 走 `delete[]` | `T[]` 由 `__sp_array_delete`（BUG-SMARTPTR-001 回归） | `SharedPtr.basic`、`SharedPtrBugArrayDelete.*`、`SharedPtrBugVoidRaw.*` |
| S3 | `shared_ptr(Y*, D)` / `(Y*, D, A)` / `(nullptr_t, D)` / `(nullptr_t, D, A)` | B | /3-4, /9-10 | 接管指针+删除器（+分配器）；删器调用 1 次；**空指针常量亦可**（BUG-SMARTPTR-003 回归） | 分配器须满足 allocator_traits | `SharedPtrBugNullptrDeleter.*`、`SharedPtrBugRefDeleter.*`、`SharedPtrAllocatorHooks.*` |
| S4 | 复制/移动/tag 移动/转换构造 | B | /5, /13-20 | 共享计数 +1；移动后源空；`shared_ptr<Base>(shared_ptr<Derived>)` 地址调整 | C++98 用 `tag<shared_ptr>` | `SharedPtr.basic`、`SmartPtrCoverageInstantiations.SharedAndWeakAssignmentPaths` |
| S5 | `shared_ptr(const weak_ptr<Y>&)` | B | /14 | 过期 weak 抛 `bad_weak_ptr`；存活则 +1 | 异常安全：不泄漏控制块 | `SmartPtrCoverageInstantiations.WeakPtrBadWeakAndLockNothrow`、`SmartPtrExceptionPaths.ExpiredWeakThrowsBadWeakPtr` |
| S6 | `shared_ptr(unique_ptr&&)` | B | /24-25 | 接管 unique_ptr（含数组形态、引用删除器）；`use_count==1` | 左值 unique_ptr 必须拒绝（负向 NEG-08） | `SharedPtr.unique_interop`、`SharedPtrBugRefDeleter.*` |
| S7 | 别名构造 `shared_ptr(const shared_ptr<Y>&, T*)` | B | /17 | `get()==r.get()` 或别名指针；共享计数 | 空别名（`get()==nullptr`）合法 | `SharedPtr.basic`、`SharedPtrBugMiCompare.*`、`SmartPtrCoverageInstantiations.CastsAndGetDeleter` |
| S8 | `~shared_ptr()` / `reset()` / `reset(Y*)` 系列 | B | /26-29 | 计数递减；0 时删除；`reset` 换新控制块 | — | `SharedPtr.basic`、`SharedPtrBugNullptrDeleter.reset_with_null_pointer_and_deleter` |
| S9 | `get()` / `operator bool` / `operator*` / `operator->` / `use_count()` | B | /30-34 | 观察器；`use_count` 为当前共享数（`long`） | `shared_ptr::unique()` 不提供（D，负向 NEG-12） | `SharedPtr.basic`、`SharedPtrBugVoidRaw.empty_void_ops` |
| S10 | `swap` / `owner_before` / `owner_less` | B | [util.smartptr.shared.cmp], [util.smartptr.ownerless] | 同一控制块 owner_before 双向 false；严格弱序 | — | `SharedPtr.owner`、`SharedPtrBugMiCompare.alias_subobjects_strict_weak_order`、`SmartPtrCoverageInstantiations.SharedAndWeakAssignmentPaths` |
| S11 | 6 种比较（同型/异型/nullptr 两侧） | B | [util.smartptr.shared.cmp]/1-13 | 按存储指针比较；异型比较用 `common_type<_Tp1*,_Tp2*>::type`（**BUG-SMARTPTR-002 回归**） | MI 下同一对象必须 `==` 且不可 `<` | `SharedPtrBugMiCompare.*`、`SmartPtrCoverageInstantiations.ComparisonsAllForms` |
| S12 | `static\|dynamic\|const_pointer_cast` | A | [util.smartptr.shared.cast] | 共享计数、指针转换；`dynamic_pointer_cast` 失败返回空 | — | `SharedPtr.casts_and_deleters`、`SmartPtrCoverageInstantiations.CastsAndGetDeleter` |
| S13 | `get_deleter<T>(const shared_ptr<Y>&)` | A | [util.smartptr.shared.obs]/6 | 删除器类型匹配返回地址；不匹配/空返回 0 | — | `SharedPtr.casts_and_deleters`、`SmartPtrCoverageInstantiations.CastsAndGetDeleter` |
| S14 | `make_shared<T>(args...)` 0~8 元 | B | [util.smartptr.shared.create] | 单次分配（inplace 控制块）；`use_count==1`；元素构造抛异常时分配回滚；**v8.1：`cxx14::ref(x)`/`cref(x)` 实参解包**——`ref` 解包为 `T&`（可绑定 `ctor(T&)`），`cref` 解包为 `const T&`，0~8 元均生效 | 9 元起不提供（负向）；1 元裸非 const 左值经 `_Ref_arg` 解包转发（HUNT-MEMORY-REF-001，支持 `ctor(T&)`，与 C++14 完美转发等价）；2~8 元非 wrapper 实参仍按 `const&` 转发（C++98 无转发引用，B 类边界）；tag<T> 载体原样透传 | `SharedPtr.make_shared`、`SmartPtrExceptionPaths.MakeSharedCtorThrowRollsBack`、`SmartPtrExceptionPaths.MakeSharedAllAritiesCtorThrow`、`FactoryRefUnwrap.MakeSharedUnpacksRefToMutableLvalue`、`FactoryRefUnwrap.CrefUnpacksToConstLvalue`、`FactoryRefUnwrap.EightAritiesCoverMacroGeneratedRange` |
| S15 | `allocate_shared<T>(A, args...)` 0~8 元 | B | [util.smartptr.shared.create] | **必须调用用户分配器**（allocate/deallocate 各 1 次；construct/destroy 钩子）；v8.1：`ref/cref` 实参解包同 S14 | 分配器 rebind 到控制块类型；1 元裸非 const 左值经 `_Ref_arg` 解包转发（HUNT-MEMORY-REF-001）；2~8 元非 wrapper 实参 `const&` 转发（B 类边界） | `SharedPtrAllocatorHooks.*`（tracker HookAlloc）、`SmartPtrCoverageInstantiations.AllocateSharedAllArities`、`FactoryRefUnwrap.AllocateSharedUnpacksRefToMutableLvalue` |
| S16 | `weak_ptr()` / 从 shared/weak 构造 / tag 移动 / operator= / reset / swap | B | [util.smartptr.weak.const], [util.smartptr.weak.assign] | 不增 shared 计数；weak 计数管理控制块生命周期 | 初始化顺序边：未绑定 owner 的 `shared_from_this` 抛 `bad_weak_ptr` | `SharedPtr.weak`、`SmartPtrCoverageInstantiations.WeakPtrAllMembers` |
| S17 | `weak_ptr::lock()` | B | [util.smartptr.weak.obs]/4 | 过期返回空 `shared_ptr`（不抛）；存活 +1 | — | `SharedPtr.weak`、`SmartPtrCoverageInstantiations.WeakPtrBadWeakAndLockNothrow` |
| S18 | `weak_ptr::expired()` / `use_count()` / `owner_before()` | B | /1-3 | 过期判定/计数/owner 序 | — | `SharedPtr.weak`、`SharedPtr.owner` |
| S19 | `enable_shared_from_this<T>` | B | [util.smartptr.enab] | `shared_from_this()`（含 const）返回既有 owner 的 `shared_ptr`；raw `new` 与 `make_shared` 两条路径 | 非 owner 调用为 UB（不测试） | `SharedPtr.cycle_and_esft`、`SmartPtrCoverageInstantiations.EnableSharedFromThisPaths` |
| S20 | `bad_weak_ptr` | B | [util.smartptr.weak.bad] | 继承 `std::exception`；`what()` 非空；catch 可捕 | 文案不绑定 | `SmartPtrCoverageInstantiations.WeakPtrBadWeakAndLockNothrow` |
| S21 | `hash<shared_ptr>` / `less<shared_ptr>` | A | [util.smartptr.hash], [util.smartptr.less] | `hash` 按 `get()`；`less` 严格弱序 | 特化存在性与一致性 | `SharedPtr.owner`、`SharedPtrBugMiCompare.std_less_shared_ptr_uses_address` |

### A 组：`shared_ptr` 原子自由函数（[util.smartptr.shared.atomic]）

| # | 签名 | 类 | 条款 | 语义 | 边界/差异 | 测试 |
|---|---|---|---|---|---|---|
| A1 | `atomic_is_lock_free(const shared_ptr<T>*)` | A | /1 | 本实现（自旋锁池）恒 false；`__shared_ptr` 形态同理 | 与 GCC 语义一致（非 lock-free） | `SharedPtr.atomic`、`SmartPtrCoverageInstantiations.AtomicFreeFunctionsBothForms` |
| A2 | `atomic_load(const shared_ptr<T>*)` | A | /3 | 原子读回拷贝、计数 +1 | 无 `_explicit`/`memory_order` 形态（C，负向 NEG-04/06） | 同上 |
| A3 | `atomic_store(shared_ptr<T>*, shared_ptr<T>)` | A | /4 | 原子写；旧值释放 | 同上 | 同上 |
| A4 | `atomic_exchange(shared_ptr<T>*, shared_ptr<T>)` | A | /5 | 返回旧值 | 同上 | 同上 |
| A5 | `atomic_compare_exchange_weak/strong(shared_ptr<T>*, shared_ptr<T>*, shared_ptr<T>)` | A | /6-7 | 相等（owner 相同）则替换返回 true，否则把当前值写入 expected 返回 false；`_Sp_locker` 双键按地址定序避免死锁 | 同上 | `SharedPtr.atomic`、`SmartPtrCoverageInstantiations.AtomicFreeFunctionsBothForms` |

### B 组：`bad_weak_ptr` / 控制块辅助 / 库内公开入口

| # | 签名 | 类 | 条款 | 语义 | 边界/差异 | 测试 |
|---|---|---|---|---|---|---|
| B1 | `__shared_ptr<T,Lp>` / `__weak_ptr<T,Lp>` | B | 实现细节（公开头内） | 三档锁策略 `_S_single/_S_mutex/_S_atomic` 的控制块构造/拷贝/weak 计数/销毁 | 非标准接口，供平台抽象测试 | `SharedPtrPlatformAbstraction.*`、`SmartPtrCoverageInstantiations.ControlBlockLockPolicies` |
| B2 | `__make_shared<T,Lp>` / `__allocate_shared<T,Lp>` | B | 实现细节 | `__shared_ptr` 形态的 make/allocate（0~8 元） | 非标准接口 | `SmartPtrCoverageInstantiations.InternalSharedPtrHelpers`、`SharedPtrPlatformAbstraction.make_shared_all_lock_policies` |
| B3 | `__sp_array_delete` | B | 实现细节 | `shared_ptr<T[]>` 裸指针路径的 `delete[]` 删除器 | BUG-SMARTPTR-001 修复载体 | `SharedPtrBugArrayDelete.*` |

---

## §2 双标准 oracle 差分（[test-spec §3]）

同一份用例表由 **cxx14 侧（C++98 编译）** 与 **std:: 参考侧（C++14 独立编译，静态库）**
各自求值，运行期逐项比对；参考侧不 include 任何 cxx14 头（purity 规则）。

| # | 差分组 | 测试 TU | 参考侧（C++14） | 用例数 | 覆盖条款 |
|---|---|---|---|---|---|
| O1 | unique_ptr | `unique_ptr_oracle_test.cpp` | `oracle/unique_ptr_oracle_stdref.cpp` + `oracle/unique_ptr_oracle_cases.hpp` | 16 | [unique.ptr] 构造/移动/释放/重置/交换/比较/转换/数组/删除器/make_unique |
| O2 | shared_ptr | `shared_ptr_oracle_test.cpp` | `oracle/shared_ptr_oracle_stdref.cpp` + `oracle/shared_ptr_oracle_cases.hpp` | 17 | [util.smartptr.shared] 构造/计数/重置/创建/数组/转换/比较/get_deleter/别名/unique 互操作/esft/owner_less |
| O3 | weak_ptr + owner + atomic | `weak_ptr_oracle_test.cpp` | `oracle/weak_ptr_oracle_stdref.cpp` + `oracle/weak_ptr_oracle_cases.hpp` | 10 | [util.smartptr.weak]/[ownerless]/[enab]/[shared.atomic] |

不进差分的已知差异（契约边界，不做"等价"断言）：

1. C++98 侧移动用 `cxx14::move`（`tag<T>` 载体），std 侧 `std::move`；两侧表达同语义但类型不同。
2. 异常文本/异常类型（`bad_alloc` 文案）不比对；只比对"是否抛出 + 可观察状态"。
3. 指针绝对值不比对（只比对相对关系/相等性/计数）。
4. `-m32` / GCC 5.4 的 `shared_ptr<void>` 差异（R4）不进差分（本机 64-bit 口径）。
5. fancy pointer 自定义 `pointer` 形态不进差分（有界支持，见 §1 U 边界）。

---

## §3 负向测试清单（`tests/negative/smart_ptr/`，20 例）

| # | 用例 | 拒绝的语义 | NEG-EXPECT（措辞无关） |
|---|---|---|---|
| NEG-01 | `neg_unique_ptr_copy_ctor.cpp` | unique_ptr 拷贝构造 | `private\|deleted` |
| NEG-02 | `neg_unique_ptr_copy_assign.cpp` | unique_ptr 拷贝赋值 | `private\|deleted` |
| NEG-03 | `neg_unique_ptr_implicit_from_raw.cpp` | `unique_ptr<T> = T*` 隐式转换 | `no viable conversion\|conversion from` |
| NEG-04 | `neg_unique_ptr_copy_init_from_make_unique.cpp` | 拷贝初始化接收 make_unique（要求可访问拷贝构造） | `private\|deleted\|no viable conversion` |
| NEG-05 | `neg_unique_ptr_array_copyinit_from_raw.cpp` | `unique_ptr<T[]> = T*` | `no viable conversion` |
| NEG-06 | `neg_unique_ptr_incompatible_pointer.cpp` | 不兼容指针转换 | `no matching function\|invalid conversion` |
| NEG-07 | `neg_unique_ptr_known_bound_array.cpp` | `make_unique<T[N]>`（已知边界数组） | `static_assertion<false>\|incomplete type` |
| NEG-08 | `neg_shared_ptr_from_unique_ptr_lvalue.cpp` | 从 unique_ptr 左值构造 shared_ptr | `no matching function` |
| NEG-09 | `neg_shared_ptr_implicit_from_raw.cpp` | `shared_ptr<T> = T*` 隐式转换 | `no viable conversion` |
| NEG-10 | `neg_shared_ptr_copyinit_from_weak.cpp` | 拷贝初始化自 weak_ptr（要求显式构造） | `conversion from .*weak_ptr` |
| NEG-11 | `neg_shared_ptr_incompatible_pointer.cpp` | 不兼容指针构造 | `no matching function\|conversion` |
| NEG-12 | `neg_shared_ptr_compare_wrong_raw.cpp` | `shared_ptr<T> == T*`（无此比较） | `no match for 'operator=='` |
| NEG-13 | `neg_shared_ptr_void_arrow.cpp` | `shared_ptr<void>::operator->` | `not a pointer-to-object\|member reference base` |
| NEG-14 | `neg_shared_ptr_void_deref.cpp` | `*shared_ptr<void>` | `void value not ignored` |
| NEG-15 | `neg_shared_ptr_void_from_raw.cpp` | `shared_ptr<void> = T*` 隐式转换 | `no viable conversion` |
| NEG-16 | `neg_weak_ptr_from_raw.cpp` | `weak_ptr<T> = T*` | `no viable conversion` |
| NEG-17 | `neg_smart_ptr_unique.cpp` | `shared_ptr::unique()`（D 类不提供） | `is not a member\|no member named` |
| NEG-18 | `neg_smart_ptr_atomic_explicit.cpp` | `atomic_load_explicit`（C 类不提供） | `is not a member\|no matching function` |
| NEG-19 | `neg_smart_ptr_atomic_volatile.cpp` | volatile 重载（C 类不提供） | `no matching function` |
| NEG-20 | `neg_smart_ptr_memory_order_arg.cpp` | `memory_order` 形参（C 类不提供） | `no member named\|has no member` |

运行证据：`run_negative_tests.py --module smart_ptr --jobs 4` → **PASS 20/20**。

---

## §4 覆盖率记录（[test-spec §5]）

命令：

```bash
cmake -S . -B build-cov -DCXX14_ENABLE_COVERAGE=ON -DCMAKE_BUILD_TYPE=Debug
cmake --build build-cov -j2
ctest --test-dir build-cov -L cxx14_module_smart_ptr
python3 tools/coverage_report.py --repo . --build-dir build-cov --module smart_ptr --gate
```

| 口径 | line | branch | 备注 |
|---|---|---|---|
| 剔除前（原始 gcov union，`--exceptions /dev/null`） | 1013/1029 = **98.4%** | 509/644 = **79.0%** | 含模板实例化并集 |
| 例外登记后（gate 口径） | **100.0%（942/942）** | **100.0%（356/356）** | PASS |
| 例外条数 | 87 行 | — | 分布见下 |

例外登记（`docs/test-contract/smart_ptr.coverage-exceptions`）分布：

| 类别 | 条数 | 依据 |
|---|---|---|
| gcov cleanup landing-pad（返回非平凡对象的清理落地垫） | 42 | [test-spec §5.1] 第 2 类 |
| 控制块/EH 清理边（`::new`/`new[]`/`_M_init_*`/宏生成档） | 22 | [test-spec §5.1] 异常清理边（throw:true 之外残余） |
| delete 表达式语义的防御清理边 | 4 | 标准要求删除器不抛，防御性 |
| gcov 多 TU 位置索引合并残臂 | 11 | [test-spec §5.3] 臂并集口径；单 TU 原始 gcov 显示该行实例化分支均被执行（工具 gcov 后端按出现位置编号导致跨 TU 臂号错位） |
| `_M_bool_dummy` 安全布尔成员（只取地址、函数体永不执行） | 3 | 防御性不可达 |
| 基类虚函数 `_Sp_counted_base::_M_destroy`（全部派生类重写） | 2 | 防御性不可达 |
| `assert` 失败臂（前置条件违反 = UB） | 2 | 防御性不可达 |
| `__throw_bad_weak_ptr` noreturn 调用的 EH 边 | 2 | 防御性收尾 |
| **合计** | **87** | 每条均带原因（见例外文件） |

聚合头 `smart_ptr.hpp`：仅 include 转发、0 可执行行 → 报告显示"无覆盖率数据"；
模块整体分母非 0（4 个实体头有数据），按 §5 口径不计入分母，无需
`module-zero-executable-lines` 登记（该指令只用于"模块全部公开头均为聚合头"的情形）。

---

### §4.1 task-67 签名探针增量复核（2026-12-08，分支 `probe/rev-build`）

命令（worktree `_wt/rev-build-probe`）：同 §4 命令，`cmake -B _cov -DCXX14_ENABLE_COVERAGE=ON
-DCMAKE_BUILD_TYPE=Debug -DCXX14_ENABLE_INFRA_TESTS=OFF`，构建 49 个模块目标（-j4）后
`ctest --test-dir _cov -L cxx14_module_smart_ptr` = **24/24 PASS**（含新增探针 TU
`tests/unit/smart_ptr/api_conformance_test.cpp`，47 个 A/B 行 / 47 个 TEST）。

实测覆盖率（-O0 + --coverage，gcov union）：

| 口径 | line | branch | 说明 |
|---|---|---|---|
| 原始 union（无例外） | 1033/1051 = **98.3%** | 517/654 = **79.1%** | 探针 TU 新增实例化，分母较 task-139 基线 +62 行 / +171 分支 |
| 现有 86 条例外剔除后 | 999/1004 = **99.5%** | 451/527 = **85.6%** | 未达 100%（`--gate` FAIL） |
| task-139 基线（探针前） | 942/942 = 100% | 356/356 = 100% | 见上表 |

分母上升原因：签名探针按契约实例化了此前未实例化的路径（`make_unique`/`make_shared`/
`allocate_shared` 5~8 元、`unique_ptr` 数组 5~8 档、atomic 全族、cast 组合、
`owner_less`/`hash`/`less` 等）。

残差（`--gate --max-items` 全量输出）：**5 行**（`shared_ptr.hpp:619/815/890` 为
gcov cleanup landing-pad；`unique_ptr.hpp:742/1063` 为 `_M_bool_dummy` 防御性不可达）
+ 49 行分支残臂（EH/跨实例化臂并集）。已按 lead 要求的机器可解析格式登记到
`（已归档）`（54 行：`[EH]` 52 条 + `[C]` 2 条），
**未修改 `.coverage-exceptions`**，待 lead 统一迁移锚点例外文件后 `--gate` 恢复 100%。

聚合头 `smart_ptr.hpp` 仍 0 可执行行（4/5 头有数据）。4 个实体头原始 line 覆盖：
`shared_ptr_base.hpp` 522/535（例外文件已登记其 13 行 → 100%）、
`shared_ptr.hpp` 188/191（3 行 EH cleanup brace 未登记）、
`unique_ptr.hpp` 241/243（2 行 `_M_bool_dummy` 未登记）、
`shared_ptr_atomic.hpp` 82/82 = 100%。

### §4.2 task-72 决策点/收尾行覆盖率收口（2026-12-08）

输入：`（已归档）`（13 行 line 残差 + 聚合头无数据）。命令
（本机主仓，仅构建模块目标；`smart_ptr` 为 header-only 模块，库本体为
`src/libs.cpp` 版本常量 TU，模板实例化随测试 TU 采集）：

```bash
cmake -S . -B _cov_sp -DCMAKE_BUILD_TYPE=Debug -DCXX14_ENABLE_COVERAGE=ON \
      -DCXX14_ENABLE_INFRA_TESTS=OFF
cmake --build _cov_sp -j4 --target <cxx14_test_unit_smart_ptr_* 全部目标>
ctest --test-dir _cov_sp -L cxx14_module_smart_ptr        # 25/25 PASS
python3 tools/coverage_report.py --build-dir _cov_sp --module smart_ptr --gate
```

实测（lcov 2.0，gcc15 -O0 --coverage，linux；例外文件 54 条未改动）：

| 口径 | line | branch | 备注 |
|---|---|---|---|
| 收口前 | 979/992 = **98.69%** | 80/80 = 100% | 13 行残差（298/299、1407、2096~2186） |
| 收口后 | **992/992 = 100.00%** | **80/80 = 100.00%** | `--gate` **PASS**，无残余 line 缺口 |

13 行逐条处置（新增 `tests/unit/smart_ptr/smart_ptr_coverage_closure_test.cpp`，
6 TEST / 全部 PASS / 0 warning；**未改 include/、未改例外文件**）：

| 行 | 原状态 | 处置 |
|---|---|---|
| `shared_ptr_base.hpp:298-299` | `_Sp_counted_base::_M_destroy(){delete this;}` 默认体（全部公开控制块均覆写） | 测试内部子类不覆写 `_M_destroy`，经基类指针虚派发执行默认体（语义：自删除），锁定防御性默认实现 |
| `shared_ptr_base.hpp:1407` | `_M_bool_dummy`（C++98 安全布尔桩，公开 typedef/成员指针目标） | 经 `__shared_ptr::_UnspecifiedBoolType_` 成员指针调用空桩函数体 + 空/非空转换断言（B 类边界） |
| `shared_ptr_base.hpp:2096,2104,2113,2123,2133,2147,2156,2165,2175,2186` | `__allocate_shared`/`__make_shared` 0~4 元重载的 `}`（gcov 记为返回临时量的 EH cleanup landing pad，正常返回不执行、lcov exception 过滤后 DA=0） | 以「构造必抛类型 + 内部自由函数入口」驱动异常展开穿过各档（0~4 元 × `_S_single/_S_mutex/_S_atomic` 抽样），使清理 landing pad 真实执行；这些是**可达 EH 路径**，不是 [C] 例外 |
| `smart_ptr.hpp`（聚合头） | 无覆盖率数据 | 聚合头仅 include/注释、0 独占可执行行；新增测试直接包含聚合头做自足性冒烟，但 gcov 无 DA 行 → 按既有 §4 口径不计分母（4/5 实体头有数据），非缺口 |

结论：task-72 后 smart_ptr 模块 line/branch 均 100%、`--gate` PASS；无新增残余项。
本轮未修改 `smart_ptr.coverage-exceptions`（54 条为 task-67 既有基线，未动）。

**T3 纯 C++98 改造后的覆盖率影响（task-82，branch `pure98/t3-smart-ptr`）**：
- 契约接口行 **39 行不变**（U 13 / S 14 / B 5 / A 7 组结构未变），负向用例 20 例不变；
- 头文件行号因删分支/改注释/改写 token 发生漂移（见 §0 行数表），
  `docs/test-contract/smart_ptr.coverage-exceptions` 的锚点已按新源码重新登记
  （line + `sha=` 同步更新，`load_coverage_exceptions --repo` 校验 13/13 通过，0 条失效）；
  其中 2 条旧锚点（`unique_ptr.hpp` 安全布尔占位桩）原登记在空白行、与实际未覆盖的
  `_M_bool_dummy()` 函数体行错位，本次校正到真实行；另新增 2 条结构化登记：
  `shared_ptr_base.hpp:659` [platform]（`-fno-rtti` 的 `#else` 分支，本构建 RTTI=1
  结构性不可达）与 `unique_ptr.hpp:473` [C]（`is_nonnull` 三目跨实例化分支臂并集残臂）。
- 实测（`coverage_report.py --module smart_ptr --gate`，Debug + lcov）：
  **line 100.0%（1077/1077）、branch 100.0%（79/79），门禁 PASS**；例外 13 条。
- 语义等价：C++98 模式下 GCC 原文的 `nullptr` token 原由 `#define nullptr 0` 宏展开为
  空指针常量，本次直接改写为字面量 0（unique_ptr 比较运算符体内改为
  `cxx14::null_ptr` 对象以保持重载解析行为），逐实例化行覆盖形态不变。

---

## §5 变异（先红后绿）证据（[test-spec §5.4]）

机制：`tools/test_mutation_smoke.py`（基线全绿 → 注入语义改动 → 期望模块测试 FAIL →
自动还原并校验）。本轮 3 个注入点全部 **KILLED**：

| # | 头文件:行 | 变异 | 结果 | 杀死测试（摘录） |
|---|---|---|---|---|
| M1 | `shared_ptr_base.hpp:785` | `delete[] __p;` → `delete __p;`（恢复 BUG-SMARTPTR-001 语义） | **MUTATION KILLED**（21 中 3 FAIL） | `shared_ptr_bug_array_delete_test`（析构计数 3≠1/崩溃） |
| M2 | `shared_ptr.hpp:461` | `__a.get() == __b.get()` → `!=`（shared_ptr 相等语义反转） | **MUTATION KILLED**（21 中 4 FAIL） | `shared_ptr_test`、`shared_ptr_bug_mi_compare_test`、`shared_ptr_bug_array_delete_test`、`smart_ptr_coverage_instantiations_test` |
| M3 | `unique_ptr.hpp:485` | `_Ops::is_nonnull` 的 `==` → `!=`（operator bool 反转） | **MUTATION KILLED**（21 中 4 FAIL） | `unique_ptr_test`、`unique_ptr_bug_fancy_pointer_test`、`smart_ptr_coverage_instantiations_test`、`smart_ptr_exception_paths_test` |

还原校验：3 次 `restore: OK`；`git status` 无库头改动。

> 注：M1–M3 的「21 中 N FAIL」为 task-36 当轮变异基线（当时 21 个模块 TU 的
> 测试集）；本轮契约口径已更新为 23 个模块 TU / `ctest -R smart_ptr` 25 个，
> 变异未重跑（任务范围仅契约与 TSan/ASan 入口，引擎/注入点未变）。如需按
> 23 TU 复核，运行 `tools/test_mutation_smoke.py`（同上机制）。

---

### §5.1 签名级探针门禁（task-67 先红后绿，2026-12-08）

| 阶段 | 命令 | 结果 |
|---|---|---|
| 红（基线 `probe/base = 95e43b0`，无探针文件） | `python3 tools/conformance_guard.py --repo . --module smart_ptr` | FAIL：47 条 A/B 行全部“缺少签名级探针”（标记 0/47），日志 `（已归档）` |
| 绿（新增 47 个签名探针） | 同上 `--gate` | PASS（47/47 行有探针；C/D 行证据可解析），日志 `（已归档）` |

探针编译期发现的差异均为**探针期望/用例错误**，未修改 `include/cxx14/smart_ptr/`
（本模块 0 个签名级实现缺陷），逐条修正证据如下：
① `unique_ptr::get_deleter()` 返回**引用**（`deleter_type&` / `const` 形态
   `_Const_deleter_ref`），不是指针——修正探针签名并改为引用断言；
② `make_unique` 返回 `cxx14::rvalue<unique_ptr>` 载体，调用点必须**直接初始化**
   （`unique_ptr<T> p(make_unique<T>(...))`），拷贝初始化会被私有拷贝构造拒绝
   （与模块头注释一致）；
③ `__shared_ptr`/`__weak_ptr` 的 `swap`/`owner_before` 等成员定义在**基类**，
   `shared_ptr`/`weak_ptr` 为继承，无法取 `&shared_ptr::swap` 的精确成员指针：
   改用公开成员调用表达式 + traits 类型断言锁定；
④ `allocate_shared` 的分配器计数探针初版统计 `CountingAlloc<T>` 静态量，而实现按
   `_Sp_alloc_rebind` 的 rebind 类型实例化分配器 → 计数恒 0（探针 bug）；改为跨
   rebind 共享的 `AllocStats` 后证明 0~8 元各档 `allocate` 均被调用（契约 S15）。

## §6 完成检查清单

- [x] 契约文件（本文件）：§0–§6 完整；A/B/C/D 分类与标准条款逐条对应
- [x] 黑盒测试：`tests/unit/smart_ptr/` 23 个 TU / 118 条 TEST；只 include
      `<cxx14/smart_ptr/smart_ptr.hpp>`（或伞头），无 detail 依赖
- [x] 历史缺陷回归：SMARTPTR-001（`shared_ptr<T[]>` delete[] 析构计数 3）、
      SMARTPTR-002（MI 异型比较严格弱序，`common_type<_Tp1*,_Tp2*>`）、
      SMARTPTR-003（`shared_ptr(nullptr_t, Deleter[,Alloc])` 编译通过）
- [x] 双标准 oracle：3 组 43 例（unique_ptr 16 / shared_ptr 17 / weak+owner+atomic 10），
      参考侧 C++14 独立编译，运行期逐项比对
- [x] 负向测试：20 例全 PASS（C/D 类不提供接口 + 语言约束拒绝）
- [x] 覆盖率：`coverage_report.py --module smart_ptr --gate` → **line 100% / branch 100%**
      （原 1013/1029 行、509/644 臂 + 87 条例外登记）
- [x] 变异：3 处注入全部 KILLED（先红后绿）
- [x] ASan/LSan：smart_ptr 全部 23 个模块测试可执行文件（`ctest -R smart_ptr` 25 个）0 error / 0 leak（见报告）
- [x] TSan：`（已归档）`（承接 task-36 harness，scale=1/3）0 data race；仓库并发路径 `smart_ptr_concurrent_paths_test` 在 TSan 构建下 0 race（见报告）
- [x] purity（147 TU 全库扫描）PASS；scope matrix（smart_ptr 23 TU 注册）PASS
- [x] `ctest -L cxx14_module_smart_ptr`：23/23 全绿（`ctest -R smart_ptr` 25/25）
- [x] 库代码仅 P3-4 注释修正（`shared_ptr_atomic.hpp` 的 atomic_is_lock_free 语义注释按实测/契约 A1 改成「链接 pthread 后恒 false」），无实现/接口/语义变更

---

## §7 未解决项 / 已知边界（不在本任务修复范围）

1. **R4 平台差异**：`shared_ptr<void>` 在 `-m32` 与 GCC 5.4 的行为差异（历史登记）；
   本机 64-bit 口径通过，跨 ABI 验证另见 bug hunt 报告。
2. **fancy pointer**：自定义 `pointer` 类型支持有界（`pointer_traits` 不支持形态不提供）；
   `unique_ptr_bug_fancy_pointer_test` 固化支持面，不进入 oracle 差分。
3. **`weak_ptr` + `enable_shared_from_this` 初始化顺序**：未绑定 owner 时
   `shared_from_this()` 抛 `bad_weak_ptr`（标准行为）；"先 shared_from_this 后托管"
   的 UB 场景不测试。
4. **R2 基线告警**：GCC<15 的 `-Wlong-long` 告警为跨模块基线（非 smart_ptr 新增），
   未在本模块重复登记。
5. **覆盖率工具口径**：gcov 后端多 TU 分支按"行内出现位置"编号，模板实例化数不同的
   TU 之间存在臂号错位；11 条 `merge` 例外即此工具口径的透明登记（语义已由单 TU 原始
   gcov 数据验证）。若后续 infra 修复 `coverage_report.py` 的臂并集实现，可回收这 11 条。
