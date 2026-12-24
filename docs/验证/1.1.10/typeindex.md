# 1.1.10 typeindex 验证报告（task-253）

> 轮次：1.1.10「类型 / 成员 / 模板属性」；任务：task-253（typeindex）；工作区 `/home/wpx/桌面/tmp/cxx14-111-base`；分支 `ver1110/integration`（自 `main` `b591ff97` 分出，含暂停快照）；审查日期 2026-12-24。基准：`third_party/gcc-6.4/`（唯一统一基准，`include/c++/6/typeindex` 与 `bits/functional_hash.h`）；C++14 标准条款为语义准绳；宿主 `std::`（g++ 15.2.0 / libstdc++ 15）仅作标准强制可观察语义的补充对照，实现定义项锁 GCC 6.4。结论：**P0 = 0；P1 = 0；P2 = 2（已落盘）**；**B 类边界新增 1 项（B8），由 7 项扩为 8 项**；**C/D 类不变**；库实现 0 改动；只新增 1 个 C++14 测试 TU（5 TEST）、4 条 C++14 负向，并同步 `docs/test-contract/typeindex.md` 与本报告；未改共享平台头/其它模块，未 commit。

## 0. 结论摘要

| 项 | 内容 |
|---|---|
| P0 | **0 项**。`type_index` / `hash<type_index>` 的类型属性、成员/访问/布局、模板/SFINAE/ODR 与 cv 边界均与 GCC 6.4 基线及宿主 `std::` 标准强制可观察语义一致；库头 0 改动。 |
| P1 | 0 项。 |
| B 类新增/更新 | **B8**：`hash` 主模板与 cv 限定实参（`hash<const type_index>` 落主模板；GCC 6.4 仅模块头时不完整、加 `<functional>` 后主模板私有 move ctor/私有 dtor 不可构造；我方仅模块头时主模板已定义、默认构造删除；两实现均不可默认构造、差别在诊断形态与主模板可见性；不新增 cv 偏特化）。B1–B7 沿用、不重开。 |
| P2（已落盘） | P2-1 新增 `tests/cxx14/typeindex/typeindex_cxx14_type_member_template_test.cpp`（1 TU / 5 TEST / 15 `CONTRACT:` 标记 A1–A12/A16/B6/B8）；P2-2 新增 4 条 C++14 负向（`tests/negative/typeindex/` #9–#12）并同步契约 `docs/test-contract/typeindex.md`（A 18 / B 8 / C 2 / D 2 = 30 行、§3 12 条、§7、§11）、本报告。 |
| 测试计数 | `tests/cxx14/typeindex/`：4 TU / 15 TEST → **5 TU / 20 TEST**；`tests/negative/typeindex/`：8 → **12** 条（C++14 新增 4）；`tests/unit/typeindex/` 6 TU / 41 TEST 回归不变。 |
| 文件 | 库头：无；测试：`tests/cxx14/typeindex/typeindex_cxx14_type_member_template_test.cpp`（新增）+ 4 个负向（新增）；契约：`docs/test-contract/typeindex.md`（内容增补/同步）；报告：本文件。未改 CMake/平台头/其它模块；未 commit。 |
| 关键验证 | 新 TU 严格档 g++/clang++ x64 PASS（5 TEST ×2）、`-m32` PASS（5 TEST ×2）；cxx14 回归 5 TU/20 TEST ×2 PASS；unit 41 TEST PASS；负向 12/12 PASS ×2；purity 16/16、contract 5/5、includes PASS、license bad=0、`ctest -R typeindex` 11/11 PASS（0.08s）、0 告警。 |

## 1. 范围、口径与基线

### 1.1 写域与文件

