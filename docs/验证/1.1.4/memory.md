# memory 模块 · 1.1.4 属性审计报告（explicit / safe-bool / 隐式转换 / move-only）

| 项 | 内容 |
|---|---|
| 版本 / 属性族 | 1.1.4 / **explicit 构造与转换、safe-bool、禁止错误隐式转换、move-only** |
| 模块 | `memory`（公开头 `include/cxx14/memory/{memory,allocator}.hpp`；`detail/memory/**` 6 头；`allocator`/`new_allocator` 实体在容器支撑层、`addressof`/`destroy`/`uninitialized_*` 在容器支撑层、`default_delete`/`make_unique`/`unique_ptr` 在 smart_ptr，均经 `memory.hpp` 转发/暴露，审计边界见 §1） |
| worktree / 分支 | `/home/wpx/桌面/tmp/cxx14-114-worktrees/memory` / `ver114/memory`（基于 1.1.3 tag `4a0f6002` 新建独立 worktree） |
| 参考 | C++14 [allocator.requirements]/[allocator.traits]/[allocator.uses]/[pointer.traits]/[ptr.align]/[util.dynamic.safety]；**vendored GCC 6.4 libstdc++（C++14 真参考）** 与 GCC 15 std 双 oracle；编译器 GCC 15 + Clang 22（C++98/C++14 双模式） |
| 结论 | **P0 = 1（已修复）**：`allocator_traits<allocator<void>>::max_size(a)` 在 C++14 应 ill-formed（std GCC 6.4/15 均拒绝），1.1.3 因回退式 `sizeof(value_type)` 对 `void` 是 GNU 扩展（仅 `-Wpointer-arith` 告警）→ 默认档静默可调用；1.1.4 改为对 `void` 硬错（非 void 回退值不变）。**其余 explicit/隐式转换面与 std 一致**：`allocator_arg_t` explicit 默认构造、allocator/new_allocator 异型转换、`uses_allocator` 15 组矩阵、`allocator_traits` 类型/传播/回退/构造、`pointer_traits`、`align`、`addressof`、函数指针类型、tag-move 分配器全部对齐。**B/P1 = 8 项登记**（pointer_safety scoped-enum 载体、allocator_arg_t triviality、C++98 alias-template 载体、construct 转发、uses_allocator 分派、allocator→new_allocator 关系 oracle、Clang C++98 私有成员 SFINAE、跨模块暴露边界）；P2 = 文档/契约同步 |
| 验证 | 全量构建（`-j3`）+ `ctest -j3` **308/308 通过**（新增 `memory_explicit_conversion_test` 6 TEST）；负向 memory 15/15 PASS；g++/clang++ 严格档 0 告警；对拍矩阵见 §2 |

## 1. 审计口径与范围边界

- 1.1.4 判级指向：`explicit` 单参构造/转换、safe-bool、C++14 禁止/要求的隐式转换、move-only 隐式/拷贝路径。
- **审计边界（重要）**：memory 公开聚合头 `memory/memory.hpp` 的组成：
  - 本模块自有实体：`detail/memory/{allocator_traits,pointer_traits,uses_allocator,pointer_safety,align,traits_probe}.hpp` + `memory/{memory,allocator}.hpp` 转发层；
  - 转发/暴露的外部实体：`allocator`/`new_allocator`/`__alloc_*`（容器支撑层 `detail/container/allocator.hpp`，owner=container）、`addressof`/`destroy`/`uninitialized_*`（`detail/container/memory.hpp` + `platform/support/addressof.hpp`，owner=container/platform）、`default_delete`/`make_unique`/`unique_ptr`（smart_ptr，owner=smart_ptr）。
  - 本轮写范围 = `include/cxx14/memory`、`include/cxx14/detail/memory`、`tests/unit/memory`、`docs/验证/1.1.4`。对外部实体做**暴露面/转换语义对拍**（read-only 探针），其内部 explicit/move 审计归各自 1.1.4 任务；跨模块发现见 §4 B6/B8。
