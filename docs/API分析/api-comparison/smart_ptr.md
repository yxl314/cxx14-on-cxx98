# smart_ptr API 对照表（1.0.6）

> **口径**：本表按 **1.0.5 API 分类口径**展开（全局 A/B/C/D = **1482 / 1570 / 297 / 652 = 4001**）；本模块
> **A 44 / B 71 / C 12 / D 30 = 157**（runtime 五模块合计 A 439 / B 502 / C 134 / D 127 = 1202）。
> 分类以 1.0.3 冻结 `classification/runtime.csv` 为唯一行集；1.0.5 的 B→A 升级 1 行在 `error`，不在本模块，
> 故本模块 1.0.5 与 1.0.3 修正后计数一致。**本表不在 1.0.6 重新分类**。
> 输入：[classification/runtime.csv](../api-surface/classification/runtime.csv)、[classification-1.0.5.md](../api-surface/classification-1.0.5.md)、
> [b-actions/runtime.csv](../api-surface/b-actions/runtime.csv)、[diff/differences.csv](../api-surface/diff/differences.csv)、
> [reference/smart_ptr.md](../api-surface/reference/smart_ptr.md)、[target/smart_ptr.md](../api-surface/target/smart_ptr.md)、[smart_ptr 契约](../../test-contract/smart_ptr.md)。

## 0. 模块范围与公开头

