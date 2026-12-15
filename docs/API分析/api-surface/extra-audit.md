# 1.0.3 多余公开面审计（target-only 公面清单）

> 任务：task-2 · 分支 `feat/103-extra`（worktree `/home/wpx/桌面/tmp/cxx14-worktrees/103-extra`，基线 `main@249d940c`）。
> 输入：`docs/API分析/api-surface/target.csv`（4376 行）与 `reference.csv`（3973 行，vendored GCC 6.4 C++14 参考面）。
> 产出仅本文件；未改动 `include/`、`src/`、`tests/` 与既有 CSV。生成日期：2026-12-15。

## 1. 执行摘要

- target 相对 reference 的 **名字路径差集为 613 行 / 423 个名字路径**（占 target 4376 行的 14.0%）。其中**真正需要动作的只有 41 行**：
  - **真多余（建议删除公开名）：2 行 / 2 名字**——`cxx14::numeric_limits`、`cxx14::string`，即把宿主 `std` 名注入 `cxx14` 命名空间，而本库并没有 `<limits>`/`<string>` 模块。
  - **内部误暴露：39 行 / 32 名字**（其中 **36 行 / 29 名字建议移入 detail 或降可见性**，1 行 `cxx14::nullptr_t` 保留待论证，2 行正常内部命名保留）——`atomic_pointer_ops`、`CXX14_ATOMIC_FLAG_DATA_TYPE`、`native_*` 别名族、`execute_native_thread_routine`、`container_adaptor_detail`、`unique_ptr_detail`、`iterator_detail`、type_traits 内部探针、`aligned_union::size_value`、`cxx14::nullptr_t`、静态断言泄漏 typedef；另有 2 行（`cxx14::detail` 命名空间、`namespace variadic` 前向声明）属正常内部命名，保留。
  - **测试/工具专用：2 行**——`cxx14::functional_contract`（契约测试钩子；同时被 `future.hpp` 内部使用，移 detail 需同步测试）。
- **必要但非标准 486 行 / 321 名字**，不属于“应删除的多余面”，而需要**单独政策**：`move`(117)、`variadic`(144)、`version`(7) 是本库登记扩展模块；139 行是 `CXX14_*`/`ATOMIC_*` 宏残留面（已有 `docs/test-contract/cxx14.md` §7 白名单，但抽取口径仍混入“std 兼容面”）；88 行是契约登记的兼容设施（`CXX14_ATOMIC_BASE`、`atomic_contract`、`spinlock`、`container::`/`memory::` 内部契约别名、`invoke`、iterator B6 归一入口等）；15 行是 C++98 表示模拟（`struct+_enum`、safe-bool、tag 赋值）。
- 另有 **84 行 / 66 名字为非候选**：属于 reference 清单自身漏采或表示差异（继承 typedef、alias template 无 `::type`、`bits/exception_ptr.h` 等未映射头、LWG 2441 定宽 atomic 别名等），**不应删除**（见 §3 排除规则、§4.5 明细）。
- 结论：target-only 面中**约 93.3%（572/613 行）不需要删除源码公开名**（其中 486 行扩展/宏/契约设施、84 行参考面漏采）；需要动作的 41 行 = **删除 2 + 迁移/降可见性 37 + 契约处置 2**，其余是“政策口径”而不是删除。最优先风险项：**`cxx14::nullptr_t` 与 cstddef/type_traits 契约的 C 类“不提供 nullptr_t”直接矛盾**（见 §5-H1）。

## 2. 统计

### 2.1 按模块

| 模块 | target-only 行 | 名字数 | 真多余 | 必要非标准 | 内部误暴露 | 测试专用 | 非候选 |
|---|---:|---:|---:|---:|---:|---:|---:|
| variadic | 144 | 47 | 0 | 144 | 0 | 0 | 0 |
| atomic | 122 | 96 | 0 | 98 | 11 | 0 | 13 |
| move | 117 | 71 | 0 | 117 | 0 | 0 | 0 |
| detail | 68 | 68 | 0 | 68（宏） | 0 | 0 | 0 |
| iterator | 41 | 41 | 0 | 3 | 1 | 0 | 37 |
| type_traits | 24 | 14 | 0 | 3 | 11 | 0 | 10 |
| concurrency | 20 | 20 | 0 | 8 | 9 | 0 | 3 |
| functional | 18 | 9 | 0 | 3 | 1 | 2 | 12 |
| container | 10 | 10 | 0 | 7 | 2 | 0 | 1 |
| memory | 10 | 10 | 0 | 8 | 0 | 0 | 2 |
| chrono | 9 | 9 | 1 | 8 | 0 | 0 | 0 |
| smart_ptr | 8 | 6 | 0 | 3 | 3 | 0 | 2 |
| error | 7 | 7 | 1 | 2 | 0 | 0 | 4 |
| utility | 7 | 7 | 0 | 7 | 0 | 0 | 0 |
| version | 7 | 7 | 0 | 7（宏） | 0 | 0 | 0 |
| tuple | 1 | 1 | 0 | 0 | 1 | 0 | 0 |
| **合计** | **613** | **423** | **2** | **486** | **39** | **2** | **84** |

其余 module（algorithm、bitset、cstddef、cstdint、typeindex）在名字路径口径下 **target-only 为 0 行**（见 §4.6 覆盖说明）。

### 2.2 按 kind

| kind | target-only 行 | 真多余 | 必要非标准 | 内部误暴露 | 测试专用 | 非候选 |
|---|---:|---:|---:|---:|---:|---:|
| type_alias | 140 | 0 | 71 | 5 | 0 | 64 |
| macro | 139 | 0 | 139 | 0 | 0 | 0 |
| member_function | 83 | 0 | 71 | 10 | 0 | 2 |
| class_template | 47 | 0 | 41 | 6 | 0 | 0 |
| class_partial_specialization | 43 | 0 | 41 | 2 | 0 | 0 |
| using_declaration | 41 | 2 | 28 | 7 | 1 | 3 |
| function_template | 32 | 0 | 28 | 1 | 0 | 3 |
| struct | 16 | 0 | 16 | 0 | 0 | 0 |
| namespace | 15 | 0 | 9 | 5 | 1 | 0 |
| constructor | 14 | 0 | 14 | 0 | 0 | 0 |
| variable | 14 | 0 | 12 | 2 | 0 | 0 |
| destructor | 13 | 0 | 3 | 0 | 0 | 10 |
| conversion_function | 11 | 0 | 11 | 0 | 0 | 0 |
| function | 3 | 0 | 0 | 1 | 0 | 2 |
| class | 2 | 0 | 2 | 0 | 0 | 0 |

### 2.3 四类口径统计（行 / 名字路径）