- 方法：
  1. **表达式矩阵**：44 + 26 + 28 + 14 = **112 case** ×（std15 / std64 / cxx14；C++14 模式 14 case 为 std14 vs cxx14 头）覆盖 allocator_arg_t/pointer_safety/hooks/align/allocator/new_allocator/allocator_traits/pointer_traits/addressof/函数指针/构造与析构；
  2. **trait 矩阵**：70 + 20 = **90 项** `is_convertible`/`is_constructible`/`is_trivial`/`is_empty`/copy-move/`uses_allocator`/`allocator_traits` 成员 × 3 列；
  3. **运行探针**：allocator_traits::construct（uses-allocator 注入与否）、destroy、max_size 回退值、allocator 成员、align、pointer_safety、tag-move 分配器、`make_unique`/`default_delete` 暴露面；
  4. 修复前后编译对照（1.1.3 归档头 vs 1.1.4）+ 全量 ctest/负向/门禁/严格档（GCC/Clang × C++98/C++14）。
- 探针（只读资产）：`/home/wpx/桌面/tmp/cxx14-probe-reports/probes/1.1.4-memory/`（`run_matrix.py`/`run_matrix1_final.py`/`run_matrix2.py`/`run_matrix3.py`、`traits_probe.py`/`traits_probe2.py`、`run_cxx14mode.py`、`cases/at_max_size_void.cpp`、`out/*`）。

## 2. 对拍结果

### 2.1 P0：`allocator_traits<allocator<void>>::max_size` 修复前后

| 配置 | 1.1.3（旧回退 `sizeof(value_type)`） | 1.1.4（`__max_size_value_size` 辅助体） | std GCC 6.4 / 15 |
|---|---|---|---|
| 默认档（无 `-pedantic-errors`） | **COMPILED**（`-Wpointer-arith` 告警） | **REJECTED**（`'value' is not a member of __max_size_value_size<void, true>`） | REJECTED |
| 严格档（`-pedantic-errors`） | REJECTED | REJECTED | REJECTED |
| `MinAlloc`（无 max_size、value_type=int）回退值 | `SIZE_MAX/sizeof(int)` | `SIZE_MAX/sizeof(int)`（不变，运行验证） | 同 |

证据：`cases/at_max_size_void.cpp`；`/tmp/mem113include`（`git archive 1.1.3`）对照编译；`out/matrix3_after.txt` 中 `at_max_size_void` 三列 R/R/R。

### 2.2 表达式矩阵汇总（112 case）

| 文件 | case 数 | DIFF | 分类 |
|---|---|---|---|
| `out/matrix1_final.txt` | 44 | 1（+1 oracle） | `at_rebind_alloc_std`（C 类：C++14 alias template 不提供，负向锁定）；`alloc_to_na` 为 GCC15/GCC6.4 oracle 差异（cxx 随 GCC6.4） |
| `out/matrix2_after.txt` | 26 | 6 | 5 项 pointer_safety 载体 B（`ps_staticcast_0/2`、`ps_cmp_int`、`ps_arith`、`ps_from_get_int`）+ `at_rebind_alloc_std`（C 类）；`alloc_to_na` oracle |
| `out/matrix3_after.txt` | 28 | **0** | allocator 成员 / 函数指针 / pointer_to / construct(UA) / tag-move 分配器 / traits bool 转换 / move-only 分配器 soccc 全部一致 |
| `out/cxx14mode.txt`（C++14 模式） | 14 | 3 | `ps_staticcast_0`（B）、`at_rebind_alloc`（C 类）、`pt_rebind_alias`（B：C++98 无 alias template）；`aarg_brace_empty` R、`aarg_direct_brace` C、`at_void_max_size` R（修复后）均与 std 一致 |

