# 1.1.11 负向测试修订 · type_traits 模块报告

| 项 | 内容 |
|---|---|
| 版本 / 属性族 | 1.1.11 负向测试修订（N1/N2/N3 重分类；删除实现假设负向） |
| 模块 | `type_traits`（`include/cxx14/type_traits/type_traits.hpp`，5744 行；公开面 128 契约行） |
| 任务 | task-262（worker w118b-4） |
| 分支 / 基线 | `ver1111/integration`，基线 `40de7fe5`（1.1.10 发布 `7660218f` 之后） |
| 参考 | C++14 N4140（[meta.*] 族、[class.derived]、[class.virtual]、[dcl.fct.spec] 等）；GCC 6.4 `third_party/gcc-6.4/include/c++/6/type_traits`；宿主 g++ 15.2.0 / clang++ 22.1.2 `-std=c++14` |
| 结论 | 负向 **58 条 → 56 条**；分类 **N1 19 / N2 37 / N3 2**；**N3 清零**（删 2 条实现假设负向）；库源码/正测零改动；契约 A/B/C/D 行不变（128 行） |
| 改动 | `tests/negative/type_traits/`：删除 2 条、保留 56 条（未改写文件内容）；`docs/test-contract/type_traits.md`：计数/编号/分类标注/§7/§12–§15 引用同步 + 新增 §16；本报告 |
| 状态 | **完成**（已实测回填；1.1.11 三机 8 配置严格验证未执行，见 §9） |

## 0. 结论摘要

- 对 `tests/negative/type_traits/` 全量 **58 条**负向逐条作 N1/N2/N3 判定（规则见 `docs/1.1.11计划书.md` §2.3、`docs/验证/1.1.11/README.md`）：**N1 = 19 条，N2 = 37 条，N3 = 2 条**。
- **N3 清零（删 2 条）**：
  - `neg_aligned_union_size_value_not_exported.cpp`（原 #44）：锁定 1.0.3 公开面收缩后的 `aligned_union` 内部尺寸成员 `_M_size_value`（private）不公开——内部名/实现细节，非标准成员名、非 C++14 属性；公开面仅 `type`/`alignment_value` 的事实保留在契约 §7 1.0.3 与 §1 B32。
  - `neg_constructible_probes_not_exported.cpp`（原 #45）：锁定 1.0.3 移入 `detail::type_traits` 的 5 个构造/转换 SFINAE 内部探针（`constructible1_expr_id`、`copy_construct_probe`、`is_base_of_access_agnostic`、`constructible1_same_source`、`constructible_ref_probe`）不在 `cxx14::` 公开——内部探针名，非标准名；公开面收缩事实同样保留于 §7 1.0.3。
  - 两条均与 container 1.1.11 删除 `neg_container_adaptor_detail_not_exported`/`neg_container_protected_impl_access`、concurrency 删除 `neg_execute_native_thread_routine_not_exported` 同类（锁内部名/实现细节），属 N3；非公开接口回退，无需 R 类行。
