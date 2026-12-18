# 1.1.3 iterator：特殊成员 / delete-default / 访问控制审计

| 项 | 内容 |
|---|---|
| 版本 / 轮次 | 1.1.3 第一轮（特殊成员-delete-default-访问控制） |
| 模块 | iterator（单公开头 `include/cxx14/iterator/iterator.hpp`） |
| worktree / 分支 | `/home/wpx/桌面/tmp/cxx14-113-worktrees/iter-memory` / `ver113/iter-memory`（基于 1.1.2 `53e99d18`） |
| 对照参考 | vendored GCC 6.4 libstdc++：`bits/stl_iterator.h`、`bits/stl_iterator_base_types.h`、`bits/stream_iterator.h`、`bits/streambuf_iterator.h`、`bits/range_access.h` |
| 审计维度 | 迭代器/适配器特殊成员（默认构造/拷贝构造/拷贝赋值/析构/跨 const 转换构造）、`= delete` / 隐式删除 / private 未定义、`= default` 等价性、triviality/POD/standard-layout、protected/private/public 访问控制、公开实现成员 |
| 结论 | **P0 = 0**：特殊成员结构、delete/default 面、访问控制、triviality、sizeof 与 GCC 6.4 std 逐项一致；仅 3 项**非特殊成员**属性偏离（noexcept/constexpr，1.1.1 已登记）；P1 = 3 类（noexcept/constexpr 延续、`istreambuf_iterator` 显式 default 成员的 C++14 模式差异、`std::iterator` D）；P2 = 1（测试缺口→本轮补） |
| 测试 | 新增 `tests/unit/iterator/special_members_test.cpp`（7 TEST，纯 C++98，GLOB 自动注册） |
| 源码改动 | **无**（特殊成员/delete/default/访问控制无 P0；不做与 C++14 语义无对应关系的伪修复） |
| 结果 | iterator 单元 13/13 PASS（新增 TU 7/7）；全量 ctest **288/288 PASS**；iterator 负向 7/7 PASS；测试纯净度 8/8；契约对账 5/5；test includes / license / layer guard 全绿 |

## 1. 审计口径

- **P 级定义（本轮）**
  - **P0**：C++14 合法特殊成员用法在 cxx14 不可用/可观察到错误（delete 失效、move-only 变成可拷贝、const 重载缺失）；访问控制可观察偏离（应 protected/private 却 public，或反之）；trait 与声明矛盾。
  - **P1**：C++98 不可精确表达的载体/属性近似（显式 `= default` 拼写、noexcept/constexpr），有等价隐式成员或已登记边界。
  - **P2**：文档化边界、测试/契约缺口、仅属性元数据差异。
  - **A / B / N/A**：A = 与 C++14/GCC 6.4 一致；B = 已登记 C++98 载体边界；N/A = C++14 公开面无此属性。
- **对照方式（三轨）**
  1. **trait 对拍**：同一批类型分别以 `-std=c++14`（cxx14 + vendored GCC 6.4 标准库头）与 `std::` 比较 27 个特殊成员/triviality/访问相关 trait（**410 项**）；
  2. **访问控制对拍**：派生类访问 protected 数据、派生/外部访问 private、公开实现成员调用，共 **13 项 ACC/REJ** 比较；
  3. **C++98 目标档压测**：`g++ -std=c++98 -I include` 运行期验证拷贝/赋值/默认构造/析构/跨 const 构造/派生访问语义。
- **探针位置**（桌面 tmp、不入库）：
  - `/tmp/it113/traits.cpp`：特殊成员/转换 trait 对拍（38 项）；
  - `/tmp/it113/full.cpp`：16 trait × 16 类型 = 256 项；
  - `/tmp/it113/full2.cpp`：11 trait × 14 类型 = 154 项（POD/literal/abstract/virtual dtor 等）；
  - `/tmp/it113/acc/*`：13 项访问控制 ACC/REJ 对拍。

## 2. 结论摘要

| 级别 | 数量 | 结论 |
|---|---|---|
| **P0** | **0** | 特殊成员（默认/拷贝/赋值/析构/跨 const 转换）、`= delete`/private 未定义面、访问控制、triviality/POD/standard-layout、sizeof 全部与 GCC 6.4 一致。C++14 迭代器公开面**没有** `= delete` 的拷贝/移动/析构，也无 move-only 适配器 → delete 失效/可拷贝性反转类 P0 不适用 |
| P1 | 3 类 | ① 3 项 noexcept/constexpr 属性偏离（`istreambuf_iterator` 默认构造 nothrow、`istream_iterator`/`istreambuf_iterator` literal）——1.1.1 已登记，非特殊成员结构问题；② `istreambuf_iterator` 的 C++14 显式 `= default` 拷贝构造/析构在 C++98 以隐式成员等价（契约 #26/#27 A），但 C++14 语言模式下 cxx14 隐式生成 move 构造（std 因用户声明拷贝构造而不生成）→ 附加成员、无行为差异；③ `std::iterator` 基类 D 类不提供（C++17 弃用/C++20 移除，C++14 仍存在，负向锁定） |
| P2 | 1 | 特殊成员/delete/default/访问控制专项测试缺口 → **本轮补** `special_members_test.cpp`（7 TEST） |
| N/A | 2 | `= delete` 特殊成员：C++14 iterator 公开面无（审计确认）；`mutable` 成员：无（1.1.1 轮次已确认） |

