# cxx14_on_cxx98 兼容说明（写法对照表）

> **文档口径（最终验收后）**：本文件的技术对照与判定口径保持有效。当前 main 已完成
> 全设备有效矩阵 **96/96 PASS**（每组 86/86）与 Win11 MSVC 独立 2 组 **172/172**；
> POSIX `run_all.py` 为 **PASS 8 / FAIL 1**，唯一 FAIL 是 `api_guard` 的 Windows 专属规则
> 在 POSIX 上“未覆盖”（跨平台正确判定），Windows 真机 PASS、违规 0、未覆盖 0。
> 当前 `docs/` 只保留差分、兼容分析、模拟分析三类文档；历史报告/证据可在 git 历史中查阅。

本文件只给「原本写法 ↔ 兼容写法」对照表；逐条判定与实现细节见五域差分/模拟文档（[`docs/`](.)）。
所有对照均以**代码事实**为准：表中「不提供」的接口均有负向测试固化，不提供假实现；历史实测数字不作为当前通过依据。

## 1. 总则与判定口径

| 判定 | 含义 | 本库做法 |
|---|---|---|
| **A** | 可等价实现 | 提供同名/近名接口，语义一致 |
| **B** | 有边界实现 | 提供但带边界（元数/类型/平台/性能），头注释与文档写明 |
| **C** | 不可诚实模拟 | **不提供**；负向测试固化「不存在」 |
| **D** | 废弃/移除 | **不提供**（P6 红线），不实现、不转发、不 `using` |

| 红线（禁止） | 说明 |
|---|---|
| `<bits/*>`、`<ext/*>`、`<tr1/*>`、`<cxxabi.h>`、`<unwind.h>` | 只依赖 C++98 标准库 + 编译器内建 |
| `_GLIBCXX_*`、`__gthread*`、`__gnu_cxx::*`、`std::__*` | 不依赖 libstdc++ 内部符号 |
| glibc 专有接口（非 POSIX 标准） | 平台层只认 POSIX/Win32 抽象 |
| 伪造语义：`initializer_list` / `constexpr` 求值 / `nullptr_t` / `char16_t` / 弱内存序 / `*_at_thread_exit` | 无法诚实兑现的一律不提供 |

| 公开面契约（支持 / 不支持） | 说明 |
|---|---|
| ✅ `<cxx14/cxx14.hpp>` | 推荐入口；与任何模块头混用、任意顺序 |
| ✅ 17 个模块聚合头 `<cxx14/<域>/<域>.hpp>` | 正式支持；每个单头自足、按 DAG 带入前置模块、**任意顺序**（memory 先于 smart_ptr 亦可用） |
| ❌ 细头（如 `<cxx14/container/vector.hpp>`） | 内部实现切片；不承诺名称/签名/顺序稳定性（仓库内由 `check_layout.py` L6 强制禁止消费者包含） |
| ❌ `detail/` | 内部实现；不承诺兼容（`detail/platform/support/ext_shim.hpp` 必须与 `ext_shim_end.hpp` 成对；F8 防护在 `cxx14/cxx14.hpp` 伞头） |
| 模块面门禁 | `probe_modules.py`（17 模块单头可用 + 代表 API 运行）与 `check_layout.py` L6 |

| 约定 | 写法 |
|---|---|
| 命名空间 | 全部 `std::` → `cxx14::` |
| 头文件 | `include/cxx14/<域>/*.hpp`；消费只包含伞头 `<cxx14/cxx14.hpp>` 或模块聚合头 |
| 判定标注 | 实现处标 `A/B/C/D`；偏离 GCC 原文处标 `cxx14 适配：<原因>` |

## 2. 语言特性

| 场景 | 原本写法（C++11/14） | 兼容写法（纯 C++98） | 判定 |
|---|---|---|---|
| 空指针 | `p = nullptr;` | `p = NULL;`（或 `0`；**公开面不提供** `nullptr` 对象/`nullptr_t`） | C |
| 编译期常量 | `constexpr int N = 3;` | `enum { N = 3 };` / `static const int N = 3;` | A（常量）/ C（求值语义） |
| 编译期函数 | `constexpr int f();` | 普通函数（无编译期求值承诺） | C |
| 异常规格 | `void f() noexcept;` | `void f() throw();` 或删除（`noexcept(expr)` 不模拟） | B |
| 编译器关闭异常 | `g++/clang++ -fno-exceptions` | **error 模块**：`<cxx14/error/error.hpp>` 可编译，不抛路径（`error_code`/`system_error`/`error_category`/`system_error` 构造与 `what()` 等）完整可用；`__throw_*` 助手（`detail/error/throw_helpers.hpp`、`__throw_system_error`）按 `CXX14_COMPILER_HAS_EXCEPTIONS` 退化为 `abort()`（调用即终止，与 GCC 6.4 libstdc++ `bits/exception_defines.h` 在 `-fno-exceptions` 下手工 `__builtin_abort()` 的退化方式一致）；`exception_ptr`/`nested_exception`/`future` 不提供（`future` 以 `#error` 明确拒绝）。其它模块（容器/算法等）的 `-fno-exceptions` 支持不在本库承诺内（伞头整体不保证） | B |
| 强类型枚举 | `enum class Color : int { red, green };` | `struct Color { enum _enum { red, green }; typedef _enum type; ... };` + 转换/位运算 | B |
| 类型推导 | `auto x = f();` | 显式类型 `T x = f();` | C |
| 表达式类型 | `decltype(x) y;` | 手写类型 / 模板参数 | C |
| 尾置返回 | `auto f() -> int;` | `int f();` | C |
| range-for | `for (auto& x : v)` | `for (T::iterator it = v.begin(); it != v.end(); ++it)` | C |
| lambda | `[](int x) { return x + 1; }` | 命名函数对象 `struct F { int operator()(int) const; };` | C |
| 初始化列表 | `std::vector<int> v = {1,2,3};` | `int a[] = {1,2,3}; v.assign(a, a+3);` | C |
| 类内成员初始化 | `int x = 3;` | 构造函数初始化列表 | C |
| 委托构造 | `A() : A(0) {}` | 私有 `init()` 公共初始化函数 | C |
| 继承构造 | `using Base::Base;` | 逐个手写转发构造函数 | C |
| 删除函数 | `A(const A&) = delete;` | 私有声明 + 不定义（C++98 惯用法） | A |
| 默认函数 | `A() = default;` | 空实现 `A() {}` | A |
| override / final | `void f() override;` / `class X final` | 删除关键字；`is_final` 不提供 | C |
| 静态断言 | `static_assert(cond, "msg");` | `CXX14_STATIC_ASSERT((cond), tag);` | A |
| 对齐 | `alignas(64) struct X;` / `alignof(T)` | `__attribute__((aligned(64)))` / `__alignof__(T)`、`alignment_of<T>::value`、`aligned_storage`；对齐桶 1/2/4/8/16/32/64/128/256，over-aligned（1..256）在 move 载体 / smart_ptr 控制块 / hashtable 节点一致支持，>256 或非法对齐在实例化期编译期拒绝 | B |
| 线程局部 | `thread_local int x;` | 不提供 | C |
| 用户定义字面量 | `3s` / `500ms` | `chrono::seconds(3)` / `chrono::milliseconds(500)` | C |
| 字符类型 | `char16_t` / `char32_t` / `u16string` | 不提供 | C |
| 变量模板 | `template<class T> T v = ...;` | 不提供 | C |
| 变长模板 | `template<class... A> void f(A...);` | `typelist` + 0~8 元定长重载（见 §4） | B |
| 右值引用 | `T&&` / `std::move` | `cxx14::tag<T>` 载体（见 §3） | B |
| 别名模板 | `template<class T> using vec = std::vector<T>;` | 不提供 `_t` 别名；写 `typename trait<T>::type` | C |
| `std::array` 初始化 | `std::array<int,3> a{1,2,3};` | `cxx14::array<int,3> a = {{1,2,3}};`（C++98 聚合双括号） | B |
| C++17 及以后 | `optional`/`variant`/`any`/`string_view`/`filesystem`/结构化绑定/`if constexpr` | **一律不提供** | C/D |

