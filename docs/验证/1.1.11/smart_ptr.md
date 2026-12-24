# 1.1.11 负向测试修订 · smart_ptr 模块报告

| 项 | 内容 |
|---|---|
| 版本 / 属性族 | 1.1.11 负向测试修订（N1/N2/N3 重分类） |
| 模块 | `smart_ptr`（`cxx14/smart_ptr/**`） |
| 任务 | task-260（owner w118b-2） |
| 分支 / 基线 | `ver1111/integration`，基线 `40de7fe5`（1.1.10 发布后） |
| 参考 | C++14 [unique.ptr.*]/[util.smartptr.*]；GCC 6.4 `third_party/gcc-6.4/`（`bits/unique_ptr.h`、`bits/shared_ptr.h`、`bits/shared_ptr_base.h`、`bits/shared_ptr_atomic.h`、`bits/unique_ptr.h`）；宿主 g++ 15.2.0 / clang++ 22.1.2 `-std=c++14` |
| 结论 | 负向 **38 条 → 34 条**；**N1 26 条、N2 8 条、N3 删除 4 条（清零）**；未发现需要修改库源码的缺陷；库源码零改动 |
| 改动 | `tests/negative/smart_ptr/` 11 改 4 删；`docs/test-contract/smart_ptr.md`（§0/§1/§3/§6/§12/新增 §16）；本报告 |
| 状态 | **完成**（已实测回填；共享契约 `cxx14.md` 未改，增量交 task-278） |

## 0. 结论摘要

- 对 smart_ptr 全部 38 条负向逐条作 N1/N2/N3 判定（规则见 `docs/1.1.11计划书.md` §3）：**N1 = 26 条、N2 = 8 条、N3 = 4 条**。
- **N3 清零**：删除 4 条锁定实现细节的用例——NEG-22 `cxx14::unique_ptr_detail` 内部命名空间、NEG-26/27/28 派生 `_Sp_counted_ptr`/`_Sp_counted_deleter`/`_Sp_counted_ptr_inplace`（内部控制块类）。这些名字/`final` 不是 C++14 公开可观察契约；若保留会锁死内部实现。
- **N1 纠正 4 条**（原注释/分类与 C++14 及 GCC 6.4 不符）：
  - **NEG-04 由原 N1 改判 N2**（重要纠正）：原注释称 `unique_ptr<T> up = make_unique<T>();` 是“C++14 明确拒绝、无保证复制消除”，**不实**——C++14 `std::unique_ptr` 有公共移动构造，宿主演探针 `std::unique_ptr<int> a = std::make_unique<int>(1);` 在 g++/clang++ `-std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors` 下 rc=0。本库以 `cxx14::rvalue<unique_ptr>`/`tag` 载体模拟移动（§0 B2），`make_unique` 返回该载体，copy-init 被私有拷贝构造拒绝；锁定的是本库 B2 载体边界，按 N2 保留并登记替代写法。
  - **NEG-12** `shared_ptr == T*`：C++14 [util.smartptr.shared.cmp] 只提供 `shared_ptr`/`shared_ptr` 与 `shared_ptr`/`nullptr_t`；GCC 6.4 `shared_ptr.h:336-363` 同；原注释“GCC 6.4 element_type* 重载已删除”不实（该重载为旧扩展，GCC 6.4 已无）。
  - **NEG-19** `atomic_load(volatile shared_ptr*)`：C++14 [util.smartptr.shared.atomic] 无 volatile 重载，GCC 6.4 `shared_ptr_atomic.h` 与宿主 libstdc++ 15 均无；由原“C 类单序政策不提供”纠正为 **N1**（语言/标准本无该重载）。
  - **NEG-20** `atomic_load(&p, order)`：C++14 只有单参 `atomic_load(const shared_ptr*)`，带 memory_order 的是 `*_explicit`；原“C 类不提供”改为 **N1**（标准无该重载）。
- **N2 登记 8 条**（保留并写清替代写法/归属）：NEG-04（B2 移动载体）、NEG-17（D 类 `unique()`，C++14 有/C++17 弃用/C++20 移除）、NEG-18（C 类 `*_explicit`/memory_order）、NEG-21（C 类 `cxx14::nullptr_t` 公开面收缩，cstddef #20）、NEG-23/24（B 类 0~8 元工厂上限）、NEG-29/30（B 类 1..256 对齐桶边界）。
- **未发现“本应支持的 C++14 接口被负向误锁”**：`*_explicit`、memory_order、`unique()`、`nullptr_t` 均已在契约登记为 C/D 类政策；0~8 元与 256 桶为既有 B 类边界；NEG-04 已按 B2 载体边界如实登记。
- 计数：**N1 26（01/02/03/05–16/19/20/25/31–38）+ N2 8（04/17/18/21/23/24/29/30）+ N3 删 4（22/26/27/28）**；卡片 §0/§3/§6/§16 同步为 34 条。
- 未改库源码；`git diff --check -- docs/test-contract/smart_ptr.md tests/negative/smart_ptr` rc=0；只动写域内文件。

