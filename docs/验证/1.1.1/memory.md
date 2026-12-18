# 1.1.1 memory：const-volatile-mutable 属性审计与验证

| 项 | 内容 |
|---|---|
| 版本 / 轮次 | 1.1.1 第一轮（const-volatile-mutable） |
| 模块 | memory（公开头 2 个：`include/cxx14/memory/memory.hpp` 96 行、`include/cxx14/memory/allocator.hpp` 87 行；私有实现 `include/cxx14/detail/memory/**` 6 头 1119 行） |
| worktree / 分支 | `/home/wpx/桌面/tmp/cxx14-111-worktrees/memory` / `ver111/memory`（基于 1.1.0 `11c465f3` 新建独立 worktree） |
| 对照参考 | vendored GCC 6.4 libstdc++：`bits/allocator.h`、`bits/alloc_traits.h`、`bits/ptr_traits.h`、`bits/uses_allocator.h`、`ext/new_allocator.h`、`<memory>`（`align` / `pointer_safety`） |
| 审计维度 | const allocator 操作、const 对象 API、const 重载、const 成员函数、volatile 可用性、mutable、cv 指针 traits、cv uses_allocator、noexcept/constexpr 属性 |
| 结论 | **P0 = 0**（const allocator / const allocator_traits / pointer_traits cv / uses_allocator cv / addressof cv / const pointer_safety 全部与 GCC 6.4 一致）；P1 = 3 类（pointer_safety 载体、noexcept 族、constexpr 载体）；P2 = 1（const/volatile 专项测试缺口→本轮补） |
| 测试 | 新增 `tests/unit/memory/const_volatile_mutable_test.cpp`（6 TEST，纯 C++98，GLOB 自动注册） |
| 源码改动 | **无**（const/volatile 维度未发现 P0；不做破坏 C++14 合法形态或 triviality 的伪修复） |
| 结果 | memory 单元 9/9 PASS（新增 TU 6/6）；全量 ctest **248/248 PASS**；memory 负向 13/13 PASS；测试纯净度 8/8；契约对账 5/5；test includes / license / layer guard 全绿 |

## 1. 审计口径

- **P 级定义（本轮，与其他模块一致）**
  - **P0**：C++14 合法用法在 cxx14 不可用（**const 对象 / const API 不可用一律 P0**）、可编译但 const 传播错误、const 重载缺失、trait 与声明矛盾。
  - **P1**：C++98 不可精确表达的属性/载体近似（noexcept、constexpr、scoped enum 载体），已有文档化载体且有等价可用形态 → 登记。
  - **P2**：文档化边界、诊断差异、测试/契约缺口、仅影响元数据。
  - **A / B / N/A**：A = 与 C++14/GCC 6.4 一致；B = 已登记 C++98 载体边界；N/A = C++14 公开面无此属性（如 memory 无 `mutable` 数据成员）。
- **对照方式（三轨）**
  1. **C++14 语言模式对拍**：同一探针以 `-std=c++14 -I include`（cxx14，宿主使用 vendored GCC 6.4 标准库头）与 std 对照，逐项断言类型/值/noexcept；
  2. **C++98 目标档压测**：新增单元测试以 `-std=c++98 -I include`（库实际目标档）验证同一批 const 语义；
  3. **否定/载体形态**：`volatile pointer_safety`、pointer_safety→int 隐式转换等载体差异单独立项（§5）。
- **探针位置**（只读审计资产，桌面 tmp、不入库）：
  - `/tmp/mem111/probe.cpp`：const allocator / const traits / pointer_traits cv / uses_allocator cv / pointer_safety 对拍；
  - `/tmp/mem111/cv.cpp`：36 项 cv 矩阵；
  - `/tmp/mem111/noex.cpp`：noexcept 族对拍；
  - `/tmp/mem111/volps_std.cpp` / `volps_cxx.cpp`：volatile pointer_safety 载体差异；
  - `/tmp/mem111/ps_std2.cpp` / `ps_cxx2.cpp`：`static_cast<int>` / `switch` 形态对拍。