## 3. 移动语义

| 场景 | 原本写法（C++11/14） | 兼容写法（纯 C++98） | 判定 |
|---|---|---|---|
| 打移动标签 | `std::move(x)` | `cxx14::move(x)`（返回 `cxx14::tag<T>`） | B |
| 移动构造 | `A(A&& o);` | `A(const cxx14::tag<A>& o);`（体内 `o.get()` 取源并置空） | B |
| 移动赋值 | `A& operator=(A&& o);` | `A& operator=(const cxx14::tag<A>& o);`（含自移动保护） | B |
| 构造调用点 | `A b(std::move(a));` | `A b(cxx14::move(a));` | B |
| 容器插入 | `v.push_back(std::move(x));` | `v.push_back(cxx14::move(x));`（`tag` 重载） | B |
| 跨 std 容器 | `std::vector<T> v; v.push_back(std::move(x));` | 只能拷贝：可拷贝 T = 先 tag 构造临时再拷贝；move-only = 编译失败 | B |
| 工厂返回 | `auto p = std::make_unique<T>(a);` | `cxx14::unique_ptr<T> p = cxx14::make_unique<T>(a);`（载体直接初始化接收） | B |
| 条件移动 | `std::move_if_noexcept(x)` | `cxx14::move_if_noexcept(x)`（按 `move_traits<T>::nothrow_move` 定制点，默认按有无 tag 入口） | B |
| 完美转发 | `std::forward<A>(a)` | `cxx14::fwd/forward`（单跳保类别：tag→tag、左值→`const T&`；无引用折叠） | B |
| 派生类移动 | `Derived(Derived&& o) : Base(std::move(o))` | `Derived(const cxx14::tag<Derived>& o) : Base(cxx14::move(static_cast<Base&>(o.get())))` | B |
| 源对象状态 | 有效但未指定 | 被调方置空/置默认，可析构、可赋值 | B |
| 交换 | `std::swap(a,b)` / ADL swap | `cxx14::swap(a,b)`；容器成员 `swap` 同名 | A |

## 4. 可变参数模板

| 场景 | 原本写法（C++11/14） | 兼容写法（纯 C++98） | 判定 |
|---|---|---|---|
| 变参形参包 | `template<class... A> void f(A...);` | 0~8 元定长重载（宏生成）；第 9 元编译失败（负向固化） | B |
| `emplace` 族 | `v.emplace_back(a,b,c);` | 同写法（0~8 元） | B |
| 工厂 | `std::make_shared<T>(a,b)` / `std::make_unique<T>(a,b)` | `cxx14::make_shared<T>(a,b)` / `cxx14::make_unique<T>(a,b)`（0~8） | B |
| 转发 | `std::forward<A>(a)...` | `cxx14::variadic::construct` 内按 `const&` 转发；引用/数组/函数类型元素精确传递 | B |
| 类型表运算 | `std::tuple`/`index_sequence` 元编程 | `cxx14::typelist` + `tuple_size`/`tuple_element`/`contains`/`index_of`/`concat` | A |
| 定长形参表宏 | — | `CXX14_TYPELIST(...)`（1~8 元统一入口；0 元用 `null_type`；9~16 元显式诊断报错）。实参含裸模板逗号（如 `std::pair<int,int>`）**必须先用 typedef 中转**；"整体加一层括号"不是 workaround（括号只影响预处理计数，语言层不是合法 type-id，VARIADIC-001） | A |

## 5. 类型萃取

| 组 | 原本写法 | 兼容写法 | 判定 |
|---|---|---|---|
| 类别判定（30 名） | `std::is_same<A,B>::value`、`std::is_class<T>`… | `cxx14::is_same<A,B>::value`、`cxx14::is_class<T>`… | A |
| 变换（19 名） | `std::remove_const<T>::type`、`std::decay<T>::type`、`std::common_type<A,B>::type` | `cxx14::remove_const<T>::type`、`cxx14::decay<T>::type`、`cxx14::common_type<A,B>::type` | A |
| 常量/辅助 | `std::integral_constant<int,3>::value`、`std::true_type`、`std::declval<T>()` | 同名（`integral_constant`/`true_type`/`false_type`/`declval`/`rank`/`extent`/`alignment_of`/`aligned_storage`/`aligned_union`） | A |
| `_v` 变量模板 | `std::is_same_v<A,B>` | 不提供（C++17）：写 `::value` | C |
| `_t` 别名模板 | `std::remove_const_t<T>` | 不提供：写 `typename cxx14::remove_const<T>::type` | C |
| `is_final` / `is_null_pointer` | `std::is_final<T>`（C++14） | 不提供 | C |
| `is_pod`/`is_literal_type`/`result_of`/`has_trivial_*` | C++11/14 废弃项 | 不提供 | D |
| 构造/赋值/析构族 | `std::is_constructible<T, A, B>::value` | `cxx14::is_constructible<T, A, B>::value`（0~8 元；无内建编译器保守近似，假阴性） | B |
| trivial 族（11 名） | `std::is_trivially_copyable<T>` | 同名；内建可用则精确，GCC 4.4 用 `__is_pod`/`__has_trivial_*` 近似；`*_move_*` 按「移动即拷贝」= 对应 copy 值 | B |
| nothrow 族（8 名） | `std::is_nothrow_move_constructible<T>` | 同名；内建分档；C++98 模式隐式构造/析构无 `throw()` 时可能判 false | B |
| `underlying_type` | `std::underlying_type<T>::type` | 同名；GCC 4.4 无 `__underlying_type` ⇒ **诚实不提供** `type` | B |
| `common_type` 元数 | `std::common_type<A,B,C>`（可变） | 同名 1~8 元；无公共类型 = 硬错误 | B |
| `aligned_union` 元数 | `std::aligned_union<N, A, B>`（可变） | 同名 1~8 元；0 元不可表达 | B |
| 属性判定 | `std::is_empty`/`is_polymorphic`/`is_abstract`/`has_virtual_destructor` | 同名；有内建精确，无内建保守近似（不误报 true） | B |

对齐存储能力：`aligned_storage`/`aligned_union` 与 `detail/platform/support/aligned_buffer.hpp` 统一到 1/2/4/8/16/32/64/128/256 对齐桶；`rvalue<T>` 载体、smart_ptr 控制块、hashtable 节点共用同一实现（hashtable 的 over-aligned 节点已按规范对齐存储修正），over-aligned 1..256 支持，>256 或非法对齐在实例化期编译期拒绝、不会静默错位。

## 6. STL（容器 / 迭代器 / 算法 / 支撑层）

