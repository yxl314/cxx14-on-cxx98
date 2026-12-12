# cxx14_on_cxx98 兼容说明（写法对照）

纯 C++98 实现的 C++14 标准库子集。本文件只回答一个问题：**原本的 C++11/14 写法，在本库怎么改**。
逐条判定与证据见 [`API分析/`](API分析/) 与 [`test-contract/`](test-contract/)；本文以代码事实为准，
「不提供」的接口均有负向测试固化。

## 1. 总则与判定口径

| 判定 | 含义 | 本库做法 |
|---|---|---|
| **A** | 可等价实现 | 提供同名接口，语义一致 |
| **B** | 有边界实现 | 提供但带边界（元数/类型/平台/性能），头注释写明 |
| **C** | 不可诚实模拟 | **不提供**，负向测试固化「不存在」 |
| **D** | 废弃/移除 | **不提供**（P6 红线），不实现、不转发、不 `using` |

**原则（P1–P6）**：能用 C++98 等价表达就等价实现（P1）；复用优先、不重复定义（P2）；
依赖编译器内建处标注能力探测（P3）；边界诚实登记（P4）；不伪造语义（P5）；
C++11/14 已废弃/移除项一律不提供（P6）。

| 红线 | 约束 |
|---|---|
| 头文件 | 只依赖 C++98 标准库与编译器内建；不用 `<bits/*>`、`<ext/*>`、`<tr1/*>`、`<cxxabi.h>`、`<unwind.h>` |
| 符号 | 不依赖 `_GLIBCXX_*`、`__gnu_cxx::*`、`__gthread*`、`std::__*`；不依赖 libstdc++ 内部实现 |
| 平台 | 平台层只认 POSIX / Win32 抽象，不认 glibc 专有接口 |
| 诚实降级 | `initializer_list`、`constexpr` 求值、`nullptr_t`、`char16_t`、弱内存序、`*_at_thread_exit` 等无法兑现的一律不提供 |

公开面：仓库内部一律 `std::` → `cxx14::`；消费者只包含伞头 `<cxx14/cxx14.hpp>`、17 个模块聚合头
`<cxx14/<域>/<域>.hpp>` 或顶层基础公开头 `<cxx14/version.hpp>` / `<cxx14/cstdint.hpp>` /
`<cxx14/cstddef.hpp>`（单头自足、任意顺序）；细头与 `detail/` 不承诺兼容（`check_layout.py` 强制）。

## 2. 语言特性

| 场景 | 原本（C++11/14） | 兼容写法（纯 C++98） | 判定 |
|---|---|---|---|
| 空指针 | `p = nullptr;` | `p = NULL;`（不提供 `nullptr_t`） | C |
| 编译期常量 | `constexpr int N = 3;` | `enum { N = 3 };` / `static const int N = 3;` | A（常量）/ C（求值语义） |
| 编译期函数 | `constexpr int f();` | 普通函数（无编译期求值承诺） | C |
| 异常规格 | `void f() noexcept;` | `void f() throw();`（`noexcept(expr)` 不模拟） | B |
| 强类型枚举 | `enum class Color : int {...};` | `struct` 包 `enum _enum` + 转换/位运算 | B |
| 类型推导 / `decltype` / 尾置返回 | `auto x = f();` `decltype(x)` `auto f() -> int` | 显式类型、手写模板参数 | C |
| range-for / lambda / 初始化列表 | `for (auto& x : v)` / `[](...){}` / `v = {1,2,3}` | 迭代器循环 / 命名函数对象 / 数组 + `assign` | C |
| 类内初始化 / 委托构造 / 继承构造 | `int x = 3;` `A() : A(0) {}` `using Base::Base;` | 构造函数初始化列表 / 私有 `init()` / 逐个转发构造 | C |
| 删除 / 默认函数 | `= delete` / `= default` | 私有声明不定义 / 空实现 | A |
| `override` / `final` | 关键字 | 删除关键字；`is_final` 不提供 | C |
| 静态断言 | `static_assert(cond, "msg")` | `CXX14_STATIC_ASSERT((cond), tag)` | A |
| 对齐 | `alignas(64)` / `alignof(T)` | `__attribute__((aligned))` / `__alignof__`、`alignment_of`、`aligned_storage`；对齐桶 1/2/4/8/16/32/64/128/256，>256 实例化期拒绝 | B |
| `thread_local` / UDL / `char16_t` / 变量模板 | 语言设施 | 不提供（时长用 `chrono::seconds(3)`） | C |
| 当变长模板 | `template<class... A>` | `typelist` + 0~8 元定长重载（见 §4） | B |
| 右值引用 | `T&&` / `std::move` | `cxx14::tag<T>` 载体（见 §3） | B |
| `_t` 别名模板 | `remove_const_t<T>` | 不提供：写 `typename cxx14::remove_const<T>::type` | C |
| `std::array` 初始化 | `std::array<int,3> a{1,2,3};` | `cxx14::array<int,3> a = {{1,2,3}};` | B |
| C++17 及以后 | `optional`/`variant`/`any`/`string_view`/`filesystem`/结构化绑定 | 一律不提供（见 §11、§13） | C/D |