| 类别 | 行数 | 名字数 | 含义 / 动作 |
|---|---:|---:|---|
| 真多余（ADD） | 2 | 2 | 不在 GCC6.4 C++14 参考面、也非本库扩展/契约设施；删除公开名即可（内部改限定引用） |
| 必要但非标准（EXT） | 486 | 321 | 扩展模块、宏残留白名单、契约登记兼容设施、C++98 模拟表示；**保留 + 单独政策/论证** |
| 内部误暴露（LEAK） | 39 | 32 | 内部实现名出现在公开命名空间；**移入 detail / 降可见性 / 改名**（其中 2 行属正常内部命名） |
| 测试/工具专用（TEST） | 2 | 2 | 为契约测试公开的内部钩子；**保留待论证或移 detail + 同步测试** |
| 非候选（NA，方法学排除） | 84 | 66 | reference 清单漏采/表示差异；**不是多余面，不动作** |

### 2.4 差集口径对比（为什么不是 1712 行）

- **朴素逐行差集（module+kind+signature 全等）**：target 侧 1712 行“未匹配”。这是假象：target 把 C++14 变参模板按 C++98 展开成 0~8 元固定重载，而 reference 只记一行 `_Args...`；例如单个 `cxx14::deque::emplace` 在 target 有 34 行重载。
- **本审计口径（名字路径归并）**：去掉 namespace 前缀与模板实参后按“限定名路径”全局匹配（`std::`/`cxx14::` 等价），得到 **613 行 / 423 名字**；被归并掉的 1099 行属于：变参展开（0~8 元）、成员重载、`struct`-vs-`class`、alias-vs-class、继承 typedef、隐式声明等表示差异。
- 归一化对“同名不同 kind”也不敏感（如 `ratio_add` 在 reference 是 `type_alias`、target 是 `class_template`，视为同一公开名），避免把表示差异误报为多余面。

## 3. 判定口径与排除规则（可复现）

1. 读取两份 CSV，按 `qualname` 计算名字路径：删除前导 `std::`/`cxx14::`（及 `__cxx11`/`__gnu_cxx` 等内联命名空间），递归删除 `<...>` 模板实参，按 `::` 拼接。
2. `target` 行若其名字路径出现在 `reference` 的任意行 → 视为“已提供”，不进候选（这过滤了 R1 变参/重载展开、R4 alias-vs-class/struct::type 等表示差异）。
3. 剩余 613 行按以下规则分类（每行命中第一条；规则与 §4 分组一一对应）：
   - **NA 非候选**：标准/DR 要求但 reference 清单漏采（继承成员、未映射头、alias template、隐式析构），逐组核对 GCC 6.4 头或宿主 libstdc++（GCC 11/15）头后排除。
   - **EXT**：`module ∈ {move, variadic, version}`；`kind == macro`（宏白名单）；契约/注释明确登记的兼容设施与模拟表示。
   - **LEAK**：非扩展模块中，内部实现命名空间/类型/函数被放进 `cxx14` 公开作用域，且无公开契约。
   - **TEST**：仅因契约测试而公开、测试文件直接引用的内部钩子。
   - **ADD**：无 `<string>`/`<limits>` 模块却把 `std` 名 `using` 进 `cxx14` 的公开名。
4. 证据字段：`include/...:line` + `declaration`（均来自 `target.csv` 的 `source_file`/`line`/`declaration`）；契约依据引用 `docs/test-contract/*.md` 与 `docs/API分析/*.md`。
5. 范围限制：本次为静态公开面审计，不编译、不跑测试；action 的“风险”是 ABI/API/测试/消费者四维静态判断，真正落地前需按项目门禁（`api_guard`/`api_inventory`/layer/platform/contract）验证。

## 4. 候选清单（证据 / 风险 / 建议动作）

### 4.1 真多余（ADD，2 行）：删除公开名

| # | qualname | kind | 证据 | 风险 | 建议动作 |
|---|---|---|---|---|---|
| A1 | `cxx14::numeric_limits` | using_declaration | `include/cxx14/chrono/chrono.hpp:97`：`using ::std::numeric_limits;` | **低**：库无 `<limits>` 模块；仅 `chrono` 内部 3 处未限定使用（`chrono.hpp:338/346/359`），测试未引用 | 删除该 `using`，内部改 `(::std::numeric_limits<...>)` 限定；不改变 API 语义 |
| A2 | `cxx14::string` | using_declaration | `include/cxx14/error/system_error.hpp:45`：`using ::std::string;` | **低-中**：库无 `<string>` 模块；被 `include/cxx14/concurrency/future.hpp:136`（`virtual cxx14::string message(int) const`）的公开签名拼写与负向用例 `tests/negative/error/neg_error_category_copy.cpp:11` 引用 | 删除该 `using` 后公共签名拼写为 `::std::string`（同类型、ABI 不变）；同步负向用例与 `future.hpp` 签名拼写 |

> 说明：`cxx14::none` 看似同类，但 `type_traits.hpp:2492-2494` 注释明确它是 “owner 内部契约”（`common_type`/`is_constructible` 跨模块占位类型），且 `chrono.hpp:991-1039` 按 `::cxx14::none` 限定使用，**归入 EXT 保留**，不列入删除。

### 4.2 内部误暴露（LEAK，39 行；可执行迁移 37 行）