## 3. 特殊成员审计矩阵

### 3.1 适配器特殊成员（C++98 目标档运行期验证 + C++14 trait 对拍）

| # | 类型 | C++14（GCC 6.4） | cxx14 | 等级 | 证据 |
|---|---|---|---|---|---|
| 1 | `reverse_iterator` | 默认构造/用户拷贝构造/隐式拷贝赋值/隐式析构；跨 const 模板构造 | 一致（trait 38 项全同） | A | `SpecialMembers.AdapterCopyDefaultAssignment`、`CrossConstConversionConstructors`；trait 对拍 |
| 2 | `move_iterator` | 默认构造/隐式拷贝/隐式赋值/隐式析构；跨 const 模板构造 | 一致 | A | 同上 |
| 3 | `back_insert_iterator` / `front_insert_iterator` | explicit 容器构造/隐式拷贝/隐式赋值/隐式析构 | 一致 | A | `AdapterCopyDefaultAssignment`；trait 对拍 |
| 4 | `insert_iterator` | 容器+位置构造/隐式拷贝/隐式赋值（要求 `_Container::iterator` 可赋值） | 一致 | A | 同上 |
| 5 | `istream_iterator` | 默认构造/`istream&` 构造/用户拷贝构造/隐式拷贝赋值 | 一致 | A | `StreamIteratorCopySemantics`；trait 对拍 |
| 6 | `ostream_iterator` | `ostream&` 构造/用户拷贝构造/隐式拷贝赋值 | 一致 | A | 同上 |
| 7 | `istreambuf_iterator` | 默认构造/`istream&`/`streambuf*` 构造；C++14 显式 `= default` 拷贝构造 + 析构 | C++98 隐式拷贝构造/析构（等价 trivial/dtor） | A（B 载体） | 同上；契约 #26/#27 |
| 8 | `ostreambuf_iterator` | `ostream&`/`streambuf*` 构造；隐式拷贝/赋值 | 一致 | A | 同上 |
| 9 | `iterator_traits` / 迭代器标签 | 空类型、隐式拷贝/赋值/析构、平凡；标签层级派生→基类 | 一致 | A | `TraitsAndTagsSpecialMembers`；trait 对拍 |
| 10 | 默认构造边界 | `reverse_iterator`/`move_iterator`/`istream_iterator`/`istreambuf_iterator` 可默认构造；`ostream_iterator`/`ostreambuf_iterator`/插入迭代器**不可** | 一致（trait `is_default_constructible` 同值） | A | trait 对拍 |
| 11 | `= delete` / private 未定义 | C++14 迭代器公开面**无** deleted/private 特殊成员 | 无（一致） | A | 源码对照；trait 对拍 |
| 12 | move-only 反转 | 所有适配器可拷贝；无 move-only 迭代器适配器 | 一致（`is_copy_constructible` 全 true） | A | `CopyableNoDeletedMembers` |

### 3.2 triviality / POD / 布局 / sizeof 对拍

| # | 项 | 结果 |
|---|---|---|
| 13 | `is_trivial` / `is_trivially_copyable` / `is_standard_layout` / `is_empty` / `is_pod` / `is_abstract` / `is_polymorphic` / `is_final` / `has_virtual_destructor` | 16 类 × 对拍全同（覆盖 reverse/move/4 插入器/4 流迭代器/5 标签/iterator_traits/指针 traits） |
| 14 | `is_trivially_*` / `is_nothrow_*` / `is_copy/move_(constructible|assignable)` / `is_destructible` | 410 项中仅 3 项偏离：`istreambuf_iterator` nothrow_default（noexcept，1.1.1 P2）、`istream_iterator`/`istreambuf_iterator` literal（constexpr，1.1.1 P2）；其余全同 |
| 15 | `sizeof` 对拍 | 16 类全同（含空基类继承与否的布局等价） |
| 16 | 临时对象/拷贝语义 | 流迭代器拷贝后读/写状态独立保持（`StreamIteratorCopySemantics`） |