## 3. 移动语义

C++98 没有右值引用。本库用 **`tag<T>` 显式标记 + `rvalue<T>` 持有式载体 + `move()` 调用点语法糖**
复刻 C++14 的移动调用点形状，使 GCC 源码可逐行改造。`tag<T>` 不拥有对象（一个指针，开销 ≈ 0）；
`rvalue<T>` 把 T 就地存放在载体内部，不额外堆分配。

| 场景 | 原本（C++11/14） | 兼容写法（纯 C++98） | 判定 |
|---|---|---|---|
| 打移动标签 | `std::move(x)` | `cxx14::move(x)` → `tag<T>`（幂等；平凡类型 move 即拷贝，源不变） | B |
| 移动构造 / 赋值 | `A(A&& o);` / `A& operator=(A&& o);` | `A(const cxx14::tag<A>& o);`（体内 `o.get()` 取源并置空）/ 同形（含自移动保护） | B |
| 构造 / 插入 / 工厂调用点 | `A b(std::move(a));` `v.push_back(std::move(x));` | `A b(cxx14::move(a));` `v.push_back(cxx14::move(x));` | B |
| 完美转发 | `std::forward<A>(a)` | `cxx14::fwd/forward`（单跳保类别，无引用折叠） | B |
| 条件移动 | `std::move_if_noexcept(x)` | 同名（按 `move_traits<T>::nothrow_move` 定制点，默认看有无 tag 移动入口） | B |
| 派生类移动 | `Derived(Derived&& o) : Base(std::move(o))` | `: Base(cxx14::move(static_cast<Base&>(o.get())))` | B |
| 交换 | `std::swap(a,b)` | `cxx14::swap(a,b)`（A 类）；容器成员 `swap` 同名 | A |

边界（B 类）：跨 `std` 容器不承诺移动（可拷贝 T 退化为拷贝，move-only 编译失败）；被移动方进入
「可析构、可赋值」状态；`move` 的裸临时量/字面量不可作实参（C++98 的 `T&` 绑不上右值）。

## 4. 可变参数

| 场景 | 原本（C++11/14） | 兼容写法（纯 C++98） | 判定 |
|---|---|---|---|
| 变参形参包 | `template<class... A> void f(A...);` | 0~8 元定长重载（宏生成）；第 9 元编译失败（负向固化） | B |
| `emplace` 族 | `v.emplace_back(a,b,c);` | 同写法（0~8 元；**非 const 左值实参按非 const 引用转发**，B8 已修复；实参混入临时量时整组退回 `const&` 档） | B |
| 工厂 | `make_shared<T>(a,b)` / `make_unique<T>(a,b)` | 同名（0~8 元） | B |
| 转发 | `std::forward<A>(a)...` | `variadic::construct` 内按 `const&` 转发（引用/数组/函数类型精确传递） | B |
| 类型表运算 | tuple / `index_sequence` 元编程 | `typelist` + `tuple_size`/`tuple_element`/`contains`/`index_of`/`concat` | A |
| 定长形参宏 | — | `CXX14_TYPELIST(...)`（1~8 元；0 元用 `null_type`；9~16 元显式诊断） | A |

边界：`CXX14_TYPELIST` 实参含裸模板逗号（如 `std::pair<int,int>`）必须先用 typedef 中转，
整体加括号不是 workaround（括号只影响预处理计数，语言层不是合法 type-id）。

## 5. 类型萃取与类型表

### 5.1 类型表（typelist）

`typelist<Ts...>` 在 C++98 下是递归 `cons` 结构，**类型表本身没有元数上限**；受定长特化限制的是
「按类型表展开的运行时接口」（`variadic::construct`、tuple 等，0~8 元）。超限一律编译失败。

### 5.2 萃取

| 组 | 原本 | 兼容写法 | 判定 |
|---|---|---|---|
| 类别判定（30 名） | `std::is_same<A,B>::value`、`std::is_class<T>` … | `cxx14::` 同名 | A |
| 变换（19 名） | `remove_const<T>::type`、`decay<T>::type`、`common_type<A,B>::type` | `cxx14::` 同名 | A |
| 常量/辅助 | `integral_constant`、`true_type`、`declval`、`rank`、`extent`、`alignment_of`、`aligned_storage/aligned_union` | `cxx14::` 同名 | A |
| 构造/赋值/析构族（8 名） | `std::is_constructible<T, A, B>` | 同名（0~8 元；无内建编译器保守近似，假阴性为主）；C++11/14 标准模式有内建时与 std 同值 | B |
| trivial 族 / nothrow 族 | `is_trivially_copyable` / `is_nothrow_move_constructible` | 同名；内建分档；C++98 档 `*_move_*` 按「移动即拷贝」取对应 copy 值，C++11/14 标准模式按 `T&&` 语义精确 | B |
| `is_base_of` / `is_convertible` / `is_empty` / `is_polymorphic` 等属性判定 | 同名 | 有内建精确；无内建保守近似（不误报 true）；`is_convertible` 的 C++98 假阳性属 B 类 | B |
| `underlying_type` | `underlying_type<T>::type` | 同名；无 `__underlying_type` 的编译器**不提供** `type`（诚实失败） | B |
| `_t` / `_v` 别名 | `remove_const_t` / `is_same_v` | 不提供（C++14/17） | C |
| `is_final` / `is_null_pointer` | C++14 新增 | 不提供 | C |
| `is_pod` / `is_literal_type` / `result_of` / `has_trivial_*` | C++11/14 废弃 | 不提供 | D |