## 1. 判定规则（口径）

| 类 | 含义 | 处理 |
|---|---|---|
| N1 | C++14 明确禁止（ill-formed/deleted/无匹配/标准本无该重载）；GCC 6.4 与宿主 std（`-std=c++14`）同样拒绝 | 保留；补 C++14 条款/源码锚点 + 真实诊断 |
| N2 | C++14 合法但 C++98 不可表达；或仅 C++11+ 设施且库 C/D 类明确不提供；或本库 B 类边界（载体/参数上限/对齐桶） | 保留；登记替代写法与 B/C/D 归属 |
| N3 | 旧契约/旧分类/实现细节推导，不是标准要求 | 删除或改写；本轮 N3 清零 |

- `NEG-STD` 规则：C++14 用例带 `// NEG-STD: c++14`；C++98 用例不带。smart_ptr 38 条原有 32 条带 c++14、6 条默认 c++98；本轮为 NEG-12/19/20/04/17/18/21/23/24 等改写的 c++14 用例统一核对标记，NEG-29/30 保留原 `// NEG-STD: c++14`（并修复其重复声明两处的问题，见 §7）。
- 依据顺序：C++14 条款 → GCC 6.4 源码锚点 → 真实编译诊断；宿主 `std::` 探针仅作标准强制可观察语义补充（实现定义项锁 GCC 6.4）。

## 2. 38 条分类总表（旧 # → 判定 → 处置）