- 写域：`include/cxx14/typeindex/**`、`tests/unit/typeindex/**`、`tests/cxx14/typeindex/**`、`tests/negative/typeindex/**`、`docs/test-contract/typeindex.md`、`docs/验证/1.1.10/typeindex.md`。
- 本轮实改：新增 `tests/cxx14/typeindex/typeindex_cxx14_type_member_template_test.cpp`、`tests/negative/typeindex/neg_typeindex_brace_init_from_pointer.cpp`、`neg_typeindex_two_arg_constructor.cpp`、`neg_typeindex_hash_const_not_default_constructible.cpp`、`neg_typeindex_volatile_member_not_callable.cpp`；同步 `docs/test-contract/typeindex.md`（+§11、B8、#9–#12、计数/状态/§7）；新增本报告。库头 `include/cxx14/typeindex/typeindex.hpp` 未改；未改 `docs/test-contract/cxx14.md`（归 lead/task-256）；未改 `docs/验证/1.1.10/README.md` 索引（归 lead/T1）。未 commit、未切分支。

### 1.2 审查范围（1.1.10 scope §7：类型 / 成员 / 模板属性）

- 公开面：`include/cxx14/typeindex/typeindex.hpp`（133 行，模块唯一公开头）：`cxx14::type_index`（10 个成员：构造 + 六比较 + `hash_code()` + `name()`，另隐式拷贝/移动/赋值/析构）、`cxx14::hash<type_index>` 全特化、`hash` 主模板前置声明（`typeindex.hpp:116`）。
- 关注面：类/结构类型属性（trivial / trivially copyable / standard-layout / POD / literal / empty / aggregate / final / polymorphic / abstract / 虚析构）、数据成员布局与对齐（含 over-aligned）、成员访问控制/成员指针/cv 绑定、静态/`constexpr` 数据成员与类外定义、`constexpr`/`noexcept`/`[[noreturn]]` 函数、默认实参与 SFINAE、模板参数/实例化/`extern template`、`thread_local`/TLS 内部载体（不新增公开 TLS API）、标准属性（`[[noreturn]]`/`[[deprecated]]`/`[[carries_dependency]]`）公开消费点。

### 1.3 口径

- 基线：GCC 6.4 `third_party/gcc-6.4/include/c++/6/typeindex:52-105`（`type_index` 与 `hash<type_index>` 全特化，`:98` 主模板仅前置声明）、`include/c++/6/bits/functional_hash.h:57-58,84-86`（主模板前置；`hash<T> : __hash_enum<T>` 非枚举基类私有 move ctor + 私有 dtor）；本机 GCC 6.4 仅含 `aarch64-linux-gnu` 配置，不直接编译，按源码逐行对拍。宿主 g++ 15.2.0 / libstdc++ 15 仅作标准强制可观察语义对照。
- P0 判据：公开 API 的类型/成员/模板属性与 C++14 标准 / GCC 6.4 可观察语义偏离且可修。实现定义（hash 数值、name 内容、类型身份 ABI）与平台差异登记 B，不升级 P0（沿用 B1/B2/B3）。
- 验证环境：本机 Linux x86_64/i386；g++ 15.2.0、clang++ 22.1.2；gtest 自建静态库（x64 与 `-m32` 对象）。

## 2. 审计：类型 / 成员 / 模板属性逐项与证据

### 2.1 库头静态审计（133 行）