| # | 条目（qualname/命名空间） | 行数 | module | 证据（source_file:line / declaration） | 风险 | 建议动作 |
|---|---|---:|---|---|---|---|
| L1 | `CXX14_ATOMIC_FLAG_DATA_TYPE` | 1 | atomic | `include/cxx14/atomic/atomic.hpp:1138`：`typedef bool CXX14_ATOMIC_FLAG_DATA_TYPE;`（`__GCC_ATOMIC_TEST_AND_SET_TRUEVAL != 1` 时为 `unsigned char`） | 低：仅 `CXX14_ATOMIC_FLAG_BASE` 成员类型 | 移入 `detail::atomic`，公开类内限定引用 |
| L2 | `atomic_pointer_ops`（含 `fetch_add/fetch_sub/add_fetch/sub_fetch` 8 个成员） | 10 | atomic | `include/cxx14/atomic/atomic.hpp:1036`、`:1087`；如 `static _P fetch_add(_P*, ptrdiff_t, ptrdiff_t)` | 中：`CXX14_ATOMIC_BASE<T*>` 内部经它分派（`:1392`），同 TU 模板、无外部符号；契约未登记 | 移入 `detail::atomic`（改 `detail::atomic_pointer_ops`），`CXX14_ATOMIC_BASE` 指针特化内部限定引用 |
| L3 | `native_t`、`native_create`、`native_join`、`native_detach`、`native_self`、`native_yield`、`native_time_t` | 7 | concurrency | `include/cxx14/concurrency/thread.hpp:127-133`：`using detail::concurrency::native_*;` | 中：`thread.hpp` 实现按这些拼写调用；GCC `<thread>` 中是全局 `__gthread_*`（非公开 API），本库 detail 已有同名实体 | 删除 `cxx14` 层 using，实现内改 `detail::concurrency::` 限定；或保留待论证 |
| L4 | `execute_native_thread_routine` | 1 | concurrency | `include/cxx14/concurrency/thread.hpp:581`：`static void* execute_native_thread_routine(void* __p)` | 低：`static` 函数（内部链接），无外部 ABI；仅线程启动例程用 | 移入 `detail::concurrency`（或保持 static 并加内部注释） |
| L5 | `container_adaptor_detail` 命名空间 | 1 | container | `include/cxx14/container/queue.hpp:62`（`stack.hpp:64`）：内部 `__queue_equal/__queue_less/__stack_equal/__stack_less` 比较器 | 低：仅 queue/stack 适配器内部使用；`__` 前缀函数已被抽取器过滤，命名空间名仍泄漏 | 移入 `detail::container`（改 `detail::container::adaptor` 或并入现有 detail 命名空间） |
| L6 | `unique_ptr_detail` 命名空间 + `::swap` | 2 | smart_ptr | `include/cxx14/smart_ptr/unique_ptr.hpp:288`、`:186`：`template<typename _T1, typename _T2> inline void swap(_Ref_tuple<...>&, ...)` | 中：`unique_ptr::get_deleter` 返回类型经 `_Const_deleter_ref`（analysis report 已记录拼写差异），部分实现 helper 依赖 | 移入 `detail::smart_ptr`；需同步 `unique_ptr.hpp` 内部限定与 `get_deleter` 返回类型拼写 |
| L7 | `iterator_detail` 命名空间 | 1 | iterator | `include/cxx14/iterator/iterator.hpp:1771`（range 探测/宿主 tag 归一内部设施） | 中：`docs/API分析/12-iterator.md` B9 提到该实现；`reverse_iterator`/`distance` 等实现引用 | 移入 `detail::iterator`；保留 `normalize_iterator_*` 公开入口（EXT-CF）不变 |
| L8 | type_traits 内部探针：`constructible1_expr_id`、`constructible1_same_source`、`copy_construct_probe`、`constructible_ref_probe`（含 `test`/`value`）、`is_base_of_access_agnostic` | 10 | type_traits | `include/cxx14/type_traits/type_traits.hpp:2179-2273`（宏 `CXX14_TT_CONSTRUCT_EXPR_SFINAE` 系列实现） | 中：`is_constructible`/`is_convertible` 实现内部强依赖；属与 GCC 私有设施同形的实现探针（非标准名） | 移入 `detail::type_traits`；公开 trait 名不变 |
| L9 | `aligned_union::size_value` | 1 | type_traits | `include/cxx14/type_traits/type_traits.hpp:4771`：`static const ::std::size_t size_value = ...` | 低：非标准 static 成员（标准 `aligned_union` 只有 `alignment_value`/`type`，GCC 6.4/宿主 GCC11 均无）；契约 type_traits B32 只登记 `type` | 降为 `private`/`protected`（类内 `type` 仍可用） |
| L10 | `nullptr_t` | 1 | smart_ptr | `include/cxx14/smart_ptr/shared_ptr_base.hpp:288`：`typedef _Sp_nullptr_t* nullptr_t;` | **高**：与 cstddef/type_traits 契约「C 类不提供 `nullptr_t`」冲突（`docs/API分析/07-cstddef.md:17/27`、`docs/test-contract/type_traits.md` C24）；随伞头/包含顺序可见性变化；名字冒充标准类型但语义为 `_Sp_nullptr_t*` | **保留待论证**（见 §5-H1）：建议改名 `detail::smart_ptr::nullptr_t` 或 `_Sp_nullptr_marker`，同步 `shared_ptr(nullptr_t)` 重载拼写/测试；或修订契约登记为 B |
| L11 | `tuple_element::tuple_element_index_out_of_bounds_369`、`..._1575` | 2 | container / tuple | `include/cxx14/container/array.hpp:369`、`include/cxx14/tuple/tuple.hpp:1573`：`CXX14_STATIC_ASSERT_DEPENDENT(_Int < _Nm, tuple_element_index_out_of_bounds)` 生成的类域 typedef（名字含 `__LINE__`） | 低：仅编译期诊断名；但以 `type_alias` 行进入公开面 | 改 `private` 段或改用 `detail::` 的静态断言 helper（宏 `CXX14_STATIC_ASSERT*` 本身保留，见 EXT） |
| L12 | `cxx14::detail` 命名空间声明 | 1 | concurrency | `include/cxx14/concurrency/future.hpp:3526` | 无：按政策 detail 为内部命名空间，正常出现 | 保留（不计公开面） |
| L13 | `namespace variadic` 前向声明 | 1 | functional | `include/cxx14/functional/reference_wrapper.hpp:250`：`namespace variadic { template <typename _T, typename _TL> struct construct; }` | 无：variadic 是本库公开扩展模块，前向声明不扩大面 | 保留（可加注释说明前向声明用途） |

> 观察：抽取器已过滤以 `__` 开头的名字（如 `container_adaptor_detail::__queue_equal` 未进入 CSV），但**内部命名空间名、无下划线内部类型/函数、`CXX14_` 前缀类型仍会进入公开面**；这是 LEAK 类的共同根因。

### 4.3 测试/工具专用（TEST，2 行）

| # | 条目 | 行数 | 证据 | 风险 | 建议动作 |
|---|---|---:|---|---|---|
| T1 | `cxx14::functional_contract` 命名空间 + `::result_of` using | 2 | `include/cxx14/functional/functional.hpp:34`、`:37`：`namespace functional_contract { using detail::functional::result_of; using detail::functional::_Weak_has; }`；契约测试 `tests/unit/functional/result_of_test.cpp` 直接引用（含 `_Weak_has`），`tests/negative/functional/neg_functional_result_of_no_type.cpp:12` 引用；库内 `include/cxx14/concurrency/future.hpp:301/307` 使用 | 中：不是纯测试专用（库内 future 也依赖），移 detail 需同步 1 处 include/ 与 3 个测试文件；`_Weak_has` 以 `_` 前缀名字公开 | 保留待论证：若移 `detail::functional` 需同步 `future.hpp` 与 3 个测试；或保留并在 `docs/test-contract/functional.md` 明确“内部契约面” |

### 4.4 必要但非标准（EXT，486 行）：保留 + 单独政策

#### 4.4.1 本库扩展模块（268 行）