| 项 | 内容 |
|---|---|
| 模块 | `smart_ptr` —— `unique_ptr`/`shared_ptr`/`weak_ptr`/`enable_shared_from_this`/控制块/删除器/工厂/C++98 `tag<T>` 移动载体 + safe-bool |
| 公开头 | `include/cxx14/smart_ptr/smart_ptr.hpp`（30 行）、`shared_ptr.hpp`（944）、`shared_ptr_atomic.hpp`（317）、`shared_ptr_base.hpp`（2270）、`unique_ptr.hpp`（**1341**）；共 **5** 个公开头、**4902** 行（`wc -l`，不含 `detail/smart_ptr/`）；聚合入口 `#include <cxx14/smart_ptr/smart_ptr.hpp>` |
| 目标公开面 | `unique_ptr<T>`/`unique_ptr<T[]>`/`default_delete`（实体在 memory 模块）/`make_unique`；`shared_ptr`/`weak_ptr`/`bad_weak_ptr`/`enable_shared_from_this`/`owner_less`/`owner_before`/`get_deleter`/cast 族/`make_shared`/`allocate_shared`/`hash`/`less`/自由 `swap`；`shared_ptr` 原子自由函数（非 `_explicit` 形态）；`allocator`/`allocator_traits` 顶层 `using` |
| 参考实现 | GCC 6.4 libstdc++ C++14：`third_party/gcc-6.4/include/c++/6/bits/{unique_ptr,shared_ptr,shared_ptr_base,shared_ptr_atomic}.h`、`backward/auto_ptr.h`（reference.csv 行数 236） |
| 标准条款 | C++14 **[unique.ptr]** 20.9（`.single`/`.dltr`/`.single.ctor`/`.single.asgn`/`.runtime`/`.create`）、**[util.smartptr.shared]** 20.10（`.const`/`.create`/`.cmp`/`.atomic`）、**[util.smartptr.weak]**、**[util.smartptr.hash]**、**[depr.auto.ptr]**（C++11 废弃/C++17 移除，D）、**[allocator.requirements]**/**[allocator.traits]** |
| 差异行 | 本模块 157 行（reference_only 53 / target_only 52 / signature_mismatch 51 / kind_mismatch 1） |
| 实现状态 | 1.0.4/1.0.5：**无 A 实现动作**（A 44 行全部「已等价/表示差异/跨模块同实体」）；1.0.5 的 71 行 B 全部「保留 B」（[b-actions/runtime.md](../api-surface/b-actions/runtime.md) §4.5，契约 §9）。1.0.3 prune 已把 `cxx14::nullptr_t` 收进 `detail::smart_ptr::nullptr_t`（L10）、`unique_ptr_detail` 移入 `detail::smart_ptr`（L6） |
| 契约 | [docs/test-contract/smart_ptr.md](../../test-contract/smart_ptr.md)（契约行 47：A 8 / B 39 / C 0 / D 0；U1–U18 / S1–S21；契约计数与本表差分行数不同口径） |
| 测试 | `tests/unit/smart_ptr/`（11 TU / 119 TEST + 4 回归 TU）、`tests/negative/smart_ptr/`（24 条负向，含 1.0.5 新增 2 条 9 元拒绝）、跨模块 `tests/integration/daily_resource_pool_test.cpp`、`xintegration_move_chain_test.cpp` |

### 0.1 本模块统计与 1.0.5 口径对齐

| 指标 | 数值 | 说明 |
|---|---:|---|
| A 语义等价 | **44** | 表示差异 16 + `default_delete` 跨模块同实体 8 + `noexcept`/SFINAE 7 + `get_deleter` 拼写 4 + 拷贝封印 3 + `owner_before` 2 + 分配器 `using` 2 + 其他 2 |
| B 可复现边界 | **71** | 工厂 arity 36 + tag 移动 31 + 安全 bool 4 |
| C 不可诚实模拟 | **12** | `shared_ptr` 原子函数 `_explicit`/`memory_order` 形态 10 + `unique_ptr(nullptr_t)` 构造 2 |
| D 废弃/政策不提供 | **30** | `auto_ptr` 全族 21 + auto_ptr 互操作 3 + `cxx14::get` 内部 helper 2 + `unique_ptr_detail` 2 + 特性宏 1 + `cxx14::nullptr_t` 1 |
| 合计 | **157** | A+B+C+D = 44+71+12+30 = 157（严格闭合） |
| inherited / delta | **16 / 141** | A 0/44、B 0/71、C 0/12、D 16/14；inherited 16 全部是 `auto_ptr` 族中 C++98 已有实体（D1） |

## 1. A/B/C/D 分类表

> 列约定：「行数」= 差异行数；「数据行/差异行」= `classification/runtime.csv` 数据行 / `diff/differences.csv` 行号；同族 `reason`/`action` 一致。
> 本模块 A/B 行交错（表示差异/tag 载体重载共享大量重载组），按成因族归并、标注行段；逐行证据在 `runtime.csv` 的 `evidence` 列。

### 1.1 A 类（44 行，语义等价）

| 族 | 行数 | 数据行 / 差异行 | 标准条款 | 目标状态 | 边界 / 证据 | 契约/测试锚点 |
|---|---:|---|---|---|---|---|
| A1 `noexcept`/`= default`/constexpr/tag 载体等表示差异 | 16 | 1127–1130,1133–1134,1136–1137,1148,1156–1157,1160–1161,1166,1176–1177 / 3741–3744,3747–3748,3750–3751,3762,3770–3771,3774–3775,3780,3790–3791 | C++14 [unique.ptr]/[util.smartptr]；契约 U1–U18/S1–S21 | 已等价（无动作） | `noexcept`→`throw()`、`= default`/constexpr、tag 载体（tag 移动本身另列 B 行）等 C++98 表示差异；源级语义等价。证据：ref `constexpr shared_ptr() noexcept : __shared_ptr<_Tp>() { }` vs 目标 `shared_ptr()` | 契约 U1–U18/S1–S21；`unit/smart_ptr/shared_ptr_test.cpp:TEST(SharedPtr, default_construct)`、`UniquePtr, default_construct` |
| A2 `default_delete<T>`/`default_delete<T[]>` 族（跨 memory 模块同实体） | 8 | 518,521,526–527,550–552,563 / 1091,1094,1099–1100,1123–1125,1136 | C++14 [unique.ptr.dltr]；契约 U15 | 已等价（无动作；实体 owner = memory 模块） | 唯一实体在 `include/cxx14/smart_ptr/detail/default_delete.hpp`，memory 模块公开头仅 `using detail::memory::default_delete` 转发（1.0.5 已把 memory 侧同实体 1 行升 A）；reference 归 smart_ptr 模块，本库归属/提取口径不同 | 契约 U15（契约记 B，分类判 A，待统一）；`unit/smart_ptr/unique_ptr_array_test.cpp:TEST(UniquePtrArray, default_delete_single_and_array)`；`unit/memory/memory_smoke_test.cpp` |
| A3 `noexcept`/`constexpr`/SFINAE 哑形参（`reset`/`hash`/`get`） | 7 | 1153,1163–1165,1167–1168,1173 / 3767,3777–3779,3781–3782,3787 | C++14 [util.smartptr.hash]/[unique.ptr.single.observers]/[unique.ptr.single.modifiers]；契约 U8–U10/S21 | 已等价（无动作） | `reset` 的 `enable_if` 哑形参、`hash::operator()` 的 `noexcept`、`get`/`hash` 按 stored pointer 求值；SFINAE 接受集合一致 | 契约 U8–U10/S21；`unit/smart_ptr/unique_ptr_test.cpp:TEST(UniquePtr, release_reset_swap)`、`shared_ptr_order_test`/`SharedPtrOrder, hash_uses_stored_pointer` |
| A4 `get_deleter()` 返回类型拼写（引用折叠的 C++98 表达） | 4 | 1169–1172 / 3783–3786 | C++14 [unique.ptr.single.observers]/5；契约 U10/U18 | 已等价（无动作） | reference `const deleter_type& get_deleter() const noexcept` vs 目标 `add_lvalue_reference<deleter_type>::type` / `detail::smart_ptr::_Const_deleter_ref<…>`：C++11 引用折叠的 C++98 等价表达，语义等价 | 契约 U10/U18（契约记 B，分类判 A，待统一）；`unit/smart_ptr/unique_ptr_test.cpp:TEST(UniquePtr, get_deleter)`、`UniquePtrArray, pointer_with_deleter_and_get_deleter` |
| A5 拷贝封印（`= delete`→私有未定义声明） | 3 | 1132,1135,1174 / 3746,3749,3788 | C++14 [unique.ptr] 不可拷贝约束；契约 U1–U2/S1–S2 | 已等价（无动作） | 两者都使拷贝用法编译期拒绝；`unique_ptr(const unique_ptr&) = delete` vs 目标私有声明/tag 构造（tag 移动另列 B） | 契约 U1–U2/S1–S2；负向 `neg_unique_ptr_copy_ctor.cpp`、`neg_unique_ptr_copy_assign.cpp` |
| A6 `shared_ptr`/`weak_ptr::owner_before` 成员模板 | 2 | 959–960 / 2676–2677 | C++14 [util.smartptr.shared.cmp]；契约 S10 | 已等价（reference 漏采） | 标准成员，GCC 6.4 提取未展开；本库已等价提供（同一控制块双向 false、严格弱序） | 契约 S10；`unit/smart_ptr/shared_ptr_cast_compare_owner_test.cpp:TEST(SharedPtrOrder, owner_before_same_and_different_blocks)`、`owner_less` |
| A7 `cxx14::allocator`/`cxx14::allocator_traits` 顶层 `using` | 2 | 970–971 / 2687–2688 | C++14 [allocator.requirements]/[allocator.traits]；契约 memory #38–#40 | 已等价（跨模块同实体） | smart_ptr 公开头为自足性转出的标准分配器面；实体来自 container/memory detail，语义同一 | memory 契约 #38–#40；`unit/smart_ptr/shared_ptr_deleter_alloc_test.cpp`（分配器钩子） |
| A8 其他 reference-only 表示差异（`= delete`/default/类型别名/函数对象） | 1 | 565 / 1138 | C++14 [unique.ptr]/[util.smartptr]；契约 U1–U15/S1–S21 | 已等价（无动作） | `unique_ptr::operator=` 拷贝封印等；表示差异登记 | 契约 U1–U15/S1–S21；负向 `neg_unique_ptr_copy_assign.cpp` |
| A9 `shared_ptr` 转换构造（`shared_ptr<Y>`→`shared_ptr<T>`，reference 漏采） | 1 | 965 / 2682 | C++14 [util.smartptr.shared.cast]；契约 S4/S12 | 已等价（reference 漏采） | 标准成员，reference 提取口径未配对；本库已等价提供（地址调整/共享计数） | 契约 S4/S12；`unit/smart_ptr/shared_ptr_test.cpp:TEST(SharedPtr, converting_construct_and_assign)` |

### 1.2 B 类（71 行，可复现边界；1.0.5 全部保留 B）

| 族 | 行数 | 数据行 / 差异行 | 标准条款 | 目标状态 | 边界 / 证据 | 契约/测试锚点 |
|---|---:|---|---|---|---|---|
| B1 工厂 arity（变参模板→0–8 元定长） | 36 | 923–939,942–958,972（target 35）+ 1143（signature 1） / 2640–2656,2659–2675,2689,3757 | C++14 [util.smartptr.shared.create]/[unique.ptr.create]；契约 S14/S15/U16 | 保留 B | `make_shared`/`allocate_shared`/`make_unique` 变参工厂 → 0–8 元定长重载，**9 元起不提供**；单次分配、`ref`/`cref` 解包、分配器钩子语义保留；2–8 元非 wrapper 实参 `const&` 转发（C++98 无完美转发） | 契约 S14/S15/U16；`unit/smart_ptr/shared_ptr_make_test.cpp:TEST(SharedPtrMake, arities_one_to_eight)`、`allocate_shared_arities_zero_to_eight`、`unit/smart_ptr/unique_ptr_make_test.cpp:TEST(UniquePtrMakeUnique, arities_one_to_eight)`；负向 `neg_make_shared_nine_args.cpp`、`neg_make_unique_nine_args.cpp`（1.0.5 新增） |
| B2 `cxx14::tag<T>` 移动载体（右值引用→tag） | 31 | 1138–1142,1144,1146–1147,1149,1151–1152,1155,1158–1159,1162,1175（16）+ 528–529,531–532,553–554,564,566–567（9）+ 961–964,966（5）+ 1202（1） | C++14 [unique.ptr.single.ctor]/[unique.ptr.single.asgn]/[util.smartptr.shared.const]/[util.smartptr.weak.const]；契约 U4/U7/S4/S16 | 保留 B | C++98 无右值引用/移动语义：`cxx14::tag<T>` 载体（`unique_ptr`/`shared_ptr` 移动构造/赋值/转换，O(1) 接管所有权、源置空），源级需 `cxx14::move`；删除器拷贝抛出行为与 std `noexcept` terminate 分叉；`shared_ptr` tag 构造由宏 `CXX14_GEN_SHARED_PTR_TAG_CTOR` 生成 | 契约 U4/U7/S4/S16；`unit/smart_ptr/unique_ptr_test.cpp:TEST(UniquePtr, move_construct_and_assign)`、`move_assign_deletes_old_then_adopts`、`shared_ptr_test.cpp:TEST(SharedPtr, move_construct_and_assign)` |
| B3 安全 bool（`unique_ptr::operator bool`） | 4 | 533–534（reference 2）+ 921–922（target 2） / 1106–1107,2638–2639 | C++11 `explicit operator bool` 的 C++98 载体；契约 U11 | 保留 B | reference `explicit operator bool() const noexcept` → 本库成员函数指针 `_UnspecifiedBoolType`（可隐式转 `bool`，std 为 explicit） | 契约 U11；`unit/smart_ptr/unique_ptr_test.cpp:TEST(UniquePtr, bool_and_deref_contexts)`、`unit/smart_ptr/unique_ptr_array_test.cpp:TEST(UniquePtrArray, pointer_construct_index_and_bool)` |

> B 闭合：36 + 31 + 4 = 71；逐行 disposition 见 [b-actions/runtime.csv](../api-surface/b-actions/runtime.csv)（`family=smart_ptr-*`，71 行全部「保留 B」）。
> 1.0.5 新增 2 条 9 元负向（`neg_make_shared_nine_args`/`neg_make_unique_nine_args`），把工厂 arity 边界固化为可复现证据。

### 1.3 C 类（12 行，C++98 不可诚实模拟，显式不提供）

| 族 | 行数 | 数据行 / 差异行 | 标准条款 | 目标状态 | 边界 / 证据 | 契约/测试锚点 |
|---|---:|---|---|---|---|---|
| C1 `shared_ptr` 原子函数的 `*_explicit`/`memory_order` 形态 | 10 | 536–545 / 1109–1118 | C++14 [util.smartptr.shared.atomic]；契约 §0 C | 不提供 | C++98 单序政策（同 atomic C1/C2）：不提供弱序/order 形参；非 `_explicit` 原子自由函数已等价提供（`atomic_load/store/exchange/compare_exchange_*`） | 契约 §0 C；负向 `neg_smart_ptr_atomic_explicit.cpp`、`neg_smart_ptr_memory_order_arg.cpp`、`neg_smart_ptr_atomic_volatile.cpp` |
| C2 `unique_ptr(nullptr_t)` 构造 | 2 | 530（reference 1）+ 1131（signature 1） / 1103,3745 | C++14 [unique.ptr.single.ctor]/[unique.ptr.runtime.ctor] | 不提供（C++98 语言边界） | C++98 无 `nullptr` 关键字/`nullptr_t` 标准类型；标记类型与 `pointer` 构造存在二义 → 不提供；源码级 `0`/`NULL` 走 `pointer` 构造等价路径（数组特化同） | 契约 §0 C/备注；`unit/smart_ptr/shared_ptr_test.cpp` 空指针用例（`0`/`NULL` 路径）；`unit/smart_ptr/unique_ptr_test.cpp:TEST(UniquePtr, default_construct)` |

### 1.4 D 类（30 行，废弃/政策不提供）

| 族 | 行数 | 数据行 / 差异行 | 标准条款 | 目标状态 | 边界 / 证据 | 契约/测试锚点 |
|---|---:|---|---|---|---|---|
| D1 `auto_ptr`/`auto_ptr_ref` 全族 | 21 | 517,519–520,522–525,535,546–549,556–562,568–569 / 1090,1092–1093,1095–1098,1108,1119–1122,1129–1135,1141–1142 | C++11 废弃 / C++17 移除（[depr.auto.ptr]）；契约 §0 D | 不提供 | `auto_ptr` 族本身为废弃项，本库明确不模拟（其中 16 行是 C++98 inherited、5 行 delta）；`api-inventory-exemptions` 登记豁免 | 契约 §0 D；[api-inventory-exemptions.md](../api-inventory-exemptions.md) smart_ptr 行 |
| D2 与 `auto_ptr` 的互操作构造/赋值（`unique_ptr(auto_ptr&&)`/`shared_ptr(auto_ptr&&)` 等） | 3 | 1145,1150,1154 / 3759,3764,3768 | C++11 废弃 / C++17 移除（[depr.auto.ptr]）；契约 §0 D | 不提供 | `auto_ptr` 族 D 类不提供，互操作面随之不提供（本库以 `tag<T>` 载体提供移动/转移） | 契约 §0 D；`unit/smart_ptr/shared_ptr_test.cpp:TEST(SharedPtr, unique_ptr_interop)`（非 auto_ptr 路径） |
| D3 `cxx14::get(_Ref_tuple<...>&)` 内部 helper 重载 | 2 | 940–941 / 2657–2658 | 政策：内部名不提供 | D 登记；**1.0.3/1.0.4 未删除** | 参数为 `detail::smart_ptr::_Ref_tuple` 内部类型（普通用户难以构造），属实现设施公开化；1.0.3 prune 未扩大范围，留待后续公开面收缩（**本表如实记录现状，不称已移 detail**） | [prune-report.md](../api-surface/prune-report.md) §4「`cxx14::get(_Ref_tuple)` 保留待 1.0.4」 |
| D4 `unique_ptr_detail` 命名空间及 `swap` | 2 | 967–968 / 2684–2685 | 政策：内部名不提供；extra-audit L6 | **1.0.3 已移入 `detail::smart_ptr`** | 内部存储 helper 的公开名，1.0.3 prune L6 内化；`get_deleter` 返回类型拼写随之改为 `detail::smart_ptr::_Const_deleter_ref<…>`（同一实体） | [prune-report.md](../api-surface/prune-report.md) L6；负向 `neg_unique_ptr_detail_not_exported.cpp` |
| D5 `__cpp_lib_make_unique` 特性测试宏 | 1 | 555 / 1128 | 特性测试宏（SD-6），非 C++14 标准正文 | 不提供（政策） | 本库 `make_unique` 为 0–8 元近似面（B1），定义该宏会把近似声明为完整 C++14 特性 → 谎报 | 契约 §0 D；`neg_smart_ptr_unique.cpp` |
| D6 `cxx14::nullptr_t` 公开 typedef | 1 | 969 / 2686 | 政策：`nullptr_t` C 类不提供；extra-audit H1/L10 | **1.0.3 已移入 `detail::smart_ptr`** | 与 cstddef/type_traits/functional 契约「`nullptr_t` C 类不提供」直接矛盾；1.0.3 prune L10 收进 `detail::smart_ptr::nullptr_t`（标记类型），`shared_ptr`/`unique_ptr` 空指针构造与比较语义不变、公开可写形式仍是 `0`/`NULL` | [prune-report.md](../api-surface/prune-report.md) L10；负向 `neg_nullptr_t_not_exported.cpp` |

> D 闭合：21 + 3 + 2 + 2 + 1 + 1 = 30。D4/D6 已由 1.0.3 prune 消除；D3 是本模块唯一「D 登记但源码仍在」的公开名，已如实标注。

### 1.5 闭合校验

- 模块闭合：**44 + 71 + 12 + 30 = 157** = `diff/differences.csv` 中 `module=smart_ptr` 差异行数（53 + 52 + 51 + 1）。
- 1.0.5 处置闭合：B `71 = 保留 B 71 + 升级 A 0`。
- 复算片段（仓库根）：

```bash
python3 - <<'PY'
import csv,collections
rows=[r for r in csv.DictReader(open('docs/API分析/api-surface/classification/runtime.csv',encoding='utf-8')) if r['module']=='smart_ptr']
print(collections.Counter(r['class'] for r in rows), sum(1 for r in rows))
PY
# 期望：Counter({'A': 44, 'B': 71, 'C': 12, 'D': 30}) 157
```

## 2. GCC 6.4 差异摘要

| 指标 | reference（GCC 6.4 C++14） | target（本库 `cxx14`） | matched | reference_only | target_only | signature_mismatch | kind_mismatch |
|---|---:|---:|---:|---:|---:|---:|---:|
| smart_ptr | 236 | 239 | 131 | 53 | 52 | 51 | 1 |

- **signature_mismatch 51** 是本模块最大项：表示差异（A1 16 + A3 7 + A4 4）+ 工厂 arity/tag 移动（B1 1 + B2 16）+ 安全 bool（B3 2）+ 拷贝封印/tag 构造（A5/B2 各若干）+ `default_delete`（A2 部分行）。C++98 的引用折叠/`noexcept`/变参替代使同一重载组签名规范化后普遍不等。
- **reference_only 53**：`auto_ptr` 族 21（D1）+ 特性宏 1（D5）+ `default_delete` 8（A2）+ tag 移动 reference 侧 9（B2）+ 安全 bool reference 侧 2（B3）+ 原子 `_explicit` 形态 10（C1）+ `nullptr_t` 构造 1（C2）+ 其他 reference-only 表示差异 1（A8）。
- **target_only 52**：工厂 arity 展开 35（B1）+ tag 载体重载 5（B2）+ 安全 bool 载体 2（B3）+ `owner_before`/分配器 `using`/转换构造/内部 helper（A6/A7/A9/D3/D4/D6）等。
- **kind_mismatch 1**：`shared_ptr` tag 构造（reference `shared_ptr(shared_ptr&&)` vs 目标宏生成 tag 构造，B2）。
- **GCC 6.4 与提取口径**：(1) `default_delete` 在 GCC 6.4 归属 `<bits/unique_ptr.h>` 而本库唯一实体在 memory 模块，reference/target 按模块映射后出现 8 行 A2；(2) `owner_before` 成员模板、`shared_ptr<Y>` 转换构造在参考面提取中漏采（A6/A9）；(3) GCC 6.4 仍提供 `auto_ptr` 族（C++98 兼容层），本库按 C++17 移除口径不提供（D1/D2）。

## 3. C++98 inherited vs C++14 delta

| 类 | inherited | delta | 合计 | 说明 |
|---|---:|---:|---:|---|
| A | 0 | 44 | 44 | 智能指针为 C++11 新增设施，C++98 参考面无对应 A 面 |
| B | 0 | 71 | 71 | arity/tag/safe-bool 载体均为本库 C++14 delta |
| C | 0 | 12 | 12 | 原子 `_explicit`/`nullptr_t` 无 C++98 对应物 |
| D | **16** | 14 | 30 | inherited 16 = `auto_ptr` 族中 C++98 已有实体（D1）；delta 14 = auto_ptr 剩余 5（[depr.auto.ptr] C++11 新增废弃面）+ 互操作 3 + 内部 helper/detail/特性宏/nullptr_t 5 |
| **合计** | **16** | **141** | **157** | 本模块 1.0.4 A 实现 = **0 行** |

- 本模块是 runtime 组 96 行 inherited 的另一来源（16 行，全部在 D1 的 `auto_ptr` 族）：`auto_ptr` 是 C++98 std 已有实体，但 C++11 废弃/C++17 移除 → 按 D 政策不提供；标 inherited 只表示「C++98 基线曾有、1.0.4 无需实现」。
- 与 `error` 的 80 行 inherited 不同，本模块 inherited 没有 A 实现项：1.0.4 A 实现（102 行）在本模块为 0；`default_delete` 的 A 8 行是「同一实体跨模块可达性」，不是 C++98 转发。

## 4. 契约/测试锚点与待统一项

- **契约锚点**：[smart_ptr 契约](../../test-contract/smart_ptr.md) §1（U1–U18 / S1–S21）、§3（负向清单）、§8（1.0.3 公开面收缩：`nullptr_t`/`unique_ptr_detail` 移 detail；`cxx14::get` 保留待 1.0.4）、§9（1.0.5 B 类处置）。
- **测试锚点**：`tests/unit/smart_ptr/{unique_ptr,unique_ptr_array,shared_ptr,shared_ptr_make,shared_ptr_deleter_alloc,shared_ptr_cast_compare_owner,smart_ptr_internal_atomic,hunt_r2_smart_ptr_edges}_test.cpp`；负向 24 条（`tests/negative/smart_ptr/`，含 1.0.5 新增 2 条 9 元拒绝与 `neg_nullptr_t_not_exported`/`neg_unique_ptr_detail_not_exported`）；跨模块 `tests/integration/daily_resource_pool_test.cpp`。
- **待统一项（交 task-8/lead，本表不改契约）**：
  1. 契约 U15 把 `default_delete` 记 **B**、U10/U18 把 `get_deleter` 记 **B**，1.0.3 分类判 **A**（同实体/引用折叠拼写等价）；1.0.5 已把 memory 侧同实体 1 行升 A，smart_ptr 侧 U15 类列仍需统一。
  2. D3（`cxx14::get(_Ref_tuple)`）在本表仍为 D 且源码未删除；若 1.0.7 做公开面收缩，应删除该重载或移入 `detail::smart_ptr` 并补负向。
  3. 契约 §0 的 A 8/B 39 与分类 A 44/B 71 不是同一口径（契约行 vs 差分行），文档轮需注明避免误读。

## 5. 模块结论

- **A 44 行全部已等价**：表示差异/`default_delete` 跨模块同实体/`get_deleter` 引用折叠拼写/`owner_before` 与转换构造漏采，1.0.4/1.0.5 无实现动作。
- **B 71 行是 C++98 语言边界的集中体现**：工厂 arity 36（9 元上限）+ tag 移动 31（无右值引用）+ 安全 bool 4（无 explicit bool）；1.0.5 全部保留 B 并补 2 条 9 元负向，未把近似冒充 A。
- **C 12 / D 30 边界清楚**：C 为单序原子面（10）与 `nullptr_t` 构造（2）；D 以 `auto_ptr` 全族（21+3）为主，另有 6 行内部误暴露/政策项，其中 4 行已由 1.0.3 prune 消除、1 行（`cxx14::get`）仍未删除。
- **GCC 6.4 校准点**：`default_delete` 模块归属、`owner_before`/转换构造漏采、`auto_ptr` C++98 兼容层，均在 §2 写明。
- **后续动作**：契约 U15/U10/U18 的类列统一与 `cxx14::get` 公开面收缩（task-8 文档轮/1.0.7），不涉及本模块语义修复。
