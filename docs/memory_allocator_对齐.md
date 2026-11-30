# memory / allocator 公共面对齐（task-44）

> 目标：把容器支撑层 `detail/container/{allocator,memory}.hpp` 的「容器自用子集」
> 补全为 GCC 6.4 libstdc++ C++14 `<memory>` 公开面，交付：
> `src/include/cxx14/memory/memory.hpp`（聚合头）、`memory/allocator.hpp`（allocator
> 细头）、`detail/memory/*`（公开面实现）。
> 口径：按用户 §0 硬性要求，源取自 GCC 6.4 的 **C++14 分支**逐段拷贝改造；容器支撑
> 层已有 GCC 原文改造实体继续复用（using 转发），不重复定义。

## 1. 源文件 → 保留 / 改写 / 跳过 矩阵

| GCC 6.4 源（行数） | 本库位置 | 保留 | 改写（C++98 词汇） | 跳过 |
|---|---|---|---|---|
| `bits/allocator.h`（852） | `memory/allocator.hpp` + `detail/container/allocator.hpp` | `allocator<T>`/`__allocator_base`/`allocator<void>`/`new_allocator` 类结构、成员名、`rebind`、`allocate/deallocate/max_size`、`operator==/!=` | `noexcept`→`throw()`、`_GLIBCXX_*` 宏→空/`throw()`、`C++11 using` 别名→类模板 | `allocator<T>::address/construct/destroy` 的 C++17 移除（本库按 C++11 形态**保留** `new_allocator` 成员）；`allocator<void>` C++17 废弃（保留并文档） |
| `bits/alloc_traits.h`（605） | `detail/memory/allocator_traits.hpp` | 公开成员名与语义：`allocator_type/value_type/pointer/const_pointer/void_pointer/const_void_pointer/difference_type/size_type`、`propagate_on_container_*`、`is_always_equal`、`allocate(2/3 参)/deallocate/max_size/select_on_container_copy_construction/construct/destroy/rebind_traits` | `__void_t`/`__detected_or` 表达式 SFINAE → **sizeof 重载探测 + bool 特化选择**（`__has_pointer`/`__has_select` 等）；`template<typename...> construct` → **0~8 元固定重载 + `variadic::construct::in_place`**；GCC 探测 allocator 旧式 `construct` 钩子的分支 → 本库 C++98 容器契约统一 placement new（与 detail 子集一致，见 §3 差异） | C++17 `rebind_alloc`、`allocate_at_least`（C++23）；异常规格 `noexcept` |
| `bits/ptr_traits.h`（154） | `detail/memory/pointer_traits.hpp` | `pointer_traits` 主模板/`<T*>` 偏特化、`__get_first_arg`/`__make_not_void` 等价结构、`pointer_to`、`rebind`、`__ptr_rebind` | 变参模板取首参 → `__has_element_type` 探测；别名模板 `rebind` → `rebind<U>::other` 结构；`relative` C++20 探测跳过 | `pointer_traits` 对「任意 `Template<T, Args...>` 指针类」自动取首参（C++98 不能偏特化变参模板）；`to_address`（C++20） |
| `bits/uses_allocator.h`（116） | `detail/memory/uses_allocator.hpp` | `allocator_arg_t`/`allocator_arg`、`uses_allocator`、`__uses_alloc_base/0/1/2`、`__use_alloc` | `__void_t<typename T::allocator_type>` → sizeof 重载探测；`is_constructible`（C++11）→ 无该 trait，默认走 GCC 的 `__uses_alloc2`（allocator 末尾，文档化差异）；变参构造分派 → 0~8 元定长（本模块只选择构造标记） | `is_constructible` 精确判定（C++98 无法可靠模拟）；C++20 `uses_allocator_construction_args` |
| `bits/stl_construct.h`（~168） | `detail/container/memory.hpp`（task-22 已改造） | `_Construct` 0~2 元、`_Destroy`、`destroy/destroy_n`、`addressof` | C++17 `destroy_at` 不存在→不提供；`std::__addressof`→本库 `__addressof` | C++20 `construct_at` |
| `bits/stl_uninitialized.h`（~500） | `detail/container/memory.hpp`（task-22 已改造） | `uninitialized_copy/copy_n/fill/fill_n`、`_Construct` 分派、异常回滚结构（`__try/__catch`） | `noexcept`→`throw()`；C++11 `move` 重载→不做（本库 C++98 无右值）；`_GLIBCXX_USE_CXX11_ABI` 分支跳过 | C++17 `uninitialized_default_construct*`/`value_construct*`/`destroy_at` |
| `bits/allocated_ptr.h`（~120） | `detail/container/memory.hpp`（task-22 已改造） | `__allocated_ptr` / `__allocate_guarded`（供 shared_ptr） | `noexcept`→`throw()` | — |
| `ext/new_allocator.h` | `detail/container/allocator.hpp`（task-22 已改造） | `__gnu_cxx::new_allocator` 全部成员（address/construct/destroy/max_size） | `noexcept`→`throw()` | — |
| 顶层 `<memory>`（154） | `memory/memory.hpp` | 聚合关系（allocator/pointer_traits/align/uninitialized/default_delete）、`make_unique`/`default_delete` 复用 smart_ptr | — | `get_temporary_buffer`/`return_temporary_buffer`/`raw_storage_iterator`/`auto_ptr`（C++17 移除）；C++17 新增 uninitialized_*；C++20 `to_address` |

## 2. 转发方案（与容器支撑层的关系）

- **同一实体 using 转发**：`cxx14::allocator`、`cxx14::new_allocator`、
  `cxx14::__alloc_rebind`、`cxx14::__alloc_traits` 直接
  `using detail::container::...`，容器继续用 `cxx14::detail::container::` 限定名，
  行为不变、零重复定义。