| 场景 | 原本写法（C++11/14） | 兼容写法（纯 C++98） | 判定 |
|---|---|---|---|
| 容器初始化 | `std::vector<int> v = {1,2,3};` | `int a[] = {1,2,3}; cxx14::vector<int> v(a, a+3);` | C |
| `emplace` | `m.emplace(a, b);` | 同写法（0~8 元） | B |
| `cbegin/cend` | `v.cbegin()` | 同（全部容器） | A |
| `shrink_to_fit` | `v.shrink_to_fit()` | 同（`vector`/`deque`） | A |
| `data` | `v.data()` | 同（`vector`/`array`；`vector<bool>::data()` 为 GCC 源忠实桩 `void data()`） | A |
| 非成员 `size/empty/data` | `std::size(v)` | 不提供（C++17） | C |
| 透明比较器查找 | `m.find("abc")`（比较器 `is_transparent`） | 同写法；**仅有序容器** `map/set/multimap/multiset`（unordered 异构查找是 C++20，不提供） | B |
| `unordered_multimap/multiset` | 有 | 提供（含 bucket/hash policy/`emplace` 0~8） | A |
| `forward_list` | `fl.insert_after(it, x)` | 同（+ `emplace_after`/`splice_after`/`merge`/`sort`） | A |
| 有状态 allocator 下的容器移动赋值 | `v = std::move(x)`（POCMA/不等分配器由标准自动分派） | `v = cxx14::move(x)`：tag 移动赋值按**运行期 allocator 相等性**分派（相等 → O(1) 窃取；不等 → 逐元素 move 到自身 allocator；序列/无序容器清空源，`forward_list` 保留源节点）；本库 POCMA/is_always_equal 为“不传播近似”（A-011 已修，与 std 逐字节对齐） | B |
| `array` | `std::array<int,3> a = {1,2,3};` | `cxx14::array<int,3> a = {{1,2,3}};` | B |
| `bitset` | `bs.to_ullong()` | 同；`to_string()`；溢出 `overflow_error` | A |
| 迭代器辅助 | `std::begin(v)` / `std::next(it)` | `cxx14::begin(v)` / `cxx14::next(it)` | A |
| 算法 | `std::sort(v.begin(), v.end())` | `cxx14::sort(v.begin(), v.end())`（算法名同名；排序/堆族内部经 `cxx14::move` 搬移 —— `sort`/`stable_sort`/`partial_sort`/`nth_element`/`reverse`/`rotate`/`make_heap` 支持 move-only 元素（如 `cxx14::unique_ptr<T>`），与 C++14 `[alg.sorting]` 的 MoveConstructible+MoveAssignable 要求一致；`remove`/`remove_if`/`unique`/`stable_partition` 同样经 tag 移动入口搬移、支持 move-only 元素（R4 A-R4-ALGO-003），搬移原语带自赋值守卫（A-R4-ALGO-001/002）） | A |
| `random_shuffle` | `std::random_shuffle(f, l)` | `cxx14::shuffle(f, l, engine)`（`random_shuffle` D 类不提供） | D |
| 移动迭代器 | `std::make_move_iterator(it)` | `cxx14::make_move_iterator(it)`（解引用 `tag<T>`） | B |
| `function` | `std::function<int(int)> f = ...;` | `cxx14::function<int(int)> f = ...;`（B：无 SBO、可调用体堆分配、值语义；无 `operator==(nullptr_t)`，用 `!f`） | B |
| `bind` | `std::bind(f, 1, std::placeholders::_1)` | `cxx14::bind(f, 1, cxx14::placeholders::_1)`（0~8；类函数对象需 `result_type`） | B |
| `mem_fn` | `std::mem_fn(&T::f)` | `cxx14::mem_fn(&T::f)`（对象+实参合计 0~8 元；成员函数形参 0~7 个） | B |
| `ref/cref` | `std::ref(x)` | `cxx14::ref(x)` | A |
| `hash` | `std::hash<std::string>()(s)` | `cxx14::hash<std::string>()(s)`（整型/字符串/指针） | A |
| `tuple` | `std::make_tuple(1,2)` / `std::get<0>(t)` | `cxx14::make_tuple(1,2)` / `cxx14::get<0>(t)`（0~8 元；`apply` 不提供） | B |
| `pair` | `std::make_pair(1,2)` | `cxx14::make_pair(1,2)`；分段构造 `cxx14::piecewise_construct` | A |
| `type_index` | `std::type_index` | `cxx14::type_index`（构造/比较/`name()` 委托宿主 `std::type_info`；`hash_code()` 统一为 `name()` 字节哈希，与 `__cplusplus` 无关；可作有序/无序容器键） | A（内部链接类型跨 TU 另有 B 类边界，见下） |
| `exception_ptr` | `std::current_exception()` | `cxx14::current_exception()`（**唯一公共壳** `cxx14::exception_ptr`/`nested_exception`；捕获/重抛/引用计数/类型查询统一经 `detail/platform/select/exception_ops.hpp` 的 `exception_ptr_ops<platform_id>` 分派；`detail/platform/abi/itanium.hpp`/`detail/platform/abi/msvc.hpp` 只提供 ABI 原语与存储适配、不再定义公开类；Itanium EH 或 MSVC EH 可用即提供） | B |
| `system_error` | `std::system_error` | `cxx14::system_error`（`errc` 78 项） | A |
| `system_category`/`generic_category` 的 `message` 文本 | `std::system_category().message(n)` | `cxx14::system_category().message(n)`：文本取宿主 `strerror`（MSVC 下用 UCRT 推荐的 `strerror_s`，同时规避 C4996 告警）；GCC 的 libstdc++ 在编译单元里用 switch 表，越界/非 errno 值的文本属**实现定义差异**（不影响 `name()`/比较/`default_error_condition`） | B |
| `std::string` | 直接用 | 直接用宿主 `std::string`（C++98 标准库） | A |

**B 类边界：`cxx14::type_index` 对内部链接类型的跨 TU 可区分性由宿主 ABI 决定**

`cxx14::type_index` 的 `==`/`!=`/`<`/`<=`/`>`/`>=` 全部委托宿主 `::std::type_info`
的 `operator==`/`before`（与 libstdc++/MSVC 的 `std::type_index` 实现一致），
`hash_code()` 统一取 `name()` 的字节哈希；因此**类型身份的可区分性由宿主 ABI 决定**，
库无法在信息已被宿主抹掉后恢复：

| 用法 | GCC/Itanium ≥4.5（含 MinGW） | Clang + libstdc++ | Apple clang + libc++（macOS） | MSVC 19.5x | el6 GCC 4.4.7（GCC<4.5） |
|---|---|---|---|---|---|
| 外部链接类型跨 TU 作键 | ✅ 正常 | ✅ 正常 | ✅ 正常 | ✅ 正常 | ✅ 正常（实测 `cross_tu_eq=1`、hash 一致） |
| 同一 TU 内的内部链接类型作键 | ✅ 正常 | ✅ 正常 | ✅ 正常 | ✅ 正常 | ✅ 正常 |
| **匿名命名空间类型**跨 TU 作键 | ✅ 不相等 | ❌ 边界：判等（`hidden_eq=1`、容器 size 2 而非 4） | ✅ 不相等 | ✅ 不相等 | ❌ 边界：判等（`hidden_eq=1`、size 3 而非 4） |
| **函数局部类**跨 TU 作键 | ✅ 不相等 | ❌ 边界：判等（`local_eq=1`） | ✅ 不相等 | ❌ 边界：判等（`local_eq=1`，与 MSVC `std::type_index` 相同） | ✅ 不相等 |

