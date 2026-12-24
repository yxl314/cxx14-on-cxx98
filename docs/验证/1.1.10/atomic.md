# atomic 模块 1.1.10 审查报告（类型 / 成员 / 模板属性）

> 轮次：1.1.10（类型、成员与模板属性复核）；任务：**task-247**（owner: `w118b-6`）；工作区 `/home/wpx/桌面/tmp/cxx14-111-base`，分支 `ver1110/integration`（HEAD `c64f4bf7`；1.1.9 已发布源码 `cc587924`）。
> 唯一参考基准：`third_party/gcc-6.4`（`include/c++/6/` 与 `include/c++/6/bits/`，下称 GCC 6.4）；C++14 标准条款为语义准绳；宿主 std（libstdc++ 15 / libc++）仅作标准强制可观察语义的对照；实现定义项锁 GCC 6.4。
> 结论：**P0 = 1（已修）、P1 = 0 新增缺陷 / B 类新登记 1 项（B14）、P2 = 1 个 C++14 测试文件（4 TEST）+ 3 条 C++14 负向 + 契约/报告同步**；`include/cxx14/atomic/atomic.hpp` 2769 → **2781 行**（+68/−56）；cxx14 7 TU/25 TEST → **8 TU/29 TEST**；unit 14 TU/75 TEST 不变；负向 24 → **27**；契约 §1 合计 56 行（A33/B11/C8/D4）→ **57 行（A34/B11/C8/D4）**，A/B 接口契约行 27 → **28 条**、B 边界 18 → **19 条**，标记 73 个/15 文件 → **74 个/16 文件**；本机 g++ 15.2.0 / clang++ 22.1.2 严格档 42/42 PASS、负向 27/27 ×2、独立 CMake/Ninja ctest **21/21** 全过。

## 0. 结论摘要

- **范围**：`include/cxx14/atomic/atomic.hpp`（2781 行，公开头；`include/cxx14/detail/atomic/` 2 个支撑头只读）；1.1.10 审计维度=类型 / 成员 / 模板属性：数据成员属性（访问控制/`mutable`/对齐/`alignas`）、trivial / standard-layout / aggregate / `final` / literal / 多态性、变量模板、模板参数 / 默认实参 / SFINAE / 偏特化 / 实例化，以及成员级属性（构造/赋值/析构的 `noexcept`、拷贝/移动封印形态）。既有 1.1.6–1.1.9 结论不回退。
- **P0 = 1（已修）**：17 型公开原子类型（`atomic_flag`、`atomic<bool>`、12 整型特化、3 指针特化）及公开兼容基类 `CXX14_ATOMIC_BASE<T>` 的拷贝构造 / 拷贝赋值 / volatile 拷贝赋值，在 C++14 档以**私有未定义**声明封印（GCC 6.4 对位为三连 `= delete`），使 17 型 `is_trivially_copyable`=false（GCC 6.4/宿主 std=true），偏离 C++14 [atomics.types.generic]/3、[atomics.flag]/3 的 "shall have deleted copy ctor / copy assignment"。修复：`CXX14_DETAIL_ATOMIC_COPY_SEAL` 宏在 C++11+ 档展开三连 `= delete`（`#if CXX14_TT_CXX11`；C++98 档保留私有未定义），17 处封印点替换；修后 17 型 `is_trivially_copyable`=true、`!is_copy_constructible/!is_copy_assignable/!is_move_constructible/!is_move_assignable`，错误形态为 deleted。
- **P1 = 0 新增；B 类登记 1 项（B14，§1.13）**：默认构造值初始化导致 17 型 `is_trivially_default_constructible` / `is_trivial` / `is_pod`=false（GCC 6.4/宿主 std 因 `= default`/简单默认构造为 true，既有 B1/B2 代价）；`atomic_flag` 另因不提供 `constexpr atomic_flag(bool)`（D2/D3，1.1.6 结论「默认构造保持非 constexpr」）且默认构造非 constexpr → `is_literal_type`=false（GCC 6.4/宿主 std=true）。**初版曾拟将 `atomic_flag()` 改 constexpr 作为 P0-2；复核 [atomics.flag]/3 未要求 literal、GCC 6.4 literal 来自扩展值构造且 1.1.6 明确保持不加，已撤回并改判 B14**，其余 16 型经 constexpr 值构造为 literal 与 std 一致。`is_aggregate`（C++17 探针）17 型均 0、与 GCC 6.4 同。既有 B 类（B1/B2/B8/B11–B13）与 C/D 类（D2/D3 等）结论保持。
- **P2 = 1 测试文件 + 3 负向 + 契约/报告**：`tests/cxx14/atomic/atomic_cxx14_type_attrs_test.cpp`（304 行/4 TEST）；`neg_cxx14_atomic_copy_ctor_deleted.cpp`、`neg_cxx14_atomic_copy_assign_deleted.cpp`、`neg_cxx14_atomic_flag_copy_ctor_deleted.cpp`（§3 #22–#24）；`docs/test-contract/atomic.md` §0/§1.1/§1.11/§1.12/§1.13/§3/§7/§1.1.10 节同步；本报告。
- **验证**：严格档 42/42 PASS（cxx14 7 目标/8 TU/29 TEST + unit 14 TU/75 TEST，g++/clang++）；负向 27/27 ×2；独立 CMake/Ninja ctest 21/21；契约 5/5、纯度 16/16、许可 bad=0、测试包含 PASS、层叠/平台/布局门禁通过；GCC 6.4 trait 探针逐字段对拍（仅 B14 差异）；`git diff --check` rc=0。