- `struct type_index`（`typeindex.hpp:64`）：唯一数据成员 `const ::std::type_info* _M_target`（:114，private）；用户提供 `type_index(const ::std::type_info& __rhs) CXX14_DETAIL_NOEXCEPT`（:65-66，非 explicit，支持隐式转换）；隐式拷贝构造/拷贝赋值/移动构造/移动赋值/析构（无用户声明）；六比较 `==`/`!=`/`<`/`<=`/`>`/`>=`（:68-90）；`hash_code()`（:92-106）与 `name()`（:108-111）`const`＋`CXX14_DETAIL_NOEXCEPT`；无其他成员/静态数据成员/变量模板/friend/默认实参/`final`/`virtual`/`override`/类外定义。
- `hash` 主模板前置声明（:116）；`template<> struct hash<type_index>`（:118-129）：`result_type=::std::size_t`、`argument_type=type_index`、`operator()(const type_index&) const CXX14_DETAIL_NOEXCEPT` 返回 `__ti.hash_code()`；空类（无数据成员、无用户构造/析构）。
- include：`<typeinfo>`、`<cstddef>`、`<cxx14/container/container.hpp>`（:50，经其传递包含 `detail/container/functional_hash.hpp`，使 `hash` 主模板在本头内已定义——与 GCC 6.4 仅前置声明不同，登记 B8）；无 `detail` 直接 include 公开面。
- grep 统计：`CXX14_DETAIL_NOEXCEPT` 10 处（构造、六比较、`hash_code`、`name`、`operator()`）；`[[noreturn]]`/`CXX14_NORETURN` 0、`[[deprecated]]` 0、`[[carries_dependency]]` 0、`thread_local` 0、`constexpr` 0、`static` 数据成员 0、变量模板 0、`= default`/`= delete` 0、默认实参 0、`friend` 0、`override`/`final` 0。
- 标准条款：`[type.index]`（`type_index` 成员与语义）、`[type.index.hash]`（`hash<type_index>` 返回 `hash_code()`）、`[type.info]`（宿主 `type_info` 委托）、`[basic.align]`/`[expr.new]`（对齐）。

### 2.2 GCC 6.4 基线对照

| 面 | GCC 6.4（`third_party/gcc-6.4`） | 我方（`include/cxx14/typeindex/typeindex.hpp`） | 判定 |
|---|---|---|---|
| 类形状 | `typeindex:52-105`：单 private `const type_info* _M_target` + 用户提供 `type_index(const type_info&)`；隐式特殊成员；无虚函数/无基类/非 final | :64-114 同形（成员名 `_M_target` 同） | 一致（P0=0） |
| 比较 | `==`/`!=` 用 `*_M_target ==/!= *__rhs._M_target`；`<`/`<=`/`>`/`>=` 委托 `before()` 对偶 | :68-90 同形 | 一致 |
| `hash_code()` | `return _M_target->hash_code();`（委托宿主） | :92-106 `name()` 字节 FNV-1a（BUG-TYPEINDEX-002 单一实现） | 数值差异属 B2（1.1.1/1.1.9 已登记，不重开） |
| `name()` | `return _M_target->name();` | :108-111 同 | 一致 |
| `hash<type_index>` | `typeindex:98-105`：`result_type`/`argument_type`/`operator()` 返回 `__ti.hash_code()` | :118-129 同形 | 一致 |
| 主模板 | `typeindex:98` 仅前置声明；`functional_hash.h:84-86` 主模板 `: __hash_enum<T>`（非枚举基类私有 move ctor/私有 dtor） | `typeindex.hpp:50` 经 `container.hpp` 已含 `functional_hash.hpp` 主模板（`__hash_primary` 私有 move ctor/私有 dtor） | 可见性差异登记 **B8**（可用性一致：`hash<const type_index>` 均不可默认构造） |
| cv 限定成员 | 成员均 `const`、非 `volatile` | 同 | 一致（负向 #12 锁定） |
| 构造/SFINAE | 非聚合、无指针/两参构造 | 同（负向 #9/#10 锁定） | 一致 |

### 2.3 类型属性矩阵（`probe_matrix.cpp` 实测，两编译器 0 差异）