- 根因：`type_info` 名对内部链接类型的编码方式由编译器/宿主 ABI 决定。
  GCC ≥4.5 在 `type_info` 名上加 `*` 前缀、libstdc++ 的 `operator==` 据此阻止跨 TU
  按名合并；GCC<4.5（el6 g++ 4.4.7）不加 `*`，同名内部链接类型被判等；
  Clang 即使搭配 libstdc++ 也不生成该前缀（实测 clang 3.8/14/18/22 均判等，属
  Clang+libstdc++ 组合的宿主行为）；MSVC 对函数局部类按 decorated name 合并。
  Apple libc++ 自身规则可区分（macOS 实测不相等）。
- 处置：**库无法修复**（类型身份信息已被宿主抹掉，无法诚实模拟）⇒ 记为 **B 类边界**，
  且 `cxx14::type_index` 的行为与宿主 `std::type_index` **完全一致**（不是 cxx14 缺陷）。
  需要跨 TU 的 `type_index` 键时改用**外部链接类型**；内部链接类型仅在单 TU 内作键。
- 同一程序内 `hash_code()` 与 `__cplusplus` 无关（单一 `name()` 字节哈希定义），
  混合标准 TU 链接不再产生 ODR 违规或两套 hash 值；但本库整体不承诺混合标准编译，
  type_index 的这一保证不改变其它模块的“单一标准编译”口径。
- **`-fno-rtti` 边界**：`type_index` 构造需要 `typeid`，`-fno-rtti` TU 内使用会在
  编译层明确报错（显式拒绝，不会静默坏语义）；跨 TU 接收 RTTI TU 产生的
  `type_index` 值、比较、`hash_code`/容器键均正常（g++/clang/MSVC `/GR-` 实测）。

## 7. 智能指针

| 场景 | 原本写法（C++11/14） | 兼容写法（纯 C++98） | 判定 |
|---|---|---|---|
| 独占所有权 | `std::auto_ptr<T> p(new T);` | `cxx14::unique_ptr<T> p(new T);`（`auto_ptr` D 类不提供） | D |
| 移动 `unique_ptr` | `std::unique_ptr<T> q = std::move(p);` | `cxx14::unique_ptr<T> q(cxx14::move(p));`（tag 构造） | B |
| 释放/重置 | `p.release()` / `p.reset()` | 同名 | A |
| 数组特化 | `std::unique_ptr<T[]> a(new T[3]);` | 同 | A |
| 自定义删除器 | `std::unique_ptr<T, D>` | 同 | A |
| `make_unique` | `std::make_unique<T>(a,b)` | `cxx14::make_unique<T>(a,b)`（0~8；载体需直接初始化接收） | B |
| `make_shared` | `std::make_shared<T>(a,b)` | `cxx14::make_shared<T>(a,b)`（0~8） | B |
| `allocate_shared` | `std::allocate_shared<T>(alloc, a)` | `cxx14::allocate_shared<T>(alloc, a)`（0~8） | B |
| `unique()` | `sp.unique()` | `sp.use_count() == 1`（`unique()` D 类不提供） | D |
| shared_ptr 原子操作 | `std::atomic_load(&sp)` / `std::atomic_load_explicit(&sp, memory_order_seq_cst)` | `cxx14::atomic_load(&sp)`（单一 seq_cst；无 `memory_order`/`_explicit`/volatile 形态） | B |
| 弱引用 | `wp.expired()` / `wp.lock()` | 同 | A |
| `enable_shared_from_this` | `class X : public std::enable_shared_from_this<X>` | `: public cxx14::enable_shared_from_this<X>`（`weak_from_this` 是 C++17，不提供） | B |
| 与空指针比较 | `p == nullptr` | `p == 0` / `p == NULL` | C |
| 取删除器 | `std::get_deleter<D>(sp)` | `cxx14::get_deleter<D>(sp)`（`-fno-rtti` 时为 0） | B |
| allocator 接口 | `allocator<void>` / `a.address(p)` / `a.construct(p)` | 复用 C++98 `std::allocator` 天然形态（D 例外：不新增、不承诺 C++11 语义） | D 例外 |
| 临时缓冲/原始存储 | `std::get_temporary_buffer` / `std::raw_storage_iterator` | 不提供 | D |

## 8. 并发套件

| 场景 | 原本写法（C++11/14） | 兼容写法（纯 C++98） | 判定 |
|---|---|---|---|
| 线程 | `std::thread t(f, a, b);` | `cxx14::thread t(f, a, b);`（实参 0~8；调用形态按 **INVOKE** 语义：函数指针/函数对象/bind 结果/reference_wrapper/成员函数指针 PMF/成员数据指针 PMD 全支持） | B |
| 线程控制 | `t.join()` / `t.detach()` / `t.joinable()` | 同名（析构未 join → `terminate`，与 std 一致） | A |
| 睡眠 | `std::this_thread::sleep_for(1s)` | `cxx14::this_thread::sleep_for(cxx14::chrono::seconds(1))` | B |
| mutex 四族 | `std::mutex` / `recursive_mutex` / `timed_mutex` / `recursive_timed_mutex` | `cxx14::` 同名（pthread 后端；**单线程退化下 timed 族仍提供**——无竞争，加锁/超时加锁即刻成功，不伪造超时；"无 timed 类型"的旧边界已取消） | B |
| 锁卫兵 | `std::lock_guard<M>` / `std::unique_lock<M>` | 同名；`unique_lock` 支持 `defer_lock`/`try_to_lock`/`adopt_lock` | A |
| 多锁 | `std::lock(m1, m2)` / `std::try_lock(m1, m2)` | `cxx14::lock` / `cxx14::try_lock` | A |
| 一次性初始化 | `std::call_once(flag, f)` | `cxx14::call_once(flag, f)` | A |
| 条件变量 | `std::condition_variable` / `_any` | `cxx14::condition_variable` / `_any`；`notify_all_at_thread_exit` 提供 | B |
| 异步/任务 | `std::async(std::launch::async, f, a)` | `cxx14::async(cxx14::launch::async, f, a)`（`launch` 为 struct enum，支持 `\|` 组合） | B |
| future 错误类型 | `std::future_error` / `future_errc` / `future_status` | `cxx14::` 同名 | A |
| future 异常传播 | 任务 `throw` 任意异常 → `future.get()` 原样重抛 | 同名语义；C++98 无 `exception_ptr` API，重抛经唯一公共壳的 `exception_ptr_ops` 分派。Itanium ABI 原语默认**委托宿主 libstdc++ 的 C++11 稳定 ABI 入口**（`std::current_exception` / `std::rethrow_exception` / `exception_ptr` 拷贝/析构/`CXX14_EXCEPTION_TYPE_CXA`，CXXABI_1.3.3 起；不碰内部布局），GCC 4.6+/5+/MinGW libstdc++ 与 el6 4.4.7 运行库已通过最终矩阵/历史实测（跨线程 + valgrind 0 错误；历史细节仅作追溯）；libc++abi 走其 `__cxa_*` 引用计数原语；MSVC 走 `detail/platform/abi/msvc.hpp` 的 vcruntime `__ExceptionPtr*` 原语（19.51 x64/x86）。ABI 头只留原语，公开壳唯一 | A |
| 原子整型/指针 | `std::atomic<int> x;` | `cxx14::atomic<int> x;`（seq_cst） | B |
| 泛型原子 | `std::atomic<T>`（任意可平凡拷贝 T） | **不提供**；仅 `bool`/整型/指针/`atomic_flag` | C |
| 内存序 | `memory_order_relaxed/acquire/release/...` | 不提供（**单一 seq_cst 政策**） | C |
| 显式内存序 | `x.load_explicit(memory_order_acquire)` | 用 `x.load()`（无 `memory_order` 形参） | C |
| 栅栏 | `std::atomic_thread_fence(...)` | 不提供 | C |
| `kill_dependency` | `std::kill_dependency(x)` | 不提供 | C |
| 原子初始化 | `std::atomic<int> x = ATOMIC_VAR_INIT(0);` / `std::atomic_init(&x, 0)` | `cxx14::atomic<int> x;`（默认构造零初始化） | D |
| flag 初始化 | `std::atomic_flag f = ATOMIC_FLAG_INIT;` | `cxx14::atomic_flag f;`（默认构造即 clear，文档化偏差） | D |
| volatile 原子 | `volatile std::atomic<int>` | 不提供 | D |
| 字符原子别名 | `atomic_char16_t` / `atomic_char32_t` | 不提供 | C |
| 线程退出通知 | `future::..._at_thread_exit` / `make_ready_at_thread_exit` | 不提供（`notify_all_at_thread_exit` 是另一个真实实现，提供） | C |
| allocator-aware future | `std::promise<T>(std::allocator_arg, a)` | 不提供（B/C 边界，文档化） | B/C |
| 读写锁 | `std::shared_timed_mutex` / `std::shared_lock`（C++14） | `cxx14::shared_timed_mutex` / `cxx14::shared_lock`（pthread_rwlock + 单线程退化） | B |
| 原子宏 | `ATOMIC_INT_LOCK_FREE` 等 | 提供；与后端一致（LOCK 后端 = 0） | A |