**A 类一致的关键项**：
- `allocator_arg_t`：explicit 默认构造（`is_convertible<int,...>`/`is_constructible<...,int>` 均 0；`= {}`（C++14 模式）R；`{}` 直构 C；`allocator_arg` 拷贝/取址/const 可用；`is_empty`/`is_standard_layout`/`is_nothrow_default_constructible` 1；向 bool 不可转）。
- `allocator` / `new_allocator`：异型转换 `allocator<long> = allocator<int>()`、`allocator<int> = allocator<void>()` 可用；`allocator<void> = allocator<int>()` 拒绝（GCC 6.4/GCC 15 均无 allocator<void> 转换构造）；`allocator<int> = 1`、`new_allocator<int> = 1` 拒绝；`new_allocator<long> = new_allocator<int>()` 可用；`allocator` 派生自 `new_allocator`（GCC 6.4 模型：`allocator<int>→new_allocator<int>` 可、反向不可；`a == n` 可）；成员 `address/max_size/allocate/deallocate/construct/destroy` 全部可用且与 `__gnu_cxx::new_allocator` 对拍一致；`allocator<void>` 无 `allocate`（std 同）。
- `uses_allocator`：15 组矩阵全一致（异型/`allocator<void>`/`const&`/`&` 分配器 → 1；cv 限定 T → 1；`int`/`allocator<int>` 自身/无 `allocator_type`/`new_allocator<int>` → 0）。
- `allocator_traits`：`allocator<int>` 类型族/传播 trait（pocca 0、pocma 1、pocs 0、iae 1）/`is_always_equal()`/bool 转换；`allocator<void>` 的 `construct`/`destroy`/`soccc` 可用、`allocate` 拒绝；`MinAlloc` 回退 `pointer=int*`、`difference=ptrdiff_t`、`iae=1`、`max_size=SIZE_MAX/sizeof(int)`；`FancyAlloc` 的 `const_pointer/void_pointer/const_void_pointer` 经 pointer_traits 派生为 `FancyPtr`；`rebind_traits<U>` 成员等价；`construct` 不做 uses-allocator 注入（单实参 `UA(int)`、显式 `UA(int, alloc)` 与 std 运行结果一致：which=1/3）；tag-move-only 分配器可 allocate/construct/destroy。
- `pointer_traits`：`pointer_to` 返回 `T*` 并可隐式转 `const T*`/`void*`；cv 指针与 cv void；`rebind<U>::other`、`element_type`、`difference_type`；`FancyPtr::pointer_to`；`pointer_to(rvalue)` 拒绝（std 同）。
- `align`：对齐/空间扣减/非法对齐或空间不足返回 0/零长；`int*` 不能绑定 `void*&`、`nullptr`/字面量空间拒绝（std 同）；`double`/`unsigned` 实参经标准转换可用。
- `addressof`：lvalue/cv/重载 `operator&` 绕过；rvalue（含 const rvalue）拒绝（GCC 6.4 与 15 均拒绝，cxx 同）。
- 函数指针类型：`align`/`addressof<int>`/`get_pointer_safety`/`declare_reachable`/`undeclare_reachable<int>`/`declare_no_pointers` 与 std 签名一致。
- hooks：`declare_reachable`/`declare_no_pointers` 空操作；`undeclare_reachable` 返回原指针（含 const）；`const char*` 传 `declare_no_pointers` 拒绝（std 同）。

### 2.3 trait 矩阵（90 项）

| 文件 | 项数 | DIFF | 分类 |
|---|---|---|---|
| `out/traits_after.txt` | 70 | 7（+1 oracle） | `aarg_trivial`/`aarg_triv_dc`（B2）；`ps_enum`/`ps_class`/`ps_conv_int`/`ps_conv_bool`/`ps_trivial`（B1）；`conv<alloc<int>,na<int>>` 为 GCC15/GCC6.4 oracle 差异（std15 0 / std64 1 / cxx 1） |
| `out/traits2.txt` | 20 | 1 | `conv<ps,bool>`（B1）；其余 copy/move/convertible/constructible/`uses_allocator`/`integral_constant`→bool 全部一致 |

关键一致项：`uses_allocator` 15/15；`is_convertible<allocator<int>, allocator<long>>`=1、`<allocator<void>, allocator<int>>`=1、`<allocator<int>, allocator<void>>`=0、`<int, allocator<int>>`=0、`<int, new_allocator<int>>`=0、`<new_allocator<int>, new_allocator<long>>`=1；copy/move traits（allocator/allocator<void>/new_allocator/allocator_arg_t/pointer_safety）全 1；`pointer_traits`/`allocator_traits` 成员类型与传播值全一致。

## 3. P0（已修复）：`allocator_traits<allocator<void>>::max_size` 在默认档被 GNU `sizeof(void)` 扩展放行