**标准版本分支（A1/A2/A3/A4/B5）**：type_traits 的 platform 层允许
`#if __cplusplus >= 201103L`（MSVC 另用 `_MSVC_LANG`；其 `__cplusplus` 恒 199711L），
精确到唯一文件 `include/cxx14/detail/platform/compiler/type_traits_language.hpp`，
归一化能力宏 `CXX14_TT_CXX11` / `CXX14_TT_CXX11_CONSTEXPR` / `CXX14_TT_CXX11_EXPR_PROBE`，
其余模块/层面继续纯 C++98、零语言标准分支。两档差异：

- **C++98 档**：语义与本轮改造前逐字一致（`add_rvalue_reference` 与 lvalue 同值、
  `is_rvalue_reference` 恒 false、`*_move_*` 按「移动即拷贝」、析构族保守近似、
  `integral_constant` 非 constexpr）——`tests/regression/type_traits/` 锁定不回归。
- **C++11/14 标准模式**（`-std=c++11/14`；MSVC `/std:c++14`）：`T&&` 形态 trait、
  `char16_t`/`char32_t` 整型判定、noexcept 析构、move 族 `T&&` 语义、
  `integral_constant` constexpr 成员与 std 逐值一致；类别内建按
  `CXX14_TT_BUILTIN_*` 逐项探测，老编译器（无对应内建）回退 C++98 模板实现。
- **远不止 A 类单点**：`is_constructible`/`is_assignable`/`is_convertible`/trivial/
  nothrow 族在标准模式下有内建即精确（含 `const`/引用成员类的 deleted 语义）。

### 5.3 对齐存储

`aligned_storage` / `aligned_union` 与 `detail/platform/support/aligned_buffer.hpp` 统一到
1/2/4/8/16/32/64/128/256 对齐桶；`rvalue<T>` 载体、smart_ptr 控制块、hashtable 节点共用同一实现，
over-aligned 1..256 支持，>256 或非法对齐在实例化期编译期拒绝。

### 5.4 定宽整型与尺寸/对齐类型（B13）

C++98 没有 `<cstdint>`（GCC 15 的 `<cstdint>` 在 `-std=c++98` 下直接 `#error`），
`max_align_t` 也是 C++11 才加入 `<cstddef>` 的类型。本库提供两个**公开基础头**
（伞头聚合，也可单独包含）：

| 场景 | 原本（C++11/14） | 兼容写法（纯 C++98） | 判定 |
|---|---|---|---|
| 定宽整型 | `std::uint32_t` / `std::int64_t` / `std::uint8_t` | `cxx14::uint32_t` / `cxx14::int64_t` / `cxx14::uint8_t`（`<cxx14/cstdint.hpp>`；exact/least/fast/ptr/max 宽度全族） | A |
| fast 族同型 | `std::int_fast16_t` / `std::uint_fast32_t` | 同名（与宿主 `<stdint.h>` **同一 typedef**；clang 上不再出现内建 `short/int` 与 glibc `long/long` 不同型） | A |
| 定宽 MIN/MAX/常量宏 | `INT32_MAX` / `UINT64_MAX` / `INT64_C(1)` | 同名宏（**取值由宿主 `<stdint.h>` 提供**；`#ifndef` 守卫，与宿主 `<stdint.h>`/`<cstdint>` 双向共存无重定义告警；旧 glibc C++98 的 `__STDC_LIMIT_MACROS`/`__STDC_CONSTANT_MACROS` 门控由 detail 头补） | A |
| 尺寸/差值 | `std::size_t` / `std::ptrdiff_t` | `cxx14::size_t` / `cxx14::ptrdiff_t`（`<cxx14/cstddef.hpp>`；与宿主同一类型，`using` 转发） | A |
| 最大对齐 | `std::max_align_t` | `cxx14::max_align_t`（POD 最大对齐载体；GNU/Clang 用无参 `__attribute__((aligned))`（i386=16 / x86_64=16），MSVC 用成员自然 ABI 最大对齐（**x86=8 / x64=8**，MSVC 的 long double 与 double 同型、无 16 字节标准标量）；与 std 相比对齐不更小，B 类） | B |
| `offsetof` | `offsetof(T, m)` | 同名（宿主 C 标准宏转发，全局可用） | A |
| `nullptr_t` | `std::nullptr_t` | 不提供（C++98 无 `nullptr` 关键字，伪造类型是虚假模拟） | C |
| `WCHAR_MIN/MAX`、`SIG_ATOMIC_MIN/MAX` | `<cstdint>` 同名宏 | 不提供（wchar/信号原子域，非定宽整型） | C |