| # | 用例文件（`tests/negative/smart_ptr/`） | 原契约点/注释要点 | 判定 | 处置 / 依据（本轮） |
|---|---|---|---|---|
| NEG-01 | `neg_unique_ptr_copy_ctor.cpp` | unique_ptr 拷贝构造（private/delete） | **N1** | 保留；[unique.ptr.single.ctor] 拷贝 ctor = delete，GCC 6.4 `unique_ptr.h:359-360`；诊断 `private` |
| NEG-02 | `neg_unique_ptr_copy_assign.cpp` | unique_ptr 拷贝赋值（private/delete） | **N1** | 保留；[unique.ptr.single.asgn]，GCC 6.4 `unique_ptr.h:637-638`；诊断 `private` |
| NEG-03 | `neg_unique_ptr_implicit_from_raw.cpp` | 裸指针构造 explicit，拒绝 copy-init | **N1** | 保留；[unique.ptr.single.ctor] pointer ctor explicit |
| NEG-04 | `neg_unique_ptr_copy_init_from_make_unique.cpp` | 原：copy-init 要求可访问拷贝构造（声称 C++14 拒绝） | **N2**（原 N1，纠正） | 保留并改注释：C++14 合法（宿主 std rc=0）；本库 B2 移动载体（`rvalue<unique_ptr>`/私有拷贝）边界；替代：直接初始化 `unique_ptr<X> p(make_unique<X>(...))` 或 `p = cxx14::move(q)` |
| NEG-05 | `neg_unique_ptr_array_copyinit_from_raw.cpp` | `unique_ptr<T[]> = T*` 拒绝 copy-init | **N1** | 保留；pointer ctor explicit（[unique.ptr.single.ctor]） |
| NEG-06 | `neg_unique_ptr_incompatible_pointer.cpp` | `unique_ptr<A>` from `B*` 不兼容指针 | **N1** | 保留；ctor 模板要求 `is_convertible<U*, pointer>`，无匹配 |
| NEG-07 | `neg_unique_ptr_known_bound_array.cpp` | `make_unique<T[N]>` 已知长度数组 | **N1** | 保留；C++14 [unique.ptr.sm] `T make_unique(Args&&...) = delete`；GCC 6.4 同 |
| NEG-08 | `neg_shared_ptr_from_unique_ptr_lvalue.cpp` | shared_ptr 只能接管 unique_ptr 右值 | **N1** | 保留；[util.smartptr.shared.const] unique_ptr ctor 取 `unique_ptr&&`，左值无匹配 |
| NEG-09 | `neg_shared_ptr_implicit_from_raw.cpp` | shared_ptr 裸指针构造 explicit | **N1** | 保留；[util.smartptr.shared.const] explicit pointer ctor |
| NEG-10 | `neg_shared_ptr_copyinit_from_weak.cpp` | shared_ptr(weak) explicit | **N1** | 保留；[util.smartptr.shared.const] weak ctor explicit |
| NEG-11 | `neg_shared_ptr_incompatible_pointer.cpp` | 不兼容指针构造 shared_ptr | **N1** | 保留；ctor 模板 `is_convertible<Y*, T*>` 不成立 |
| NEG-12 | `neg_shared_ptr_compare_wrong_raw.cpp` | 原：`shared_ptr<T> == T*`（称 GCC 6.4 无 element_type* 重载） | **N1**（依据纠正） | 保留并改条款注释；[util.smartptr.shared.cmp] 仅 shared_ptr/共享与 nullptr_t；GCC 6.4 `shared_ptr.h:336-363`；宿主 std 同拒 |
| NEG-13 | `neg_shared_ptr_void_arrow.cpp` | `shared_ptr<void>::operator->` | **N1** | 保留；[util.smartptr.shared.obs] `T* operator->()`，T=void → `void*` 上 `->` 不成立 |
| NEG-14 | `neg_shared_ptr_void_deref.cpp` | `*shared_ptr<void>` | **N1** | 保留；[util.smartptr.shared.obs] `T& operator*()`，void& 非法 |
| NEG-15 | `neg_shared_ptr_void_from_raw.cpp` | `shared_ptr<void> = T*` copy-init | **N1** | 保留；explicit pointer ctor 拒绝 copy-init |
| NEG-16 | `neg_shared_ptr_weak_from_raw.cpp` | `weak_ptr<T> = T*` | **N1** | 保留；[util.smartptr.weak.const] 无指针 ctor，无匹配 |
| NEG-17 | `neg_smart_ptr_unique.cpp` | `shared_ptr::unique()` | **N2** | 保留改注释；D 类政策不提供（C++14 有、C++17 弃用、C++20 移除）；替代 `p.use_count() == 1` |
| NEG-18 | `neg_smart_ptr_atomic_explicit.cpp` | `atomic_load_explicit` 等 | **N2** | 保留改注释；C 类单序政策；C++14 [util.smartptr.shared.atomic] 有 `*_explicit`；替代：非 explicit 恒 `seq_cst` 形态 |
| NEG-19 | `neg_smart_ptr_atomic_volatile.cpp` | 原：volatile 重载属 C 类不提供 | **N1**（由 C 类纠正） | 保留改注释并核对 `NEG-STD: c++14`；C++14 原子共享指针重载无 volatile；GCC 6.4 `shared_ptr_atomic.h`、宿主 std 均无 |
| NEG-20 | `neg_smart_ptr_memory_order_arg.cpp` | 原：memory_order 形参属 C 类不提供 | **N1**（依据纠正） | 保留改注释；[util.smartptr.shared.atomic] `atomic_load` 仅单参；宿主 std 两参亦无匹配；替代见 NEG-18 |
| NEG-21 | `neg_nullptr_t_not_exported.cpp` | `cxx14::nullptr_t` 不导出 | **N2** | 保留改注释；C 类公开面收缩（cstddef #20）；替代 `decltype(nullptr)` / `std::nullptr_t` |
| NEG-22 | `neg_unique_ptr_detail_not_exported.cpp` | `cxx14::unique_ptr_detail` 内部命名空间 | **N3 → 删除** | 内部实现名（已在 `detail::smart_ptr`）；公开面契约不锁内部名 |
| NEG-23 | `neg_make_unique_nine_args.cpp` | `make_unique` 9 元实参 | **N2** | 保留改注释；B 类 0~8 元边界（U16）；替代：拆分 ≤8 元或 `new T(...)` 后 wrap |
| NEG-24 | `neg_make_shared_nine_args.cpp` | `make_shared` 9 元实参 | **N2** | 保留改注释；B 类 0~8 元边界（S14）；替代：拆分 ≤8 元或 `shared_ptr<T>(new T(...))` |
| NEG-25 | `neg_cxx14_override_wrong_signature.cpp` | `override` 错签名（1.1.7 属性负向） | **N1** | 保留；C++14 [class.virtual] `override` 要求匹配 `const`/`noexcept`；`what()` 缺 const 不覆盖 |
| NEG-26 | `neg_control_block_ptr_final_derive.cpp` | 派生 `_Sp_counted_ptr`（final） | **N3 → 删除** | 内部控制块类（实现细节）；非公开可观察契约 |
| NEG-27 | `neg_control_block_deleter_final_derive.cpp` | 派生 `_Sp_counted_deleter`（final） | **N3 → 删除** | 同上 |
| NEG-28 | `neg_control_block_inplace_final_derive.cpp` | 派生 `_Sp_counted_ptr_inplace`（final） | **N3 → 删除** | 同上 |
| NEG-29 | `neg_smart_ptr_make_shared_over_256_bucket.cpp` | `make_shared<alignas(512)>` | **N2** | 保留改注释；B 类 aligned_storage 1..256 桶边界（S14）；替代：对齐 ≤256 或显式对齐分配器+删除器/自定义控制块；更正“allocate_shared 512 可过”旧述（两路同桶外硬失败） |
| NEG-30 | `neg_smart_ptr_allocate_shared_over_256_bucket.cpp` | `allocate_shared<alignas(512)>` | **N2** | 保留改注释；同桶边界（S15）；修复重复 `// NEG-STD` 声明 |
| NEG-31 | `neg_smart_ptr_weak_ctor_noexcept_reverse.cpp` | `shared_ptr(const weak_ptr&)` 误标 noexcept 反命题 | **N1** | 保留；[util.smartptr.shared.const] weak ctor 非 noexcept（可抛 bad_weak_ptr），反命题 static_assert 必败 |
| NEG-32 | `neg_bad_weak_ptr_what_noexcept_reverse.cpp` | `bad_weak_ptr::what()` 丢 noexcept 反命题 | **N1** | 保留；[except.what] `what()` 为 noexcept，反命题 static_assert 必败 |
| NEG-33 | `neg_cxx14_shared_ptr_unique_ptr_double_mismatch.cpp` | `unique_ptr<double>` → `shared_ptr<int>` 接管 | **N1** | 保留；LWG2399 约束 [util.smartptr.shared.const] `is_convertible<Y*, T*>` 不成立；GCC 6.4 `shared_ptr_base.h:957-966` |
| NEG-34 | `neg_cxx14_shared_ptr_unique_ptr_const_mismatch.cpp` | `unique_ptr<const int>` → `shared_ptr<int>` 接管 | **N1** | 同上；const int* 不能隐式转 int* |
| NEG-35 | `neg_cxx14_shared_ptr_unique_ptr_brace.cpp` | `shared_ptr<Base> sp(move(u), {})` | **N1** | 保留；C++14 无接受 `{}` 的二元 unique_ptr 接管 ctor；GCC/std 均拒绝；本库私有 `__sp_unique_ptr_tag` 拒 `{}`（F3） |
| NEG-36 | `neg_cxx14_default_delete_const_mismatch.cpp` | `default_delete<int>` ← `default_delete<const int>` | **N1** | 保留；[unique.ptr.dltr.dflt] 转换 ctor 要求 `is_convertible<U*, T*>`（const int*→int* 不成立）；本库 `_Conv_enable` |
| NEG-37 | `neg_cxx14_default_delete_array_const_mismatch.cpp` | `default_delete<int[]>` ← `default_delete<const int[]>` | **N1** | 同上，数组转换 `is_convertible<U(*)[], T(*)[]>` 不成立 |
| NEG-38 | `neg_cxx14_unique_ptr_array_derived_to_base.cpp` | `unique_ptr<Base[]>` 接管 `unique_ptr<Derived[]>` | **N1** | 保留；数组 ctor 约束不允许不同元素类型数组转换 |