## 1. 范围、口径与基线

- **轮次口径**：`接口属性审查范围.md` §7（1.1.10 专章：类型、成员与模板属性；P0/P1/P2 定义与写域）；`docs/1.1.10计划书.md`；`docs/铁面测试规范.md`（R1–R16）；`docs/test-contract/atomic.md`；`docs/验证/1.1.9/atomic.md`。1.1.10 不重做 1.1.6–1.1.9 既有审计域（除直接回归），既有结论不回退（`docs/1.1.10计划书.md` §5）。
- **基线**：HEAD `c64f4bf7`（docs: 1.1.10 暂停快照与复工入口）；`b591ff97` 1.1.9 发布源码；1.1.9 atomic P0-1（shim 名泄漏，`atomic.hpp:1047`）已收口。
- **写域**：`include/cxx14/atomic/**`、`tests/{unit,cxx14,negative}/atomic/**`、`docs/test-contract/atomic.md`、`docs/验证/1.1.10/atomic.md`。未改 `include/cxx14/detail/platform/**`（`attributes.hpp` 只读）、`include/cxx14/detail/atomic/**`、其它模块头、CMake、`docs/验证/1.1.10/README.md`；未 commit/未切分支/未 push。
- **基准口径**：GCC 6.4 唯一统一参考：`include/c++/6/atomic`（bool `:58-68`、泛型 `:165-189`、`T*` `:324-334`、整型 `:514-` 起）；`include/c++/6/bits/atomic_base.h`（`atomic_flag :160-170`、`__atomic_base :238-253`、`__atomic_base<_PTp*> :565-584`）；C++14 标准条款 [atomics.types.generic]/3、[atomics.flag]/3、[atomics.types.operations]。宿主 std（libstdc++ 15）仅作标准强制可观察语义对照。
- **基线测试**（改动前，取自 1.1.9 报告）：cxx14 7 TU/25 TEST、unit 14 TU/75 TEST、负向 24/24、A/B 接口契约行 27 条 + B 边界 18 条、标记 73 个/15 文件、纯度 16 项 PASS；本轮改动后全部重跑（见 §7）。

## 2. 审计：类型 / 成员 / 模板属性

### 2.1 方法与原始证据（全部本机真实执行）

1. **公开头结构扫描**：`wc -l include/cxx14/atomic/atomic.hpp` → 2781（改动后）；唯一公开命名空间 `cxx14`；无匿名命名空间、`extern "C"`、`extern template`、显式实例化、`friend` 注入、命名空间级 `static` 函数/变量、`final` 类、虚函数/虚基类、公开静态数据成员、变量模板、`alignas`（除原子实现内部对齐需求由基类/特化天然提供，见 §2.1-3）；`using` 声明（`atomic_contract`/`atomic_futex` 尾部与既有 `detail` 引入）为 1.1.9 已审口径；默认实参仅 futex 模板（`0x80000000`，既有 B 边界）。
2. **类型/成员清单**：公开 17 型 = `atomic_flag`（`atomic.hpp:1250` 起，继承 `CXX14_ATOMIC_FLAG_BASE` `:1232`）、`atomic<bool>`（`:1731`）、`atomic<T>` 整型特化 12（`char/signed char/unsigned char/short/unsigned short/int/unsigned int/long/unsigned long/long long/unsigned long long/wchar_t`）、`atomic<T*>`（泛型偏特化，含 `const T*` 等）；泛型 `atomic<T>` 仅声明不定义（C6，用户类型拒绝，负向 #1/#2）；公开兼容基类 `CXX14_ATOMIC_BASE<T>`（整型/指针特化）与 `CXX14_ATOMIC_FLAG_BASE`（A2/A27/A28，非 C++14 标准面，1.1.6–1.1.9 既有口径保留）；内部实现基类 `CXX14_ATOMIC_BASE` 与 `atomic_flag` 的 `_M_i`/`_M_base`/`_M_b` 成员布局见 1.1.5/1.1.6 报告（不回退）。
3. **数据成员/访问控制/对齐核对**：
   - `atomic_flag`：`CXX14_ATOMIC_FLAG_BASE` 单成员 `_M_i`（`CXX14_ATOMIC_FLAG_DATA_TYPE`）；`atomic<bool>`：`private: CXX14_ATOMIC_BASE<bool> _M_base;`；`atomic<T*>`：`private: CXX14_ATOMIC_BASE<T*> _M_b;`；整型特化继承 `public CXX14_ATOMIC_BASE<T>`（13 条公开非虚继承边，1.1.7 已核）。成员访问控制：lock guard `_M_lock` 私有、`spinlock` 保护成员；公开型无 over-aligned 成员、无 `alignas`；尺寸/对齐与 GCC 6.4/宿主 std 一致（flag 1/1、bool 1/1、int 4/4、long long 8/8、T* 8/8、const int* 8/8；B11 既有对齐上下界由负向 #19/#20 锁定）。