| 组 | 行数 | 名字数 | 证据/内容 | 风险 | 动作 |
|---|---:|---:|---|---|---|
| `move` 模块（模块 136 行中的 117 行扩展名；另 19 行 `move/forward/swap/move_if_noexcept/exchange` 与 std 同名，不算扩展名） | 117 | 71 | `include/cxx14/move/move.hpp`：`tag<T>`(:376)、`rvalue<T>`(:419)、`move_traits/move_traits_base`(:345/:368)、`make_rvalue`(:619)、`fwd`(:823)、`move_detail`(:72)、`tag_value`/`swap_dispatch` 等；README 17 模块表、`docs/API分析/14-move.md`、契约 `docs/test-contract/move.md` 均登记该模块为本库公开扩展 | API：非 std 名；与 C++14 `move/forward/swap/exchange` 语义对照但不可移植 | **保留**；在 API 报告中单列“扩展模块”，不计入 std C++14 兼容面（见 §6-P1） |
| `variadic` 模块 | 144 | 47 | `include/cxx14/variadic/typelist.hpp`：`null_type`(:29)、`typelist`(:35)、`concat/contains/index_of/push_back/push_front`；`variadic.hpp`：`variadic::construct`(:145)、0~8 元展开、`CXX14_TYPELIST*` 宏(:431)；README、`docs/API分析/20-variadic.md` 登记为公开扩展 | API/宏：扩展名 + 便利宏 | **保留**（同上） |
| `version` 模块 | 7 | 7 | `include/cxx14/version.hpp:19-34`：`CXX14_VERSION_MAJOR/MINOR/PATCH/ENCODE/VERSION/VERSION_STRING/VERSION_ATLEAST` | 无（版本宏是公开配置面；`cxx14.md` §7 白名单第③族） | **保留** |

#### 4.4.2 宏残留面（跨切面共 139 行；本节分类口径 115 行）

| 来源 | 行数 | 代表证据 | 说明 |
|---|---:|---|---|
| `detail/` 头（经公开头传递） | 68 | `include/cxx14/detail/platform/detect.hpp:213` `CXX14_PLATFORM_ID`；`detail/platform/compiler/attributes.hpp:84` `CXX14_FORCE_INLINE`；`detail/platform/abi/select.hpp:68` `CXX14_EP_BACKEND_*` | 全部落在 `docs/test-contract/cxx14.md` §7 宏白名单族（`CXX14_HAS_*`、`CXX14_COMPILER_*`、`CXX14_ARCH_*`、`CXX14_PLATFORM_*`、`CXX14_ABI_*`、`CXX14_GTHREAD_*`、`CXX14_EP_*`、`CXX14_PP_NARG*`、属性/内建宏等） |
| `atomic` 模块 | 37 | `detail/platform/compiler/atomic_raw.hpp:32` `CXX14_ATOMIC_RAW_ADD_FETCH`；`atomic_backend.hpp:111` `CXX14_ATOMIC_BACKEND_ID` | 白名单第③族；另有 10 个标准 `ATOMIC_*_LOCK_FREE` 宏与 reference 同名（非 target-only） |
| `chrono` 模块 | 8 | `detail/platform/os/backend.hpp:51` `CXX14_CLOCK_SOURCE_ID`；`chrono/chrono.hpp:72` `CXX14_CHRONO_HAS_STEADY_CLOCK` | 白名单第③族（其中 7 个由 detail 头传递） |
| `type_traits` 模块 | 2 | `include/cxx14/type_traits/type_traits.hpp:4833/4840` `CXX14_STATIC_ASSERT(_DEPENDENT)` | 公开能力宏（C++98 替代 `static_assert`，`docs/cxx14兼容说明.md` 有语法对照），白名单第③族 |
| `variadic` 模块 | 17 | `detail/platform/support/variadic_pp.hpp:139` `CXX14_TYPELIST`；`variadic/variadic.hpp:431-443` `CXX14_TYPELIST_1..8` | 扩展模块公开宏（README 明确 `CXX14_TYPELIST(...)` 为公开内容） |
| `version` 模块 | 7 | `include/cxx14/version.hpp` | 见 4.4.1 |

> 计数说明：宏共 139 行是跨切面汇总（按来源模块）；其中 `variadic` 17 行、`version` 7 行已计入 §4.4.1 的扩展模块行，故 §4.4.2 计入 EXT 分类的只有 115 行（`detail` 68 + `atomic` 37 + `chrono` 8 + `type_traits` 2），与 §2.3 的 486 行不重复计数。
>
> 风险/动作：宏无命名空间，消费者只要包含公开头就可使用；`detail/` 来源的 68 个宏属于内部实现但已被白名单承认（B 类残留）。**建议**：公开面统计/报告中把 `source_file` 位于 `include/cxx14/detail/` 的宏行标注为“内部宏残留”，不计入 std 兼容面；不要删除（会破坏平台适配与白名单门禁）。

#### 4.4.3 契约/注释登记的兼容设施与内部契约面（88 行）