## 9. 时间

| 场景 | 原本写法（C++11/14） | 兼容写法（纯 C++98） | 判定 |
|---|---|---|---|
| 时长构造 | `std::chrono::seconds(3)` | `cxx14::chrono::seconds(3)` | A |
| 时长字面量 | `3s` / `500ms` | 不提供（C）：`cxx14::chrono::seconds(3)` / `milliseconds(500)` | C |
| 换算 | `std::chrono::duration_cast<...>(d)` | `cxx14::chrono::duration_cast<...>(d)`（向零截断） | A |
| 时间点 | `std::chrono::system_clock::time_point` | `cxx14::chrono::system_clock::time_point` | A |
| 时间点换算 | `std::chrono::time_point_cast<...>(tp)` | `cxx14::chrono::time_point_cast<...>(tp)` | A |
| 墙钟 | `system_clock::now()` / `to_time_t` / `from_time_t` | 同名（POSIX `gettimeofday` / Win `GetSystemTimeAsFileTime` / 其他 `time()` 秒级） | B |
| 单调钟 | `std::chrono::steady_clock` | `cxx14::chrono::steady_clock`，**必须 `#if CXX14_CHRONO_HAS_STEADY_CLOCK` 守卫**；无单调时钟平台**类型不存在** | B/C |
| 高精度钟 | `std::chrono::high_resolution_clock` | `cxx14::chrono::high_resolution_clock`（= `system_clock`，与 libstdc++ C++14 一致） | A |
| 比率 | `std::ratio<1,3>` | `cxx14::ratio<1,3>` | A |
| 比率运算 | `std::ratio_add<a,b>::type` | `cxx14::ratio_add<a,b>::type`（任意精度中间量，仅末结果越界报错） | A |
| 公共类型 | `std::common_type<D1,D2>::type` | `cxx14::common_type<...>::type`（duration/time_point 特化） | A |
| 时间字面量命名空间 | `using namespace std::chrono_literals;` | 不提供 | C |
| 日历/时区 | `year_month_day` / `tzdb`（C++20） | 不提供 | C |

## 10. 平台、特性宏与包含顺序

| 特性宏 | 默认 | 作用 |
|---|---|---|
| `CXX14_HAS_ITANIUM_EH` | 按平台探测 | `exception_ptr`/`future` 的 Itanium ABI 族开关；与 `CXX14_HAS_MSVC_EH` 都不可用时 `exception_ptr`/`future` 不提供（error 模块其余部分仍可用） |
| `CXX14_CHRONO_HAS_STEADY_CLOCK` | POSIX/Windows = 1 | =0 时 `steady_clock` **类型不存在**（不退化墙钟；强行 =1 无时钟源为明确 `#error`） |
| `CXX14_GTHREAD_SINGLE` | 未定义 | 单线程退化后端（不包含 pthread 系统头） |
| `CXX14_PLATFORM_NO_POSIX` | 未定义 | 强制走非 POSIX 退化分支（在 POSIX 机器上测退化路径） |
| `CXX14_FORCE_LOCK_BACKEND` | 未定义 | 强制锁池后端；此时必须整体接管 smart_ptr 控制块的 `__atomic_*` token |
| `CXX14_ABI_GNU_HOST_EP` | 1（GNU 路径；libc++abi 分支固定 0） | Itanium ABI **原语层**（`detail/platform/abi/itanium.hpp`）的 GNU 运行库托管模式：绑定宿主 libstdc++ 的 C++11 exception_ptr ABI 入口（默认开，旧新运行库通用）。设 0 保留「按 GCC 6.4 内部布局自管 copy/destroy/type 原语」的研究/对照实现；其中 `current_exception`/`rethrow_exception` 两种模式都委托宿主 ABI 入口——旧回退的自管重抛在重抛后 `current_exception()` 会读到运行库残留记账（悬挂非空指针 → 析构 UAF，BUG-error-006），已不再使用。属 ABI 原语实现选择，与公开壳无关 |

exception_ptr（P17 收敛）：公共面只有 `cxx14::exception_ptr`/`nested_exception` 一个壳（`error/exception.hpp`）；壳内所有操作经 `exception_ptr_ops<platform_id>` 分派到当前 EH ABI 后端。`detail/platform/abi/itanium.hpp`、`detail/platform/abi/msvc.hpp` 只保留 ABI 布局/符号与 `exception_ptr_abi_*` 原语、`exception_ptr_abi_storage` 存储适配，**不再定义公共类**（MSVC 旧重复公开类已删除）。

| 平台 | 线程/锁 | 时钟 | 备注 |
|---|---|---|---|
| POSIX（Linux） | pthread | `gettimeofday` + `clock_gettime(CLOCK_MONOTONIC)`（Linux 走 `syscall` 免 `-lrt`） | 完整能力 |
| Windows（MSYS2/UCRT64） | winpthreads | `GetSystemTimeAsFileTime` + QPC | Windows 并发测试已真实接入；兼容层结果按 `win32-emulation` 单列，不计入公开矩阵通过；MSVC 最终矩阵 172/172 |
| 单线程退化 | 无系统线程 | `time()` 秒级 / `gettimeofday` | 并发类型可编译；timed mutex 族仍提供（无竞争 → 加锁/超时加锁即刻成功，不伪造超时；见 `concurrency/mutex.hpp` 头注释） |
| 无 POSIX 且无 Win32 | 单线程 | `time()` 秒级 | `steady_clock` 不提供 |
| 旧 libstdc++ 运行库（GCC 4.x ABI，如 el6 系统 4.4.7 的 `libstdc++.so.6.0.13`，即使使用 g++-9 编译也仍链接它） | pthread | 完整 | **完整能力**：Itanium ABI 原语层默认托管模式绑定运行库导出的 C++11 ABI 入口（CXXABI_1.3.3），不依赖内部布局；el6 最终矩阵已通过 future 异常传播（含 provider 析构后重抛）与 valgrind 0 错误（历史细节仅作追溯）。旧「自管布局」原语实现仅作 `-DCXX14_ABI_GNU_HOST_EP=0` 回退保留 |
| macOS / Apple clang（libc++abi，动态库在 dyld 共享缓存） | pthread | 完整 | `exception_ptr` 族调用 libc++abi 原语（`__cxa_rethrow_primary_exception`/`__cxa_current_primary_exception`/引用计数），**必须显式链接 `-lc++abi`**：macOS 的 `libc++.dylib` 未再导出这些符号（Linux 上 `clang++ -stdlib=libc++` 会自动带 `-lc++abi`，macOS 不会）。CMake 构建对 APPLE 的 target 已自动 `find_library(c++abi)` 并 PUBLIC 链接；手工编译请自行追加 `-lc++abi`（BUG-error-002） |