类型/宏来源（B13-AUDIT-01/02/03 修正）：28 个类型别名与 55 个 limits/常量宏**统一取宿主
`<stdint.h>`**（detail 头 include 前定义 `__STDC_LIMIT_MACROS`/`__STDC_CONSTANT_MACROS` 并在
include 后恢复，旧 glibc C++98 才有 55 宏），保证 `cxx14::int_fast16_t` 与 `std::int_fast16_t`
**同型**；detail 头按系统头处理，宏展开的 `-Wlong-long`/`-Wc++11-long-long` 告警面与宿主
`<stdint.h>` 逐条同形。极老平台无 C99 `<stdint.h>` 时不满足本库「C++98 + 定宽整型」支持面。

## 6. STL（容器 / 迭代器 / 算法 / 支撑层）

| 场景 | 原本（C++11/14） | 兼容写法（纯 C++98） | 判定 |
|---|---|---|---|
| 容器初始化 | `std::vector<int> v = {1,2,3};` | `int a[] = {1,2,3}; cxx14::vector<int> v(a, a+3);` | C |
| `emplace` | `m.emplace(a, b);` | 同写法（0~8 元；**非 const 左值实参按非 const 引用转发**，B8 已修复；残余 = 0~8 元上限、临时量退回 `const&` 档） | B |
| `cbegin/cend` / `shrink_to_fit` / `data` | 成员函数 | 同名（`vector<bool>::data()` 为 GCC 源忠实桩 `void data()`） | A |
| 有状态 allocator 下的移动赋值 | `v = std::move(x)` | `v = cxx14::move(x)`：按运行期 allocator 相等性分派（相等 O(1) 窃取；不等逐元素 move） | B |
| 透明比较器查找 | `m.find("abc")`（`is_transparent`） | 同写法，**仅有序容器**；unordered 异构查找（C++20）不提供 | B |
| `array` / `bitset` / 配接器 | 同名 | `cxx14::` 同名（`array` 用 C++98 双括号初始化） | A/B |
| 迭代器辅助 | `std::begin/next/prev/distance` | `cxx14::` 同名 | A |
| 算法 | `std::sort(v.begin(), v.end())` | `cxx14::` 同名；排序/堆/修改族经 tag 搬移，支持 move-only 元素 | A |
| `random_shuffle` | C++14 废弃 | 不提供（用 `cxx14::shuffle`） | D |
| 移动迭代器 | `make_move_iterator` | `cxx14::make_move_iterator`（解引用 `tag<T>`） | B |
| `function` / `bind` / `mem_fn` | `std::function` / `std::bind` / `std::mem_fn` | `cxx14::` 同名（0~8 元）；`function` 无 SBO、可调用体堆分配 | B |
| `ref/cref` / `hash` / `pair` / `make_pair` | 同名 | `cxx14::` 同名（`pair` 支持 `piecewise_construct`） | A |
| `tuple` | `make_tuple` / `get<N>` | `cxx14::` 同名（0~8 元）；`apply` 不提供 | B |
| `type_index` | `std::type_index` | `cxx14::type_index`（委托宿主 `type_info`；`hash_code` 统一为 `name()` 字节哈希） | A（+B 边界） |
| `exception_ptr` / `nested_exception` / `system_error` | 同名 | `cxx14::` 同名（见 §8、§10） | A/B |
| `std::string` | 直接用 | 直接用宿主 `std::string`（C++98 标准库） | A |

### 6.1 B 类边界速查

| 边界 | 结论 |
|---|---|
| `type_index` 内部链接类型跨 TU 作键 | 可区分性由宿主 ABI 决定，本库与宿主 `std::type_index` 行为一致；需跨 TU 请用外部链接类型 |
| 跨 `std` 容器 | 只承诺拷贝；move-only 元素编译失败 |
| `function` | 无 SBO；无 `operator==(nullptr_t)`，用 `!f` |
| 容器 `emplace` / `tuple` / `function` / `bind` | 定长 0~8 元；超限编译失败；容器 `emplace` 非 const 左值实参按非 const 引用转发（B8 已修复） |
| `exception_ptr` | 需平台 EH ABI 可用（Itanium/MSVC）；`-fno-exceptions` 下降级见 §10 |

## 7. 智能指针