4. **类型属性探针（对拍 GCC 6.4 头；`/home/wpx/桌面/tmp/cxx14-110-audit-atomic-w118b6/`：`forms.hpp`、`traits.cpp`；输出 `ours_g.txt`/`ours_clang.txt`/`ours_before.txt`/`g64_g.txt`/`host_g.txt`）**：
   - 18 形态（17 型 + `CXX14_ATOMIC_BASE<int>`/`<int*>`/`CXX14_ATOMIC_FLAG_BASE` 等基类/兼容设施）逐字段输出：`is_trivially_copyable`/`is_trivially_default_constructible`/`is_trivial`/`is_standard_layout`/`is_pod`/`is_literal_type`/`is_empty`/`is_final`/`is_polymorphic`/`is_abstract`/`has_virtual_destructor`/`is_aggregate`（`-std=c++17` 探针）/尺寸/对齐/可拷贝移动/默认构造与析构 `noexcept` 等。
   - **修复前**（旧头副本 `oldinc/`，由 `atomic.hpp.orig`（HEAD 版本）还原）：17 型 `trivially_copyable`=0（私有未定义），`!is_copy_constructible`/`!is_copy_assignable`；其余同下。
   - **修复后 vs GCC 6.4（`g++ -std=c++14 -nostdinc++ -isystem third_party/gcc-6.4/include/c++/6 -isystem third_party/gcc-6.4/include/aarch64-linux-gnu/c++/6` 编译同一 `traits.cpp`）**：逐字段仅以下差异——17 型 `triv=0`（GCC 6.4=1）、`tdc=0`（GCC 6.4=1）；`atomic_flag` 另 `lit=0`（GCC 6.4=1、宿主 std=1），其余 16 型 `lit=1`（GCC 6.4/宿主 std=1）；其余字段全部一致：`sl=1`、`tc=1`、`td=1`、`empty=0`、`final=0`、`poly=0`、`abs=0`、`agg=0`、`noexcept` 默认构造/析构=1、`!is_move_constructible/!is_move_assignable`、`!is_copy_constructible/!is_copy_assignable`、尺寸/对齐一致（GCC 6.4：flag 1/1、bool 1/1、int 4/4、long long 8/8、int* 8/8、const int* 8/8）。
   - **宿主 std 对照**：`std::atomic<T>` 17 型 `triv=1/tc=1/tdc=1/lit=1`（flag 亦 `lit=1`，因 `constexpr atomic_flag(bool)` 扩展 + `= default` 构造）；我方 `triv`/`tc` 修后已对齐，`tdc`/`lit(flag)` 为 B14 边界。
   - **验证 `= delete` 语义探针**：`p0probe.cpp`（修复后）确认 `std::is_copy_constructible`/`is_copy_assignable` 假、`is_trivially_copyable` 真、`atomic<int> b(a)`/`a = b` 编译错误原因含 deleted（见 §3）；C++98 模式下 `p0probe98` 仍报 private（错误形态不回退）。
5. **aggregate / 成员属性 / 模板维度**：`-std=c++17` 下 `__is_aggregate` 探针 17 型均 0（含 `atomic_flag`、`atomic<bool>`、整型/指针特化），GCC 6.4 同 0（C++14 无 `is_aggregate` trait，不作 C++14 契约）；`CXX14_ATOMIC_BASE<T>`/`CXX14_ATOMIC_FLAG_BASE` 为聚合体（POD 兼容基类，GCC 6.4 同）；`atomic_flag` 默认构造 `CXX14_DETAIL_NOEXCEPT` 且用户提供（非平凡），`atomic<bool>`/整型/指针特化默认构造 `CXX14_DETAIL_CONSTEXPR` + 值初始化 `_M_base`/`_M_b`（B1）；`atomic_flag` 拷贝封印 3 处、`CXX14_ATOMIC_BASE` 两特化各 3 处、`atomic<bool>`/整型/指针特化各 3 处（合计 17 处宏展开）；`atomic_flag`/各特化成员函数 `noexcept` 口径 1.1.5 已审、本轮未改。
6. **成员级 `final`/多态**：全部 17 型 + 公开基类 + `spinlock`/`CXX14_ATOMIC_LOCK_GUARD` `is_final=0`/`is_polymorphic=0`/`has_virtual_destructor=0`/`is_abstract=0`，与 1.1.7 及 GCC 6.4/宿主 std 一致（不回退）；无公开 `final` 类、无虚函数/虚基类、无 `override` 使用点。

### 2.2 逐项结论（对照 1.1.10 审计维度）