## 2. 结论摘要

| 级别 | 数量 | 结论 |
|---|---|---|
| **P0** | **0** | 未发现 const 对象/const API 不可用、const 重载缺失、const 传播错误；memory 的 const 面与 GCC 6.4 逐项一致（§3/§4） |
| P1 | 3 类 | ① `pointer_safety` scoped-enum 载体：可隐式转 int/bool、volatile 对象操作不可用、可默认构造（契约 #45 已登记载体说明，§5-1）；② noexcept 族缺申报（`pointer_traits<T*>::pointer_to`、`align`、`get_pointer_safety`、`allocator_traits::max_size`，§5-2）；③ C++14 `constexpr` 载体（`allocator_arg` 为 static const、`align` 等，§5-3） |
| P2 | 1 | const/volatile 专项测试缺口 → **本轮补** `const_volatile_mutable_test.cpp`（6 TEST） |
| B 边界（保持） | 2 类 | `pointer_safety` scoped enum 载体差异；`allocator_traits::is_always_equal`（C++17 名字、GCC 6.4 C++14 分支已提供）按既有契约保留 |

## 3. 审计矩阵

> 等级：**A** = 与 C++14/GCC 6.4 一致；**P1** = 属性/载体登记；**N/A** = C++14 公开面无此属性；**B** = 既有登记边界。

### 3.1 const allocator / const allocator_traits 操作

| # | 场景 | C++14（GCC 6.4） | cxx14 现状 | 等级 | 证据 |
|---|---|---|---|---|---|
| 1 | `const allocator<T>::max_size()` | `max_size() const` 可调用 | 一致（`new_allocator::max_size() const throw()`） | A | `MemoryConst.ConstAllocatorOperations`；`cv.cpp` |
| 2 | `const allocator<T>::address(T&)` / `address(const T&)` | 两个 const 成员均可用 | 一致（`cxx14::addressof` 转发） | A | 同上 |
| 3 | 从 const 分配器拷贝构造 / 跨 value_type 构造 | 取 `const allocator&` / `const allocator<U>&` | 一致 | A | 同上 |
| 4 | const 分配器相等比较 | `operator==/!=` 取 const 引用 | 一致（同/跨 value_type 均有重载） | A | 同上 |
| 5 | `const new_allocator<T>::max_size()` / `address` | 同 #1/#2 | 一致 | A | 同上 |
| 6 | `allocator_traits<A>::max_size(const A&)` | 取 `const Alloc&`；有 const `max_size` 时透传 | 一致 | A | `MemoryConst.ConstAllocatorTraitsOperations` |
| 7 | `allocator_traits<A>::select_on_container_copy_construction(const A&)` | 取 `const Alloc&`；有 const 钩子时调用 | 一致 | A | 同上 |
| 8 | 分配器只有**非 const** `max_size`/`soccc` | const Alloc& 上不可调用 → 回退 `numeric_limits<size_type>::max()/sizeof(value_type)` / 返回副本 | 一致（SFINAE 探测要求 const 调用） | A | 同上（`nonconst_hooks_alloc`） |
| 9 | allocator_traits 静态成员经 const traits 对象调用 | 全静态、无 this 依赖 | 一致 | A | 同上 |
| 10 | `allocator_traits<A>::allocate/deallocate/construct/destroy` | 取 `Alloc&`（非 const）；const 分配器不可用 | 一致（非 const 形参；未额外放宽） | A | 源码对照 `allocator_traits.hpp:256-307` |

### 3.2 const / volatile 对象 API 与 const 重载