- 位置：`include/cxx14/detail/memory/allocator_traits.hpp` → `allocator_traits::_S_max_size(const _Alloc&, false_type)`。
- C++14 属性：[allocator.traits.members]/7：`max_size(a)` 返回 `a.max_size()`（若良构），否则 `numeric_limits<size_type>::max() / sizeof(value_type)`。`allocator<void>` 无 `max_size()` 且 `value_type=void` ⇒ 回退式 `sizeof(void)` 非法 ⇒ `allocator_traits<allocator<void>>::max_size(a)` 应 **ill-formed**（GCC 6.4/15 std 均拒绝；GCC 6.4 的 `allocator_traits<allocator<_Tp>>` 偏特化直接调 `__a.max_size()` 亦拒绝）。
- 1.1.3 现状：回退式直接 `sizeof(value_type)`；GCC 把 `sizeof(void)` 当 GNU 扩展（仅 `-Wpointer-arith` 告警），故**默认档（无 `-pedantic-errors`）静默编译并返回 `SIZE_MAX`**——C++14 明确禁止的用法在 cxx14 可调用（严格档才报错）。
- 修复：新增 `__max_size_value_size<_Tp, is_void<_Tp>::value>` 辅助体——非 void 给 `static const size_t value = sizeof(_Tp)`，void 特化**无 `value` 成员**；回退式改为 `max() / __max_size_value_size<value_type>::value`。效果：`allocator<void>` 调用在默认档与严格档均硬错（与 std 同向）；非 void 回退值不变（`MinAlloc` 运行验证 `SIZE_MAX/sizeof(int)`）；`allocator_traits<allocator<void>>` 的类型族/`construct`/`destroy`/`soccc` 不受影响（只在实际调用 `max_size` 时实例化）。
- 验证：`cases/at_max_size_void.cpp` 前后对照（§2.1）；全量 308 测试通过；`MinAlloc`/`allocator<int>` 的 `max_size` 回归（`MemoryExplicit.AllocatorTraitsTypesAndConversions`）。

## 4. P1 / B 登记（C++98 载体近似与跨模块边界）