- **N1 补依据（19 条）**：`bool_constant`/`_v`/`void_t`/`is_aggregate`（C++17 设施，C++14 无、std C++14 同、本库显式不提供）、`enable_if<false>` 无 `::type`、`common_type` 无公共类型、`make_signed/unsigned<bool>` 拒绝、`underlying_type<非枚举>` 拒绝、`alignment_of<void>` 拒绝（C++98/C++14 两条）、`aligned_storage` 非法对齐 3 拒绝、`aligned_storage<0>` 零长拒绝、`aligned_union` 0 元拒绝、`final` 类继承、`override` 签名不符/非虚、`integral_constant::value` 与 `aligned_union::alignment_value` 只读赋值——逐条对照 C++14 条款 + GCC 6.4 源码锚点 + 宿主 std，见 §4。
- **N2 保留（37 条）**：23 个 `_t` 别名不提供 + `is_null_pointer`/`is_final`（C++98 与 C++14 两条）/`is_pod`/`is_literal_type`/`result_of`/`has_trivial_*` 族（C++11+ 标准设施、库 C/D 类不提供）+ `common_type`/`aligned_union` 9 元定长上限（B36、0~8 元）+ `aligned_storage` 超 256 桶（C++98/C++14 各一）+ `aligned_union` 超 256 桶（B31/B32）；逐条写替代写法，见 §5 与契约 §16.2。
- **未发现“本应支持的 C++14 合法接口被负向误锁”**：除上述 2 条内部名负向外，其余 56 条均可归入 N1 或 N2；无新增 R 类、无新增接口缺口。
- 计数：负向 58 → **56**（`NEG-STD: c++14` 12 条不变、`NEG-STD: c++98` 44 条 = 56−12）；契约负向清单重编号（原 #46–#58 → #44–#56，删除原 #44/#45），§0/§3/§6/§7/§12–§15 引用同步，新增 §16。
- 验证：负向 runner g++/clang++ 均 **56/56 PASS**；`check_contract_refs --module type_traits` 5 项 PASS（A/B 93 行、261 标记/27 文件）；`test_purity --module type_traits --gate` 16 项 0 FAIL；`check_test_includes` PASS（1627 条）；license `bad=0`；`git diff --check` rc=0。
- 库源码（`include/cxx14/type_traits/**`）0 改动、正测 0 改动、CMake 0 改动。

## 1. 判定规则（口径）

| 类 | 含义 | 处理 |
|---|---|---|
| N1 | C++14 明确禁止（ill-formed/deleted/无匹配/明确不提供）；C++17 新增而 C++14 无的设施（`bool_constant`/`_v`/`void_t`/`is_aggregate`，std C++14 同、本库显式不提供；照 container 先例归 N1）；GCC 6.4 与宿主 std（`-std=c++14`）同样拒绝 | 保留；补 C++14 条款/GCC 6.4 源码锚点/真实诊断 |
| N2 | C++14 合法但 C++98 不可表达，或仅 C++11+ 才有的标准设施库明确不提供，或已登记 B 行/文档化实现边界（0~8 元定长 arity、对齐桶 1..256 等），且有替代写法 | 保留；登记 B/C 行并写清替代写法（§7/§16.2） |
| N3 | 旧契约/旧分类/实现细节推导，非标准要求；锁定内部名/实现细节或本应支持的 C++14 合法接口 | 删除（确有接口缺口转 R 类并另报 lead）；公开面收缩事实保留于 §7 |

- `NEG-STD` 规则：12 条 `NEG-STD: c++14`（1.1.7 4 条、1.1.8 5 条、1.1.9 2 条、1.1.10 1 条）与 44 条 `NEG-STD: c++98` 全部保留原文件头；本轮未改任何负向文件内容。
- 依据顺序：C++14 标准条款 → GCC 6.4 `type_traits` 源码锚点（`third_party/gcc-6.4/include/c++/6/type_traits`，1.1.10 前已核对的锚点本机 grep 复核）→ 真实编译诊断。

## 2. 58 条分类总表

> 编号为 1.1.10 基线旧编号（删除原 #44/#45 后，新编号 = 旧编号 − 2（旧 #46 起）；完整“新 # ↔ 原 # ↔ 类 ↔ 依据/替代写法”见契约 §16.2）。