| 组 | 行数 | 名字数 | 证据 | 风险 | 动作 |
|---|---:|---:|---|---|---|
| `CXX14_ATOMIC_BASE<T>`（类模板 + 指针偏特化 + 4 构造 + 2 转换 + 35 成员） | 43 | 23 | `include/cxx14/atomic/atomic.hpp:1229`（主模板）、`:1381`（`<_PTp*>` 偏特化）；自由函数形参类型 `atomic_fetch_add(CXX14_ATOMIC_BASE<_ITp>* __a, ...)`（`:1993`）；契约 `docs/test-contract/atomic.md` A2/A21 明确登记该名（对照 GCC `__atomic_base`） | **中-高**：`atomic<T>` 的公开基类，且是自由函数的公开形参拼写；改名/移动会改变源码拼写（ABI 不变，模板 inline） | **保留**（契约登记）；如需净化，只能改名 `detail::atomic_base` + 自由函数形参随之变化，需 ABI/契约联合裁决（§5-H3） |
| `CXX14_ATOMIC_LOCK_GUARD<Lock>` | 3 | 3 | `include/cxx14/atomic/atomic.hpp:218`；契约 A28 | 低：非标准名，已被契约登记 | 保留 |
| `atomic_contract` 命名空间 + 7 using | 8 | 8 | `include/cxx14/atomic/atomic.hpp:2176`（`using detail::atomic_ref_add` 等）；`smart_ptr/shared_ptr_base.hpp:361-382`、`concurrency/future.hpp:626` 使用；示例移植 `example/concurrentqueue/internal/cxx14_compat.hpp:251` 消费者使用；契约 A29/A31 | 中：内部引用计数原语公开化（被示例当公开契约面消费）→ 已是事实 API | 保留（契约登记，改为“兼容设施/公开契约面”） |
| `CXX14_ATOMIC_FLAG_BASE` | 1 | 1 | `include/cxx14/atomic/atomic.hpp:1197`，`atomic_flag` 公开基类；source 注释：POD、standard-layout、C 互操作 | **中**：移动命名空间会改变公开基类观测（`is_base_of`/布局声明） | 保留待论证（§5-H4） |
| `spinlock` | 6 | 6 | `include/cxx14/atomic/atomic.hpp:163`；README atomic 模块内容、契约 A27；`shared_ptr` 锁后端使用 | 低：非标准扩展名，契约登记 | 保留 |
| `cxx14::container::*`（`allocator`/`new_allocator`/`less`；`__alloc_*` 已被过滤） | 4 | 4 | `include/cxx14/container/container.hpp:55-63`（“owner 内部契约”注释）；`docs/test-contract/cxx14.md` §10 登记“文档化 `cxx14::container::*` 内部契约面”；容器单测 10 个文件直接使用 `cxx14::container::allocator` | 中：非 std 组织名，测试/契约消费 | 保留（内部契约面），在公开面报告中标注“非 std、不承诺稳定” |
| `cxx14::memory::*` 别名集 + `new_allocator`/`memory::make_unique` | 9 | 9 | `include/cxx14/memory/allocator.hpp:34-56`；`memory/memory.hpp:52` 注释、`smart_ptr/unique_ptr.hpp:1325`；契约 memory #40；`tests/unit/memory/memory_smoke_test*.cpp` 使用 `cxx14::memory::make_unique` | 中：GCC 私有名 `__alloc_rebind/__alloc_traits` 公开化（契约 #24/#25 登记 B 类） | 保留（契约登记） |
| `invoke` | 1 | 1 | `include/cxx14/functional/invoke.hpp:1268` `using detail::functional::invoke;`；`docs/API分析/11-functional.md:15/28/36` 明确“C++17 名字，本库作为 INVOKE 语义公开扩展”；`tests/unit/functional/invoke_test.cpp` | 低-中：C++17 名出现在 C++14 库（已登记为公开扩展） | 保留 |
| iterator B6 归一入口（`normalize_iterator_tag`/`iterator_category_t`/`normalize_iterator_category`） | 3 | 3 | `include/cxx14/iterator/iterator.hpp:318-333`；契约 iterator #39/#40、`docs/API分析/12-iterator.md` B6 | 低：公开扩展（互操作承诺） | 保留 |
| `seq_at` 与 `make_index_sequence::type` 等 | 7 | 7 | `include/cxx14/utility/index_sequence.hpp:155-194`；契约 utility #37、K5（C++98 无 alias template 的载体名） | 低：非 std 名的 C++98 实现载体 | 保留 |
| `is_reference_wrapper` | 2 | 1 | `include/cxx14/functional/bind.hpp:116/121`；契约 functional #27 明确“无 std 对应、R2 由 A 改 B、不承诺与 std 等价” | 中：消费者可能误当标准 trait | **保留待论证**（建议后续移 `detail::functional` 并保持 bind 内部使用；见 §5-H5） |
| `cxx14::none` | 1 | 1 | `include/cxx14/type_traits/type_traits.hpp:2492-2494`（注释登记为 owner 内部契约）；`chrono.hpp:991-1039` 按 `::cxx14::none` 使用 | 低：内部跨界占位类型 | 保留（内部契约面） |

#### 4.4.4 C++98 表示模拟（15 行）

| 组 | 行数 | 证据 | 风险 | 动作 |
|---|---:|---|---|---|
| `struct+_enum` 模拟 scoped enum（`future_errc`/`launch`/`future_status` 的构造与 `operator _enum`） | 6 | `include/cxx14/concurrency/future.hpp:92/102/103`、`:191/200/201`、`:270/279/280`；契约 concurrency #20 记录 `_enum` 口径 | 中：`_enum` 转换/构造额外公开，但 `switch`/比较惯用法依赖 | 保留（模拟机制）；在契约中继续登记 |
| safe-bool 转换（`unique_lock`/`shared_lock`/`error_code`/`error_condition`/`unique_ptr`） | 6 | `concurrency/mutex.hpp:607`、`shared_mutex.hpp:412`、`error/system_error.hpp:301/376`、`smart_ptr/unique_ptr.hpp:608/905`：`operator _Bool_type()/operator _UnspecifiedBoolType()` | 中：转换函数签名暴露内部 `_Bool_type`/`_UnspecifiedBoolType` 名 | 保留（C++98 惯用法，等价 `explicit operator bool`） |
| 容器/适配器 `operator=(const tag<...>&)` | 3 | `include/cxx14/container/queue.hpp:123`、`stack.hpp:129`、`priority_queue.hpp:137` | 中：额外 tag 重载（move 载体路径） | 保留（move 模块 tag 移动语义入口） |

### 4.5 非候选（NA，84 行 / 66 名字）：reference 清单漏采/表示差异

| 组 | 行数 | 理由与验证证据 |
|---|---:|---|
| iterator 五件套 typedef（`back_insert_iterator`/`front_insert_iterator`/`insert_iterator`/`istream_iterator`/`istreambuf_iterator`/`ostream_iterator`/`ostreambuf_iterator`/`reverse_iterator`） | 37 | 标准成员类型；GCC 6.4 经 `std::iterator` 基类提供，reference 只记基类未展开继承成员（`third_party/gcc-6.4/include/c++/6/bits/stl_iterator.h`：`class back_insert_iterator : public iterator<output_iterator_tag, void, void, void, void>`） |
| `std::function` 析构（9 个特化） | 9 | GCC 6.4 `std::function` 无显式析构（隐式声明，`functional:1834` 起），reference 无行；target 因 C++98 实现显式声明，属标准 API 表示差异 |
| type_traits `add_lvalue_reference::type`/`remove_pointer::type` 等 | 10 | GCC 6.4 C++14 以 alias template 实现，无 `::type` 嵌套行；标准要求 `::type`，target 的 struct 形态是等价/更标准表示 |
| atomic 定宽别名 `atomic_int8_t…atomic_uint64_t` | 8 | **LWG 2441（Exact-width atomic typedefs should be provided）**；GCC 6.4 未实现（`grep -rn atomic_int8_t third_party/gcc-6.4/include` 为空），宿主 libstdc++（GCC 11+，`/usr/include/c++/11/atomic:1107` 注释 “LWG 2441”）提供 → 标准/DR 要求，非多余 |
| `std::atomic<T>::value_type/difference_type`（含 `CXX14_ATOMIC_BASE` 名下 2 行） | 5 | 标准成员；reference 经 `__atomic_base` 继承口径未展开；宿主 libstdc++ `atomic:64/198` 有 `using value_type = …` |
| error `exception_ptr` 家族（`current_exception`/`rethrow_exception`/`make_exception_ptr`/`exception_ptr` using） | 4 | 标准名，定义在 `bits/exception_ptr.h`；reference error 模块 `files` 未映射该头 → 漏采 |
| `shared_ptr::owner_before`（2 个重载） | 2 | 标准成员 [util.smartptr.shared.cmp]；reference 以 `__shared_ptr`/`__weak_ptr` 内部名记录（`bits/shared_ptr_base.h:1085/1447`） |
| `std::less` 的 `first_argument_type`/`second_argument_type`/`result_type` | 3 | C++98/11 兼容 typedef，GCC 6.4 经 `binary_function` 基类（`bits/stl_function.h:381`），reference 记基类未展开 |
| `future::swap`/`shared_future::swap` | 2 | 标准成员（libc++ 明确声明：`/usr/include/c++/v1/future:951/1920`）；reference/GCC 6.4 未显式给出 |
| `priority_queue::value_compare` | 1 | 标准成员类型（宿主 GCC 11 `bits/stl_queue.h:493`）；GCC 6.4 未定义，契约 container #29 已登记 A |
| `memory` 模块顶层 `allocator_arg`/`allocator_arg_t` | 2 | 标准名，定义在 `bits/uses_allocator.h`，reference memory 模块未映射该头 |
| `once_flag::~once_flag` | 1 | 标准隐式析构；reference 无显式行，target C++98 实现显式声明 |

