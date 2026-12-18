# 1.1.2 memory：allocator / pointer_traits 左右值调用与 ref 边界审计

| 项 | 内容 |
|---|---|
| 版本 / 轮次 | 1.1.2 第一轮（ref 限定） |
| 模块 | memory（公开头 `include/cxx14/memory/memory.hpp` 96 行、`allocator.hpp` 87 行；`detail/memory/**` 6 头 1119 行） |
| worktree / 分支 | `/home/wpx/桌面/tmp/cxx14-112-worktrees/memory` / `ver112/memory`（基于 1.1.1 `b232d8dd`，新建独立 worktree） |
| 对照参考 | vendored GCC 6.4 libstdc++：`bits/ptr_traits.h`、`bits/alloc_traits.h`、`bits/align.h`（`align`/`pointer_safety` 在 `<memory>`） |
| 审计维度 | `pointer_traits` 左右值调用与 `pointer_to` 引用绑定（含 cv void 指针 / 花式指针）、`allocator_traits` 左值/右值调用（allocate/deallocate/construct/destroy/max_size/soccc）、`addressof` / `align` 的 ref 返回与引用形参、ref-qualified 成员 |
| 结论 | **P0 × 1 类（已修复）**：`__make_not_void` 只特化精确 `void`，cv void 未映射内部占位类型 → `pointer_traits<const void*>`（及 volatile/cv void 指针、element_type 为 cv void 的花式指针）在**类实例化阶段**即「forming reference to void」硬错误，与 GCC 6.4 偏离；P1 = 3 类（rebind C++98 结构、element_type 首参提取边界、construct 完美转发/右值），登记不改；P2 = 1（测试缺口→本轮补） |
| 测试 | 新增 `tests/unit/memory/ref_boundary_test.cpp`（6 TEST，纯 C++98，GLOB 自动注册） |
| 源码改动 | `include/cxx14/detail/memory/pointer_traits.hpp`（`__make_not_void` 改为 `conditional<is_void<...>>`，+7/−6） |
| 结果 | memory 单元 10/10 PASS（新增 TU 6/6）；全量 ctest **268/268 PASS**；memory 负向 13/13 PASS；测试纯净度 8/8；契约对账 5/5；test includes / license / layer guard 全绿 |

## 1. 审计口径

- **P 级定义（本轮）**
  - **P0**：C++14 合法用法在 cxx14 不可用（类实例化/调用/绑定硬错误）、ref 引用形成错误、与 GCC 6.4 可观察偏离且影响使用。
  - **P1**：C++98 无法精确表达的载体近似（rebind 结构 vs alias、完美转发/右值引用缺失、noexcept/constexpr），有文档化载体且可降级使用。
  - **P2**：文档化边界、测试/契约缺口、仅属性元数据差异。
  - **A / B / N/A**：A = 与 C++14/GCC 6.4 一致；B = 已登记 C++98 载体边界；N/A = C++14 `<memory>` 公开面无此属性。
- **对照方式**
  1. **接受/拒绝对拍**：同一表达式分别用 `-std=c++14`（std 参考，vendored GCC 6.4 头）与 `-std=c++14 -I include`（cxx14）编译，比较 ACC/REJ（左右值绑定、cv void、数组/函数引用、rvalue 分配器等 20+ case）；
  2. **cxx14 目标档**：`g++ -std=c++98 -I include` 用「具名引用绑定 + 地址恒等 + `is_same`」验证修复后的可用性；
  3. **前后对照**：1.1.1 基线（`cxx14-111-base/include`）与 1.1.2 修复后同探针编译结果；
  4. **ref 语义**：`pointer_to` 返回值为指针（非引用）、`align` 的 `void*&`/`size_t&` 形参、`addressof` 的 cv/数组/函数引用返回。