| 场景 | 原本（C++11/14） | 兼容写法（纯 C++98） | 判定 |
|---|---|---|---|
| 独占所有权 | `std::auto_ptr<T>` | `cxx14::unique_ptr<T>`（`auto_ptr` D 类不提供） | D |
| 移动 `unique_ptr` | `q = std::move(p)` | `q(cxx14::move(p))`（tag 构造） | B |
| 释放/重置/数组特化/自定义删除器 | 同名 | 同名 | A |
| `make_unique` / `make_shared` / `allocate_shared` | 同名 | 同名（0~8 元） | B |
| `unique()` | `sp.unique()` | `sp.use_count() == 1`（`unique()` D 类不提供） | D |
| shared_ptr 原子操作 | `atomic_load(&sp)` / `_explicit` | `cxx14::atomic_load(&sp)`（单一 seq_cst） | B |
| 弱引用 / `expired` / `lock` | 同名 | 同名 | A |
| `enable_shared_from_this` | 同名 | 同名（`weak_from_this` 是 C++17，不提供） | B |
| 空指针比较 | `p == nullptr` | `p == 0` / `p == NULL` | C |
| `get_deleter<D>` | 同名 | 同名（`-fno-rtti` 时为 0） | B |

## 8. 并发套件

| 场景 | 原本（C++11/14） | 兼容写法（纯 C++98） | 判定 |
|---|---|---|---|
| 线程 | `std::thread t(f, a, b);` | `cxx14::thread t(f, a, b);`（实参 0~8，按 INVOKE 语义支持函数/函数对象/PMF/PMD） | B |
| `join/detach/joinable` | 同名 | 同名（析构未 join → `terminate`，与 std 一致） | A |
| `sleep_for` | `this_thread::sleep_for(1s)` | `this_thread::sleep_for(cxx14::chrono::seconds(1))` | B |
| mutex 四族 | `std::mutex` / `recursive_mutex` / `timed_mutex` / `recursive_timed_mutex` | `cxx14::` 同名（pthread 后端；单线程退化下 timed 族仍提供，不伪造超时） | B |
| 锁卫兵 / `lock` / `try_lock` | 同名 | `cxx14::` 同名（`unique_lock` 支持三种 tag） | A |
| `call_once` | 同名 | `cxx14::call_once` 同名（一次执行/异常回滚后可重试/并发只执行一次与 std 一致）；**B 边界（Hunt-R2 F1）：callable 按值拷贝**——左值 callable 的内部状态修改对调用方不可见（std 用 `Callable&&` 转发，C++98 无转发引用；实测 `_Callable&` 重载与按值重载并存时对类左值/函数左值均二义性，不可行）；右值 callable 不受影响；需要状态可见时用 `cxx14::ref(obj)` / `cxx14::cref(obj)` 包装 | B |
| 条件变量 | `condition_variable` / `_any` | `cxx14::` 同名；`notify_all_at_thread_exit` 提供 | B |
| `async` / `future` / `promise` / `packaged_task` | 同名 | `cxx14::` 同名（`launch` 为 struct enum，支持 `\|`） | B |
| 原子整型/指针 | `std::atomic<int>` | `cxx14::atomic<int>`（seq_cst） | B |
| 泛型 `atomic<T>` / `memory_order` / `_explicit` / `fence` / `kill_dependency` | 同名 | **不提供**（单一 seq_cst 政策；仅 bool/整型/指针/`atomic_flag`） | C |
| `atomic_init` / `ATOMIC_VAR_INIT` / `ATOMIC_FLAG_INIT` | 同名 | 不提供（默认构造即零初始化 / 默认构造即 clear，文档化偏差） | D |
| `shared_timed_mutex` / `shared_lock` | C++14 | `cxx14::` 同名（pthread_rwlock + 单线程退化） | B |
| `*_at_thread_exit` 族 / 字符原子别名 / volatile 原子 | 同名 | 不提供 | C/D |

## 9. 时间

| 场景 | 原本（C++11/14） | 兼容写法（纯 C++98） | 判定 |
|---|---|---|---|
| 时长构造 / 换算 | `std::chrono::seconds(3)` / `duration_cast` | `cxx14::chrono::` 同名（向零截断） | A |
| 时长字面量 | `3s` / `500ms` | 不提供（C）：`chrono::seconds(3)` / `milliseconds(500)` | C |
| 时间点 / 换算 | `system_clock::time_point` / `time_point_cast` | `cxx14::chrono::` 同名 | A |
| 墙钟 | `system_clock::now()` / `to_time_t` / `from_time_t` | 同名（POSIX `gettimeofday` / Win `GetSystemTimeAsFileTime`） | B |
| 单调钟 | `std::chrono::steady_clock` | `cxx14::chrono::steady_clock`，**必须 `#if CXX14_CHRONO_HAS_STEADY_CLOCK` 守卫**；无单调源平台类型不存在 | B/C |
| 高精度钟 | `high_resolution_clock` | `cxx14::chrono::high_resolution_clock`（= `system_clock`） | A |
| 比率 | `std::ratio<1,3>` / `ratio_add` | `cxx14::` 同名（任意精度中间量） | A |
| 公共类型 | `common_type<D1,D2>::type` | `cxx14::common_type`（duration/time_point 特化） | A |
| `chrono_literals` / 日历 / 时区 | 同名 | 不提供 | C |