小计：38 = N1 26（01/02/03/05–16/19/20/25/31–38）+ N2 8（04/17/18/21/23/24/29/30）+ N3 删除 4（22/26/27/28）。删除后 34 = N1 26 + N2 8。

## 3. N3 删除/改写清单

| 文件 | 处置 | 理由 | 契约同步 |
|---|---|---|---|
| `neg_unique_ptr_detail_not_exported.cpp`（NEG-22） | **删除** | 原锁定 `cxx14::unique_ptr_detail` 内部命名空间；该实现细节已迁 `detail::smart_ptr`，公开面不承诺内部名 | §3 删行；§0 负向 34、五类/违规点计数调整；§16 记录 |
| `neg_control_block_ptr_final_derive.cpp`（NEG-26） | **删除** | 原锁定 `_Sp_counted_ptr` 为 `final`（1.1.7 属性负向）；内部控制块类不是 C++14 可观察属性 | 同上 |
| `neg_control_block_deleter_final_derive.cpp`（NEG-27） | **删除** | 同上（`_Sp_counted_deleter`） | 同上 |
| `neg_control_block_inplace_final_derive.cpp`（NEG-28） | **删除** | 同上（`_Sp_counted_ptr_inplace`） | 同上 |

无改写型 N3；N1/N2 共 11 条改写注释（NEG-04/12/17/18/19/20/21/23/24/29/30），其中 NEG-04 同时改分类（N1→N2）。实现形状的锁定若有保留价值，已在正测/内部实现中保留，不以负向即公开契约；`_Sp_counted_*` 的 `final` 仍由库源码维持（`shared_ptr_base.hpp`），仅删负向。

## 4. 保留的 N1 清单与 C++14 依据（26 条）