- **完整版 allocator_traits 独立**：`cxx14::allocator_traits` 定义在
  `detail/memory/allocator_traits.hpp`（新增完整成员）；容器继续用
  `detail::container::allocator_traits`（task-22 子集）。两者共存是**有意**的：
  避免改变已验收容器的分配器契约（例如容器不探测旧式 construct 钩子）。
- **memory 公共设施复用**：`addressof`/`destroy`/`destroy_n`/
  `uninitialized_*` 已在 `detail/container/memory.hpp` 中放在 `cxx14` 顶层
  （GCC 原文改造），`memory/memory.hpp` 仅 include，不重复定义。
- **smart_ptr 兼容层冲突（lead 集成注意）**：`detail/ext_shim.hpp` 也为智能
  指针源码提供顶层 `cxx14::allocator`/`allocator_traits`/`__alloc_rebind`
  （`_Sp_default_allocator`，带 make_shared 过对齐支持，语义不能替换）。
  - `memory/allocator.hpp` 用 `#ifndef _CXX14_EXT_SHIM_HPP` 守护顶层转发：
    若 smart_ptr 已先包含，则跳过顶层同名转发，规范面始终可从
    `cxx14::memory::allocator`/`cxx14::memory::allocator_traits` 使用；
  - 建议伞头顺序：`smart_ptr` 在 `memory` 之前；反向顺序会命中原有冲突，
    需 lead 统一（或后续把 ext_shim 的公共 allocator 改为条件 using）。
  - `default_delete`/`make_unique`：若已包含 `smart_ptr/unique_ptr.hpp`
    （`_CXX14_UNIQUE_PTR_H`），`detail/memory/default_delete.hpp` 只做 using
    转发；否则提供同源独立 definition（两路径不要混用）。

## 3. C++98 差异（文档化，可接受）

1. `allocator_traits::construct` 不探测 allocator 的旧式 `construct` 成员钩子：
   C++98 无变参表达式 SFINAE，统一 placement new + `variadic::construct`；与
   detail 子集一致。标准分配器（`allocator`/`new_allocator`/自定义无钩子分配器）
   行为相同。
2. `uses_allocator` 构造标记：无 `is_constructible`，`__uses_alloc` 的 true 分支
   固定选 `__uses_alloc2`（allocator 作为最后实参）；只提供 allocator_arg 前置
   构造的类型需自己处理（GCC C++14 会选 `__uses_alloc1`）。
3. `pointer_traits` 对不提供 `element_type` 的任意类模板指针不能自动取首参；
   `T*` 与带 `element_type` 的指针类（智能指针）完全支持。
4. `pointer_traits::rebind` 是 `struct rebind<U>{ typedef ... other; }` 而非
   别名模板（C++98 无别名模板）；本库测试与文档统一使用 `::other`。
5. 不做 `initializer_list` 重载（语言不可模拟）；不做 C++17+ 接口。

## 4. 公开接口清单（测试逐项覆盖）

- `allocator<T>`：`value_type/pointer/const_pointer/reference/const_reference/
  size_type/difference_type/rebind/allocate/deallocate/construct/destroy/max_size`
  （后三者经 `new_allocator` 继承）；`allocator<void>` + `rebind`。
- `allocator_traits<A>`：§1 所列全部成员 + `rebind_traits<U>`；`construct` 0~8。
- `allocator_arg_t` / `allocator_arg` / `uses_allocator<T,A>`。
- `pointer_traits<P>`（`pointer/element_type/difference_type/rebind/pointer_to`）、
  `__ptr_rebind`。
- `align(alignment, size, ptr&, space&)`。
- `addressof`（重载 `operator&`）、`uninitialized_copy/copy_n/fill/fill_n`、
  `destroy/destroy_n`。
- `default_delete<T>` / `default_delete<T[]>`；smart_ptr 已包含时 `make_unique`
  经 using 公开。

## 5. el6 数据（最终提交树）

| 项 | g++4.4.7 | g++-9.1.1 |
|---|---|---|
| 自测 TU | **55/55 PASS**（新增 memory_allocator_test） | **55/55 PASS** |
| 编译警告 | **0** | **0** |
| negative_tests | **87/87 PASS**（新增 3 个 memory 负向） | 87/87 PASS |
| layout_guard / port_audit / gcc_tests | PASS（layout 需 lead 把 memory 加入 MODULES + 伞头，见 §2） | PASS |

valgrind-3.8.1（g++4.4.7 `-g -O0`）：`memory_allocator_test` **0 error / 0 leak**。

`port_audit_container.py` 新增 memory_* 模块映射（严格率；实现拆在 detail/memory/，
逐文件审计）：`memory_allocator_traits` 20.8%、`memory_pointer_traits` 34.1%、
`memory_uses_allocator` 43.9%、`memory_align` 15.4%、`memory_default_delete` 35.3%。
严格率偏低的原因见 §3：GCC C++14 的 `__void_t`/`__detected_or`/`is_constructible`
分派在 C++98 必须换成 sizeof 探测/定长重载，行级 token 无法逐字保留；结构与公开
成员名已按 GCC 原文保留，松命中率 60~80%。

## 6. 明确不做（C++17+）

`get_temporary_buffer`/`return_temporary_buffer`、`raw_storage_iterator`、
`auto_ptr`、`allocator<T>::address/construct/destroy` 的 C++17 移除（保留）、
`destroy_at`/`uninitialized_default_construct*`/`uninitialized_value_construct*`、
`to_address`（C++20）、`scoped_allocator_adaptor`（可选，未做；文档说明）。