## 4. delete / default / 访问控制矩阵

### 4.1 访问控制（与 GCC 6.4 逐项 ACC/REJ 对比，13/13 一致）

| # | 成员 | C++14 访问级 | cxx14 访问级 | 等级 | 证据 |
|---|---|---|---|---|---|
| 1 | `reverse_iterator::current` / `__traits_type` | protected | protected（`iterator.hpp:606`） | A | `ProtectedDataAccessibleToDerived`；派生访问 ACC 对拍 |
| 2 | `move_iterator::_M_current` / `__traits_type` / `__base_ref` | protected | protected（`iterator.hpp:1218`） | A | 同上 |
| 3 | `back_insert_iterator::container` / `front_insert_iterator::container` | protected | protected（`iterator.hpp:923/1025`） | A | 同上 |
| 4 | `insert_iterator::container` / `iter` | protected | protected（`iterator.hpp:1117`） | A | 同上 |
| 5 | `istream_iterator::_M_stream/_M_value/_M_ok` | private | private（`iterator.hpp:1442`） | A | 派生访问 REJ 对拍 |
| 6 | `ostream_iterator::_M_stream/_M_string` | private | private | A | 同上 |
| 7 | `istreambuf_iterator::_M_sbuf/_M_c`（mutable） | private mutable | private mutable | A | 同上；1.1.1 mutable 轮确认 |
| 8 | `ostreambuf_iterator::_M_sbuf/_M_failed` | private | private | A | 同上 |
| 9 | `istream_iterator::_M_equal` | public | public | A | `PublicImplementationSurface` |
| 10 | `istreambuf_iterator::equal` | public | public | A | 同上 |
| 11 | `ostreambuf_iterator::failed` / `_M_put` | public | public | A | 同上 |
| 12 | 五件套 typedef / `base()` / `operator*`/`->`/`[]` | public | public | A | 既有测试 |
| 13 | 内部实现命名空间泄漏（`cxx14::iterator_detail`） | —（内部设施） | 已迁入 `detail::iterator`，负向锁定 | A（1.0.3 已修） | 既有负向 `neg_iterator_detail_not_exported.cpp` |

### 4.2 delete / default 边界

| # | 项 | C++14（GCC 6.4） | cxx14 | 等级 | 证据 |
|---|---|---|---|---|---|
| 14 | `= delete` 拷贝/移动/析构 | 迭代器公开面无 deleted 特殊成员 | 无（一致） | A | 源码对照；trait 对拍 |
| 15 | private 未定义特殊成员 | 无 | 无 | A | 源码对照 |
| 16 | 显式 `= default` 成员 | 仅 `istreambuf_iterator` 拷贝构造/析构（C++11 分支） | C++98 隐式成员等价（trivial）；C++14 语言模式附加隐式 move 构造（无行为差异） | A（B 载体） | 契约 #26/#27；trait 对拍 |
| 17 | 聚合性/trivial 性 | 标签为空平凡类型；适配器非平凡（用户构造） | 一致 | A | trait 对拍 |
| 18 | `std::iterator` 基类（C++14 存在、C++17 弃用/C++20 移除） | 提供（protected/public typedefs） | D 类不提供（五件套直接声明） | B（契约 #5 D，负向锁定） | 既有负向 `neg_iterator_base_not_provided.cpp` |

## 5. 结论与 P0 判定依据

- **特殊成员结构**：默认/拷贝/赋值/析构/跨 const 转换构造与 GCC 6.4 逐项一致（trait + 运行期双重验证）。
- **delete/default**：C++14 iterator 公开面不存在 deleted/private 特殊成员；唯一显式 `= default` 成员（`istreambuf_iterator` 拷贝构造/析构）由 C++98 隐式成员等价承载（契约 A），无 delete 失效面。
- **访问控制**：protected（适配器内部状态）/private（流迭代器状态）/public（五件套、`_M_equal`、`equal`、`failed`、`_M_put`）与 GCC 6.4 完全一致；内部命名空间泄漏已在 1.0.3 修复并有负向锁定。
- **triviality/POD/布局/sizeof**：410 项对拍中 3 项偏离均为 noexcept/constexpr 属性（1.1.1 已登记），不属于特殊成员/delete/default/访问控制维度。
- **结论：P0 = 0，无需修改 `include/cxx14/iterator/**`。**

## 6. P1 登记（本轮未改）