> **1.0.8 更正（追加注释，不覆写 1.0.3 原判定）**：上表 `future::swap`/`shared_future::swap` 行「标准成员（libc++ 明确声明）」的判定经 1.0.7/1.0.8 两轮实测**有误**——C++14 `[futures.unique_future]`/`[futures.shared_future]` 均不存在成员 `swap`（GCC 6.4 `future` 类只有私有 `_M_swap`；本机 libstdc++ 15 实测 `std::future<int> a, b; a.swap(b);` 编译失败）。二者应判为**非标准扩展**并保留 B（见 `classification-1.0.7.md` §3、`b-review/runtime.md` §3.3、`classification-1.0.8.md` §4.1）。1.0.3 原结论保留在此以便追溯，不回写历史。

### 4.6 重点模块覆盖说明（任务要求逐项）

- **`detail` 模块（68 行）**：`target.csv` 中 detail 模块 **100% 是宏**，无类/函数/别名；全部来自 `include/cxx14/detail/**` 且落在 `docs/test-contract/cxx14.md` §7 的宏白名单族（见 4.4.2）。结论：**不是“误暴露的公开类/API”，而是宏无法命名空间隔离导致的“内部宏残留面”**；建议在公开面报告中按来源路径标内部、不计 std 兼容面，不在 1.0.3 删除（删除会破坏平台适配与白名单门禁）。
- **`move`（117）/`variadic`（144）**：均为 README 与 `docs/API分析/14-move.md`、`20-variadic.md`、测试契约登记的**本库公开扩展模块**，**不从库公开面剔除**；但必须从“std C++14 兼容面”统计中单列剔除（否则任何 `--strict-extra` 门禁都会长期红）。当前 `api-inventory-report.md` 已把它们标为“扩展”但不进 `allowed_extra`/配置，属口径缺口（§6-P1）。
- **`cstddef`（0 target-only 行）**：target 3 行 = `size_t`/`ptrdiff_t`（`using ::std::…`）+ `max_align_t`（`include/cxx14/cstddef.hpp:42` `using detail::max_align_t`），名字路径均在 reference 中。注意：`max_align_t` 的**实体定义在 detail**，公开 typedef 直指内部类型；九机报告已登记 macOS/arm64 对齐 16 vs libc++ 8 的 B 类边界。`nullptr_t` 在 cstddef 侧属 C 类不提供，但 smart_ptr 侧存在同名公开 typedef（§5-H1）。
- **`cstdint`（0 target-only 行）**：28 行均为 `using detail::intN_t/uintN_t/…`（`include/cxx14/cstdint.hpp:55-90`），名字路径全部在 reference（cstdint 的 113 行参考面包含 55 个定宽 limits/常量宏与 28 个 typedef 等）。注意两点：① 公开 typedef 指向 detail 实体（内部定义成为公开 ABI 的底层类型）；② reference 的 55 个 `INT*_MIN/MAX` 等宏在 target.csv 中不可见（宿主透传宏，见 §7-Q2），属抽取口径问题而非“多余面”。
- **`std` 公开面中的宏/兼容设施/内部名**：宏 139 行（4.4.2）；兼容设施 88 行（4.4.3，`CXX14_ATOMIC_BASE`/`atomic_contract`/`spinlock`/`invoke`/B6 等）；内部名 37 行（4.2 LEAK 可执行部分）。
- **`algorithm`/`bitset`/`typeindex`**：名字路径口径 target-only = 0。注意 `api-inventory-report.md` 中 algorithm 顶层“多余 43”是**按模块局部对账**产生的（target `algorithm/algorithm.hpp` 传递包含 functional/utility 头，把 `addressof`/`bit_and`/`pair` 等 std 名带入 algorithm 模块），这些名字在全局 reference 面都有 → 不属于本审计的“多余公开面”，但属报告口径噪声（§7-Q1）。

## 5. 高风险项（按优先级）

- **H1 `cxx14::nullptr_t` 与 C 类契约冲突（最优先）**：`smart_ptr/shared_ptr_base.hpp:288` 在 `cxx14` 公开作用域把 `_Sp_nullptr_t*` 命名为 `nullptr_t`；而 `docs/API分析/07-cstddef.md:17/27`、`docs/test-contract/type_traits.md` C24、`docs/test-contract/functional.md` #49 均声明“C++98 无 nullptr 关键字，`nullptr_t` C 类不提供”，且 `tests/negative/functional/neg_functional_nullptr_t_absent.cpp` 以“未声明”为预期。实际消费者（伞头/含 smart_ptr 时）可以写出 `cxx14::nullptr_t`，且 `tests/unit/smart_ptr/shared_ptr_test.cpp:59` 正在使用它。风险：**契约自相矛盾、名字语义冒充标准类型、可见性随包含顺序变化**。动作：保留待论证，建议改名 `detail::smart_ptr` 标记（如 `_Sp_nullptr_marker`），公开重载仍用该 marker 类型；或明确修订契约为 B 类并登记。
- **H2 扩展模块被计入 C++14 公开面（口径风险）**：`move`+`variadic`+`version` 268 行是本库扩展，占 target-only 的 43.7%；若“std C++14 公开面”不单列扩展模块，任何严格 extra 门禁都无法收敛。动作：在 `tools/config/api_inventory.json`/报告口径中把三模块标记为 extension（`allowed_extra` 或新增 `extension_modules`），并在本审计清单中排除。
- **H3 `CXX14_ATOMIC_BASE` 兼容性**：43 行、`atomic<T>` 公开基类 + `atomic_fetch_*` 自由函数公开形参类型（契约 A2/A21）。语义上它是 GCC `__atomic_base` 的对位实现，名字带 `CXX14_` 内部前缀却事实上是公开 ABI/API 拼写。移动/改名会破坏源码兼容（模板 inline，无二进制 ABI），但需契约/ABI 政策裁决；1.0.3 建议**不动**，仅登记为“兼容设施”。
- **H4 `CXX14_ATOMIC_FLAG_BASE` 公开 POD 基类**：`atomic_flag : public CXX14_ATOMIC_FLAG_BASE`，source 注释以 standard-layout/C 互操作为设计目的。移动命名空间/改名会改变公开基类观测（`is_base_of`、布局声明），风险中；建议保留待论证，若净化需与 ABI/layout 门禁（`check_layout.py`）联合评审。
- **H5 `is_reference_wrapper` 与 `functional_contract`**：前者无 std 对应（契约 #27 B 类），消费者可能误当标准 trait；后者是“契约测试 + future 内部”双用途公开钩子（含 `_Weak_has` 下划线名）。两者都建议在 1.0.3 保留、后续重构统一移入 `detail::functional` 并同步测试。
- **H6 宏残留面 139 行**：无命名空间隔离，`detail/` 内部宏（68）与平台选择宏对消费者可见；`cxx14.md` §7 已白名单登记，但公开面口径若把宏当“公开 API”会误导。动作：口径标注 + 保持白名单门禁，不删除。
- **H7 `cxx14::string`/`cxx14::numeric_limits` 公开注入 std 名**：低风险但自相矛盾（`system_error.hpp:45` 注释写“本库不在 cxx14 内注入 std 名字”，行为却注入了）。动作：按 §4.1 删除，注意 `future.hpp:136` 签名拼写与 1 个负向用例。
- **H8 内部命名空间族**（`native_*`、`container_adaptor_detail`、`unique_ptr_detail`、`iterator_detail`、`move_detail`）：前四者建议移 `detail::*`；`move_detail` 在扩展模块内（117 行已归 EXT），更名 `detail::move` 属跨模块大改，建议后续独立任务。