| # | 场景 | C++14（GCC 6.4） | cxx14 现状 | 等级 | 证据 |
|---|---|---|---|---|---|
| 11 | `pointer_traits<const T*>`：pointer/element_type/difference_type/rebind/pointer_to | element_type=const T；rebind<U>=U*；pointer_to 返回 const T* | 一致 | A | `MemoryConst.ConstPointerTraitsAndAddressofCv`；`cv.cpp` |
| 12 | `pointer_traits<volatile T*>` / `<const volatile T*>` | element_type 保留 volatile/cv | 一致 | A | 同上 |
| 13 | 全静态成员经 `const pointer_traits` 对象调用 | 可用 | 一致 | A | 同上 |
| 14 | `addressof(const T&)` / `(volatile T&)` / `(const volatile T&)` 的精确 cv 归属 | 返回 const T* / volatile T* / const volatile T* | 一致 | A | 同上（`addressof_kind` 重载精确匹配）；既有 `MemoryAddressof.*` |
| 15 | `uses_allocator<const/volatile/const volatile T, A>` | cv 限定类型仍按 `T::allocator_type` 判定 | 一致 | A | `MemoryConst.CvQualifiedUsesAllocator` |
| 16 | `uses_allocator<T, const A>` | `is_convertible<const A, T::allocator_type>` | 一致 | A | 同上 |
| 17 | `uses_allocator<无 allocator_type 类型, A>`（含 cv 形态） | false | 一致 | A | 同上 |
| 18 | `const pointer_safety` 对象：比较（双向）、拷贝、`static_cast<int>`、默认构造 | scoped enum 全部可用 | 一致（载体形态；契约 #45） | A（B 载体） | `MemoryConst.ConstPointerSafetyObject`；`cv.cpp` |
| 19 | `const allocator_arg_t` / `const allocator_arg_t&` | const 标签对象可用、可拷贝 | 一致 | A | `MemoryConst.ConstAllocatorArgTag` |
| 20 | `allocator_arg_t` explicit 默认构造 | 无 int 隐式转换 | 一致 | A | 同上（`is_convertible<int,...>` = false） |
| 21 | `volatile pointer_safety` 对象：比较 / 拷贝 | scoped enum 的 volatile 对象合法（std 编译 0 error） | **不可用**（const 转换算子/`const&` 拷贝构造不能绑定 volatile；4 error） | P1（载体，§5-1） | `/tmp/mem111/volps_{std,cxx}.cpp` |

### 3.3 const 成员函数 / mutable / 其它属性

| # | 场景 | C++14（GCC 6.4） | cxx14 现状 | 等级 | 证据 |
|---|---|---|---|---|---|
| 22 | memory 公开面实例 const 成员函数清单 | `pointer_safety::operator _enum() const`（唯一实例成员函数） | 一致（const 限定在；缺 volatile 限定见 #21） | A/P1 | 源码 `pointer_safety.hpp:45` |
| 23 | allocator 的 const 成员函数（max_size/address） | const | 一致（实体在容器支撑层，经公开面验证 #1/#2） | A | `MemoryConst.ConstAllocatorOperations` |
| 24 | `mutable` 数据成员 | memory 公开类型（allocator/new_allocator/allocator_traits/pointer_traits/uses_allocator/allocator_arg_t/pointer_safety）**均无 mutable** | 一致；`grep mutable include/cxx14/memory include/cxx14/detail/memory` = **0 命中** | N/A | grep 证据 |
| 25 | const 对象不可被修改（const 传播） | const 对象只读 | 一致：const 分配器只能调 const 成员；`const pointer_safety` 只读比较 | A | 测试 #1/#18 |
| 26 | `default_delete` / `make_unique`（memory.hpp 转发，owner=smart_ptr） | const 正确性随 smart_ptr 实体 | 未在本轮改（实体不在写范围）；memory 聚合头只做 using 转发 | N/A（跨模块） | 契约 #41；既有 smoke 测试 |

## 4. P0 判定依据