| 旧 # | 用例（`tests/negative/type_traits/`） | 判定 | 依据 / 处理 |
|---|---|---|---|
| 1–23 | `neg_alias_*_not_provided.cpp`（23 个 `_t` 别名） | **N2** | C++14 提供 `_t` 别名模板（[meta.trans.*]），C++98 无 alias template 不可表达（C 类；§7 #1）；替代 `typename X<...>::type`；保留 |
| 24 | `neg_is_null_pointer_not_provided.cpp` | **N2** | C++11+ 标准 trait（[meta.unary.prop]），库 C 类不提供；替代 `is_same<remove_cv<T>::type, decltype(nullptr)>`；保留 |
| 25 | `neg_is_final_not_provided.cpp` | **N2** | C++14 标准 trait（[meta.unary.prop]），库 C25 不提供（C++98 目标）；替代 `__is_final` 内建/派生探针；保留 |
| 26 | `neg_bool_constant_not_provided.cpp` | **N1** | C++17 设施，C++14 无此名（C 类）；std C++14 同不提供；保留 |
| 27 | `neg_is_same_v_not_provided.cpp` | **N1** | `_v` 变量模板 C++17 设施，C++14 标准不要求（库 C 类）；保留 |
| 28–30 | `neg_is_pod_not_provided.cpp`、`neg_is_literal_type_not_provided.cpp`、`neg_result_of_not_provided.cpp` | **N2** | C++11+ 标准设施，库 D 类不提供；替代 `is_trivial && is_standard_layout` / `__is_literal_type` / `decltype`；保留 |
| 31–33 | `neg_has_trivial_*_not_provided.cpp`（3 个） | **N2** | C++11 遗留 trait 族（C++14 标 deprecated，由 `is_trivially_*` 取代），库 D 类不提供；替代 `is_trivially_default_constructible`/`_copy_constructible`/`_copy_assignable`；保留 |
| 34 | `neg_enable_if_false_has_no_type.cpp` | **N1** | `enable_if<false,T>` 按 [meta.trans.other] 无 `::type`；GCC 6.4 `:2165-2171` 主模板空、宿主 std 同；保留 |
| 35 | `neg_common_type_no_common_type.cpp` | **N1** | `common_type<int, void*>` 无公共类型 → 无 `::type`（[meta.trans.other]；LWG 2141 SFINAE 友好）；本库硬错误（§7 #8 B 边界），负向只锁“无 `type`/直接使用失败”可观察结果；保留 |
| 36 | `neg_common_type_nine_arguments.cpp` | **N2** | C++98 无变参模板 → 0~8 元定长（B36）；替代嵌套；保留 |
| 37 | `neg_aligned_union_nine_arguments.cpp` | **N2** | 同上：`aligned_union` 0~8 元定长；替代嵌套；保留 |
| 38 | `neg_make_signed_bool_rejected.cpp` | **N1** | [meta.trans.other]：`make_signed<T>` 排除 bool；GCC 6.4 `:1939` 显式特化声明不定义（`::type` incomplete）、宿主 std 同拒；保留 |
| 39 | `neg_make_unsigned_bool_rejected.cpp` | **N1** | 同上；GCC 6.4 `:1835`；保留 |
| 40 | `neg_underlying_type_non_enum_rejected.cpp` | **N1** | [meta.trans.other]：T 须为枚举；GCC 6.4 `:2254` `__underlying_type(_Tp)` 内建对非枚举报错、宿主 std 同；B34 边界；保留 |
| 41 | `neg_alignment_of_void_rejected.cpp` | **N1** | `alignment_of<void>` 违 [meta.unary.prop]（T 须完整类型/数组）；宿主 std 硬错误（1.1.8 探针实测）、GCC 6.4 `:1477-1479` `__alignof__(_Tp)`；B33；保留 |
| 42 | `neg_aligned_storage_bad_alignment.cpp` | **N1** | `aligned_storage<1,3>` 非合法对齐（`Align` 须为某类型 alignof；3 非 2 的幂）；GCC 6.4 `:2052-2060` 与宿主 std 均拒；B31；保留 |
| 43 | `neg_aligned_storage_over_bucket.cpp` | **N2** | `aligned_storage<1,512>` C++14 合法但本库桶 1..256（B31）；GCC 6.4 任意 2^k；替代 `alignas(512)` 手工存储；保留 |
| 44 | `neg_aligned_union_size_value_not_exported.cpp` | **N3** | 内部成员名 `_M_size_value` 不公开——删除（§3）；公开面事实留 §7 1.0.3 |
| 45 | `neg_constructible_probes_not_exported.cpp` | **N3** | detail 内部探针名不公开——删除（§3）；公开面事实留 §7 1.0.3 |
| 46 | `neg_void_t_not_provided.cpp` | **N1** | `void_t` C++17 设施（CWG 1558 DR；C++14 不要求，C28）；GCC 6.4 C++14 档无公开 `std::void_t`；保留（新 #44） |
| 47 | `neg_cxx14_final_class_inheritance_rejected.cpp` | **N1** | [class.derived]：`final` 类不可作基类；GCC 6.4/宿主 std 同（`NEG-STD: c++14`）；保留（新 #45） |
| 48 | `neg_cxx14_override_wrong_signature.cpp` | **N1** | [class.virtual]/[dcl.fct.spec]：`override` 须匹配被覆盖虚函数签名；保留（新 #46） |
| 49 | `neg_cxx14_override_not_virtual.cpp` | **N1** | [class.virtual]：`override` 覆盖非虚成员 ill-formed；保留（新 #47） |
| 50 | `neg_cxx14_is_final_not_provided.cpp` | **N2** | C++14 标准 trait `is_final`（C25），库 C++98 目标不提供（含 C++14 档）；GCC 6.4 `:713-716` 有；替代 `__is_final`/派生探针；保留（新 #48） |
| 51 | `neg_cxx14_aligned_storage_zero_length.cpp` | **N1** | [meta.trans.other]：`Len` shall be nonzero；GCC 6.4 零长数组扩展（严格档同拒）、宿主 std 严格档拒；本库显式拒绝（B31）；保留（新 #49） |
| 52 | `neg_cxx14_aligned_union_zero_arguments.cpp` | **N1** | [meta.trans.other]：至少一个类型；GCC 6.4 `:2093` `static_assert(sizeof...(_Types) != 0, "At least one type is required")`；本库 B32；保留（新 #50） |
| 53 | `neg_cxx14_aligned_storage_over_256_align.cpp` | **N2** | C++14 合法 over-aligned 但本库桶 1..256（B31）；GCC 6.4/宿主 std 支持；替代手工 `alignas(512)`；保留（新 #51） |
| 54 | `neg_cxx14_aligned_union_over_256_align.cpp` | **N2** | 同上，`aligned_union` 受 256 桶约束（B32/B31）；保留（新 #52） |
| 55 | `neg_cxx14_alignment_of_void_rejected.cpp` | **N1** | 同旧 #41（`alignment_of<void>`；B33）；保留（新 #53） |
| 56 | `neg_cxx14_integral_constant_value_read_only.cpp` | **N1** | `integral_constant::value` 为 `static constexpr` 只读（A31；[meta.help]；GCC 6.4 `:69-88`）；赋值 ill-formed；保留（新 #54） |
| 57 | `neg_cxx14_aligned_union_alignment_value_read_only.cpp` | **N1** | `aligned_union::alignment_value` 为只读 `static const`（B32/B39；GCC 6.4 `:2100`）；赋值 ill-formed；保留（新 #55） |
| 58 | `neg_cxx14_is_aggregate_not_provided.cpp` | **N1** | `is_aggregate` C++17 设施（C29）；GCC 6.4 C++14 档不提供、宿主 std `-std=c++14` 不提供；保留（新 #56） |