## 6. 建议动作汇总

### 6.1 动作汇总（41 行候选 + 5 项待裁决）

| 动作 | 条目 | 行数 | 落地要点 / 验证 |
|---|---|---:|---|
| **删除公开名** | A1 `numeric_limits`、A2 `string` | 2 | 内部限定引用；同步 `future.hpp` 签名拼写与 1 个负向用例；跑 `api_guard`/`api_inventory`（预期 target-only 减 2） |
| **移入 detail / 降可见性** | L1~L9、L11（atomic flag 数据类型、`atomic_pointer_ops`、`native_*`、`execute_native_thread_routine`、`container_adaptor_detail`、`unique_ptr_detail`、`iterator_detail`、traits 探针、`aligned_union::size_value`、静态断言 typedef） | 36 | 全部为模板/static/inline 实现设施，无外部符号 ABI；逐组跑对应模块单测 + `clang-format`/layer/platform 门禁 |
| **保留待论证（属于 41 行内的 3 行）** | L10 `nullptr_t`（1 行）、T1 `functional_contract`（2 行） | 3 | 需 lead/ABI 政策裁决（H1/H5）；本轮只登记，不改公开面 |
| **另行裁决（不计入 41 行）** | `CXX14_ATOMIC_FLAG_BASE`（1 行）、`is_reference_wrapper`（2 行）、`move_detail` 更名（属 EXT-move 117 行内） | 3 行 + 1 项 | 需 ABI/layout/重构任务（H4/H5）；本轮只登记 |
| **契约口径** | EXT 486 行 | — | 不改源码；在 API 报告/配置中登记扩展模块与宏白名单，避免“多余面”长期红 |

### 6.2 制度/口径建议（不涉及 C++ 源码）

- **P1**：`tools/config/api_inventory.json` 增加“扩展模块”登记（`move`/`variadic`/`version`），`api_diff.py` 报告把扩展模块单列；否则 `--strict-extra` 无法作为门禁。
- **P2**：`tools/api_surface.py` 对 target 抽取增加“内部来源过滤”：`source_file` 在 `include/cxx14/detail/` 下的行默认标记 `internal`（不进入“std 兼容公开面”统计），宏仍保留在 total 供白名单对账。
- **P3**：把本文件 §4.2 的 LEAK 组转成“公开面净化白名单/负向测试”：每移一组，`api_guard` 增加一条“不得再公开该名”的锁定，防止回退。
- **P4**：LEAK/ADD 变更属公开面收缩，按项目语义应 minor 版本并更新 `CHANGELOG.md`；本轮仅审计，不 bump 版本（默认 `CXX14_VERSION_PATCH` 仍为 2）。

## 7. 未决问题

- **Q1 参考面口径**：`reference.csv` 由 vendored GCC 6.4 抽取，存在已知漏采（summary 记录 unmapped 已过滤 1767 行）：`bits/exception_ptr.h`、`bits/uses_allocator.h` 等未映射头，继承成员未展开，alias template 的 `::type` 无行。本审计对 84 行逐组做了头文件/标准核对后排除，但**建议下一轮把“标准条文核对”固化进工具**（而非依赖 CSV 单一口径），否则“多余面”清单会周期性误报。
- **Q2 `cstdint` 定宽宏**：reference cstdint 113 行含 55 个 `INT*_MIN/MAX`/`SIZE_MAX` 等宏；`target.csv` 无这些宏（宿主 `<stdint.h>` 透传，`detail/platform/compiler/stdint_limits.hpp` 定义）。这是抽取口径（宏来源为宿主头）还是 target 缺面？需 task-1/抽取工具 owner 确认；不属于“多余面”，但影响两表对账完整性。
- **Q3 `nullptr_t` 裁决**：改名/降 detail（需改 shared_ptr 重载拼写 + 2 个单测 + 1 个负向用例）还是修订契约为 B 类“提供 `_Sp_nullptr_t*` 记号的 `cxx14::nullptr_t`”？建议 lead 裁决；本审计倾向“改名 + 契约维持 C 类”。
- **Q4 `CXX14_ATOMIC_BASE` / `CXX14_ATOMIC_FLAG_BASE` 政策**：是否接受“`CXX14_` 前缀=内部命名但契约登记为公开兼容设施”的现状？若要求彻底 detail 化，需同步改自由函数形参拼写与契约 A2/A21/A28，属独立缺陷任务。
- **Q5 内部命名空间更名范围**：`move_detail`/`unique_ptr_detail`/`iterator_detail`/`container_adaptor_detail` 是否在 1.0.3 一并做？`move_detail` 被 move/容器/智能指针/tuple/utility 多模块实现引用，建议拆独立任务并做全量回归。
- **Q6 `functional_contract` 归属**：移 `detail::functional`（同步 `future.hpp` + 3 个测试）还是保留并在契约中登记“内部契约面”？涉及测试可读性，建议与 task-1 的报告口径一起定。
- **Q7 `detail` 宏是否算公开面**：`cxx14.md` §7 以“B 类宏残留白名单”承认其存在；本审计建议在“std 兼容面”统计中排除 `detail/` 来源。需与 `api_inventory` 配置/门禁 owner 对齐后再改 `allowed_extra`。

## 8. 复现命令