毫秒以下计时请用 `steady_clock`：POSIX 的 `system_clock` 只有 µs 精度（实现定义差异，B 类）。

## 10. 平台、特性宏与编译器开关

| 特性宏 | 默认 | 作用 |
|---|---|---|
| `CXX14_HAS_ITANIUM_EH` | 按平台探测 | `exception_ptr`/`future` 的 Itanium ABI 族开关；与 `CXX14_HAS_MSVC_EH` 都不可用时二者不提供（error 其余部分可用） |
| `CXX14_CHRONO_HAS_STEADY_CLOCK` | POSIX/Windows = 1 | =0 时 `steady_clock` **类型不存在**（不拿墙钟冒充单调；强行 =1 无时钟源为明确 `#error`） |
| `CXX14_GTHREAD_SINGLE` | 未定义 | 单线程退化后端（不包含 pthread 系统头） |
| `CXX14_PLATFORM_NO_POSIX` | 未定义 | 强制非 POSIX 退化分支（可在 POSIX 机器上测退化路径） |
| `CXX14_FORCE_LOCK_BACKEND` | 未定义 | 强制锁池原子后端（须在 include 前定义，整体接管控制块原子操作） |
| `CXX14_ABI_GNU_HOST_EP` | 1 | Itanium ABI 原语层的 GNU 运行库托管模式（绑定宿主 libstdc++ C++11 ABI 入口，旧/新运行库通用）；=0 为研究用自管布局回退 |

平台能力（本机/历史实测汇总；「未实测」= 未确认）：

| 平台 | 线程/锁 | 时钟 | 备注 |
|---|---|---|---|
| POSIX（Linux） | pthread | `gettimeofday` + `clock_gettime(CLOCK_MONOTONIC)` | 完整能力 |
| Windows | winpthreads / MSVC 原生 | `GetSystemTimeAsFileTime` + QPC | MSVC 需 `/utf-8 /EHsc /std:c++14` |
| 单线程退化 | 无系统线程 | `time()` 秒级 | 并发类型可编译；timed mutex 族仍提供 |
| macOS / libc++abi | pthread | 完整 | `exception_ptr` 族需显式链接 `-lc++abi`（CMake 已自动处理） |
| 旧 libstdc++ 运行库（GCC 4.x ABI） | pthread | 完整 | 默认托管模式绑定运行库 C++11 ABI 入口 |

**编译器开关边界**：

- `-fno-exceptions`：**承诺仅限 `error` 模块公开面**——`error` 模块的 `error_code`/`system_error`/
  `error_category` 等非抛路径完整可用；内部 `__throw_*` 助手退化为 `abort()`；
  `exception_ptr`/`nested_exception`/`future` 不提供（`future` 以 `#error` 明确拒绝）。
  **容器 / 智能指针等其它模块依赖异常，不在 `-fno-exceptions` 承诺内**：`smart_ptr` 聚合头在
  `-fno-exceptions` 下直接编译失败（`shared_ptr_base.hpp:301 throw bad_weak_ptr()`），`container`
  聚合头单独包含虽可通过，但实例化容器插入等会抛路径即失败。实测（本机 g++ 15.2 / clang++ 22.1）：
  ```bash
  $ cat > noexc.cpp <<'EOF'
  #include <cxx14/error/error.hpp>
  int main() { return 0; }
  EOF
  $ g++ -std=c++98 -fno-exceptions -Iinclude -c noexc.cpp -o noexc.o && echo GXX_OK
  GXX_OK
  $ clang++ -std=c++98 -fno-exceptions -Iinclude -c noexc.cpp -o noexc.o && echo CLANG_OK
  CLANG_OK
  $ g++ -std=c++98 -fno-exceptions -Iinclude -c - <<'EOF'
  #include <cxx14/smart_ptr/smart_ptr.hpp>
  int main() { return 0; }
  EOF
  include/cxx14/smart_ptr/shared_ptr_base.hpp:301:24: error: exception handling disabled,
        use '-fexceptions' to enable
  ```
- `-fno-rtti`：`type_index` 构造在编译层明确报错（不静默坏语义）；`get_deleter` 返回 0。
- 未测试即未确认：仅承诺第四节所列平台/编译器组合，其余组合不做保证。

## 11. C/D 类不提供总表