| 审计维度 | 结论 | 处置 |
|---|---|---|
| 数据成员属性（访问控制/`mutable`/对齐/`alignas`） | `atomic_flag::_M_i`、`atomic<bool>::_M_base`、`atomic<T*>::_M_b`、整型特化继承基类；无 over-aligned、无 `alignas` 公开面，尺寸/对齐与 GCC 6.4/宿主 std 一致；`spinlock`/lock guard 成员私有（A27/A28 兼容设施） | 无问题；B11 既有负向 #19/#20 保留 |
| trivial / standard-layout / aggregate / literal / `final` / 多态 | 修复后 17 型 `trivially_copyable`=1、`standard-layout`=1、`trivially_destructible`=1、`final`=0、非多态/非抽象、`is_aggregate`=0；`is_trivial`/`is_pod`=0（B14，既有 B1/B2 代价）；`atomic_flag` 非 literal（B14，1.1.6 结论保持）；其余 16 型 literal=1 | P0-1 修 + 正负测试；B14 登记，不回退 1.1.6 |
| 拷贝/移动封印形态（成员级类型属性） | **P0-1**：17 型 + `CXX14_ATOMIC_BASE<T>` 在 C++14 档原私有未定义 → 改 GCC 6.4 原形三连 `= delete`（C++98 档保留私有未定义） | 已修 + 负向 #22–#24 + 既有 #12 |
| 变量模板 | 公开头 0 个变量模板；`std::atomic` 相关仅类模板/别名；不新增 | 无问题 |
| 模板参数/默认实参/SFINAE/偏特化/实例化 | 类模板参数与特化（`bool`/12 整型/`T*`/`atomic_flag` 非模板）为既有接口；默认实参仅 futex 模板（既有 B 边界）；无新增 SFINAE 点；实例化/链接由 1.1.9 2-TU 测试保持 | 无问题；不回退 1.1.9 |
| 公开兼容设施（`CXX14_ATOMIC_BASE`/`CXX14_ATOMIC_FLAG_BASE`/`spinlock`/lock guard/`atomic_contract`） | 非 C++14 标准面（A2/A21/A27–A31，B5）；`CXX14_ATOMIC_BASE` 两特化 3 处封印同步 `= delete`；`spinlock`/`atomic_contract` 布局/成员不变 | 兼容设施封印随 P0-1 同步；结构/语义不变 |
| 既有 B/C/D 结论 | B1/B2（值初始化/flag 清零）、B8（平凡析构）、B11（对齐）、B12/B13（1.1.9）、C6/C7、D1/D2/D3/... | 不回退；新 B14 登记 |

## 3. P0 判定与修复

**P0-1：C++14 档 17 型及公开兼容基类的拷贝封印为「私有未定义」而非 `= delete`，破坏 `is_trivially_copyable` 与标准要求的 deleted 语义。**

- **标准依据**：C++14 [atomics.types.generic]/3："Specializations and instantiations of the `atomic` template shall have a deleted copy constructor, a deleted copy assignment operator, and a `constexpr` value constructor."；[atomics.flag]/3（`atomic_flag`）"shall be standard layout ... deleted copy constructor, deleted copy assignment operator, and a trivial destructor."。GCC 6.4 对位实现：`include/c++/6/atomic:66-68`（bool）、`:187-189`（泛型）、`:332-334`（`T*`）、`:521-523` 等（整型）；`bits/atomic_base.h:164-166`（`atomic_flag`）、`:251-253`（`__atomic_base` 整型）、`:582-584`（`__atomic_base<T*>`），均为三连 `= delete`。
- **缺陷现象**（修复前，g++/clang++ 严格档实测）：
  - `tests/cxx14/atomic/atomic_cxx14_traits_test.cpp` 既有断言/探针：`std::is_trivially_copyable<cxx14::atomic<int>>::value == false`、`is_copy_constructible/assignable == false`（私有未定义在 C++11+ 下不满足 trivially copyable）；与 GCC 6.4/宿主 std 的 `true` 偏离（修复前 `ours_before.txt` 17 型 `tc=0`、`triv=0`）；
  - 错误形态为 `private` 而非 `deleted`：负向原型 `p0probe.cpp`（旧头副本）中 `atomic<int> b(a)` 报 `'cxx14::atomic<int>::atomic(const cxx14::atomic<int>&)' is private within this context`（g++）而非 `use of deleted function`；`atomic<long long>` 同理；
  - 既有 `tests/cxx14/atomic/atomic_cxx14_traits_test.cpp` 未对 `is_trivially_copyable` 作正向断言（仅锁 `!copy_constructible`），故 1.1.6–1.1.9 未暴露；1.1.10 类型属性维度触发。
- **根因**：C++98 目标不支持 `= delete`，历史实现统一用「private 成员声明、不定义」近似不可拷贝；C++11+ 档未按标准切回 `= delete`（1.1.9 审计注记显示多处注释仍写「C++11+ 可换 `= delete`」但未实施）。
- **修复（`include/cxx14/atomic/atomic.hpp`，2769 → 2781 行，+68/−56）**：
  - 新增宏（`:97-106`）：
    ```cpp
    #if CXX14_TT_CXX11
    # define CXX14_DETAIL_ATOMIC_COPY_SEAL(_Type) \
        _Type(const _Type&) = delete; \
        _Type& operator=(const _Type&) = delete; \
        _Type& operator=(const _Type&) volatile = delete
    #else
    # define CXX14_DETAIL_ATOMIC_COPY_SEAL(_Type) \
        _Type(const _Type&); \
        _Type& operator=(const _Type&); \
        _Type& operator=(const _Type&) volatile
    #endif
    ```
    （C++11+ 为 3 条 `= delete`；C++98 为私有未定义声明；宏在文件尾随既有清理区 `#undef`。）
  - 17 处替换：`atomic_flag`（`:1287`）、`CXX14_ATOMIC_BASE` 整型基类（`:1544`）与指针基类（`:1745`）、`atomic<bool>`（`:1831`）、整型/指针特化（`:1989`、`:2019`、`:2050`、`:2081`、`:2112`、`:2143`、`:2174`、`:2205`、`:2236`、`:2267`、`:2300`、`:2332`、`:2363`），均保留原有 `private:` 区与 `// C++98 ...` 说明；POD 兼容基类 `CXX14_ATOMIC_FLAG_BASE` 与 `spinlock`/`atomic_contract` 不涉及拷贝封印，未改。
  - C++98 档展开与修改前完全等价（私有未定义），负向 #12 继续按 private 错误形态锁定；C++11+ 档 `= delete` 仍为公开可见的删除声明（保持原有 `private:` 位置：`= delete` 可声明于任意访问区，GCC 6.4 亦在 `private:`/公有区混排，语义等价；错误信息均为 deleted）。
  - 同步顶部注释（`:70-73`）与各封印处注释（不再声称「C++11+ 可换 `= delete`」）。