- **const 对象可用性**：`const allocator<T>` / `const new_allocator<T>` / `const allocator_traits<A>`（无状态）/ `const pointer_traits<...>` / `const pointer_safety` / `const allocator_arg_t&` 全部可构造并调用 C++14 要求的 const API（§3）。
- **const 重载对**：`address(reference)` ↔ `address(const_reference)` 均为 const 成员；`allocator_traits` 的 `max_size` / `soccc` 取 `const Alloc&`；`pointer_traits<T*>::pointer_to` 对 const T* 返回 const T*。
- **cv 传播**：addressof / pointer_traits / uses_allocator 的 const/volatile/const volatile 输入均保持正确 cv；`const pointer_safety` 只读 API 完整。
- **const Alloc& 语义**：非 const 钩子在 const 视角下按标准回退（不是误用非 const 重载）。
- **volatile**：`pointer_traits` cv 指针与 `addressof` volatile 输入通过；`volatile pointer_safety` 对象操作不可用属载体近似（P1，§5-1，C++14 scoped enum 的 volatile 语义无 C++98 诚实模拟，见下）。
- **mutable**：模块公开类型无 mutable 数据成员（N/A）。
- **结论：P0 = 0，无需修改 `include/cxx14/memory/**` 与 `include/cxx14/detail/memory/**`。**

### 4.1 为什么 `pointer_safety` 载体差异不计 P0

- C++14 `enum class pointer_safety` 不允许隐式转 int/bool；cxx14 用 `struct + 内层 enum + operator _enum()` 模拟（库内 enum-class 模拟惯例），因此 `int i = ps` / `bool b = ps` 可用 —— 属**已知载体差异**（契约 #45 明确登记，与 safe-bool 近似同族）。
- 忠实修复不可行且会引入更大偏离：
  - 删除 `operator _enum()` → C++14 合法的 `static_cast<int>(ps)`、`switch(ps)`、`relaxed == ps` 全部不可用；
  - 增加 `const volatile` 转换算子可让 volatile 比较可用，但 volatile 拷贝/赋值仍需用户 `copy ctor(const volatile&)`，会**破坏 `is_trivially_copyable`**（std scoped enum 平凡可拷贝）；
  - 增加 `explicit operator int` 又无法同时满足 `switch`（要求隐式转换到整型/枚举）。
- 故按 scope 文档「safe-bool/近似载体登记 B/P1，不得写成 A」的同口径，登记为 **P1/B（本轮未改）**；具体 volatile 对象不可用面建议在契约 #45 载体说明中补充（文档写范围外）。

## 5. P1 登记（本轮未改）

### 5.1 `pointer_safety` scoped-enum 载体（B/P1）

| 差异 | C++14 std（GCC 6.4） | cxx14 | 证据 |
|---|---|---|---|
| 隐式转 int/bool | 禁止（scoped enum） | 允许（`operator _enum()` 经 enum→int 标准转换） | `is_convertible<pointer_safety,int>`：std=0 / cxx14=1；`is_convertible<...,bool>`：std=0 / cxx14=1 |
| `volatile pointer_safety` 对象比较/拷贝 | 合法（std 编译 0 error） | 不可用（4 error：const 成员/`const&` 拷贝构造不能绑定 volatile） | `/tmp/mem111/volps_{std,cxx}.cpp` |
| 默认构造 | 枚举对象默认初始化（值不确定） | 可默认构造 = `relaxed`（契约 #45 已登记） | 既有 `PointerSafety.EnumConstantsAndComparison` |
| `static_cast<int>` / `switch` | 可用 | 可用（载体保留） | `/tmp/mem111/ps_{std,cxx}2.cpp` 均 0 error |

### 5.2 noexcept 族（P1，属性元数据）

| API | GCC 6.4 | cxx14 | 证据 |
|---|---|---|---|
| `pointer_traits<T*>::pointer_to` | `noexcept`（`bits/ptr_traits.h:141`） | 无 | `noexcept(std::pointer_traits<int*>::pointer_to(x))`=1 vs cxx14=0 |
| `align(align, size, void*&, size_t&)` | `noexcept`（`<memory>:115`） | 无 | std=1 vs cxx14=0 |
| `get_pointer_safety()` | `noexcept`（`<memory>:146`） | 无 | std=1 vs cxx14=0 |
| `allocator_traits<A>::max_size(const A&)` | `noexcept`（`bits/alloc_traits.h:366`） | 无 | std=1 vs cxx14=0 |

> `allocator` / `new_allocator` 的构造/`address`/`max_size` 已用 `throw()` 近似（契约 #2/#3/#5 已登记），不重复列 P1。