小计：**N1 19（旧 #26、27、34、35、38、39、40、41、42、46、47、48、49、51、52、55、56、57、58）**；**N2 37（旧 #1–25、28–33、36、37、43、50、53、54）**；**N3 2（旧 #44、45）**；合计 58。

## 3. N3 删除/改写清单（2 条，全部删除；无改写）

| 原 # | 用例文件（已删除） | 旧锁定内容 | 删除理由 | 公开面事实保留位置 |
|---|---|---|---|---|
| 44 | `tests/negative/type_traits/neg_aligned_union_size_value_not_exported.cpp` | 1.0.3 公开面收缩：`aligned_union` 内部尺寸成员 `_M_size_value` 不公开 | 内部名（非标准成员名、非 C++14 属性）；属“内部名 + 实现细节”N3；与 container `neg_container_adaptor_detail_not_exported`/`neg_container_protected_impl_access`、concurrency `neg_execute_native_thread_routine_not_exported` 同类 | 契约 §7 1.0.3 节 + §1 B32（标准公开面仅 `type`/`alignment_value`）；正测覆盖 |
| 45 | `tests/negative/type_traits/neg_constructible_probes_not_exported.cpp` | 1.0.3 公开面收缩：5 个构造/转换 SFINAE 探针不在 `cxx14::` 公开（移入 `detail::type_traits`） | 内部探针名（detail 命名空间），非标准名；测试层 R14 本禁引用 `cxx14::detail`；属 N3 | 契约 §7 1.0.3 节；正测/探针矩阵覆盖公开 trait 语义 |