| 组 / 用例 | C++14 条款依据 | GCC 6.4 / 宿主锚点 | 本轮实测（`-std=c++14`） |
|---|---|---|---|
| 01 `neg_unique_ptr_copy_ctor.cpp`、02 `neg_unique_ptr_copy_assign.cpp` | [unique.ptr.single.ctor] 拷贝 ctor = delete；[unique.ptr.single.asgn] 拷贝赋值 = delete | GCC 6.4 `unique_ptr.h:359-360`、`:637-638`；宿主 std 同拒 | `error: ‘cxx14::unique_ptr<int>::unique_ptr(const cxx14::unique_ptr<int>&)’ is private` / clang `calling a private constructor` |
| 03 `neg_unique_ptr_implicit_from_raw.cpp`、05 `neg_unique_ptr_array_copyinit_from_raw.cpp` | [unique.ptr.single.ctor] pointer ctor 为 explicit；copy-init 拒绝 | GCC 6.4 `explicit unique_ptr(pointer)` | `no viable conversion` / `conversion from ‘int*’` |
| 06 `neg_unique_ptr_incompatible_pointer.cpp` | [unique.ptr.single.ctor] 模板 ctor 要求 `is_convertible<U*, pointer>` | GCC 6.4 `__uniq_ptr_impl` 约束 | `no matching function` / `no matching constructor` |
| 07 `neg_unique_ptr_known_bound_array.cpp` | [unique.ptr.sm] `T make_unique(Args&&...) = delete` | GCC 6.4 `make_unique` 删除回退（本库 `static_assert`） | `static assertion failed`（行 24） |
| 08 `neg_shared_ptr_from_unique_ptr_lvalue.cpp` | [util.smartptr.shared.const] unique_ptr 接管 ctor 形参 `unique_ptr<Y,D>&&` | GCC 6.4 `shared_ptr_base.h:957-966` | `no matching function` |
| 09 `neg_shared_ptr_implicit_from_raw.cpp`、15 `neg_shared_ptr_void_from_raw.cpp` | [util.smartptr.shared.const] `explicit shared_ptr(_Yp*)` | GCC 6.4 shared_ptr.h explicit ctor | `no viable conversion` / `conversion from` |
| 10 `neg_shared_ptr_copyinit_from_weak.cpp` | [util.smartptr.shared.const] `explicit shared_ptr(const weak_ptr<Y>&)` | GCC 6.4 同 | `conversion from ‘...weak_ptr...’` |
| 11 `neg_shared_ptr_incompatible_pointer.cpp` | [util.smartptr.shared.const] ctor 模板约束 `is_convertible<Y*, T*>` | GCC 6.4 `shared_ptr.h` 约束 | `cannot convert ‘double*’ to ‘int*’` |
| 12 `neg_shared_ptr_compare_wrong_raw.cpp` | [util.smartptr.shared.cmp] 仅 `shared_ptr`/`shared_ptr` 与 `shared_ptr`/`nullptr_t` | GCC 6.4 `shared_ptr.h:336-363`（无 element_type* 重载）；宿主 `std::shared_ptr<int> == (double*)0` rc=1 | `no match for ‘operator==’ (operand types are ‘cxx14::shared_ptr<int>’ and ‘double*’)` |
| 13 `neg_shared_ptr_void_arrow.cpp`、14 `neg_shared_ptr_void_deref.cpp` | [util.smartptr.shared.obs] `T* operator->()`/`T& operator*()`，T=void 不成立 | GCC 6.4 shared_ptr void 特化同样拒绝 | `void*` 上 `->` / `void&` 非法 |
| 16 `neg_shared_ptr_weak_from_raw.cpp` | [util.smartptr.weak.const] 无指针 ctor | GCC 6.4 `weak_ptr.h` 无 pointer ctor | `no matching function` |
| 19 `neg_smart_ptr_atomic_volatile.cpp` | [util.smartptr.shared.atomic] 无 volatile 形参重载 | GCC 6.4 `shared_ptr_atomic.h` 无 volatile；宿主 `std::atomic_load(volatile std::shared_ptr<int>*)` rc=1 | `no matching function for call to ‘atomic_load(volatile cxx14::shared_ptr<int>*&)’` |
| 20 `neg_smart_ptr_memory_order_arg.cpp` | [util.smartptr.shared.atomic] `atomic_load(const shared_ptr<T>*)` 单参；memory_order 仅 `*_explicit` | 宿主 `std::atomic_load(&p, std::memory_order_seq_cst)` rc=1 | `no matching function ... atomic_load(cxx14::shared_ptr<int>*, legacy_order)` |
| 25 `neg_cxx14_override_wrong_signature.cpp` | [class.virtual] `override` 必须匹配基类虚函数签名（含 const/noexcept） | 宿主 std 同 | `marked ‘override’, but does not override` |
| 31 `neg_smart_ptr_weak_ctor_noexcept_reverse.cpp` | [util.smartptr.shared.const] weak ctor 非 noexcept（可抛 `bad_weak_ptr`） | GCC 6.4 weak ctor 无 noexcept | `static assertion failed`（反命题） |
| 32 `neg_bad_weak_ptr_what_noexcept_reverse.cpp` | [except.what] `what() const noexcept` | GCC 6.4 `bad_weak_ptr::what()` noexcept | `static assertion failed`（反命题） |
| 33 `neg_cxx14_shared_ptr_unique_ptr_double_mismatch.cpp`、34 `..._const_mismatch.cpp` | [util.smartptr.shared.const] unique_ptr 接管约束 `is_convertible<Y*, T*>`（LWG2399） | GCC 6.4 `shared_ptr_base.h:957-966` | `no matching function`/约束失败 |
| 35 `neg_cxx14_shared_ptr_unique_ptr_brace.cpp` | C++14 无 `shared_ptr(unique_ptr&&, {})` 二元形态；`{}` 不能填充默认实参旁路 | GCC/std 均拒绝；本库 `__sp_unique_ptr_tag` 私有（F3） | `no matching function`（行 26） |
| 36 `neg_cxx14_default_delete_const_mismatch.cpp`、37 `..._array_const_mismatch.cpp` | [unique.ptr.dltr.dflt] 转换 ctor 约束 `is_convertible<U*, T*>` / 数组 `is_convertible<U(*)[], T(*)[]>` | GCC 6.4 `default_delete` 约束；本库 `_Conv_enable` | `no matching constructor` / 约束失败 |
| 38 `neg_cxx14_unique_ptr_array_derived_to_base.cpp` | [unique.ptr.single.ctor] 数组转换 ctor 约束不允许不同元素类型数组 | GCC 6.4 array 转换约束 | `no matching function` |