| 接口 | 标准 | 判定 | 替代写法 |
|---|---|---|---|
| `initializer_list` 构造/插入 | C++11 | C | 数组 + 迭代器 / 逐个 `push_back` |
| `constexpr` 求值（变量/函数/构造） | C++11/14 | C | `enum` / `static const` / 运行期函数 |
| `nullptr` / `nullptr_t` | C++11 | C | `NULL` / `0`；公开面不提供 `nullptr_t`，内部仅有 smart_ptr 忠实移植 GCC 源所需的 `_Sp_nullptr_t*` 标记类型（不属于公开面；历史 `cxx14::null_ptr` 替身对象已随兼容层删除） |
| `char16_t` / `char32_t` / `u16string` / `u32string` | C++11 | C | 不提供 |
| `auto` / `decltype` / 尾置返回 / range-for / lambda | C++11 | C | 见 §2 |
| `thread_local` / `alignas` / UDL / 继承构造 / 委托构造 | C++11 | C | 见 §2 |
| `_t` 别名模板 / `_v` 变量模板 | C++14/17 | C | `typename …::type` / `::value` |
| `is_final` / `is_null_pointer` | C++14 | C | — |
| `is_pod` / `is_literal_type` / `result_of` / `has_trivial_*` | C++11/14 | D | — |
| `auto_ptr` | C++98 | D | `cxx14::unique_ptr` |
| `get_temporary_buffer` / `raw_storage_iterator` | C++98 | D | 不提供 |
| `shared_ptr::unique()` | C++98 | D | `use_count() == 1` |
| `copy_exception` | C++11 | D | `make_exception_ptr` |
| `uncaught_exception` | C++17 废弃 | D | 库内部用 `::std::uncaught_exception()` |
| `unexpected` / `unexpected_handler` | C++11 废弃 | D | 不提供 |
| `random_shuffle` | C++14 废弃 | D | `cxx14::shuffle` |
| `bind1st/2nd`、`ptr_fun`、`mem_fun*`、`not1/2`、`unary_function`、`binary_function` | C++11 废弃 | D | `cxx14::bind` / `function` / `ref` |
| `rel_ops` | C++20 移除 | D | 不提供 |
| 非成员 `size` / `empty` / `data` | C++17 | C | 成员函数 |
| `apply` / `weak_from_this` | C++17 | C | 不提供 |
| 泛型 `atomic<T>` | C++11 | C | 仅 bool/整型/指针/`atomic_flag` |
| `memory_order` / 弱序族 / `_explicit` / `fence` / `kill_dependency` | C++11 | C | 单一 seq_cst |
| `atomic_init` / `ATOMIC_VAR_INIT` / `ATOMIC_FLAG_INIT` | C++11 | D | 默认构造/赋值 |
| volatile 原子操作 | C++20 废弃 | D | 不提供 |
| `future::*_at_thread_exit` 族 | C++11 | C | 不提供（`notify_all_at_thread_exit` 例外，提供） |
| `chrono_literals` | C++14 | C | `chrono::seconds(3)` |
| 日历 / `tzdb` / `floor` / `ceil` / `round` | C++17/20 | C | 不提供 |
| 无单调时钟平台的 `steady_clock` | C++11 | C | 特性宏 = 0 时类型不存在 |

## 12. 验证与门禁

- 构建：CMake ≥ 2.8.12（老版本用 `mkdir build && cd build && cmake ..`）；库以 `-std=c++98` 编译；
  header-only 主体 + 唯一 TU `src/libs.cpp`（版本标识）。
- 测试：公开模块单元测试（`tests/unit/`，`LABELS=cxx14_public`）+ 集成测试（`tests/integration/`）+
  回归测试（`tests/regression/`）+ 负向用例（`tests/negative/`，必须编译失败）+ C++14 标准模式测试
  （`tests/cxx14/`，仅 type_traits 标准版本分支）；契约行覆盖由测试内 `// CONTRACT: <stem>:<行号>`
  标记对账（`tools/check_contract_refs.py`）。
- 门禁（`-DCXX14_ENABLE_INFRA_TESTS=ON` 注册 CTest INFRA 共 11 项）：布局两级公开面、测试包含粒度、
  测试纯净度、契约覆盖、反假绿、平台层边界、include 层叠方向、仅依赖 C++98 标准库、install/export
  包端到端、负向用例、tools 自身质量审计；另 `-DCXX14_ENABLE_COVERAGE=ON` 启动覆盖率门禁。
- **门禁运行政策**：脚本门禁强制要求 **Python >= 3.11**，且**只在现代机器上运行**；老旧工具链
  （老 Python / 老编译器）只要求 `ctest` 通过，不注册门禁、不做诊断/环境兼容垫片（Python < 3.11
  或缺解释器时 `configure` 打印明确 STATUS 并跳过门禁注册）。
- 发布口径：现代机器 = `ctest` 全量（公开测试 + INFRA 门禁）全 PASS；老机器 = 公开 `ctest` 全 PASS
  （按政策不注册门禁）。SKIP 只表示未测，不得作为通过依据。

## 13. C++17 及以后一律排除

`optional`、`variant`、`any`、`string_view`、`filesystem`、并行算法、结构化绑定、`if constexpr`、
`is_invocable`、`apply`、`weak_from_this`、`in_place_t`、`not_fn`、`scoped_allocator` 等 C++17 及以后
设施**一律不提供**，不提供近似替身（避免误导消费方）。C++20 的 `std::span`、`atomic_ref`、
`type_identity`、`remove_cvref` 等同样不提供。

## 14. 已知边界摘要