- 无 R 类新增：两处删除均为内部名/实现细节，不涉及“本应支持的 C++14 合法接口”。
- 删除后内部名不再被负向锁定（测试层覆盖退让，非公开接口变化）；已在契约 §16.5 与 §8 登记。

## 4. 保留的 N1 清单与 C++14 依据（19 条）

| 新 # | 用例 | C++14 / GCC 6.4 / 宿主 std 依据 | 真实诊断要点（负向 runner 实测通过） |
|---|---|---|---|
| 26 | `neg_bool_constant_not_provided.cpp` | C++14 无 `bool_constant`（C++17 引入）；GCC 6.4 C++14 档无；宿主 std `-std=c++14` 无 | 无该模板名（`NEG-EXPECT` 措辞无关） |
| 27 | `neg_is_same_v_not_provided.cpp` | C++14 无 `_v` 变量模板（C++17）；GCC 6.4/宿主 std C++14 无 | 无该成员 |
| 34 | `neg_enable_if_false_has_no_type.cpp` | [meta.trans.other]/[meta.enable]：`enable_if<false,T>` 无 `::type`；GCC 6.4 `:2165-2171` 主模板空；宿主 std 同 | 无 `::type` |
| 35 | `neg_common_type_no_common_type.cpp` | [meta.trans.other]：无公共类型 → 无 `::type`（LWG 2141）；GCC 6.4 `:2189-2247` SFINAE；宿主 std 报 no type named；本库硬错误（§7 #8 B 边界） | 本库条件表达式硬错误（负向锁“使用失败/无 type”可观察结果） |
| 38 | `neg_make_signed_bool_rejected.cpp` | [meta.trans.other]：`make_signed<T>` T 为整型/枚举且非 bool；GCC 6.4 `:1939` 显式特化不定义；宿主 std 同拒 | `::type` 报 incomplete/no type |
| 39 | `neg_make_unsigned_bool_rejected.cpp` | 同上；GCC 6.4 `:1835` | 同上 |
| 40 | `neg_underlying_type_non_enum_rejected.cpp` | [meta.trans.other]：T 须枚举；GCC 6.4 `:2254` `__underlying_type(_Tp)` 内建报错；宿主 std 同 | not an enumeration type / 无 type |
| 41 | `neg_alignment_of_void_rejected.cpp` | [meta.unary.prop]：T 须完整类型/数组，void 不满足；宿主 std 硬错误（1.1.8 探针实测）；GCC 6.4 `:1477-1479` `__alignof__(_Tp)` | invalid/incomplete/no member |
| 42 | `neg_aligned_storage_bad_alignment.cpp` | [meta.trans.other]：`Align` 须为某类型 alignof（3 非 2 的幂）；GCC 6.4 `:2052-2060` 与宿主 std 均拒；B31 | incomplete/无 type |
| 44 | `neg_void_t_not_provided.cpp` | C++17 `void_t`（CWG 1558 DR；C++14 不要求，C28）；GCC 6.4 C++14 档无公开名；宿主 std `-std=c++14` 无 | 无该模板 |
| 45 | `neg_cxx14_final_class_inheritance_rejected.cpp` | [class.derived]：`final` 类不可作基类；GCC 6.4/宿主 std 同；C++98 无 `final` 语法（§7 #18） | cannot derive from final / is marked final |
| 46 | `neg_cxx14_override_wrong_signature.cpp` | [class.virtual]/[dcl.fct.spec]：`override` 须匹配被覆盖虚函数签名 | marked override / does not override |
| 47 | `neg_cxx14_override_not_virtual.cpp` | [class.virtual]：覆盖非虚成员 ill-formed | 同上 |
| 49 | `neg_cxx14_aligned_storage_zero_length.cpp` | [meta.trans.other]：`Len` shall be nonzero；GCC 6.4 零长数组扩展（`-pedantic-errors` 同拒）；宿主 std 严格档拒；本库拒绝（B31） | negative size/incomplete/无 type |
| 50 | `neg_cxx14_aligned_union_zero_arguments.cpp` | [meta.trans.other]：至少一个类型；GCC 6.4 `:2093` `static_assert`；本库 B32 | incomplete/undefined template |
| 53 | `neg_cxx14_alignment_of_void_rejected.cpp` | 同新 #41（B33） | 同上 |
| 54 | `neg_cxx14_integral_constant_value_read_only.cpp` | `integral_constant::value` 为 `static constexpr` 只读（A31；[meta.help]；GCC 6.4 `:69-88`）；赋值 ill-formed | g++ `assignment of read-only variable ...`；clang++ `cannot assign to variable ... const-qualified type ...` |
| 55 | `neg_cxx14_aligned_union_alignment_value_read_only.cpp` | `alignment_value` 只读 `static const`（B32/B39；GCC 6.4 `:2100`）；赋值 ill-formed | 同上 |
| 56 | `neg_cxx14_is_aggregate_not_provided.cpp` | `is_aggregate` C++17 设施（C29）；GCC 6.4 C++14 档与宿主 std `-std=c++14` 均不提供 | 无该成员 |