说明：N1 证据链为“C++14 条款 + GCC 6.4 源码/行为锚点 + 真实诊断（C++14 手探针与 runner）”；宿主 `std::` 探针用于 NEG-12/19/20（证明标准语义同样拒绝，而非本库政策）与 NEG-04（证明标准接受，从而纠正分类）。探针日志见 §7。

## 5. N2 登记与替代写法（8 条）

| 文件 | 属性 / 原分类 | N2 理由 | 替代写法 | 契约行 |
|---|---|---|---|---|
| NEG-04 `neg_unique_ptr_copy_init_from_make_unique.cpp` | B2 移动载体边界 | C++14 合法（宿主 std copy-init rc=0）；本库 `unique_ptr` 无真实移动构造，`make_unique` 返回 `rvalue<unique_ptr>`（`move.hpp:526 class rvalue : public tag<T>`），copy-init 落私有拷贝构造 | 直接初始化 `cxx14::unique_ptr<X> p(cxx14::make_unique<X>(...));`（实测 g++/clang++ rc=0）；或 `p = cxx14::move(q)` | §0 B2、§1、§16.5 |
| NEG-17 `neg_smart_ptr_unique.cpp` | D 类政策（`shared_ptr::unique()` 不提供） | C++14 有、C++17 弃用、C++20 移除；库按 D 类不提供 | `p.use_count() == 1` | §0 D 类、§1 S9、§7.9 |
| NEG-18 `neg_smart_ptr_atomic_explicit.cpp` | C 类政策（单序原子） | C++14 [util.smartptr.shared.atomic] 有 `*_explicit`；库只提供默认 `seq_cst` 形态 | `atomic_load(&p)`/`atomic_store(&p,v)` 等非 explicit 形态 | §0 C 类、§1 A2、§7.1 |
| NEG-21 `neg_nullptr_t_not_exported.cpp` | C 类公开面收缩（cstddef #20） | `cxx14::nullptr_t` 不导出；`decltype(nullptr)`/`std::nullptr_t` 由 cstddef 政策决定 | `decltype(nullptr)` / `std::nullptr_t` | cstddef #20/§3 |
| NEG-23 `neg_make_unique_nine_args.cpp` | B 类 0~8 元上限（U16） | 变参工厂提供 0~8 元；9 元起不提供 | 拆分 ≤8 元构造/委托，或 `new T(...)` 后 wrap | §1 U16、§2 注 3、§7 第 10 项 |
| NEG-24 `neg_make_shared_nine_args.cpp` | B 类 0~8 元上限（S14） | 同上 | 拆分 ≤8 元或 `shared_ptr<T>(new T(...))` | §1 S14、§2 注 3、§7 第 10 项 |
| NEG-29 `neg_smart_ptr_make_shared_over_256_bucket.cpp` | B 类 aligned_storage 1..256 桶（S14） | 桶外未定义（`aligned_buffer`/`type_traits.hpp` 256 特化）；`make_shared<alignas(512)>` 硬失败 | 对齐 ≤256 或显式对齐分配器 + 删除器/自定义控制块 | §1 S14、§7.1 |
| NEG-30 `neg_smart_ptr_allocate_shared_over_256_bucket.cpp` | B 类同边界（S15） | 同上；`allocate_shared` 控制块 `_M_storage` 同为 `aligned_buffer`；与 `make_shared` 两路同桶外硬失败 | 同 NEG-29 | §1 S15、§7.1 |