- **修复后行为**（实测）：
  - `is_trivially_copyable` 17 型全部 `true`；`is_copy_constructible`/`is_copy_assignable`/`is_move_constructible`/`is_move_assignable` 全部 `false`；`is_nothrow_copy_constructible`=false；`is_trivially_destructible`=true；`is_standard_layout`=true；
  - 错误形态 deleted：g++ `use of deleted function 'cxx14::atomic<int>::atomic(const cxx14::atomic<int>&)'` / `... operator=(const cxx14::atomic<int>&)`，clang++ `call to deleted constructor of 'cxx14::atomic<int>'` / `overload resolution selected deleted operator '='`；`atomic_flag` 同形；
  - 值赋值/`operator=` 重载、`++/--` 返回语义、`atomic_contract` 兼容设施、C++98 私有封印不变（既有 unit 14 TU/75 TEST、cxx14 其余 6 目标全过）。
- **负向锁定**：#22 `neg_cxx14_atomic_copy_ctor_deleted.cpp`、#23 `neg_cxx14_atomic_copy_assign_deleted.cpp`、#24 `neg_cxx14_atomic_flag_copy_ctor_deleted.cpp`（均 `NEG-STD: c++14` + `NEG-EXPECT` 含 deleted + `NEG-LINE` 精确到调用行；g++/clang++ 均按期望编译失败；修复前旧头下错误为 private 而非 deleted，用例设计上同时要求 deleted 形态）。
- **P0-2 撤回记录**：初版曾将 `atomic_flag()` 改为 `CXX14_DETAIL_CONSTEXPR` 以对齐 `is_literal_type<atomic_flag>`；核查 [atomics.flag]/3 仅要求 standard-layout/trivial default ctor/deleted copy/trivial dtor（未要求 literal）、GCC 6.4 的 literal 来源于公开扩展 `constexpr atomic_flag(bool)`（`bits/atomic_base.h:169-171`，供 `ATOMIC_FLAG_INIT`）而本库 1.1.6 已登记不提供该扩展（D2/D3）且明确「C++14 不要求 `atomic_flag()` constexpr，保持不加」，故撤回该改动并归 B14，避免回退 1.1.6 结论。

## 4. 测试变更

### 4.1 新增 C++14 用例

- `tests/cxx14/atomic/atomic_cxx14_type_attrs_test.cpp`（304 行；4 TEST；77 处静态断言 + 25 处 `EXPECT_*`/`ASSERT_*`；`// CONTRACT: atomic:A34, atomic:B14`；只 include `<cxx14/atomic/atomic.hpp>` + 标准 oracle 头 + gtest，不引用内部名/无平台宏/无 `#if`/无跳过断言）：
  - `AtomicCxx14TypeAttrs.DefaultValueInitAndClearBoundary`：`atomic_form_parity<Cx, Std, IsFlag>` 对 17 型与宿主 `std::atomic` 逐值对拍 `is_trivially_copyable`（真）、`is_standard_layout`（真）、`is_trivially_destructible`（真）、`!is_copy_constructible/!is_copy_assignable/!is_move_constructible/!is_move_assignable`、`is_empty`（假）、`is_polymorphic`（假）、`is_nothrow_default_constructible`/`is_nothrow_destructible`（真）、`is_trivially_default_constructible`（本库 false、std true 的 B14 锁定）与尺寸/对齐；运行时默认值初始化清零 + `atomic_flag` 默认 clear、状态机。
  - `AtomicCxx14TypeAttrs.AtomicFlagDefaultAndLiteralBoundary`：`atomic_literal_parity` 对 16 型 `is_literal_type`=true 与 std 对拍；`atomic_flag` 锁 `!is_literal_type`（B14）并做 `clear`/`test_and_set` 值语义；标志默认构造清零边界（`_M_i` 值初始化 `= { }`）。
  - `AtomicCxx14TypeAttrs.NonCopyableValueAssignmentStillWorks`：17 型 `is_trivially_copyable`=true 与 `!is_copy_*`/`!is_move_*`/`is_nothrow_copy_constructible`=false 静态矩阵；值赋值 `operator=`、`++`/`--` 返回值（`a=7`、`++a`/`a++`=6 等）与 std 对拍；`CXX14_ATOMIC_BASE<int>` 赋值/读取可用。
  - `AtomicCxx14TypeAttrs.CompatBaseDefaultValueInitBoundary`：`CXX14_ATOMIC_BASE<int>`/`<int*>` 默认值初始化/清零/布局/非 trivial 边界（B14），不判兼容设施为 C++14 标准面（A2/A27/A28 既有）。