> 诊断措辞以 `tests/negative/type_traits/*.cpp` 的 `NEG-EXPECT` 正则为准（措辞无关；不含编译器标识/排版 token，`test_purity` 0 违规）。

## 5. N2 登记与替代写法（37 条）

| 类别 | 条数 | 用例 | 替代写法 / 边界登记 |
|---|---|---|---|
| `_t` 别名模板（C++14 `[meta.trans.*]`） | 23（旧 #1–23） | `neg_alias_*_not_provided.cpp` | `typename X<...>::type`；C 类行；§7 #1 |
| `is_null_pointer`（C++11+） | 1（旧 #24） | `neg_is_null_pointer_not_provided.cpp` | `is_same<remove_cv<T>::type, decltype(nullptr)>` |
| `is_final`（C++14，C++98 与 C++14 档各 1） | 2（旧 #25、#50） | `neg_is_final_not_provided.cpp`、`neg_cxx14_is_final_not_provided.cpp` | `__is_final` 内建/派生探针（平台层 `CXX14_DETAIL_IS_FINAL` 为库内入口，非公开）；C25 |
| `is_pod`/`is_literal_type`/`result_of`（C++11+；D 类） | 3（旧 #28–30） | `neg_is_pod_not_provided.cpp`、`neg_is_literal_type_not_provided.cpp`、`neg_result_of_not_provided.cpp` | `is_trivial && is_standard_layout` / `__is_literal_type` / `decltype` 或 SFINAE 推导 |
| `has_trivial_*` 族（C++11 遗留；D 类） | 3（旧 #31–33） | `neg_has_trivial_*_not_provided.cpp` | `is_trivially_default_constructible` / `_copy_constructible` / `_copy_assignable` |
| 定长 arity 上限（0~8 元） | 2（旧 #36、#37） | `neg_common_type_nine_arguments.cpp`、`neg_aligned_union_nine_arguments.cpp` | 嵌套 `common_type<common_type<A,B>::type, C>` / `aligned_union<Len, aligned_union<0,A,B>::type, C>`；B36 |
| over-aligned 对齐桶（1..256） | 3（旧 #43、#53、#54；`aligned_storage`/`aligned_union` × C++98/C++14） | `neg_aligned_storage_over_bucket.cpp`、`neg_cxx14_aligned_storage_over_256_align.cpp`、`neg_cxx14_aligned_union_over_256_align.cpp` | 手工 `alignas(512) unsigned char buf[N]` / ≤256 桶；B31/B32；GCC 6.4 与宿主 std 支持任意 2^k |