| # | 差异 | C++14 | cxx14 | 结论/原因 | 证据 |
|---|---|---|---|---|---|
| P1-1 | `istreambuf_iterator` 默认构造的 noexcept | `_GLIBCXX_USE_NOEXCEPT` → `is_nothrow_default_constructible=1` | 无 noexcept → `=0` | 1.1.1 已登记 noexcept 族（C++98 可 `throw()` 但全库公开面约定不声明）；非特殊成员结构差异 | trait 对拍 `/tmp/it113/full.cpp` |
| P1-2 | `istream_iterator` / `istreambuf_iterator` 默认构造 constexpr | C++14 constexpr 默认构造 → literal type | 无 constexpr → 非 literal | 1.1.1 已登记 constexpr 族；C++98 不可表达 | trait 对拍 `/tmp/it113/full2.cpp` |
| P1-3 | `istreambuf_iterator` 的显式 `= default` 拷贝构造/析构 | C++14 用户声明（抑制隐式 move） | C++98 隐式成员（C++14 模式附加隐式 move 构造） | C++98 不可写 `= default`；隐式成员语义等价（trivial、nothrow），附加 move 构造无行为差异（契约 #26/#27 A） | trait 对拍；既有测试 |
| P1-4 | `std::iterator` 基类 | C++14 提供（C++17 弃用） | D 类不提供 | 按「C++17 及以后排除」政策登记 D；C++98 无该基类亦不影响五件套（直接声明）；负向锁定 | 契约 #5；`neg_iterator_base_not_provided.cpp` |
| P1-5 | `iterator_traits` DR2408 SFINAE | 缺成员迭代器 SFINAE 静默 | 硬错误（C++98 转发结构） | 1.1.1 已登记 B/P4；非特殊成员维度 | 既有负向 `neg_iterator_traits_missing_typedef.cpp` |

## 7. P2（本轮处置）

| # | 项 | 处置 |
|---|---|---|
| P2-1 | 特殊成员/delete/default/访问控制专项测试缺口（既有测试覆盖行为，但未系统锁定拷贝/赋值/默认构造矩阵、protected 派生访问、公开实现成员、跨 const 构造） | **本轮修复**：新增 `tests/unit/iterator/special_members_test.cpp`（7 TEST） |
| P2-2 | 契约/文档未单列「特殊成员/访问控制」维度（本轮报告给出完整矩阵） | 契约文档在写范围外，记录于本报告 §3/§4 供后续契约修订 |

## 8. 变更文件

| 文件 | 类型 | 说明 |
|---|---|---|
| `tests/unit/iterator/special_members_test.cpp` | 新增 | 特殊成员/delete-default/访问控制专项测试（7 TEST，纯 C++98，GLOB 自动注册） |
| `docs/验证/1.1.3/iterator.md` | 新增 | 本报告 |

`include/cxx14/iterator/**` **无源码改动**：P0 = 0。

## 9. 测试与门禁结果

| 项 | 命令 | 结果 |
|---|---|---|
| iterator 单元 | `ctest -R unit_iterator`（构建 `-j3`、测试串行） | **13/13 PASS**（新增 TU 7/7） |
| 全量单元+集成+回归+std14 | `ctest` | **288/288 PASS** |
| iterator 负向 | `python3 tools/run_negative_tests.py --repo . --module iterator` | 7/7 PASS |
| 测试纯净度 | `python3 tools/test_purity.py --repo . --module iterator --gate` | 8 项 FAIL 0 |
| 契约对账 | `python3 tools/check_contract_refs.py --repo . --module iterator` | 5 项 FAIL 0 |
| 测试 include 粒度 | `python3 tools/check_test_includes.py --repo .` | PASS（0 细粒度/detail） |
| license | `python3 tools/check_license_headers.py --repo .` | total=803 bad=0 |
| include 层叠 | `python3 tools/layer_guard.py --repo . --gate` | PASS（违规 0） |

构建目录：`/home/wpx/桌面/tmp/iter-memory-113-build`（`cmake -G Ninja -DCMAKE_BUILD_TYPE=Release`，构建 `-j3`，串行 ctest）。

## 10. 复现（关键探针）

```sh
# 1) 特殊成员/triviality/布局/sizeof 对拍（C++14，std GCC6.4 vs cxx14）
G64="-nostdinc++ -I third_party/gcc-6.4/include/c++/6 \
     -I third_party/gcc-6.4/include/aarch64-linux-gnu/c++/6"
g++ -std=c++14 $G64 -I include /tmp/it113/full.cpp  -o /tmp/full  && /tmp/full   # 256 项，1 偏离（noexcept）
g++ -std=c++14 $G64 -I include /tmp/it113/full2.cpp -o /tmp/full2 && /tmp/full2  # 154 项，2 偏离（constexpr）

# 2) 访问控制 ACC/REJ 对拍（13 项，全同）
#    /tmp/it113/acc/ 下逐条 std vs cxx14 编译：protected 派生访问 ACC、
#    private 派生访问 REJ、public 实现成员 ACC
```