| 包含顺序 | 支持 | 说明 |
|---|---|---|
| 伞头 `<cxx14/cxx14.hpp>` | ✅ | 推荐 |
| 模块聚合头任意顺序（含 `memory` 先、`smart_ptr` 先、伞头后） | ✅ | `probe_include_order.py` 对全部头文件做两两顺序 + 模块聚合头全排列校验；当前以脚本实跑为准 |
| `<cxx14/memory/*>` 先于 `<cxx14/smart_ptr/*>` | ✅ | default_delete 已统一为 `smart_ptr/detail/default_delete.hpp` 唯一实现源；smart_ptr 兼容层改用私有 `_Sp_alloc_rebind` 并对其公有别名按 memory 模块条件化 |
| `detail/platform/support/ext_shim.hpp` 单独使用 | ❌ | 必须与同目录 `ext_shim_end.hpp` 成对；F8 防护在 `cxx14/cxx14.hpp` 伞头 |
| `detail/` 内部头任意组合 | ❌（不作承诺） | 内部头，非公开面 |

allocator/ext_shim：`detail/platform/support/ext_shim.hpp` 只保留 GCC 原文内部名的 `using`/薄转发；`cxx14::allocator`/`allocator_traits`/`__allocated_ptr` 的唯一实体在 `detail/container/allocator.hpp`、`detail/memory/allocator_traits.hpp`（`cxx14::memory` 支撑层），**不存在第二套**，include 顺序不再产生两态同名类型；`ext_shim.hpp`/`ext_shim_end.hpp` 成对使用的要求不变。

## 11. C/D 类不提供总表

| 接口 | 标准版本 | 判定 | 替代写法 |
|---|---|---|---|
| `initializer_list` 构造/插入 | C++11 | C | 数组 + 迭代器 / 逐个 `push_back` |
| `constexpr` 求值（变量/函数/构造） | C++11/14 | C | `enum` / `static const` / 运行期函数 |
| `nullptr` / `nullptr_t` | C++11 | C | `NULL` / `0`（内部 detail 替身仅用于逐字保留 GCC 源，非公开承诺） |
| `char16_t` / `char32_t` / `u16string` / `u32string` | C++11 | C | 不提供 |
| `auto` / `decltype` / 尾置返回 / range-for / lambda | C++11 | C | 见 §2 写法对照 |
| `thread_local` / `alignas` / UDL / 继承构造 / 委托构造 | C++11 | C | 见 §2 写法对照 |
| `_t` 别名模板 / `_v` 变量模板 | C++14/17 | C | `typename …::type` / `::value` |
| `is_final` / `is_null_pointer` | C++14 | C | — |
| `is_pod` / `is_literal_type` / `result_of` / `has_trivial_*`（3 个） | C++11/14 | D | — |
| `auto_ptr` | C++98 | D | `cxx14::unique_ptr` |
| `get_temporary_buffer` / `return_temporary_buffer` / `raw_storage_iterator` | C++98 | D | 不提供 |
| `shared_ptr::unique()` | C++98 | D | `use_count() == 1` |
| `copy_exception` | C++11 | D | `make_exception_ptr` |
| `uncaught_exception` | C++17 废弃 | D | 库内部用 `::std::uncaught_exception()` |
| `unexpected` / `unexpected_handler` / `set_unexpected` | C++11 废弃 | D | 不提供 |
| `random_shuffle` | C++14 废弃 | D | `cxx14::shuffle` |
| `bind1st` / `bind2nd` / `ptr_fun` / `mem_fun` / `mem_fun_ref` / `not1` / `not2` / `unary_function` / `binary_function` | C++11 废弃 | D | `cxx14::bind` / `function` / `ref` |
| `rel_ops` | C++20 移除 | D | 不提供 |
| 非成员 `size` / `empty` / `data` | C++17 | C | 成员 `size()` / `empty()` / `data()` |
| `apply` / `weak_from_this` | C++17 | C | 不提供 |
| `optional` / `variant` / `any` / `string_view` / `filesystem` / 并行算法 | C++17+ | C | 不提供（C++17 及以后一律排除） |
| 泛型 `atomic<T>` | C++11 | C | 仅 `bool`/整型/指针/`atomic_flag` |
| `memory_order` / 弱序族 / `*_explicit` / `fence` / `kill_dependency` | C++11 | C | 单一 `seq_cst`；用非 explicit 版 |
| `atomic_init` / `ATOMIC_VAR_INIT` / `ATOMIC_FLAG_INIT` | C++11 | D | 默认构造/赋值 |
| volatile 原子操作 | C++20 废弃 | D | 不提供 |
| `atomic_char16_t` / `atomic_char32_t` | C++11 | C | 不提供 |
| `future::*_at_thread_exit` 族 | C++11 | C | 不提供（`notify_all_at_thread_exit` 例外，提供） |
| `chrono_literals` | C++14 | C | `chrono::seconds(3)` |
| 日历 / `tzdb` / `floor` / `ceil` / `round` | C++17/20 | C | 不提供 |
| 无单调时钟平台的 `steady_clock` | C++11 | C | 特性宏 = 0 时类型不存在 |

## 12. 验证与门禁

当前 main 的最终验收结果：

- 全设备有效矩阵 **96/96 PASS**（每组 86/86），Win11 MSVC 独立 2 组 **172/172**；
- CMake 最低版本 **2.8.12**；旧 CMake 使用 `mkdir build && cd build && cmake ..`；
- 公开 CTest 测试源 **279** 个（`LABELS=cxx14_public`，覆盖 17 个模块 + 伞头），Phase 2 集成测试 **11** 个
  （`LABELS=cxx14_integration`），默认合计 **290** 个；`-DCXX14_ENABLE_INFRA_TESTS=ON` 后 infra 单列 **45** 个、
  legacy 语料 **22** 个，合计 **357** 个（g++ 15.2 / CMake 3.28 实测；其它工具链以本机 configure / `ctest -N` 输出为准）；
- `test_scope_matrix`、`check_test_includes`、`check_layout` 等静态门禁 PASS；
- POSIX `run_all.py` 为 **PASS 8 / FAIL 1**，唯一 FAIL 是 Windows 专属 `api_guard` 规则在 POSIX
  上“未覆盖”；Windows 真机同一规则集 PASS、违规 0、未覆盖 0。

常用验证命令：