- `cxx14::type_index` vs 宿主 `std::type_index`：`is_class=1`、`is_empty=0`、`is_trivial=0`、`is_trivially_default_constructible=0`、`is_trivially_copy_constructible=1`、`is_trivially_move_constructible=1`、`is_trivially_copy_assignable=1`、`is_trivially_move_assignable=1`、`is_trivially_destructible=1`、`is_trivially_copyable=1`、`is_pod=0`、`is_standard_layout=1`、`is_literal_type=0`、`is_final=0`、`is_polymorphic=0`、`is_abstract=0`、`has_virtual_destructor=0`、`is_default_constructible=0`、`is_nothrow_default_constructible=0`、`is_copy_constructible=1`、`is_move_constructible=1`、`is_nothrow_copy/move_constructible=1`、`is_copy/move_assignable=1`、`is_destructible/is_nothrow_destructible=1`；`is_constructible<const type_info&>/<type_info&>/<type_info>=1`，`<const type_info*>=0`、`<int>=0`、`<void*>=0`；`is_convertible<const type_info&, type_index>=1`、`<type_info&, type_index>=1`、`<type_info, type_index>=1`、`<type_index, const type_info&>=0`、`<type_index, bool>=0`、`<type_index, int>=0`。
- `cxx14::hash<cxx14::type_index>` vs 宿主 `std::hash<std::type_index>`：`is_class=1`、`is_empty=1`、`is_trivial=1`、`is_trivially_default_constructible/copy/move/assign/destructible=1`、`is_trivially_copyable=1`、`is_pod=1`、`is_standard_layout=1`、`is_literal_type=1`、`is_final/polymorphic/abstract=0`、`has_virtual_destructor=0`、`is_default_constructible=1`、`is_nothrow_default_constructible=1`、`is_copy/move_constructible/assignable=1`、`is_destructible=1`；`is_constructible<hash<type_index>>=1`、`is_convertible<hash<type_index>, std::size_t>=0`；`is_constructible<hash<const type_index>>=0`（B8）。
- `cxx14::is_*` 层 vs 宿主 `std::is_*`（`probe_cxx14traits`，87 行两编译器 0 差异）：`is_trivial`、`is_trivially_copyable`、`is_standard_layout`、`is_empty`、`is_polymorphic`、`is_abstract`、`is_default_constructible`、`is_constructible`、`is_convertible`、`is_assignable`、`is_nothrow_constructible`、`is_nothrow_copy_constructible`、`has_virtual_destructor`、`is_destructible` 全部一致。

### 2.4 成员 / 访问 / 布局 / cv 绑定（探针 + 新 TU 实测）

- 布局：本机 x64 `sizeof(type_index)=8`、`alignof=8` == 指针/宿主；`-m32` 为 4/4；`alignof(type_index)=8 <= alignof(std::max_align_t)=16` → 非 over-aligned（B6 沿用）；`hash<type_index>` 空类 `1/1` == 宿主 `std::hash`。
- 成员指针：`&type_index::hash_code`（`const size_t (type_index::*)() const`）、`&type_index::name`（`const char* (type_index::*)() const`）、六比较（`bool (type_index::*)(const type_index&) const`）、`&hash<type_index>::operator()`（`size_t (hash<type_index>::*)(const type_index&) const`）逐一类型匹配；const 成员可经 `const type_index&`、非 const `type_index&`、右值 `type_index` 及对应成员指针调用；`hash<type_index>::operator()` 同上。
- 访问控制：唯一数据成员 `_M_target` private；外部不可访问（1.1.7 负向 #6 已锁定；不动）；无 friend、无 protected、无静态数据成员、无变量模板、无类外定义（1.1.9 结论沿用）。
- cv 边界：`name()`/`hash_code()`/六比较/`operator()` 均 `const` 非 `volatile`；`volatile type_index` 上调用成员两编译器均编译失败（g++ `passing 'volatile cxx14::type_index' as 'this' argument discards qualifiers`、clang++ `'this' argument ... has type 'volatile cxx14::type_index', but function is not marked volatile`）→ 负向 #12。

### 2.5 模板 / SFINAE / ODR 边界（探针 + 新 TU）