> 说明：旧 #43（C++98 档 `aligned_storage<1,512>`）与旧 #53/#54（C++14 档）合计 3 条；旧 #25 与旧 #50 为 `is_final` 2 条；N2 合计 23+1+2+3+3+2+3 = 37。GCC 6.4 `std::aligned_storage` 为 `__attribute__((__aligned__((_Align))))` 任意对齐（`type_traits:2052-2060`），本库有限桶为 B31 近似，故保留负向并写替代写法。

## 6. 契约更新

`docs/test-contract/type_traits.md`（676 → 750 行）：

- §0：测试目录“58 条负向用例” → “56 条（1.1.11 删除 2 条 N3 后）”；完成状态“负向 58 条” → “56 条（1.1.11 前 58 条，删 2 条 N3 实现假设负向）”并追加 1.1.11 汇总句；**A/B/C/D 行不变**（128 行：A 53 / B 40 / C 29 / D 6）。
- §3：标题 58→56 且注明“1.1.11 由 58 条重编号”；结果行改 **56/56 PASS**（保留 2026-12-24 1.1.10 实测 58/58 记录）；补记行加入 1.1.11 修订说明；表内删除原 #44/#45 行、原 #46–#58 重编号为 #44–#56（原编号映射见 §16.2）；删除表内多余空行使表连续；每行“契约点”后追加 **（N1）/（N2）** 分类标注（56 行：N1 19、N2 37）。
- §6：清单负向计数 46→44、58→56、58/58→56/56（历史 1.1.8/1.1.9/1.1.10 条目仅把 §3 引用改为新号并标“原 #NN”、计数注“当时”）；新增 1.1.11 核对项。
- §7：1.0.3 负向锁定两文件名处注明“1.1.11 按 N3 规则删除，见 §16.3；公开面收缩事实仍保留于本节”；§7 #18/#20/#22 与 §10/§12–§15 的 §3 引用同步（#47–50→#45–48、#50→#48、#52–55→#50–53、#53/#54→#51/#52、#51–55→#49–53、#56–57→#54–55、#58→#56（原 #58））。
- 新增 **§16 1.1.11 负向测试修订（task-262）**：16.1 分类规则表；16.2 保留清单 56 行（新 #/原 #/类/用例/依据与替代写法）；16.3 删除清单 2 行；16.4 实测与对账；16.5 新发现/遗留。
- §15 历史快照中的旧计数（58 条/58/58）保留为 1.1.10 当时事实，不回改（与 1.1.10 报告索引口径一致）。

## 7. 负向计数与验证（真实执行，2026-12-24）

- 目录计数：`tests/negative/type_traits/` **56 个 `.cpp`**（1.1.10 基线 58，删 2）；`NEG-STD: c++14` **12** 条、`NEG-STD: c++98` **44** 条。
- 负向 runner（g++ 15.2.0）：
  `python3 tools/run_negative_tests.py --repo . --module type_traits --cxx g++`
  → `小结：56 项，FAIL 0 项（A 真实违规 0 项、C 客观未验证 0 项、B 已按 owner 规则收口 0 项）`
- 负向 runner（clang++ 22.1.2）：`--cxx clang++` → 同上 **56 项，FAIL 0 项**。
- 契约对账：`python3 tools/check_contract_refs.py --repo . --module type_traits`
  → `契约文件：1 个；A/B 接口契约行：93 条；B 边界行：0 条；契约标记：261 个（27 个文件）`；5 项全 PASS（覆盖、可解析、无幽灵标记、含 TEST、格式合法）。