- **探针位置**（桌面 tmp、不入库）：
  - `/tmp/mem112/matrix.cpp`：pointer_traits 左右值/ref 初筛；
  - `/tmp/mem112/fix.cpp`：修复后 cv void 指针全矩阵；
  - `/tmp/mem112/cases`、`/tmp/mem112/run_case`：20+ case 的 std/cxx14 ACC/REJ 对拍；
  - `/tmp/mem112/std_cvvoid.cpp`：GCC 6.4 std cv void 对照；
  - `/tmp/mem112/ba_cvvoid.cpp`：P0 前后对照。

## 2. 结论摘要

| 级别 | 数量 | 结论 |
|---|---|---|
| **P0** | **1 类（已修复）** | `__make_not_void` 只特化精确 `void`；而 GCC 6.4 std 的 `__make_not_void = conditional<is_void<T>::value, __undefined, T>`，`is_void` 对 const/volatile/const volatile void 均为真。cxx14 对 cv void 形成 `const void&` 形参引用 → `pointer_traits<const void*>` 等**类实例化即硬错误**（1.1.1 基线 `sizeof(pointer_traits<const void*>)` → "forming reference to void"），C++14 合法类型查询不可用 |
| P1 | 3 类 | ① `pointer_traits<Ptr>::rebind` 为 C++98 `rebind<U>::other` 结构（std 为 alias，契约 #26 B）；② 无 `element_type` 的类模板指针 element_type 提取为 `__undefined`（std 经首模板实参推导，契约 K3 B）；③ `allocator_traits::construct` 右值/完美转发：C++14 `Args&&` 转发，cxx14 0~8 元固定重载按 `const&`/`&` 承载（契约 #21 B；tag 移动载体路径可用） |
| P2 | 1 | 左右值调用/ref 边界专项测试缺口 → **本轮补** `ref_boundary_test.cpp`（6 TEST）；契约 #26/#27 的文字可补 cv void 说明（写范围外） |
| N/A | 2 | ref-qualified 成员：C++14 `<memory>` 公开类型（allocator / pointer_traits / allocator_traits / uses_allocator / allocator_arg_t / pointer_safety）无 `&`/`&&` 限定成员；`allocator` 的 const 成员（max_size/address）1.1.1 已覆盖 |

## 3. 审计矩阵

### 3.1 `pointer_traits` 左右值调用与引用绑定

| # | 场景 | C++14（GCC 6.4） | cxx14 1.1.1 | cxx14 1.1.2 | 等级 | 证据 |
|---|---|---|---|---|---|---|
| 1 | `pointer_traits<T*>::pointer_to(T&)` 非 const 左值 | 返回 `T*`（值） | 一致（`addressof`） | 不变 | A | `MemoryRefBoundary.PointerTraitsLvalueRefBinding` |
| 2 | `pointer_traits<const T*>::pointer_to(const T&)` / 非 const 左值绑定 | 返回 `const T*` | 一致 | 不变 | A | 同上 |
| 3 | `pointer_traits<volatile T*>` / `<const volatile T*>` 的 `pointer_to` 左值绑定 | cv 保留 | 一致 | 不变 | A | `PointerTraitsCvQualifiedLvalueBinding` |
| 4 | 数组引用：`pointer_traits<row*>::pointer_to(row&)` | 返回 `row*`（数组指针） | 一致 | 不变 | A | `PointerTraitsLvalueRefBinding` |
| 5 | 函数引用：`pointer_traits<fn*>::pointer_to(func)` | 返回函数指针 | 一致 | 不变 | A | 同上 |
| 6 | 花式指针：主模板 `pointer_to(element_type&)` 左值转发 | 调 `Ptr::pointer_to` | 一致 | 不变 | A | 同上 |
| 7 | `pointer_to(rvalue element)` | 拒绝（`T&` 不能绑右值） | 拒绝 | 拒绝（同 std） | A（否定形态） | ACC/REJ 对拍 |
| 8 | **`pointer_traits<const void*>` 类实例化 + 类型查询** | **可实例化**：`element_type=const void`、`pointer=const void*`、`difference_type=ptrdiff_t`、`rebind<int>=int*` | **硬错误**：`const void&` 形参引用（"forming reference to void"） | **可实例化，类型查询全部可用** | **P0（已修复）** | §4；`PointerTraitsCvVoidInstantiation` |
| 9 | **`pointer_traits<volatile void*>` / `<const volatile void*>`** | 可实例化 | 硬错误（同族） | 可实例化 | **P0（同族，已修复）** | 同上 |
| 10 | **花式指针 `element_type = const void` 的主模板实例化** | 可实例化（`__make_not_void<const void>=__undefined`） | 硬错误（同族） | 可实例化 | **P0（同族，已修复）** | 同上 |
| 11 | `pointer_traits<void*>` 实例化 / `rebind<int>` | 可实例化；`pointer_to(__undefined&)` 不可调用 | 一致（`__make_not_void<void>` 精确特化） | 不变 | A | 同上 |
| 12 | `pointer_traits<Ptr>::rebind<U>::other` | std：alias `rebind<U>` = 新指针类型 | C++98 结构 + `::other` | 不变 | B（契约 #26） | 既有 `CVQualifiedPointers`/`PtrRebindAlias` |
| 13 | 无 `element_type` 类模板指针的 `element_type` | 首模板实参 `T` | `__undefined`（`is_class<Template<T,Args...>>` 无法偏特化） | 不变 | B（契约 K3） | 既有 `TemplatePointerElementTypeBoundary` |