### 5.3 constexpr 载体（P1/P2）

- C++14 `allocator_arg` 为 `constexpr` 对象（内部链接），cxx14 为 `static const` 对象（内部链接）—— `is_convertible`/可用性与 const 视角无差异，仅常量求值分类差异（C++98 不可表达）。
- `pointer_safety` 枚举常量在 C++14 是常量表达式；cxx14 内层 enum 常量同样是常量表达式（一致）。
- `align` 在 C++14 非 constexpr（C++20 才加），无差异。

## 6. P2（本轮处置）

| # | 项 | 处置 |
|---|---|---|
| P2-1 | memory 的 const/volatile 专项测试缺口：既有测试覆盖 `pointer_traits` cv 指针、addressof const/volatile、uses_allocator cv、allocator_traits 部分 const 用法，但缺「const 分配器对象操作 / 非 const 钩子在 const 视角下的回退 / const pointer_safety 对象 / const allocator_arg」的成组锁定 | **本轮修复**：新增 `tests/unit/memory/const_volatile_mutable_test.cpp`（6 TEST） |
| P2-2 | 契约 #45 载体说明未列「volatile 对象操作不可用」 | 写范围外（`docs/test-contract/`），记录于 §5.1 供后续契约修订 |

## 7. 变更文件

| 文件 | 类型 | 说明 |
|---|---|---|
| `tests/unit/memory/const_volatile_mutable_test.cpp` | 新增 | const/volatile/mutable 属性族专项测试（6 TEST，纯 C++98，GLOB 自动注册，无 CMake 改动） |
| `docs/验证/1.1.1/memory.md` | 新增 | 本报告 |

`include/cxx14/memory/**`、`include/cxx14/detail/memory/**` **无源码改动**：P0 = 0。

## 8. 测试与门禁结果

| 项 | 命令 | 结果 |
|---|---|---|
| memory 单元 | `ctest -R unit_memory`（构建 `-j4`、测试串行） | **9/9 PASS**（新增 TU 6/6） |
| 全量单元+集成+回归+std14 | `ctest` | **248/248 PASS** |
| memory 负向 | `python3 tools/run_negative_tests.py --repo . --module memory` | 13/13 PASS |
| 测试纯净度 | `python3 tools/test_purity.py --repo . --module memory --gate` | 8 项 FAIL 0 |
| 契约对账 | `python3 tools/check_contract_refs.py --repo . --module memory` | 5 项 FAIL 0 |
| 测试 include 粒度 | `python3 tools/check_test_includes.py --repo .` | PASS（0 细粒度/detail） |
| license | `python3 tools/check_license_headers.py --repo .` | total=759 bad=0 |
| include 层叠 | `python3 tools/layer_guard.py --repo . --gate` | PASS（违规 0） |

构建目录：`/home/wpx/桌面/tmp/memory-build`（`cmake -G Ninja -DCMAKE_BUILD_TYPE=Release`，构建 `-j4`，串行 ctest）。

## 9. 复现（关键探针）

```sh
# 1) C++14 cv 对拍（vendored GCC 6.4 std + cxx14）：35 PASS + 1 已登记载体偏差
G64="-nostdinc++ -I third_party/gcc-6.4/include/c++/6 \
     -I third_party/gcc-6.4/include/aarch64-linux-gnu/c++/6"
g++ -std=c++14 $G64 -I include /tmp/mem111/cv.cpp -o /tmp/mem111/cv && /tmp/mem111/cv

# 2) noexcept 族（std=1 / cxx14=0 四组）
g++ -std=c++14 $G64 -I include /tmp/mem111/noex.cpp -o /tmp/mem111/noex && /tmp/mem111/noex

# 3) volatile pointer_safety 载体差异（std 编译通过 / cxx14 4 error）
g++ -std=c++14 $G64 /tmp/mem111/volps_std.cpp -o /tmp/mem111/volps_std     # 0 error
g++ -std=c++14 $G64 -I include /tmp/mem111/volps_cxx.cpp                    # 4 error
```