- 纯净度：`python3 tools/test_purity.py --repo . --module type_traits --gate`
  → `规则计数：R1=0 R2=0 R3=0 R4=0 R5=0 R6=0 R7=0 R8=0 R9=0 R10=0 R11=0 R12=0 R13=0 R14=0 R15=0 R16=0`；`小结：16 项，FAIL 0 项`。
- 包含粒度：`python3 tools/check_test_includes.py --repo .` → `检查 1627 条 cxx14 include，允许 21 个头`；`PASS（0 条细粒度/detail include，0 个 detail 测试目录）`。
- 许可证头：`python3 tools/check_license_headers.py` → `license headers: total=1303 derived=68 self=1235 bad=0`。
- `git diff --check` → 无输出（rc=0）。
- `git status --short`（本模块写域）：`M docs/test-contract/type_traits.md`、`D tests/negative/type_traits/neg_aligned_union_size_value_not_exported.cpp`、`D tests/negative/type_traits/neg_constructible_probes_not_exported.cpp`、`?? docs/验证/1.1.11/type_traits.md`；库源码/正测 `git diff` 为空。
- 说明：工作树同时含其它 worker 对 `docs/test-contract/*`、`tests/negative/*`、`docs/验证/1.1.11/*` 的并发改动（非本模块）；以上命令结果为本模块在共享工作树上的实测。

## 8. 跨模块登记 / 遗留

- **无跨模块库缺陷**：本模块 1.1.11 仅删 2 条内部名负向、重编号并补依据；`include/cxx14/type_traits/**` 零改动。
- **无共享契约 `cxx14.md` 改动**：type_traits 负向清单在 `docs/test-contract/type_traits.md`（独立契约），不涉及 `cxx14.md` 增量；`cxx14.md` 仍由 task-278 串行收口。
- **遗留（测试层覆盖退让）**：删除 2 条 N3 负向后，`aligned_union` 内部成员 `_M_size_value` 与 `detail::type_traits` 探针名不再被负向锁定（R14 本禁测试引用 detail）；公开面收缩事实保留于 §7 1.0.3 + §1 B32，由正测/探针矩阵承担。后续如再引入内部名负向，应先检查是否属 N3。
- **历史报告不回改**：`docs/验证/1.1.8/type_traits.md`、`docs/验证/1.1.9/type_traits.md`、`docs/验证/1.1.10/type_traits.md` 的旧编号/旧文件名/旧计数（55/57/58 条）保留为历史快照；本契约 §0/§3/§6/§7/§12–§15 已同步新编号并标“原 #NN”。
- **N2 边界提示**：C++98 目标下 `_t`/`is_null_pointer`/`is_final`/`is_pod`/`is_literal_type`/`result_of`/`has_trivial_*` 仍为 C/D 类不提供（替代写法见 §5 与契约 §16.2）；若未来引入 C++11+ 专属目标模式，需复核这些负向与 B/C 行。

## 9. 未执行声明

- 未重跑 **CMake/ctest 正测**：本模块未改库源码、未改正测、未改 CMake 注册（负向用例由 runner 直接编译，不进 CMake 目标）；1.1.10 基线正测（`ctest -R type_traits` 37/37）与负向 runner 的 1.1.11 回归面由上述负向/契约/纯净度检查覆盖。
- 未跑 **三机 8 配置严格验证**（1.1.11 打 tag 前由 lead 统一执行 `docs/验证/1.1.11-three-machine.md`）；未做 MSVC / aarch64 复核（本任务只动负向清单与契约文本，无跨平台源码变化）。
- 未重跑 `coverage_report.py`（需覆盖率构建；本轮无新增/修改正测与源码，覆盖率数字与 1.1.10 相同）。
- 未修改 1.1.11 报告索引 `docs/验证/1.1.11/README.md` 的模块表（由 lead/收口任务回填；本报告已在 `docs/验证/1.1.11/type_traits.md` 落盘）。
- 未执行 `git commit` / 分支操作（遵守铁律：不 commit、不切分支、不 push）。