- 构造面：`type_index` 非聚合（private 成员 + 用户构造），`type_index v = { &typeid(int) }` 两编译器失败（g++ `could not convert ... from '<brace-enclosed initializer list>' to 'cxx14::type_index'`、clang++ `no matching constructor for initialization`）；两参 `type_index(typeid(int), typeid(double))` 失败（g++ `no matching function for call to 'type_index::type_index(const type_info&, const type_info&)'`、clang++ `no matching constructor`）→ 负向 #9/#10。
- 互操作：`const type_info&`/`type_info&`/`type_info` 隐式转换构造 `type_index` 并作为六比较/赋值/`hash<type_index>` 右操作数可用；`typeid(int) == type_index` 反向不可用（同宿主）；`hash<type_index>` 接受 `const type_info&`/`type_info&`/`type_info`（经隐式转换），拒绝 `const type_info*`/`int`/`void*`。
- `hash<const type_index>`：GCC 6.4 仅模块头时主模板不完整（`aggregate ... has incomplete type`），加 `<functional>` 后主模板 `: __hash_enum`（私有 move ctor/私有 dtor）不可默认构造；我方仅模块头时主模板已定义（`__hash_primary` 私有 move ctor/私有 dtor），`hash<const type_index> h;` 两编译器均失败（g++ `use of deleted function`、clang++ `call to implicitly-deleted default constructor`）；宿主 15 同（仅模块头不完整、加 `<functional>` deleted）→ B8、负向 #11。测试不承诺 `hash<const T>` 可用、不强加 cv 特化。
- 显式实例化/`extern template` 探针：`template struct cxx14::hash<cxx14::type_index>;` 对全特化无新实例化、两编译器接受；`extern template struct cxx14::hash<cxx14::type_index>;` 命名空间作用域两编译器接受（未入正/负向断言，仅探针记录）。
- ODR：`type_index` 成员与 `hash<type_index>::operator()` 类内隐式 inline 唯一实体沿用 1.1.9 2-TU 证据（A17/A18，`typeindex_odr_link_test.cpp` + `_tu2.cpp` 回归 PASS）；`hash_code()` 名哈希单一实现（BUG-TYPEINDEX-002）未改。
- 实例化/模板参数：`hash<type_index>` 全特化不依赖模板参数边界；无类模板/变量模板/别名模板属于本模块公开面；`type_index` 无默认实参/无 SFINAE 构造模板 → 无新增 P0。

### 2.6 标准属性 / TLS（沿用 1.1.8，无新增）

- `[[noreturn]]`/`[[deprecated]]`/`[[carries_dependency]]` 公开消费点 0：模块不抛成员（`CXX14_DETAIL_NOEXCEPT` 10 处，C++14 `noexcept` / C++98 `throw()`）不是 noreturn 站点；[type.index] 无 deprecated 成员、无 order-dependency 接口；不伪造可选设施（B5 沿用）。
- TLS：模块无 TLS 成员/内部载体、无公开 TLS API（B4 沿用；`type_local` 零命中）；C++11+ 用户可自建 `thread_local cxx14::type_index` 每线程实例（1.1.8 正向覆盖），D2 默认构造仍不可用（负向 #7 沿用）。
- 本次不新增宏/设施。

## 3. P0 判定与修复

- **P0 = 0**。判定依据：① 类型属性与宿主 std 逐项相等；② 成员/访问/布局（8/8、4/4、非 over-aligned、成员指针 cv 绑定）与 GCC 6.4 同形；③ 构造/SFINAE/模板边界与 GCC 6.4 失败面一致，唯一差别为 `hash` 主模板可见性/诊断形态，登记 B8；④ 标准属性/TLS/ODR 无新偏离。
- 库实现 **0 改动**；未新增/调整宏；未改 CMake/共享平台头/其它模块。已修 P0 为 0，无需修复项。

## 4. 测试变更