- 说明：既有 `atomic_cxx14_traits_test.cpp` 已断言 `!is_copy_constructible` 等；本轮新增 `is_trivially_copyable` 正向与 deleted 错误形态锁定；不修改既有断言、不回退 B 类口径。

### 4.2 新增 C++98 用例

- 无新增；既有 unit 14 TU/75 TEST（含 `atomic_flag`/`atomic_types`/`atomic_compatibility`/`atomic_ref_boundary`/`special_members`/`virtual_final` 等）全部复跑 PASS，确认 C++98 档私有封印与行为不变。

### 4.3 负向用例

- 新增 3 条（`tests/negative/atomic/`，负向总数 24 → 27）：
  - `neg_cxx14_atomic_copy_ctor_deleted.cpp`（`NEG-STD: c++14`；`NEG-EXPECT: (use of deleted function|call to deleted constructor|deleted|no matching constructor|no match for)`；`NEG-LINE` 指向 `cxx14::atomic<int> b(a);`）；
  - `neg_cxx14_atomic_copy_assign_deleted.cpp`（`NEG-STD: c++14`；`NEG-EXPECT: (use of deleted function|overload resolution selected deleted operator|deleted|no match for|no viable overloaded)`；`NEG-LINE` 指向 `a = b;`）；
  - `neg_cxx14_atomic_flag_copy_ctor_deleted.cpp`（`NEG-STD: c++14`；`NEG-EXPECT` 同 #22；`NEG-LINE` 指向 `cxx14::atomic_flag b(a);`）。
- 实测：`run_negative_tests.py --module atomic --cxx {g++,clang++}` 27/27 PASS（两编译器；3 条新用例错误原因均为 deleted，g++ `use of deleted function ...` / clang++ `call to deleted constructor ...`、`overload resolution selected deleted operator`）；旧头副本下 #22 报 private 而非 deleted 的门禁判别见 `p0probe` 原型与 runner 输出。

### 4.4 契约标记

- 新增 1 个 `// CONTRACT` 标记（`atomic_cxx14_type_attrs_test.cpp:35` → `atomic:A34, atomic:B14`）；标记总数 73 → **74 个/16 文件**；标记均指向真实 A/B 行（契约对账 5/5 PASS，无幽灵标记、格式合法、所在文件含 TEST）。

## 5. P1 / B 类边界与 C 类（登记，不改）

- **新增 B 行 1 项（§1.13 B14）**：默认构造值初始化 / `atomic_flag` literal 边界：
  1. 17 型默认构造为用户提供的显式值初始化（A11/B1、A16/B2）：`is_trivially_default_constructible`/`is_trivial`/`is_pod`=false（GCC 6.4 经 `= default` 简单默认构造为 true、宿主 std 同）——既有 B1/B2 代价，1.1.6–1.1.9 不回退；
  2. `atomic_flag`：默认构造非 constexpr、且不提供 `constexpr atomic_flag(bool)` 扩展/`ATOMIC_FLAG_INIT`（D2/D3、1.1.6 结论）→ `is_literal_type`=false（GCC 6.4/宿主 std=true）；其余 16 型经 constexpr 值构造为 literal=1、与 std 一致；
  3. `CXX14_ATOMIC_BASE<T>` 显式值初始化非 trivial/POD（非标准兼容设施，A2/A27/A28）；
  4. `is_aggregate`（C++17 探针）17 型均 0、与 GCC 6.4 同；C++14 目标无 `is_aggregate` trait，不承诺。
- **既有 B/C/D 保持**：B1/B2（默认零初始化 / flag 默认 clear）、B8（trivially destructible）、B11（对齐上下界）、B12/B13（1.1.9 声明/链接边界）；C6（泛型不提供）、C7（char16_t/char32_t 特化不提供）、C/D 其余见 §1.9 与 1.1.5–1.1.9 报告。`is_final` 为 C 类不提供（1.1.7）。
- **未改**：`include/cxx14/detail/atomic/**`（`atomic_futex.hpp:63` 全局 `__cxx14_futex_ll` 属 1.1.9 B13 跨模块遗留，本轮只读复核，不改）；`spinlock`/`CXX14_ATOMIC_LOCK_GUARD`/`atomic_contract` 非 C++14 公开兼容设施不改；`atomic_futex` 模板默认实参不改；`attributes.hpp` 只读。

## 6. P2 与契约/报告同步

- **契约 `docs/test-contract/atomic.md`**（370 → 414 行）：
  - §0：公开头 2781 行、cxx14 8 TU/29 TEST、负向 27、完成状态 1.1.10 快照（§1 57 行 = A34/B11/C8/D4，不含兼容 52 行 = A29/B11/C8/D4；§1.11 B12–B13 + §1.13 B14 共 3 行边界，逻辑合计 60 行）；新增 1.1.10 变更行；计数段同步；
  - §1.1：A1/A16 边界注「C++14 档 `= delete`、C++98 档私有未定义；见 A34」；D5 注 C++98 形态与 C++14 A34；
  - 新增 §1.12（A34：17 型 + 公开兼容基类不可拷贝、GCC 6.4 三连 `= delete` 对照、17 处封印、负向 #22–#24、4 TEST 引用与 B14 边界）与 §1.13（B14 行，表头「契约点」）；
  - §3：负向清单 24 → 27 条，新增 #22–#24（`NEG-STD: c++14`，deleted 错误形态）；§7：清单更新（57/60 行计数、8 TU/29 TEST、负向 27、21 项 ctest、1.1.10 复核项）；
  - 文末新增「1.1.10 类型 / 成员 / 模板属性审查（w118b-6，task-247）」节（P0/P1/P2、证据、验证、未执行、风险）。