| # | 组 | 偏离/边界 | 说明与判定 | 处置 |
|---|---|---|---|---|
| B1 | **`pointer_safety` scoped-enum 载体**（1.1.1 已登记，本轮补 explicit 方向） | 隐式 int/bool 泄漏（`is_convertible<pointer_safety,int/bool>` std 0 / cxx 1；`p == 0`、`p + 1`、`int i = get_pointer_safety()` std R / cxx C）；`is_enum` 1→0、`is_class` 0→1、`is_trivial` 1→0；**`static_cast<pointer_safety>(int)` std C / cxx R**（1.1.4 新增发现）；默认构造=relaxed；`volatile pointer_safety` 不可用（1.1.1） | C++98 无 scoped enum；`struct + _enum + operator _enum()` 是既定载体。`static_cast<pointer_safety>(int)` 与 `pointer_safety p(1)` 在 C++98 同属 direct-initialization，无法区分：加 `explicit pointer_safety(int)` 可修前者但会放行 std 禁止的后者并令 `is_constructible<pointer_safety,int>` 变 1；删除 `operator _enum()` 会破坏 `static_cast<int>`/`switch`/`==`（1.1.1 §4.1 已论证）。保持现状（不新增过松直构），登记 B/P1；替代写法 `pointer_safety(static_cast<pointer_safety::_enum>(n))` | **B/P1**（契约 #45 载体说明；1.1.1/1.1.3 已登记，本轮补 explicit 方向） |
| B2 | `allocator_arg_t` triviality | `is_trivial`/`is_trivially_default_constructible` std 1 / cxx 0 | C++98 无 `= default`；1.1.3 为对齐 `is_nothrow_default_constructible` 与阻断 `= {}` 采用显式用户默认构造（互斥载体），已登记 | **B**（1.1.3 已登记；本报告复核） |
| B3 | C++98 alias-template 载体 | `allocator_traits<A>::rebind_alloc<U>`：std C / cxx R（**C 类，不提供**，负向 `neg_allocator_traits_rebind_alloc_not_provided.cpp` 锁定）；`pointer_traits<P>::rebind<U>`：std alias 直接作类型，cxx 为 `rebind<U>::other` 结构（契约 #26 B）；`rebind_traits<U>`：cxx 嵌套类继承（成员等价，类型身份不同，契约 #17） | C++98 无 alias template；按 lead 既有裁决：`rebind_alloc` 为 C 类语言边界，替换公开设施 `rebind_traits`/`__alloc_rebind`；`pointer_traits::rebind` 为 B | **C / B**（既有契约，不改） |
| B4 | `allocator_traits::construct` 转发 | C++14 `Args&&` 完美转发/右值；cxx14 0~8 元固定重载按 `const&`/`&` 承载 + `cxx14::tag<T>` 移动载体（`__alloc_is_move_tag` 分支） | 1.1.2 已登记（契约 #21 B）；本轮验证 tag-move 元素 `construct(a, p, cxx14::move(tm))` 可用（`at_construct_tag` C/C/C），plain C++11 右值 move-only 元素不可用（C++98 无移动构造，结构性） | **B**（#21） |
| B5 | `uses_allocator` 构造分派 | `__uses_alloc<true,...>` 恒取 `__uses_alloc2`（allocator 末尾）；C++14 按 `is_constructible<T, allocator_arg_t, Alloc, Args...>` 优先 `__uses_alloc1` | C++98 无 `is_constructible`/变参；`__use_alloc` 为内部辅助（grep 全库：公开容器未接线，仅 memory 内部定义；无公开可达路径）；头注释已文档化 | **B**（内部近似；若后续容器接线需按 1.1.x 重审） |
| B6 | `allocator` 派生自 `new_allocator`（GCC 6.4 模型） | `is_convertible<allocator<int>, new_allocator<int>>`：std15 0 / std64 1 / cxx 1；`allocator<int>→new_allocator<int>`、`a == n` 同理 | GCC 6.4 `allocator` 派生自 `__gnu_cxx::new_allocator`；GCC 15 改为内部 `__new_allocator`（`std::new_allocator` 在 GCC 6.4/15 均非 `std` 公开名，cxx14 的 `new_allocator` 对应 GCC 6.4 `__gnu_cxx::new_allocator`，契约 #24/#25 扩展名）。cxx14 与 GCC 6.4 一致 | **A（oracle 注记）** |
| B7 | Clang `-std=c++98` 私有成员 SFINAE | `uses_allocator<T, A>` 且 `T::allocator_type` 为 **private**：std15/std64（C++14）false；gcc98 false；gcc14/clang14（cxx14 头）false；**clang98 硬错**（access 不参与 SFINAE，C++98 规则） | 1.1.3 报告已登记“老前端访问检查不参与 SFINAE 的残余硬错误边界”；GCC C++98 与 GCC/Clang C++14 均与 std 一致；单元测试不纳入 private allocator_type 用例（避免 Clang C++98 严格档失败），探针记录 | **B**（编译器/语言模式边界；1.1.3 P2 延续） |
| B8 | 跨模块暴露边界（owner=smart_ptr/container） | `memory.hpp` 暴露 `make_unique`/`default_delete`/`unique_ptr`：`unique_ptr<int> p = cxx14::make_unique<int>(5);` std C / cxx R（C++98 移动载体 copy-init 限制，direct-init `unique_ptr<int> p(make_unique<int>(5))` C）；`is_move_constructible<unique_ptr<int>>` std 1 / cxx 0；`default_delete` 空/可拷贝/转换拒绝与 std 一致 | 属 smart_ptr/move 模块 1.1.4 审计范围；memory 仅转发。`allocator`/`new_allocator`/`addressof`/`uninitialized_*` 实体在容器支撑层，本轮仅做暴露面与转换语义对拍（全部一致，见 §2） | **跨模块注记**（交 smart_ptr/container 1.1.4） |

## 5. P2（文档/契约同步，汇总轮处理；本任务写范围外）