### 3.2 `allocator_traits` 左右值调用

| # | 场景 | C++14 | cxx14 | 等级 | 证据 |
|---|---|---|---|---|---|
| 14 | `allocate(Alloc&, n)` / `deallocate(Alloc&, p, n)` | 取非 const 左值分配器 | 一致（左右值对拍：rvalue 分配器 REJ 同 std） | A | `AllocatorTraitsLvalueRvalueCalls`；ACC/REJ 对拍 |
| 15 | `construct(Alloc&, p, args...)` 0 元 / 左值实参 / 右值实参 | 左值引用保持、右值转发移动 | 0 元/1 元均可用；非 const 左值引用保持（HUNT-MEMORY-REF-001）；右值按 `const&` 拷贝（B） | A（C++98 类型）/ B（完美转发） | 同上；契约 #21 |
| 16 | `destroy(Alloc&, p)` | 取非 const 左值分配器 | 一致 | A | 同上 |
| 17 | `max_size(const Alloc&)` / `select_on_container_copy_construction(const Alloc&)` | 取 const 分配器引用，左值/右值分配器均可绑定 | 一致（1.1.1 const 轮已验证；本轮补右值绑定） | A | 同上 |
| 18 | 右值分配器调 `allocate` | 拒绝（`Alloc&`） | 拒绝（同 std） | A（否定形态） | ACC/REJ 对拍 |
| 19 | `construct` 的右值实参 → C++14 移动构造 | 支持（`Args&&`） | 按 `const&` 拷贝；move-only 需 tag 载体（B） | B（契约 #21） | 契约 #21；既有 `ConstructWithMoveTagCarrier` |

### 3.3 `addressof` / `align` 的 ref 返回与引用形参

| # | 场景 | C++14 | cxx14 | 等级 | 证据 |
|---|---|---|---|---|---|
| 20 | `addressof(T&)` 对象 / const / volatile / cv 引用 | 返回对应 cv 的 `T*`（值） | 一致 | A | `AddressofRefBoundary` |
| 21 | `addressof(array&)` / `addressof(function&)` | 返回数组指针 / 函数指针 | 一致（1.1.1 修复的 addressof 对非对象类型同样成立） | A | 同上 |
| 22 | `align(align, size, void*& ptr, size_t& space)` | 通过引用更新 ptr、扣减 space（不扣 size）；失败不改参数 | 一致 | A | `AlignRefBoundary`；既有 align 测试 |
| 23 | `align(..., rvalue pointer, ...)` | 拒绝（`void*&`） | 拒绝（同 std） | A（否定形态） | ACC/REJ 对拍 |
| 24 | ref-qualified 成员（`&`/`&&`） | `<memory>` 公开类型无 | 无 | N/A | 源码对照 |