- **报告**：本文件 `docs/验证/1.1.10/atomic.md`（9 节 + 附录）。
- **`docs/验证/1.1.10/README.md`**：模块表由 T1/lead 维护，本轮未改（写域外）；atomic 行待 T1 按本报告更新为完成。
- **报告对账**：`docs/验证/1.1.9/atomic.md` 保留不修改（历史记录）；本轮记录见本文件与契约 §1.1.10 节。

## 7. 验证命令与结果（真实执行）

环境：Linux 宿主机，g++ 15.2.0（`/usr/bin/g++`）、clang++ 22.1.2；仓库 `/home/wpx/桌面/tmp/cxx14-111-base`（HEAD `c64f4bf7`）；独立路径 `/home/wpx/桌面/tmp/cxx14-110-audit-atomic-w118b6`（探针/gtest 静态库/严格档二进制）与 `/home/wpx/桌面/tmp/cxx14-1110-build-w118b6-atomic`（CMake/Ninja）。所有构建经 `flock /home/wpx/桌面/tmp/cxx14-build.lock` 且 `-j2` 串行。

| 项 | 命令 | 结果 |
|---|---|---|
| 严格档直编+运行 | `/home/wpx/桌面/tmp/cxx14-110-audit-atomic-w118b6/run_strict.sh`（日志 `run_strict.log`/`run_strict2.log`）：cxx14 TU `-std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -pthread -Iinclude -Itests -isystem third_party/googletest/include` + gtest 静态库；unit TU `-std=c++98` 同严格档；g++/clang++ | **42/42 PASS**（7 个 cxx14 目标/8 TU/29 TEST + 14 个 unit TU/75 TEST，两编译器；0 告警）；注释修订后新测试单独重编 g++/clang++ rc=0、`4 tests ... [ PASSED ] 4 tests` |
| 负向（g++） | `python3 tools/run_negative_tests.py --repo . --module atomic --cxx g++` | **27/27 PASS**（`/home/wpx/桌面/tmp/cxx14-1110-atomic-neg-gcc.log`） |
| 负向（clang++） | `python3 tools/run_negative_tests.py --repo . --module atomic --cxx clang++` | **27/27 PASS**（`/home/wpx/桌面/tmp/cxx14-1110-atomic-neg-clang.log`） |
| 契约 | `python3 tools/check_contract_refs.py --repo . --module atomic` | **5/5 PASS**（A/B 接口契约行 28 条、B 边界行 19 条、标记 74 个/16 文件、无幽灵标记） |
| 纯度 | `python3 tools/test_purity.py --repo . --module atomic --gate` | **16/16 PASS**（R1–R16=0） |
| 测试包含 | `python3 tools/check_test_includes.py --repo .` | **PASS**（1622 条 cxx14 include、0 条 detail/细粒度） |
| 许可 | `python3 tools/check_license_headers.py --repo .` | total=1305 derived=68 self=1237 **bad=0** |
| 层叠 | `python3 tools/layer_guard.py --repo . --gate` | **PASS**（头 162、include 边 654、违规 0、悬空 0） |
| 平台边界 | `python3 tools/platform_guard.py --repo . --gate` | **10/10 PASS**（FAIL 0；含既存 R9 警告级提示 3 处非本模块） |
| 布局 | `python3 tools/check_layout.py --repo .` | 仅 1 项既存违规 `src/libs.cpp <- <cxx14/functional/bind.hpp>`（非本模块改动，1.1.9 已记录） |
| 独立 CMake/Ninja | `cmake -S . -B /home/wpx/桌面/tmp/cxx14-1110-build-w118b6-atomic -G Ninja -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON`；`ninja -j2` 21 个 atomic 目标；`ctest -R "cxx14_test_(cxx14_atomic|unit_atomic)" --output-on-failure -j2` | configure rc=0；build rc=0（49 步）；**100% tests passed, 0 failed out of 21**（unit 14 + cxx14 7；标签 `cxx14_module_atomic` 21、`cxx14_std14` 7）；编辑后增量重建 + ctest 复跑仍 21/21 |
| 负向/旧头对照探针 | `p0probe.cpp`（旧头副本 `oldinc/` vs 新头）、`traits.cpp`、`forms.hpp`、`baseprobe.cpp`、`basert.cpp`、`p0probe98.cpp` | 旧头：17 型 `tc=0`、copy 错误 private；新头：17 型 `tc=1`、copy 错误 deleted/`use of deleted function`；C++98 档新旧头一致（private 未定义） |
| GCC 6.4 探针对拍 | `g++ -std=c++14 -nostdinc++ -isystem third_party/gcc-6.4/include/c++/6 -isystem third_party/gcc-6.4/include/aarch64-linux-gnu/c++/6 traits.cpp`（+`-std=c++17` 聚合探针） | 修后 vs GCC 6.4 仅 `triv`(17)/`tdc`(17)/`lit`(flag) 差异（B14）；其余字段（含尺寸/对齐/noexcept/standard-layout/非多态/非 final/聚合性）一致 |
| 空白检查 | `git diff --check` | rc=0 |