1. `docs/test-contract/memory.md`：补 1.1.4 测试证据（`explicit_conversion_test.cpp`：`MemoryExplicit.*` 6 TEST）；`#45 pointer_safety` 载体说明补 explicit 方向（`static_cast<pointer_safety>(int)` 不可用 + 替代写法）；`#18 allocator_traits::rebind_alloc` C 类说明可注“1.1.4 复核保持”；新增“`allocator_traits<allocator<void>>::max_size` 应 ill-formed（1.1.4 P0 修复）”条目。
2. `docs/验证/1.1.1/memory.md` §5.1 可补 `static_cast<pointer_safety>(int)` 一项；1.1.4 报告为最终口径。
3. `docs/API分析/13-memory.md`：若列 `allocator_traits::max_size`/pointer_safety 载体，补 1.1.4 结论。
4. 跨模块：smart_ptr 1.1.4（`make_unique`/`unique_ptr` copy-init 与 move trait）、container 1.1.4（`allocator`/`new_allocator`/`addressof`/`uninitialized_*` 内部 explicit/move 审计）可引用本报告 B6/B8 与探针。

## 6. 变更文件

| 文件 | 类型 | 说明 |
|---|---|---|
| `include/cxx14/detail/memory/allocator_traits.hpp` | 修改 | 1.1.4 P0：新增 `__max_size_value_size` 辅助体（void 无成员值 → 硬错）；`_S_max_size` 回退式改用它（非 void 值不变） |
| `tests/unit/memory/explicit_conversion_test.cpp` | 新增 | 1.1.4 explicit/隐式转换/uses_allocator/allocator_traits/pointer_traits/align/addressof/pointer_safety 回归（6 TEST） |
| `docs/验证/1.1.4/memory.md` | 新增 | 本报告 |

## 7. 构建与验证（串行，`-j3`）

```bash
cmake -S /home/wpx/桌面/tmp/cxx14-114-worktrees/memory \
      -B /home/wpx/桌面/tmp/cxx14-114-build-memory -G Ninja -DCMAKE_BUILD_TYPE=
cmake --build /home/wpx/桌面/tmp/cxx14-114-build-memory -j3
ctest --test-dir /home/wpx/桌面/tmp/cxx14-114-build-memory -j3
# 100% tests passed, 0 tests failed out of 308
#   cxx14_test_unit_memory_explicit_conversion_test ... Passed（新增 6 TEST）
#   既有 memory 14 TU（allocator_traits/memory_allocator/uses_allocator/pointer_traits/
#   align_addressof/pointer_safety/special_members_access/const_volatile_mutable/
#   ref_boundary/uninitialized/smoke 等）全过
$ python3 tools/run_negative_tests.py --repo . --filter memory --jobs 3
15 项，FAIL 0 项
$ python3 tools/test_purity.py / check_test_includes.py / check_license_headers.py / check_contract_refs.py --module memory
全部 PASS
```

严格档（GCC 15 / Clang 22 × `-std=c++98` / `-std=c++14`，`-pedantic-errors -Wall -Wextra -Werror`）：新测试 `explicit_conversion_test.cpp` 在 **g++/clang++ -std=c++98 严格档**均 0 告警编译通过；P0 负向探针 `cases/at_max_size_void.cpp` 在 GCC/Clang 两档均硬错（与 std 同向）。

对拍资产：`out/matrix1_final.txt`（44）、`out/matrix2_after.txt`（26）、`out/matrix3_after.txt`（28，0 DIFF）、`out/traits_after.txt`（70）、`out/traits2.txt`（20）、`out/cxx14mode.txt`（14）。

## 8. 后续轮次交接

- 汇总轮：§5 文档/契约同步。
- 1.1.5（noexcept/throw）：`pointer_traits<T*>::pointer_to`/`align`/`get_pointer_safety`/`allocator_traits::max_size` 等 `noexcept` 申报（1.1.1 P1 延续）；`allocator_arg_t` triviality（B2）与 pointer_safety 载体（B1）不因 noexcept 轮改变。
- 1.1.6 及以后：`allocator_traits::rebind_alloc`（C 类）与 `pointer_traits::rebind`（B）为 C++98 alias-template 结构限制；`uses_allocator` 分派（B5）若容器接线需专项评估。
- 跨模块：smart_ptr（B8）/container（allocator 实体）1.1.4 任务可引用本报告探针与结论。