## 4. P0 详情与修复

### 4.1 现象（1.1.1 基线 `b232d8dd`）

任一 cv void 指针的 `pointer_traits` 在**类实例化阶段**即硬错误（尚未调用成员）：

```cpp
#include <cxx14/memory/memory.hpp>
int main(){ sizeof(cxx14::pointer_traits<const void*>); }   // 1.1.1：编译失败
```

1.1.1 基线 error：

```
detail/memory/pointer_traits.hpp:120:3: error: forming reference to void
```

C++14/GCC 6.4 std 对照：`std::pointer_traits<const void*>` 可实例化，且
`element_type`=const void、`pointer`=const void*、`difference_type`=ptrdiff_t、
`rebind<int>`=int*；`pointer_traits<volatile void*>` / `<const volatile void*>`
同样可实例化。因此 C++14 合法的**类型查询**（`element_type`/`pointer`/`rebind`）
被 cxx14 的类实例化错误整体阻断（P0）。

### 4.2 根因

`__make_not_void<T>` 只特化精确 `void`：

```cpp
template<typename _Tp> struct __make_not_void { typedef _Tp type; };
template<> struct __make_not_void<void> { typedef __undefined type; };
```

GCC 6.4 参考实现为 `conditional<is_void<_Tp>::value, __undefined, _Tp>::type`，而
`is_void` 对 const/volatile/const volatile void **也为真**。cv void 未映射到
`__undefined` 时，`pointer_traits` 的 `pointer_to(typename __make_not_void<element_type>::type&)`
形参形成 `const void&` / `volatile void&`（引用 void 非法）→ 类模板成员声明实例化
即硬错误；`element_type` 为 cv void 的**花式指针**主模板同族。

### 4.3 修复（1.1.2）

`include/cxx14/detail/memory/pointer_traits.hpp:74` 改为镜像 GCC 6.4 的条件映射：

```cpp
template<typename _Tp>
struct __make_not_void
{ typedef typename conditional<is_void<_Tp>::value, __undefined, _Tp>::type type; };
```

- 非 void：`type = T`（与修前一致，零行为变化）；
- `void` / const void / volatile void / const volatile void：`type = __undefined`（内部占位类型）；
- `pointer_to(__undefined&)` 与 std 一样**声明可用但不可调用**（无 __undefined 对象），
  属参考实现同款的不可用边界（非缺陷）；
- `pointer_traits<void*>` 等既有行为不变。

### 4.4 语义

- cv void 指针的 `pointer_traits` 可实例化，`element_type` 保留 cv；
  `pointer` / `difference_type` / `rebind<U>::other`（=U*）与 std 一致。
- `pointer_traits<Ptr>` 主模板对 `element_type = cv void` 的花式指针同样可实例化。
- `pointer_to` 的左值引用绑定、返回值语义、其它 cv 指针与花式指针路径零改动。

## 5. P1 登记（本轮未改）

| # | 差异 | C++14 | cxx14 | 结论/原因 | 证据 |
|---|---|---|---|---|---|
| P1-1 | `pointer_traits<Ptr>::rebind` 形态 | alias template `rebind<U>` = 新指针类型 | C++98 嵌套结构 `rebind<U>::other` | 无 alias template；契约 #26 已登记 B，消费方经 `::other` | 既有 `PtrRebindAlias`；本轮 `PointerTraitsLvalueRefBinding` |
| P1-2 | 无 `element_type` 的类模板指针 element_type | `__get_first_arg` 取首模板实参 `T` | `__undefined`（C++98 不能对 `Template<T, Args...>` 偏特化） | 契约 K3 B；difference_type 仍回退 ptrdiff_t；负向固定 | 既有 `TemplatePointerElementTypeBoundary` |
| P1-3 | `allocator_traits::construct` 右值/完美转发 | `Args&&` 转发（右值移动） | 0~8 元固定重载：`const&`/`&` 承载（非 const 左值引用保持；右值走拷贝；move-only 走 tag 载体） | C++98 无右值引用；契约 #21 B；既有 `ConstructWithMoveTagCarrier` 正例 | `AllocatorTraitsLvalueRvalueCalls`；契约 #21 |
| P1-4 | noexcept / constexpr 族（1.1.1 登记延续） | `pointer_traits<T*>::pointer_to` / `align` / `get_pointer_safety` / `allocator_traits::max_size` 为 noexcept；`allocator_arg` constexpr | 无 | C++98 不可精确表达；1.1.1 报告已登记，本轮不改 | 1.1.1 `memory.md` §5 |