- 新增 `tests/cxx14/typeindex/typeindex_cxx14_type_member_template_test.cpp`（1 TU / 5 TEST / 15 `CONTRACT:` 标记 A1–A12/A16/B6/B8；仅 include 公开聚合头 `<cxx14/typeindex/typeindex.hpp>`、`<cxx14/type_traits/type_traits.hpp>` 与宿主标准头；无 detail include/内部宏/平台宏/条件编译）：
  - `TypeIndexTraitsAndLayoutMatchGcc64Baseline`：`type_index` 类型属性矩阵、构造/转换/赋值 SFINAE、sizeof/alignof/非 over-aligned，`cxx14::is_*` 与宿主对拍；
  - `HashFunctorTraitsAndLayoutMatchGcc64Baseline`：`hash<type_index>` 类型属性/空类/大小对齐与 `cxx14::is_*` 对拍；
  - `MemberAccessLayoutAndCvBinding`：成员指针类型/绑定/调用、const 左值/非 const 左值/右值、`hash::operator()` 成员指针（cxx14 侧固定 GCC 6.4 签名，final 收口删除宿主 `std::hash<type_index>::operator()` 成员指针签名对拍，见 §8）、唯一 private 成员布局；
  - `TemplateSpecializationAndSfinaeBoundaries`：隐式转换参与比较/赋值/hash、反向 `type_info == type_index` 不可用、`hash<type_index>` 拒绝指针/int/void*、`hash<const type_index>` 主模板默认构造不可用（编译期 SFINAE 断言）；
  - `RuntimeComparisonAndHashParity`：同类型/异类型比较与序公理、`name()` 非空/稳定、`hash_code()` 关系不变量、`hash<type_index>()(x)==x.hash_code()`、宿主 `std::type_index` 对拍。
- 新增 4 条 C++14 负向（`tests/negative/typeindex/`，均 `NEG-STD: c++14` + `NEG-LINE` + 措辞无关 `NEG-EXPECT`，仅 `-c` 编译失败即 PASS）：
  - #9 `neg_typeindex_brace_init_from_pointer.cpp`（A1/A12/A16 花括号/指针构造边界）；
  - #10 `neg_typeindex_two_arg_constructor.cpp`（A1/A12/A16 两参/模板构造边界）；
  - #11 `neg_typeindex_hash_const_not_default_constructible.cpp`（B8 `hash` 主模板/cv 限定）；
  - #12 `neg_typeindex_volatile_member_not_callable.cpp`（A10/A11 成员 cv 限定）。
- 回归：既有 `tests/cxx14/typeindex/` 4 TU / 15 TEST、`tests/unit/typeindex/` 6 TU / 41 TEST 未改并全 PASS；1.1.5–1.1.9 结论不回退。

## 5. B 类边界与 C 类（登记，不改）

- **B8（新增）**：`hash` 主模板与 cv 限定实参。标准只规定 `hash<type_index>` 特化；`hash<const type_index>` 落主模板：GCC 6.4 仅模块头时主模板不完整、加 `<functional>` 后 `: __hash_enum` 私有 move ctor/私有 dtor 不可默认构造；我方仅模块头时主模板已定义（`: __hash_primary` 镜像），默认构造删除、无 `operator()`；宿主 15 同。两实现均不可用、失败面一致；差别为诊断形态/主模板可见性。不新增 cv 偏特化；负向 #11 + 契约 §1.4 B8 + 本报告 §2.5。
- B1–B7 沿用、不重开：B1 内部链接/函数局部类身份（宿主 ABI）；B2 `hash_code` 数值不跨实现承诺（BUG-TYPEINDEX-002 单一 name 哈希）；B3 `-fno-rtti` 分档；B4 TLS；B5 标准属性 0 消费点；B6 对齐/over-aligned；B7 外部链接类型跨 TU 身份。
- C/D 不变：C1 `before()` 不提供、C2 `operator<<` 不提供、D1 `raw_name()` 不提供、D2 默认构造不提供（负向 #1–#4 沿用）。
- **契约增量交付清单（供 lead 汇总/核对，`docs/test-contract/typeindex.md` 已在本轮同步落盘）**：① 计数 A 18 / B 8 / C 2 / D 2 = 30 行（原 29）；② §1.4 新增 B8 行；③ §3 负向清单 8 → 12（新增 #9–#12 及 NEG-EXPECT）；④ §0 测试目录（cxx14 5 TU/20 TEST、负向 12 条）、契约维护（1.1.10 复核）、完成状态（1.1.10 交付段）；⑤ §7 核对清单（B1–B8、12/12 负向、1.1.10 条目、ctest 1.1.10 结果）；⑥ 新增 §11（11.1–11.4）；⑦ `docs/test-contract/cxx14.md` 不在本模块写域，未动——如需汇总 1.1.10 总计数请以本报告 §5 与契约 §11 为准。