- 更正旧表述：1.1.10 报告/注释中“`allocate_shared` 512 可过”不实，已在 NEG-29/30 注释与 §1 S15 行同步更正；正测 `smart_ptr_cxx14_attr_align_tls_test.cpp` 只覆盖 64/128/256，无 >256 正例。
- 本轮未新增正测（任务范围仅负向/契约/报告）；N2 的“C++14 合法”由宿主 std 探针证明（NEG-04/17/18/21/23/24 均标准接受），本库替代写法由 `uptr_ok.cpp`（直接初始化/tag move）与 1.1.10 正测覆盖。

## 6. 契约更新（`docs/test-contract/smart_ptr.md`，已落盘）

1. **§0**：行 11 负向 `38 → 34` 条（N1 26 + N2 8，N3 删 4）；行 12 维护注记追加 1.1.11；行 13 完成状态与 task-260；行 40-43：C 类加上 `cxx14::nullptr_t`、volatile 移出 C 类（改 N1）、D 类 `unique()` 补 C++14/17/20 说明。
2. **§1**：U16/S14/S15 注记更新（0~8 元、1..256 桶、S15 两路同失败）；A2 注记（C 类单序）；S9 `unique()` 注记；行 58（`8 TU / 47 TEST`，1.1.10 现状）。
3. **§3**：标题 38 → **34 例**；表删除 NEG-22/26/27/28 行；改写 NEG-04/12/17/18/19/20/21/23/24/29/30 行（分类/依据/替代写法）；表后新增 1.1.11 分类统计说明；运行证据追加 1.1.11 `34/34`（g++/clang++）。
4. **§6**：负向计数 34；**§12**：B-1/B-3 追加 1.1.11 负向修订说明；新增 **§16（1.1.11 负向修订复核）**：16.1 判定口径、16.2 分类计数、16.3 N3 删除、16.4 N1 纠正（NEG-12/19/20；NEG-04 改判说明）、16.5 N2 保留与替代写法（8 条）、16.6 N1 维持清单（23 条）、16.7 改动文件与计数、16.8 验证与刻意未执行项。
5. 共享 `docs/test-contract/cxx14.md` **未改**（由 task-278 串行合并）；cstddef #20 相关表述只在 smart_ptr 契约引用，不重复定义。

## 7. 负向计数与验证（真实执行）

- 负向运行（唯一权威 `tools/run_negative_tests.py`，默认 `-std=c++98`，C++14 用例由 `// NEG-STD: c++14` 切换）：
  - `python3 tools/run_negative_tests.py --repo . --module smart_ptr --jobs 4 --cxx g++` → **rc=0**，`小结：34 项，FAIL 0 项（A 真实违规 0 项、C 客观未验证 0 项、B 已按 owner 规则收口 0 项）`，PASS 34/34（日志 `/tmp/w118b-2-cp/neg-gxx.log`）。
  - 同命令 `--cxx clang++` → **rc=0**，34/34、FAIL 0（`/tmp/w118b-2-cp/neg-clang.log`）。
  - 首轮曾有 1 项 FAIL：NEG-29 文件内重复 `// NEG-STD: c++14`（“只允许一条”）；`edit` 删除重复行后 34/34。NEG-04 改判 N2 后重跑仍 34/34（诊断为私有拷贝构造，NEG-LINE 仍命中）。