## 6. P2（本轮处置）

| # | 项 | 处置 |
|---|---|---|
| P2-1 | allocator/pointer_traits 左右值调用与 ref 边界专项测试缺口（1.1.1 覆盖 const 传播，未覆盖 cv void 实例化、pointer_to 左值绑定、construct 左右值、align ref 语义） | **本轮修复**：新增 `tests/unit/memory/ref_boundary_test.cpp`（6 TEST） |
| P2-2 | 契约 #26/#27 文字未提 cv void 指针的实例化边界 | 写范围外（`docs/test-contract/`），记录于 §4 供后续契约修订 |

## 7. 变更文件

| 文件 | 类型 | 说明 |
|---|---|---|
| `include/cxx14/detail/memory/pointer_traits.hpp` | 修改 | `__make_not_void` 由「精确 void 特化」改为 `conditional<is_void<T>::value, __undefined, T>`（镜像 GCC 6.4；+7/−6） |
| `tests/unit/memory/ref_boundary_test.cpp` | 新增 | 左右值调用 / ref 边界专项测试（6 TEST，纯 C++98，GLOB 自动注册） |
| `docs/验证/1.1.2/memory.md` | 新增 | 本报告 |

## 8. 测试与门禁结果

| 项 | 命令 | 结果 |
|---|---|---|
| memory 单元 | `ctest -R unit_memory`（构建 `-j4`、测试串行） | **10/10 PASS**（新增 TU 6/6） |
| 全量单元+集成+回归+std14 | `ctest` | **268/268 PASS** |
| memory 负向 | `python3 tools/run_negative_tests.py --repo . --module memory` | 13/13 PASS |
| 测试纯净度 | `python3 tools/test_purity.py --repo . --module memory --gate` | 8 项 FAIL 0 |
| 契约对账 | `python3 tools/check_contract_refs.py --repo . --module memory` | 5 项 FAIL 0 |
| 测试 include 粒度 | `python3 tools/check_test_includes.py --repo .` | PASS（0 细粒度/detail） |
| license | `python3 tools/check_license_headers.py --repo .` | total=781 bad=0 |
| include 层叠 | `python3 tools/layer_guard.py --repo . --gate` | PASS（违规 0） |

构建目录：`/home/wpx/桌面/tmp/memory-112-build`（`cmake -G Ninja -DCMAKE_BUILD_TYPE=Release`，构建 `-j4`，串行 ctest）。

## 9. 复现（P0 前后对照）

```sh
cat > /tmp/ba_cvvoid.cpp <<'EOF'
#include <cxx14/memory/memory.hpp>
int main(){ return (int)sizeof(cxx14::pointer_traits<const void*>); }
EOF
g++ -std=c++98 -I /home/wpx/桌面/tmp/cxx14-111-base/include /tmp/ba_cvvoid.cpp
# 1.1.1：pointer_traits.hpp:120: error: forming reference to void
g++ -std=c++98 -I <1.1.2 worktree>/include /tmp/ba_cvvoid.cpp -o /tmp/ba_cvvoid && /tmp/ba_cvvoid
# 1.1.2：编译通过并返回 sizeof

# std GCC 6.4 对照（cv void 的 element_type/rebind/实例化均可用）
g++ -std=c++14 <vendored GCC 6.4 头> /tmp/mem112/std_cvvoid.cpp -o /tmp/std_cvvoid && /tmp/std_cvvoid
# -> std const void* elem=1 rebind<int>=1 ptr=1 diff=1; volatile/cv void 可实例化
```