## 6. P1 / P2 与契约交接

- P1 = 0。
- P2-1：新增 1 TU / 5 TEST（类型/成员/模板属性矩阵与边界）。
- P2-2：新增 4 条 C++14 负向；契约 `docs/test-contract/typeindex.md` 同步（见 §5 增量清单）；本报告 9 节。
- 未改 `docs/test-contract/cxx14.md`、`docs/验证/1.1.10/README.md`、`docs/API分析/**`、CMake；如需更新 README 索引/总表由 lead/T1 处理。

## 7. 验证与证据（真实执行，2026-12-24，本机；g++ 15.2.0 / clang++ 22.1.2）

- 隔离路径：`/home/wpx/桌面/tmp/cxx14-1110-w118b-3/`（严格档脚本 `ti/run_ti.sh`、探针 `ti/*.cpp`、构建 `build/`；不入库）。
- 正向新增（严格档 `-std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -pthread -Iinclude -Itests -isystem third_party/googletest/include`，gtest 静态库自建）：
  - g++ x64：`[  PASSED  ] 5 tests.` rc=0；clang++ x64：`[  PASSED  ] 5 tests.` rc=0；
  - `-m32`：g++ `[  PASSED  ] 5 tests.` rc=0；clang++ `[  PASSED  ] 5 tests.` rc=0（gtest32 对象链接）。
- 正向回归：`ti/run_ti.sh` 覆盖 cxx14 5 TU × 两编译器 x64：g++/clang++ 各 `attr 5 + return 3 + spec 3 + type_member 5 + virtual 4 = 20 TEST` 全 PASS，`FAIL=0`。
- 负向：`python3 tools/run_negative_tests.py --repo . --module typeindex --cxx g++` → `12 项，FAIL 0 项`；`--cxx clang++` → `12 项，FAIL 0 项`。
- 纯度：`python3 tools/test_purity.py --repo . --module typeindex --gate` → 16 项，FAIL 0（`R1..R16=0`）。
- 契约：`python3 tools/check_contract_refs.py --repo . --module typeindex` → 5/5 PASS；输出：`契约文件：1 个；A/B 接口契约行：18 条；B 边界行：8 条；契约标记：116 个（10 个文件）`。
- 许可/卫生：`python3 tools/check_license_headers.py --repo .` → `total=1298 derived=68 self=1230 bad=0`（复跑时 `total=1299 derived=68 self=1231 bad=0`，因其它模块并行新增文件）；`git diff --check` rc=0；`git diff --stat -- include/cxx14/typeindex` 为空（库头 0 改动）。
- 独立构建：`cmake -S /home/wpx/桌面/tmp/cxx14-111-base -B /home/wpx/桌面/tmp/cxx14-1110-w118b-3/build`（Ninja，Release）+ `ninja -j2 <11 个 typeindex 测试目标>`：编译/链接 0 告警（`build_typeindex.log` 28 行、无 warning/error）；`ctest --test-dir build -R typeindex` → **11/11 tests passed（0.08s）**：unit 6 TU（`explicit_implicit 6`、`special_member_access 4`、`typeindex_const 6`、`typeindex_odr_link 4`、`typeindex 15`、`typeindex_value_category 6` = 41 TEST）+ cxx14 5 TU（`attr_align_tls 5`、`return_type 3`、`spec 3`、`type_member_template 5`、`virtual_final 4` = 20 TEST）。