| 项目 | 命令 | 结果/口径 |
|---|---|---|
| 全量构建 | `mkdir build && cd build && cmake .. && cmake --build . -j` | 0 error；CMake 2.8.12+ 可用 |
| 公开 CTest | `ctest -L cxx14_public --output-on-failure` | 279 个公开测试（实际以 configure / `ctest -N` 输出为准） |
| infra 单列 | `cmake .. -DCXX14_ENABLE_INFRA_TESTS=ON && ctest -L cxx14_infra` | 45 个 infra 用例（默认不注册） |
| 负向测试 | `python3 tools/run_negative_tests.py --repo . --cxx g++` | 238/238 必须编译失败 |
| 布局 | `python3 tools/check_layout.py --repo .` | 0 违规 |
| 测试 include | `python3 tools/check_test_includes.py --repo .` | 671 条 include，0 条 detail/细头 |
| 测试范围 | `python3 tools/test_scope_matrix.py --repo . --gate` | 279 个公开源→17 模块，PASS |
| 标准库依赖 | `python3 tools/probe_std_deps.py --repo . --cxx g++ --link-check --hostile --gate` | A 类真实违规 0；S10/S11b 环境未验证按 FAIL 记录，属于诊断项，不纳入静态 PASS 判定 |
| 模块面 | `python3 tools/probe/probe_modules.py --repo .` | 17 个模块聚合头单头可用 |
| el6 兼容门禁 | `python3 tools/el6_ci.py --repo . --cxx g++` | 门禁脚本入口；历史结果仅作追溯（最终矩阵 CentOS6 16/16 PASS，见最终矩阵报告） |
| 示例工程 | `mkdir build-example && cd build-example && cmake .. && cmake --build . -j` | 0 警告、exit 0、输出确定性 |
| GCC 原生套件 | `python3 tools/run_gcc_tests.py --profile cxx98` | FAIL-LIB>0 即失败；历史分类仅作追溯，不作为当前通过依据 |

测试布局约定：`tests/unit/<模块>/*_test.cpp` 为单元测试，
`tests/integration/<模块>/*_test.cpp` 为集成测试（`composite/` 复合场景、
`composite/cross/` 为多 TU/编译门禁对抗探针）；`tests/negative/` 为「必须编译失败」
负向用例；`tests/gcc/fail_lib_repros/`、`tests/win32/`、`tests/msvc/` 为单独资产。
默认 CTest 注册公开模块测试 **279** 个（`cxx14_public`）+ Phase 2 集成测试 **11** 个（`cxx14_integration`），
合计 **290** 个；infra/negative/gcc/cross 需 `-DCXX14_ENABLE_INFRA_TESTS=ON` 才注册（infra **45** 个、legacy 语料 **22** 个，合计 **357**）。
gtest 1.8.1（最后支持 C++98 的版本）以源码 vendored 在 `third_party/googletest`，无外部依赖。

### 12.1 真实项目（cpp-sort / ConcurrentQueue）验证边界（v8.3.1）

**证据来源**：`example/port/reports/findings.md`（真实项目移植报告，提交 `54e9431`；
当前移植 worktree 为 `_wt/example-port/example/port/`，最小复现 `scripts/findings/p*.cpp`）。
两份移植的实际结果：**cpp-sort 1.17.3 1356/1356 PASS、0 warning**；
**ConcurrentQueue v1.0.5 6 组合矩阵 45/45 PASS**（TSan 仅测试脚手架
`std::vector<bool>` 竞态、与库无关；宿主 `<atomic>/<thread>/...` closure = 0）。
移植过程暴露的**可用性边界**（签名对但消费方言/类型身份不一致）登记如下。

**v8.3.1 收口状态（2026-12-09）**：三份移植（cpp-sort / ConcurrentQueue / range-v3 0.12.0）
的全部 A 类发现 A1–A9 与 C2 已吸收（`e2b5e94`/`5a3d849`/`cadd60b`/`7a453c7`/`8836ccb`/
`e5c03ea`），修复均在 `CXX14_LANG_VERSION >= 201103L` 守卫内、C++98 口径逐字不变；
range-v3 移植结果 414 处替换、**255/255 测试 PASS、0 error、0 新增告警**。
B/C 边界逐条筛选理由与消费方适配建议见
[`example/port/reports/triage-v8.3.1.md`](../example/port/reports/triage-v8.3.1.md)。
**混用原则（用户口径）**：本库功能模块是自用实现，不承诺与宿主 std 双向混用——
用了 `cxx14::chrono` 就不要混 `std::chrono`，`pair/tuple`、智能指针、迭代器 tag 同理；
因此不提供 `std::chrono` 转换、`std::tuple` 互操作偏特化等“双轨”接口（C4/C6/C7/C8）。

#### B 类：与 std 语义背离（C++98 设计边界，适配后可用）

| # | 设施 | 实测背离（最小复现要点） | 消费方适配建议 |
|---|---|---|---|
| B1 | `move/forward` | `cxx14::move` 返回 `tag<T>` 载体，不是 `T&&`；无引用折叠/完美转发（`p16_move_type.cpp`） | 移动构造/赋值点用 `cxx14::tag<T>` 形参或 `cxx14::move(...)` 实参；泛型转发处改写为 `fwd/forward` 单跳入口 |
| B2 | `begin/end` | 依赖容器嵌套 `iterator/const_iterator` typedef；成员-only range 不匹配（`p3_begin.cpp`，与 **A2 同根因**） | C++98 消费方言：给 range 补五件套 typedef；C++11+ 消费方言由 **v8.3.1 修复中**（`__cplusplus >= 201103L` 分支的 `decltype(c.begin())` 形态） |
| B3 | 迭代器 tag | `cxx14::*_iterator_tag` 与 `std::*_iterator_tag` 是两套类型（`is_same`/继承为 false，`p4_tags.cpp`） | 按泛型语义（`iterator_traits`/算法分派）使用，不要 `is_base_of<std::...>` 硬分派；跨库迭代器经本库 `distance/advance` 值语义互操作 |
| B4 | `swap` | `cxx14::swap(int&,int&)` 无匹配（泛型重载仅类/联合、数组；`p20_swap.cpp`） | 标量/指针用宿主 `std::swap`；类类型可继续用 `cxx14::swap` |
| B5 | `exchange` | 按值返回旧值要求 `T` 可拷贝；move-only 类型编译失败（`p9_exchange.cpp`） | move-only 改用 `cxx14::exchange(obj, cxx14::move(x))` 的 tag 入口（返回 `rvalue<T>` 载体） |
| B6 | `declval` | 非引用 `T` 的 `declval<T>()` 返回 `T&`（C++11 为 `T&&`；`p24_declval.cpp`） | 仅用于未求值上下文/类型探测；需要右值语义处改写为 `tag<T>`/显式类型计算 |
| B7 | `unique_ptr`/`make_unique` | 移动入口是 `tag<unique_ptr>` 载体；`make_unique` 返回工厂载体而非 `unique_ptr<T>`（`p14_uptr.cpp`、`p19_make_unique.cpp`） | `std::move(uptr)` 调用点改用 `cxx14::move(uptr)`；接收 `make_unique` 结果先存载体再 `release`/构造目标（C4 不吸收） |
| B8 | `reverse_iterator`/`move_iterator` | 与宿主 `std::reverse_iterator/std::move_iterator` 是不同类（`p23_rev_identity.cpp`；cpp-sort 的 `iter_swap/iter_move` 定制点按 std 特化 → 重载歧义） | 定制点按本库类型写偏特化（`cxx14::reverse_iterator`/`cxx14::move_iterator`），或统一经 `iter_swap/iter_move` 通用函数而非类型特化 |
| B9 | `pair/tuple` | 与宿主 `std::pair/std::tuple` 类型不同；`cxx14::get` 不接受 `std::pair`；无 `tuple_element` 互操作偏特化（`p10_pair.cpp`） | 边界处用转换构造（`cxx14::pair` 有 `std::pair` 互操作 ctor）；`get`/`tuple_element` 统一在 cxx14 类型上使用（C6 不吸收） |