| 边界 | 结论 | 详见 |
|---|---|---|
| 变参模拟 | 0~8 元定长特化；无变参模板/完美转发；`const A&` 转发（拷贝次数与 std 不同） | §4 |
| 移动语义 | `tag<T>` 载体替代右值引用；跨 std/ABI 不承诺；`move(x)` 对平凡类型为 no-op | §3 |
| tuple / function / bind 转换构造 | C++98 用「恒非 explicit」近似 C++14 条件 explicit | §6 |
| 平台后端 | win11/MinGW 走 winpthreads；MSVC 局部类 `type_index` 为 B；macOS `exception_ptr` 需 `-lc++abi` | §10 |
| 语言标准 | 库只承诺 C++98；C++11/14/17 编译器可编译本库，但不提供基于 C++11 的精确语义 | §2 |
| 混合标准 TU | 不承诺；库头零标准分支（任何 `-std` 下执行同一份 C++98 实现） | §10 |
| `noexcept` 跨库分叉 | C++98 无 `noexcept` 语法：std 中 `noexcept` 的操作（如 `unique_ptr` 移动构造、`shared_ptr(raw,deleter)` 控制块删除器构造）在本库以文档化异常保证替代 → 「删除器/可调用体拷贝抛异常」在 std 下 `terminate`、本库传播；不可跨库逐字节迁移 | 契约 `smart_ptr.md` §7-6、`memory.md` §7 |
| 极值时间输入 | R2 已修复（`3bc3e80`）：`time_point::max()`/超大相对时长**饱和钳制**为「有效无限等待」（不溢出、不立即超时、不忙等；安全余量约 146 年）；32 位 `time_t` 平台钳到 `time_t` 上限（2038），语义为有效无限但不精确 | 契约 `concurrency.md` §7.2 |
| `allocator::allocate(max_size())` | 运行期合法（抛 `bad_alloc`），但 `-O1/-O2` 常量折叠可能触发 `-Werror=alloc-size-larger-than=` 编译诊断（`std::allocator` 因宿主 `system_header` 不告警）；契约只承诺运行期语义 | 契约 `memory.md` §7 |
| 宿主派生迭代器 tag | R2 已修复（`c05a58a`）：「派生自 `std::*_iterator_tag` 的宿主迭代器按类别归一化」，算法 tag 分派与 `distance/advance` 一致可用（反向「宿主算法吃本库迭代器」仍为 B）；修复前 12 个算法入口拒绝派生 tag | 契约 `iterator.md` §6-11、`algorithm.md` §7 |
| tuple 构造性 trait | R2 已修复（`c05a58a`）转换构造/赋值/1~8 元转发构造的 `[tuple.cnstr]` SFINAE 参与约束（现代档与 std 对齐）；**默认构造 trait 仍 B 分档**（`is_default_constructible<tuple<NoDef>>` 本库 1 / std 0，C++98 无法约束零参 ctor 参与）；老编译器档为宽松近似、同型短路 `is_constructible<tuple<int,int>, int>` 残留 1/0 | 契约 `tuple.md` §7.2 K7 |
| `forward_list::sort(comp)` 比较器抛出 | R3 登记（`HUNT-R3-B-01`，继承上游 libstdc++）：异常时仅顺序 unspecified（`[forwardlist.ops]`），实测可挂死/丢元素+节点泄漏，与 std GCC15 逐 k 一致；`list::sort` 另有 catch-relink 基本保证（不丢元素/不泄漏），`forward_list` 无该处理；**不承诺元素保持/不挂死/不泄漏** | 契约 `container-sequences.md` §1.5 #111、§1.7.2 |
| `promise::set_value` 结果拷贝抛出 | R3 登记（`HUNT-R3-B-S2`）：本次 set 无效果、shared state 保持未就绪、可重试；未重试前 `future::get()` 阻塞等待（非立即 `future_error`）；与 std 一致 | 契约 `concurrency.md` §7.3、#17 |
| `duration` 整数 rep 溢出 | R3 登记（`HUNT-R3-B-S3`）：有符号整数溢出 UB，标准不承诺饱和/回绕（与 std 一致）；R2-D-01/02 修复的只是 concurrency 换算的 int64 溢出钳制 | 契约 `chrono.md` #15、§1.6 |
| ILP32 `make_shared` 首选对齐 | R3 登记（`R3-A-S1`，B 类平台边界、合法不修）：i386 `alignof(long long)=4` → 工厂 in-place 缓冲 4 对齐（std preferred 8）；仅「超出标准要求的首选对齐」弱化；**勿把该 8 字节标量对象交给库外 8 字节原子原语/对齐敏感指令** | 契约 `smart_ptr.md` §7-8、`memory.md` §7 |
| i386 无 486+ RMW 的 default 后端 8 字节原子 | R3 登记（`R3-A-S3`）：default 后端按 `__atomic_always_lock_free` 逐类型降级锁池（`is_lock_free()==false`、`ATOMIC_LLONG_LOCK_FREE=1`），header-only 无 libatomic 引用；std 同目标需 `-latomic` | 契约 `atomic.md` §1.7 B7、§6.4 |