> 说明：严格档 42/42 为两编译器合计（每编译器 7 个 cxx14 测试目标 + 14 个 unit 测试目标 = 21 个 TU/TEST 二进制；cxx14 共 8 个 TU，其中 linkage 目标含 `_tu2.cpp` 共 8 TU/29 TEST）。`ctest` 的 21 个测试 = unit 14 + cxx14 7 个目标（其中 `atomic_cxx14_linkage_test` 为 2-TU 目标）。

## 8. 跨模块风险与遗留

- **共享头并发**：本模块严格档/ctest 结果基于快照 HEAD `c64f4bf7` 的工作树；工作树同时含其它 1.1.10 worker 的改动（`concurrency/mutex.hpp`、`functional/function.hpp`/`mem_fn.hpp`/`reference_wrapper.hpp`、`detail/container/adaptor_ctor_pass.hpp`/`pair.hpp`、`detail/memory/uses_allocator.hpp`、`iterator/iterator.hpp`、`move/move.hpp`、`tuple/tuple.hpp`、`type_traits` 测试/契约等），本模块未改这些文件；若他模块后续改动引入问题，与本模块无关。
- **未越界**：未改 `include/cxx14/detail/platform/**`（含 `attributes.hpp`）、`include/cxx14/detail/atomic/**`、其它模块头、`docs/验证/1.1.10/README.md`、CMake；未 commit/未切分支/未 push。
- **遗留观察（非本模块缺陷）**：
  1. B14：若后续版本承诺 `is_trivial`/`is_pod` 或 `atomic_flag` literal 与 GCC 6.4 对齐，需要把 17 型默认构造改 `= default` 并补 `constexpr atomic_flag(bool)`/ATOMIC_FLAG_INIT 扩展——会回退 1.1.6 B1/B2/D2/D3 口径，需 lead 决策；
  2. 既有 `sync`/`lock` 后端 `constexpr` 用例异常（sync rc=139；lock/force_lock 1 PASS/1 FAIL，1.1.8 已登记）与 B13 全局 `__cxx14_futex_ll`（1.1.9 B 边界）不在本轮范围，未复跑三后端矩阵（1.1.9 报告结论保留）；
  3. `platform_guard` 3 处既存 R9 警告级提示与 `check_layout` 1 项既存违规（`functional/bind.hpp`，lead 写域）非本模块改动。
- **任务队列**：完成后按 lead 指示 `team_task_list(status=pending, ready=true)` 领下一个 ready 未归属的 1.1.10 模块任务（一次一个），并回报本任务结果。

## 9. 未执行声明与结论

- **未执行**：
  1. 三机真实环境（Win11/MSVC x64/x86、macOS clang、CentOS 6 GCC 4.8）编译/运行/ctest——本轮本机简单验证，按 `docs/验证/1.1.10/README.md` 口径到 tag 前三机 8 配置验证；
  2. GCC 6.4 实机编译/运行——仅源码对照 + 本机 g++ 以 `-nostdinc++ -isystem third_party/gcc-6.4/include/c++/6` 编 GCC 6.4 头探针对拍；
  3. 全量 `ctest`（仅 atomic 21 项；全仓 400+ 目标由 lead 集成轮/并发 worker 验证）；
  4. 覆盖率门禁（`coverage_report.py`）、mutation、TSan/UBSan/ASan、`-m32` 矩阵——本轮无新增库接口、仅封印形态与类型属性修正，未复跑（1.1.8/1.1.9 既有矩阵结论保留）；
  5. 三后端/回退矩阵（`-DCXX14_FORCE_SYNC_BACKEND`/lock/`-DCXX14_HAS_ATOMIC_BUILTINS=0`）本模块本轮未复跑（1.1.9 报告 24/24 负向与 25 TEST 矩阵保留；本轮负向默认配置 27/27 已跑）；
  6. MSVC 本地编译（`CXX14_TT_CXX11` 为平台层宏，测试不直接使用；MSVC 分支静态核对为 GCC 6.4 同形 `= delete`，未实机跑）。
- **结论**：1.1.10 atomic 模块类型/成员/模板属性审计完成；P0-1 已修（C++14 档 17 型 + 公开兼容基类拷贝封印恢复 GCC 6.4 原形三连 `= delete`，`is_trivially_copyable` 恢复为真、错误形态 deleted；C++98 档私有未定义保留），由 C++14 类型属性用例（4 TEST）与 3 条 C++14 负向 + 既有 24 条负向锁定；B14（默认构造值初始化 trivial/POD 与 `atomic_flag` literal 边界）如实登记、1.1.6–1.1.9 结论不回退；契约（2781 行/28 行 A/B/19 B 边界/27 负向/74 标记）与本报告同步；严格档 42/42、负向 27/27 ×2、契约 5/5、纯度 16/16、许可 bad=0、测试包含/层叠/平台门禁 PASS、独立 ctest 21/21、GCC 6.4 探针对拍通过；无遗留 P0/P1 阻塞。