> 审计脚本为临时脚本（按任务约束不提交），核心口径已固化在 §3；以下命令可在仓库内独立复现关键数字。

```bash
cd <repo>   # 本 worktree：/home/wpx/桌面/tmp/cxx14-worktrees/103-extra
# 0) 输入规模
wc -l docs/API分析/api-surface/reference.csv docs/API分析/api-surface/target.csv
# reference.csv 3973 / target.csv 4376（含表头）

# 1) 名字路径差集：613 行 / 423 名字；朴素逐行差集 1712 行
python3 - <<'EOF'
import csv, re, collections
D = "docs/API分析/api-surface/"
def load(n):
    with open(D + n, newline="", encoding="utf-8") as f:
        return list(csv.DictReader(f))
ref, tgt = load("reference.csv"), load("target.csv")
T = re.compile(r"<[^<>]*>")
def norm(q):
    out = []
    for s in q.split("::"):
        s2 = s
        while T.search(s2):
            s2 = T.sub("", s2)
        s2 = s2.strip()
        if s2 in ("std", "cxx14", "__cxx11", "__gnu_cxx", "__debug", "__profile") or not s2:
            continue
        out.append(s2)
    return "::".join(out)
rn = set(norm(r["qualname"]) for r in ref)
ex = [r for r in tgt if norm(r["qualname"]) not in rn]
print("target-only rows:", len(ex), "distinct name paths:", len(set(norm(r["qualname"]) for r in ex)))
print("by module:", dict(collections.Counter(r["module"] for r in ex)))
EOF

# 2) 逐类计数（与 §2.3 一致：NA 84 / EXT 486 / LEAK 39 / TEST 2 / ADD 2）
#    分类规则见 §3（逐行命中第一条）；完整临时脚本运行方式：
#    python3 /home/wpx/桌面/tmp/extra_audit.py   # 输出 /home/wpx/桌面/tmp/extras_classified.txt

# 3) 关键证据抽查
grep -n "using ::std::numeric_limits" include/cxx14/chrono/chrono.hpp
grep -n "using ::std::string" include/cxx14/error/system_error.hpp
grep -n "typedef _Sp_nullptr_t\* nullptr_t" include/cxx14/smart_ptr/shared_ptr_base.hpp
grep -n "struct CXX14_ATOMIC_BASE\|CXX14_ATOMIC_FLAG_DATA_TYPE" include/cxx14/atomic/atomic.hpp | head
grep -n "namespace container_adaptor_detail\|namespace unique_ptr_detail\|namespace iterator_detail" \
    include/cxx14/container/queue.hpp include/cxx14/smart_ptr/unique_ptr.hpp include/cxx14/iterator/iterator.hpp
grep -n "CXX14_STATIC_ASSERT_DEPENDENT(_Int < _Nm" include/cxx14/container/array.hpp
grep -n "static const ::std::size_t size_value" include/cxx14/type_traits/type_traits.hpp

# 4) 参考面漏采核对（GCC 6.4 vs 宿主 libstdc++）
grep -rn "atomic_int8_t" third_party/gcc-6.4/include/c++/6 | head    # 空 → GCC6.4 未实现 LWG2441
grep -n "LWG 2441\|atomic_int8_t" /usr/include/c++/11/atomic | head   # 宿主提供（DR 2441）
grep -n "current_exception\|make_exception_ptr" third_party/gcc-6.4/include/c++/6/bits/exception_ptr.h | head
grep -n "owner_before" third_party/gcc-6.4/include/c++/6/bits/shared_ptr_base.h | head
```

---

**审计结论**：1.0.3 真正可执行的“多余公开面”收缩为 41 行（删除 2、移 detail/降可见性 36、契约处置 3），其中无高风险删除项；风险集中在 `nullptr_t` 契约矛盾、扩展模块口径、`CXX14_ATOMIC_*` 公开基类/宏残留面。建议按 §6.1 先行落地低风险 38 行（A1/A2 + L1~L9/L11），同时由 lead 裁决 H1/H3/H4/H5 后再处理 `nullptr_t` 与原子基类。

---

## 9. 1.0.3 执行结果（task-4 回填，2026-12-15）

> 基线：`main@9e39589b`（本审计基于 `main@249d940c`，结论未变）；执行分支 `feat/103-prune`。
> 完整变更/验证证据见同目录 `prune-report.md`。

### 9.1 已执行（39/41 行）

| 动作 | 条目 | 结果 |
|---|---|---|
| 删除公开名 | A1 `cxx14::numeric_limits`、A2 `cxx14::string` | 已删除 using；内部/公开签名改 `::std::numeric_limits` / `::std::string`（同类型、ABI 不变） |
| 移入 detail | L1 `CXX14_ATOMIC_FLAG_DATA_TYPE`、L2 `atomic_pointer_ops`、L3 `native_*`、L4 `execute_native_thread_routine`、L5 `container_adaptor_detail`、L6 `unique_ptr_detail`、L7 `iterator_detail`、L8 type_traits 探针 | 全部内化到 `detail::{atomic,concurrency,container::adaptor,smart_ptr,iterator,type_traits}`；公开拼写相应限定 |
| 降可见性 | L9 `aligned_union::size_value`、L11 静态断言 typedef ×2 | L9：private + `_M_size_value`；L11：private + `_` 前缀（抽取器过滤）；标准公开面 `type`/`alignment_value` 不变 |
| 内部化 | L10 `cxx14::nullptr_t` | 标记类型收进 `detail::smart_ptr::nullptr_t`；`shared_ptr/unique_ptr` 空指针构造/比较语义不变；契约维持 cstddef #20「不提供」 |
| 复算 | target 公开面 | 4376 → 4337 行（−39）；名字路径 target-only 613 → 574 行 / 423 → 391 名字，与上表逐项对应，0 新增 |

### 9.2 保留待后续（2/41 行 + 政策项）

- **T1 `functional_contract`（2 行）**：维持 §4.3 结论，保留至 1.0.4 统一移 `detail::functional` 并同步 `future.hpp` + 3 个测试；本版未静默改名。
- **H3/H4 `CXX14_ATOMIC_BASE` / `CXX14_ATOMIC_FLAG_BASE`**：按任务约束保留源码拼写与 ABI，本版不动。
- **H5 `is_reference_wrapper` / Q5 `move_detail`**：不在本版范围，维持原建议。
- **H6/P1/P2 宏与扩展模块口径**：move/variadic/version 与宏白名单保留；口径单列属 1.0.4 工具工作。
- **L12/L13**：按原判定保留（正常内部命名）。
- **`cxx14::get`（classification D，2 行）**：不在本 41 行清单内，保留待 1.0.4 与分类并集处理。

### 9.3 验证

`prune-report.md` §5：默认 ctest 237/237、tools pytest 1264/1264、覆盖率 100%、`tools_audit --gate` PASS、`api_inventory_gate` PASS，新增 13 条负向用例全 PASS。