#### C 类：不吸收的接口缺口（登记为 C，消费方需迁移）

| # | 缺口 | 实测 | 不吸收理由 / 适配 |
|---|---|---|---|
| C4 | `make_unique` 返回 `unique_ptr<T>` | `decltype(make_unique<int>())` 是工厂载体（`p19`） | 返回值语义依赖 C++11 右值/删除函数；本库保留 tag 载体形态，消费方显式接收载体 |
| C6 | `tuple_element/tuple_size/get` 对宿主 `std::pair/std::tuple` 互操作 | `cxx14::get<0>(std::pair<int,int>&)` 无匹配（`p10`） | 增加 std 类型偏特化会把“两套类型身份”问题扩大；建议在 cxx14 类型上使用，边界处显式转换 |
| C7 | `wait_*_timed` 接受 `std::chrono` 形参 | 形参为 `cxx14::chrono::duration`，与 `std::chrono` 无隐式转换（CQ 4 处调用点） | 保留自足 chrono（不引宿主依赖）；消费方在边界处换算成 `cxx14::chrono` 单位/构造 |
| C5 | `memory_order` 弱序 / fence | 有意只提供单一强序（已有 C 类登记） | 证据引用本报告 `p18_missing.cpp`；消费方保留宿主 `std::memory_order_*` 或接受 seq_cst |
| C1 | alias template `*_t/*_v` | 语言级不可提供（已有 C 类登记） | 证据引用 `p5_alias.cpp`；消费方改写 `typename ...::type` |
| C3 | `integral_constant::constexpr operator()` | C++98 无 `constexpr`（已有 C 类登记） | 证据引用 `p6_integral_constant.cpp`；用 `::value` 替代 |

#### A 类（v8.3.1 修复中，非已修）

- **A1** `is_integral/is_unsigned` 缺 `char16_t/char32_t`（C++11+ 消费方言才可见；
  由 v8.3.1 修复中）。
- **A2** `begin/end` 成员-only range（C++11+ 消费方言修复中，C++98 分支保持现行为）。
- A3（伞头 `-Wconversion` 3 条）/A4（`atomic.hpp:600` 偶发误报）为质量项，由并行
  修复/定位任务处理；本报告不复制其结论。

> 纪律：以上边界**不改 `include/`**、不登记为“已修”；真实项目移植作为发布前
> canary 复跑（`_matrix/canary`，v8.3.1 并行任务落地），任何 B/C 项变化需同步
> 本表与 `docs/cxx14与std的能力对照表.md` §7.1。

## 13. 内部 legacy 符号登记（第三轮 Wave-3，task-185）

| 符号 | 位置 | 状态 | 说明 |
|---|---|---|---|
| `CXX14_PLATFORM_THREAD_ACTIVE_P`（`namespace cxx14` 版） | `include/cxx14/detail/platform/support/ext_shim.hpp` | **保留（有调用点，不可删）** | 第三轮 Wave-3 复核更正：本定义**被** `smart_ptr/shared_ptr_atomic.hpp` 的 `atomic_is_lock_free`（`#ifdef CXX14_GTHREADS` 分支，非限定名查找绑定本定义）调用 → 返回 1 表示「本实现用自旋锁串行化、非 lock-free」；删除会破坏公开 API。与之并存的 `detail/platform/os/{posix,win32,single}/gthread.hpp`（`namespace cxx14::detail::concurrency`）同名静态函数才供 gthread 原语使用。仅加注释标注，不删除、不改变行为；登记见 `r3-fix-c.md`（git 历史归档）§legacy 更正 |


## 14. 真实项目 canary 与 A4 `atomic` 误报（v8.3.1）

### 14.1 真实项目 canary（发布前验收）

- 入口：`_matrix/run_canary.sh`（说明/基线 pin/输出契约见 `_matrix/canary/README.md`）。
- 消费方基线（按 pin 的 tag/commit 只读引用，gitignore 不入库、不新增 vendor）：
  cpp-sort 1.17.3（C++14，Catch2 全量 `1356` 项）与 moodycamel::ConcurrentQueue
  v1.0.5（C++11，unittests `45` 项 × `{g++, g++-11, clang++-22} × {c++11, c++14}` 6 组合）。
- 判据：cpp-sort `1356/1356` 且 0 warning；CQ 每组合 `45/45` 且本库头 0 warning
  （上游 v1.0.5 测试自身的 2 条 `-Wself-move` 属第三方资产、单列不计）；用例数
  漂移即 FAIL。缺基线/缺网络/缺编译器时打印 **SKIP 原因**，不输出假 PASS。
- CI：`.github/workflows/ci.yml` 的 `canary` job 仅在 schedule（每周）/ 手动
  `workflow_dispatch` / release published 触发，不挂每次 push。

### 14.2 A4：`atomic` load 包装的 `-Wstringop-overflow`（GCC 14/15 `-O2` 误报）

- **现象**：ConcurrentQueue 移植树 Release 构建时，本库头出现
  `atomic.hpp:600:24: warning: '__atomic_load_8' writing 8 bytes into a region of
  size 0 overflows the destination [-Wstringop-overflow=]`。
- **复现条件**（最小复现：`_matrix/canary/repro/a4_atomic_load_overflow.cpp`，
  约 30 行；canary 第 3 步把它作为回归锚点）：

  | 维度 | 复现 | 不复现 |
  |---|---|---|
  | 编译器 | g++ 14.3.0 / 15.2.0 | g++ 11.5.0、clang 22 |
  | 优化 | `-O2` / `-O3` | `-O0` / `-O1` |
  | 标准 | `-std=c++11` / `-std=c++14` | — |
  | 上下文 | 显式 producer `enqueue_bulk`（BLOCK_SIZE=4 的 custom traits） | 单条 `enqueue` |

- **性质**：GCC 中端**误报**。同一调用形态在宿主 libstdc++ 的 `std::atomic` load
  （`bits/atomic_base.h:501`）上同样告警；改写 wrapper（`__atomic_load` / volatile
  指针 / 临时变量）只把告警迁移到新行、不消失，故不改热路径。
- **处置**（方案 b，最小范围）：`include/cxx14/atomic/atomic.hpp` 的
  `atomic_ops<atomic_backend_atomic, T>::load` 仅对该 `return` 一行做
  `#pragma GCC diagnostic push/ignored("-Wstringop-overflow")/pop`，GCC 版本守卫用
  平台层归一化宏 `CXX14_COMPILER_GNU && CXX14_COMPILER_VERSION >= 12000`
  （business 头不出现原始 `__GNUC__`；platform_guard/raw_guard 零违规）。
  14/15 实测复现、11 不复现；12/13 未实测按保守上界纳入；GCC<12 不展开，
  centos6 gcc4.4.7 不受影响。
  抑制范围只含一行、无内存写入语义，原子语义/性能路径不变；原子测试全 PASS。
- **结果**：canary CQ 6 组合 `warns=0`；主仓 gcc15 Release 构建 0 warning；A4 最小
  复现从 1 warning 变为 0。