## 8. 跨模块、风险与交接

- 未改库头/共享平台头/CMake/其它模块；未新增宏/可选设施；无跨模块风险需上报。
- 风险/注意：① `hash<const type_index>` 在只 include 模块头时与 GCC 6.4 诊断形态不同（B8 已登记），若未来更换 `typeindex.hpp` 的容器头依赖或给 `hash` 主模板加 cv 特化，负向 #11 会变红并暴露差异；② `hash_code()` 数值仍不跨实现承诺（B2，未变）；③ `typeindex.hpp:50` 的 `container.hpp` 传递包含是 B8 的来源，不是缺陷，不建议为对齐 GCC 6.4 主模板可见性而删（会破坏 `_Hash_impl` 使用，且宿主 15 在 C++14 亦不依赖该可见性）。
- 交接：`docs/test-contract/cxx14.md` 总计数如由 lead 汇总，typeindex 30 行（A18/B8/C2/D2）、负向 12、cxx14 5 TU/20 TEST；README 索引（`docs/验证/1.1.10/README.md`）中 typeindex 行状态由 lead/T1 更新。
- **final 收口修订（宿主 std 实现定义 oracle 去化，`cc508d85`）**：三机预验证发现 `tests/cxx14/typeindex/typeindex_cxx14_type_member_template_test.cpp` 曾断言宿主 `std::hash<type_index>::operator()` 的成员指针签名 `std::size_t (std::hash<std::type_index>::*)(const std::type_index&) const`；该形参形态为实现细节——GCC 6.4 与 libstdc++-darwin 为 `const type_index&`，libc++ 与 libstdc++ 15 为按值 `type_index`（均满足 `[type.index.hash]` 标准要求），导致 AppleClang 构建失败。修订：删除 `std_call_pmf` 与对应的宿主成员指针签名断言，保留 cxx14 侧 `std::size_t (cxx14::hash<cxx14::type_index>::*)(const cxx14::type_index&) const` 绑定与运行期 `hash(x)==x.hash_code()` 断言（锁 GCC 6.4 形态），其余宿主标准强制语义对拍保持。库头 0 改动，测试计数不变（1 TU/5 TEST，743 行）；本机 g++/clang++ 严格档复验 5/5 TEST PASS；三机结果见 `docs/验证/1.1.10-three-machine.md`（final8 归档 `89f822584dd4dc1616360a40fd9de040`，源码 `cc508d85`，最终三机报告）。

## 9. 结论与未执行声明

- **结论**：typeindex 1.1.10 类型/成员/模板属性审计完成；**P0 = 0、P1 = 0、P2 = 2（已落盘）**；B 类新增 B8（7→8 项）；C/D 不变；库实现 0 改动；新增 1 TU/5 TEST + 4 负向；正/负向、纯度、契约、独立 ctest 全部通过；既有 1.1.5–1.1.9 结论不回退。
- **未执行声明（本报告范围）**：① 本机未在旧编译器（GCC 4.4.7 / Clang 3.4.2）、MSVC、macOS 上运行本新增 TU/负向；三机 8 配置总回归由 lead 统一执行并记录于 `docs/验证/1.1.10-three-machine.md`（final8 归档 `89f822584dd4dc1616360a40fd9de040`，源码 `cc508d85`，最终三机报告），本报告不重复记录三机结果；③ 未跑覆盖率门禁（由 lead 统一执行）；④ 未在 GCC 6.4 真机编译（本机仅有 aarch64 配置，按 GCC 6.4 源码逐行对拍 + 宿主标准可观察语义；三机阶段补测）；⑤ 未改 CMake/库头/平台头/其它模块，未 commit；⑥ 不更新 `九机验证报告.md`。