- 契约引用：`python3 tools/check_contract_refs.py --repo . --module smart_ptr` → **5 项 PASS，FAIL 0**（契约 §1 57 行 A16/B41/C0/D0；标记 292 / 22 文件）。
- 纯净度：`python3 tools/test_purity.py --repo . --module smart_ptr --gate` → **16 项 PASS，FAIL 0**（R1–R16 全 0；扫描 67 个测试源、负向 34；`--gate` 全绿 rc=0）。
- 空白/补丁卫生：`git diff --check -- docs/test-contract/smart_ptr.md tests/negative/smart_ptr` → **rc=0**。全仓 `git diff --check` 另有 `docs/test-contract/algorithm.md:580: new blank line at EOF`（其它 worker 写域，已回报 lead，不属本模块）。
- C++14 手工对拍探针（`/tmp/w118b-2-cp/probe_neg.sh` → `probe-cxx14.log`）：对 11 个改写负向以 `g++/clang++ -std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -Iinclude -Itests -c` 逐个编译，全部**报错**且诊断行落在 NEG-LINE 窗口 ±3 行内：NEG-04 行 26（`is private` / `calling a private constructor`）、NEG-12 行 22、NEG-17 行 21、NEG-18 行 21、NEG-19 行 23、NEG-20 行 34、NEG-21 行 19、NEG-23/24 行 24、NEG-29/30 行 23/30（`type_traits.hpp:5584` `aligned_storage_impl<512,512>` incomplete/undefined）。
- 宿主 `std::` 对拍探针（`/tmp/w118b-2-cp/host_*.cpp`，`-std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors`）：
  - NEG-04 语义：`std::unique_ptr<int> a = std::make_unique<int>(1);` → g++ clang++ 均 **rc=0**（故为 N2，非 N1）；
  - NEG-12：`std::shared_ptr<int> p; p == (double*)0` → 两编译器 **rc=1**（`no match for operator==` / `invalid operands`）；
  - NEG-19：`std::atomic_load(volatile std::shared_ptr<int>*)` → 两编译器 **rc=1**（`no matching function`，cv 不兼容）；
  - NEG-20：`std::atomic_load(&p, std::memory_order_seq_cst)` → 两编译器 **rc=1**（无两参重载）；
  - 本库可用形态：`uptr_ok.cpp`（`unique_ptr<int> a(make_unique<int>(1)); b = cxx14::move(a); unique_ptr<int> c(cxx14::move(b));`）两编译器 **rc=0**。
- GCC 6.4 锚点核对（读 `third_party/gcc-6.4/include/c++/6/bits/`）：`shared_ptr.h:336/342/347/352/358/363` 仅 shared_ptr/nullptr_t 比较；`shared_ptr_atomic.h` 无 `volatile`，`atomic_load_explicit`:98、`atomic_load(const shared_ptr<_Tp>*)`:106 等；`unique_ptr.h:359-360` 拷贝 ctor deleted、`:637-638` 拷贝赋值 deleted；`shared_ptr_base.h:957-966` `__shared_ptr` unique_ptr ctor；`unique_ptr.h:760-761` `hash<unique_ptr> : __hash_base`。

## 8. 跨模块登记 / 遗留

- **`cxx14::nullptr_t` 公开面收缩**：NEG-21 属 C 类（`tests/negative/cxx14/` 池与 cstddef #20 同源）；`cxx14::nullptr_t` 的公开面由 cstddef 契约 #20/§3 定义，smart_ptr 只引用不改；`cxx14.md` 增量由 task-278 统一合并。
- **B2 移动载体边界（NEG-04）**：`cxx14::unique_ptr` 不提供真实 `T&&` 移动构造，`make_unique` 返回 `rvalue<unique_ptr>`（`move.hpp:526`）；copy-init 不可用是此架构可见语义，已在 §0 B2 与 §16.5 登记替代写法。是否需在移动载体层扩展（使 copy-init 可用）属库设计决策，本轮不改源码，留 lead 统筹。
- **0~8 元工厂上限、1..256 对齐桶**：既有 B 类边界（§1 U16/S14/S15）；NEG-29/30 注释与 §1 S15 已更正旧述（两路同失败），非本轮新引入。
- **其它 worker 工作树**：全仓 `git diff --check` 报 `docs/test-contract/algorithm.md:580` 行尾空行（algorithm 写域），不属本模块，已回报 lead。
- 无遗留库缺陷；无需要 lead 裁决的跨模块 API 问题。

## 9. 未执行声明

- 本轮为 1.1.11 负向测试修订专项（`docs/1.1.11计划书.md`）：**未改库源码**、未新增/改动正测、未重跑 ctest/全量正测回归（1.1.10 发布基线 523/523 不变；负向 34 条变更不改正测）。
- **未执行三机验证**（centos6/win11/macos 在打 tag 前由 lead 统一执行，见 `docs/验证/1.1.11-three-machine.md`）、未 bump `version.hpp`、未打 tag、未更新本机/三机九机报告。
- 未执行 `git commit`/切分支/push/ssh 远程；改动仅落盘于 `ver1111/integration` 工作树写域内文件。
- `docs/验证/1.1.11/README.md` 索引由 lead/T1 维护，本轮未改（待 lead 回填 smart_ptr 行：状态完成、负向基线 38、N1 26/N2 8/N3 4、删 4/改 11、负向 34、报告本文件）。
- 探针日志位于临时目录 `/tmp/w118b-2-cp/`（非仓库交付物；结论已摘要入本报告与契约 §16）。
