# cxx14 兼容说明 —— C++14 接口在 C++98 上的落地规范

> **本文档是编写本库任何头文件之前必须先读的规范。**
> 它回答一个唯一的问题：C++14 的接口（语言特性 + 标准库设施）在 C++98 上
> **应该怎么写**，才能做到「运行时效果一致、不假装、不依赖 glibc/libstdc++」。

---

## 1. 目的与适用范围

本库（命名空间 `cxx14`）的唯一目标是：

> 在 **C++98** 之上，补齐 **C++14 相对 C++98 缺失的接口**，
> 范围限定为：**STL + 智能指针 + 并发套件 + 时间 + 类型萃取**；
> 允许用 `using` / 继承 / 组合复用 C++98 标准库；
> 只使用 C++98 标准库 + 编译器内建 + 明确的平台层；
> **无法诚实兑现的语义承诺一律不模拟。**

本文档规定「怎么写」。差分层面的接口清单与可模拟性结论按**五域各一份**组织：

| 域 | 差分清单 | 模拟分析 |
|---|---|---|
| 类型萃取 | [`cxx14差分-01-类型萃取.md`](cxx14差分-01-类型萃取.md) | [`cxx14模拟-01-类型萃取.md`](cxx14模拟-01-类型萃取.md) |
| STL（容器/迭代器/算法/支撑层） | [`cxx14差分-02-STL.md`](cxx14差分-02-STL.md) | [`cxx14模拟-02-STL.md`](cxx14模拟-02-STL.md) |
| 智能指针 | [`cxx14差分-03-智能指针.md`](cxx14差分-03-智能指针.md) | [`cxx14模拟-03-智能指针.md`](cxx14模拟-03-智能指针.md) |
| 并发套件 | [`cxx14差分-04-并发套件.md`](cxx14差分-04-并发套件.md) | [`cxx14模拟-04-并发套件.md`](cxx14模拟-04-并发套件.md) |
| 时间 | [`cxx14差分-05-时间.md`](cxx14差分-05-时间.md) | [`cxx14模拟-05-时间.md`](cxx14模拟-05-时间.md) |

---

## 2. 五条总原则

| # | 原则 | 含义 |
|---|---|---|
| P1 | **差分原则** | 只补 C++98 缺失的东西。C++98 已有一致的设施，一律 `using ::std::X;` 复用，不重复实现 |
| P2 | **复用优先** | 复用阶梯：① `using` 同一实体 → ② 继承 + 追加成员 → ③ 组合包装 → ④ 自研。只有①②③都不可行才自研 |
| P3 | **诚实原则** | 无法在运行时兑现的语义承诺，**不提供接口**（而不是提供近似实现后让使用者误以为可用） |
| P4 | **运行时一致** | 「模拟成功」的判定标准是**运行时行为与使用效果一致**，不追求编译期形式一致（如 `constexpr` 求值、`noexcept` 运算符、SFINAE 诊断文本） |
| P5 | **依赖红线** | 只用 C++98 标准库 + C89 头 + 编译器内建 + 平台层。禁止 `<bits/>`、`<ext/>`、`<tr1/>`、`<cxxabi.h>`、`<unwind.h>`、`_GLIBCXX_*`、`__gthread*`、`__gnu_cxx` |
| P6 | **废弃不模拟（D 类）** | 凡在 C++14 及其之后（C++14/C++17/C++20）被**废弃或移除**的接口，一律**不实现、不转发、不提供**（`auto_ptr`、`bind1st`、`random_shuffle`、`result_of`、`is_pod`、`get_temporary_buffer`、`allocator<void>`、`atomic_init`、`ATOMIC_VAR_INIT` 等）。理由：标准已判其死刑，提供即误导 |

---

## 3. 语言特性映射总表

| C++11/14 特性 | C++14 形态 | 本库 C++98 写法 | 可模拟性 |
|---|---|---|---|
| 右值引用 / 移动语义 | `T&&`、`std::move`、`std::forward` | `cxx14::tag<T>` 载体 + `cxx14::move(x)` | ⚠️ 部分（运行时一致，语法不同） |
| 可变参数模板 | `template<class... A> f(A&&...)` | `typelist` + `variadic::construct` 0~8 元 + 宏生成定长重载 | ⚠️ 部分（上限 8） |
| 强类型枚举 | `enum class E : int {}` | `struct E { enum _enum {...}; }` + 隐式转换 + 位运算重载 | ⚠️ 部分（近类型安全） |
| `nullptr` / `nullptr_t` | `nullptr`、`nullptr_t` | `0`（**公开面不提供承诺**；内部 detail 替身仅用于逐字保留 GCC 源，见 §7.1） | ❌ 接口不可模拟（用 0 替代） |
| `constexpr` | `constexpr T f() {}` / `constexpr T v = ...` | 普通函数 / `static const` / 枚举常量 | ⚠️ 仅运行时一致，无编译期求值 |
| `noexcept` | `noexcept`、`noexcept(expr)` | `throw()`（C++98 异常规格）或删除 | ⚠️ 部分（`noexcept(expr)` 不可表达） |
| `= delete` | `f() = delete;` | 私有声明 + 不定义 | ✅ |
| `= default` | `f() = default;` | 空实现 / 不声明 | ✅ |
| `override` / `final` | 成员函数后缀 / 类后缀 | 删除（无检查；`final` 类语义无法强制） | ⚠️ 仅删除关键字 |
| `auto` / `decltype` / 尾置返回 | `auto x = ...` | 显式类型 + `typename ...::type` | ❌ 接口语法不可模拟（语义可等价表达） |
| range-for | `for (auto& x : c)` | 显式迭代器循环 | ❌ 语法不可模拟 |
| 别名模板 | `using X = Y<T>;`、`decay_t<T>` | `typedef` / `typename Y<T>::type` | ❌ `_t` 名字不可模拟（等价写法存在） |
| 变量模板 | `template<class T> constexpr T v = ...;` | `integral_constant<T,V>::value` / 静态常量 | ❌ `_v` 名字不可模拟（等价写法存在） |
| 类内成员初始化 | `int x = 0;` | 构造函数初始化列表 | ✅ |
| 委托构造 / 继承构造 | `A() : A(0) {}` / `using B::B;` | 拆到 `_M_init()` 辅助函数 / 手写转发构造 | ✅ |
| 初始化列表 / `initializer_list` | `vector<int> v{1,2,3}` | **不模拟**（用数组/逐个 push 替代） | ❌ 语法不可模拟 |
| 统一初始化 `{}` | `T x{a,b}` | 显式构造 `T x(a,b)` | ❌ 语法不可模拟 |
| lambda / 泛型 lambda | `[](int x){...}` | 手写函数对象类型 | ⚠️ 部分（运行时一致，语法不同；泛型 lambda 需模板函数对象） |
| `static_assert` | `static_assert(cond, "msg")` | `CXX14_STATIC_ASSERT` 宏（数组/枚举技巧） | ✅（无消息文本/无 C++14 单参形式） |
| `alignas` / `alignof` | `alignas(16) T x;` / `alignof(T)` | `__attribute__((aligned(n)))` + `__alignof__` 内建（平台层封装） | ⚠️ 依赖编译器内建 |
| `thread_local` | `thread_local T x;` | pthread key / Win32 TLS（平台层） | ⚠️ 仅支持可析构对象，有运行开销 |
| `long long` | C++11 类型 | `__extension__ long long`（GCC/Clang/MSVC 均支持） | ⚠️ 编译器扩展，文档化前提 |
| `char16_t` / `char32_t` | C++11 类型 | **不模拟** | ❌ 类型不可模拟 |
| `u8""` / `u""` / `U""` / `R"(...)"` 字面量 | C++11 | **不模拟**（普通字符串 + 手工转义） | ❌ 语法不可模拟 |
| 数字分隔符 `1'000`、二进制 `0b101` | C++14 | 写成 `1000` / `0x5` | ❌ 语法不可模拟 |
| 用户定义字面量（UDL） | `"x"_s`、`1s` | 显式构造 `seconds(1)` | ❌ 语法不可模拟 |
| `[[deprecated]]` / 属性 | C++14/17 | 删除 / `__attribute__((deprecated))`（平台层） | ⚠️ 可选 |
| 泛型 lambda、变量模板、`_t` 别名、`std::integer_sequence` | C++14 | 见 §4–§8 对应条目 | ⚠️/❌ 见清单 |
| 三向比较、概念、模块、协程 | C++20（超范围） | 不实现 | ❌ |

> 可模拟性图例：✅ 完全可模拟；⚠️ 部分可模拟（有边界，必须文档化）；❌ 接口不可诚实模拟
> （等价写法可以存在，但不能提供同名接口）。

---

## 4. 移动语义（核心）

### 4.1 问题

C++11/14 的移动语义由**右值引用**驱动：

```cpp
// C++14
struct A {
  A(A&& o) noexcept;            // 移动构造
  A& operator=(A&& o) noexcept; // 移动赋值
};
A b = std::move(a);              // 触发移动
```

C++98 没有右值引用，也没有 `std::move`。直接省略 = 全部退化为拷贝（对 move-only 类型
（`unique_ptr`、`thread`、`future`）直接不可用）。

### 4.2 方案：`tag<T>` 载体

用一个**独立的标记类型**承载「这是右值」的信息：

```cpp
namespace cxx14 {

template <class T>
struct tag
{
  explicit tag(T& x) : _M_x(x) {}
  T& get() const { return _M_x; }
private:
  T& _M_x;
};

template <class T>
inline tag<T> move(T& x) { return tag<T>(x); }

// 需要返回载体本身时（工厂/中转用）
// 注意：实现（src/include/cxx14/move/move.hpp 的 rvalue<T>）为
//   就地存储 + 构造即窃取 + 未消费析构回收；get() 返回 T&；不要求 T 可拷贝。
// 上面“拷贝持有 / const T& get()”只是语义示意，以实现为准。
template <class T>
struct rvalue
{
  explicit rvalue(T& x);      // 构造即窃取
  T& get() const;            // 取用（可再次作为 tag 来源）
  // 复制即转移；未消费则析构回收
};

} // namespace cxx14
```

要点：

* `tag<T>` **只引用不拥有**，生命周期跟随原对象；
* 移动语义由被调方（`tag` 重载）实现，调用方只负责「打标签」；
* 移动后的原对象状态由被调方保证（通常置空/置默认），与 C++14 语义一致。

### 4.3 移动构造与移动赋值怎么写

```cpp
// C++14 原形
class buffer {
  char* _M_p;
  std::size_t _M_n;
public:
  buffer(buffer&& o) noexcept : _M_p(o._M_p), _M_n(o._M_n)
  { o._M_p = 0; o._M_n = 0; }

  buffer& operator=(buffer&& o) noexcept
  { ...; return *this; }
};

// C++98 落地
class buffer {
  char* _M_p;
  std::size_t _M_n;
public:
  // 移动构造：唯一入参是 const tag<buffer>&
  buffer(const cxx14::tag<buffer>& __o) throw()
    : _M_p(__o.get()._M_p), _M_n(__o.get()._M_n)
  {
    __o.get()._M_p = 0;
    __o.get()._M_n = 0;
  }

  // 移动赋值：注意自赋值/自移动保护
  buffer& operator=(const cxx14::tag<buffer>& __o) throw()
  {
    if (this != &__o.get())
      {
        delete[] _M_p;
        _M_p = __o.get()._M_p;
        _M_n = __o.get()._M_n;
        __o.get()._M_p = 0;
        __o.get()._M_n = 0;
      }
    return *this;
  }
};
```

**写法约定**

1. 参数一律 `const cxx14::tag<T>&`（不是 `tag<T>` 值传递，避免二次包装）；
2. 移动构造/赋值**不**标 `noexcept`（C++98 只有 `throw()`；是否标 `throw()` 与 C++14 的
   `noexcept` 语义不完全等价，见 §7.3，按 GCC 原文决定）；
3. 移动后源对象必须处于「可析构、可赋值」状态；
4. 派生类移动构造需调用基类的 `tag` 构造：`tag` 不提供 `Derived&→Base&` 的隐式转换，
   `base(cxx14::tag<base>(o))` **不可行**；正确写法是先取基类左值再打标签：
   `base(cxx14::move(static_cast<Base&>(o.get())))`（见 `move.hpp` 已知局限）。

### 4.4 调用点

```cpp
A a;
A b(cxx14::move(a));       // 移动构造
b = cxx14::move(a);        // 移动赋值
container.push_back(cxx14::move(x));
p = cxx14::unique_ptr<T>(cxx14::move(q));
```

**不要**指望 `cxx14::tag<T>` 能自动被 `std::` 类型消费。实测（`std::vector::push_back(cxx14::move(x))`）：

| 情形 | 实际行为 |
|---|---|
| `T` 可拷贝且实现了 `T(const tag<T>&)` | 可编译：先经 tag 构造临时（源被搬空），再由容器拷贝一次（比 C++14 多一次拷贝） |
| move-only `T`（无拷贝） | **诚实编译失败**（std 容器要求拷贝） |

即：「tag 不触发 std 的移动入口、跨 std 边界只能拷贝」成立（C++98 硬边界，
见 [`cxx14模拟-02-STL.md`](cxx14模拟-02-STL.md) §2），但不存在「tag 被当作普通对象拷贝」的第三条路。

### 4.5 何时退化为拷贝

| 场景 | 行为 | 原因 |
|---|---|---|
| 传 `const T&` 左值 | 拷贝 | 无「右值」信息 |
| 传 `cxx14::move(const T&)` | 拷贝（tag 重载不存在时） | const 对象不能移动 |
| 类型只有拷贝构造、调用点传 `tag` | **诚实编译失败** | C++98 下 tag 无消费入口；要拷贝请直接传左值 |
| 泛型代码未传 `tag` | 拷贝 | 需要显式 `cxx14::move` |
| 传 `tag<T>` 给 `std::` 容器 | 可拷贝 T：移动临时 + 容器拷贝；move-only：编译失败 | std 类型不认识 tag，见 §4.4 |

### 4.6 `move_if_noexcept`

C++11 的 `std::move_if_noexcept` 用于「移动可能抛异常时改为拷贝」。C++98 无
`noexcept` 运算符，本库用 **move_traits 显式定制点**近似：

```cpp
// 实现：move_traits_base<T> 提供默认转移协议，
// 默认 nothrow_move = has_tag_ctor<T>（有 tag 移动入口即视为“不抛”）。
template <class T> struct move_traits_base
{ enum { nothrow_move = has_tag_ctor<T>::value ? 1 : 0 }; };
template <class T> struct move_traits : move_traits_base<T> { };

template <class T>
inline typename conditional<move_traits<T>::nothrow_move, tag<T>, const T&>::type
move_if_noexcept(T& x)
{ ... }
```

**定制规则**：默认按「是否有 tag 移动入口」自动判定（保持容器扩容走移动、
move-only 类型可用）；需要强制拷贝回退时，显式特化 `move_traits<T>`
（建议派生 `move_traits_base<T>` 并覆写 `nothrow_move = 0`）。
**不追求与 C++14 完全一致**：C++14 自动推导 `noexcept`，本库靠契约 + 定制点。

### 4.7 完美转发

C++14 的「万能引用 + `std::forward`」在本库**不模拟**：所有转发按
`const T&` 拷贝进入目标类型。影响：

* 实参被多拷贝一次（性能）；
* move-only 类型不能作为转发实参（需显式 `tag` 重载）；
* 语义（最终对象状态）一致。

### 4.8 与变异/别名交互

`tag<T>` 只持有 `T&`：**不要**保存 `tag` 对象本身跨语句使用（源对象可能已销毁）。
需要跨作用域传递时，用被移动后的**目标对象**，不要传递 `tag`。

---

## 5. 可变参数模板

### 5.1 表示：`typelist`

```cpp
struct null_type {};

template <class H, class T = null_type>
struct typelist { typedef H head; typedef T tail; };

// 构造入口宏（计数并展开成 typelist）
#define CXX14_TYPELIST(...) ...
```

### 5.2 构造：`variadic::construct`

```cpp
namespace variadic {
template <class T, class TL> struct construct;      // 0~8 元偏特化
}

// 用法：T* p = variadic::construct<T, CXX14_TYPELIST(int, const char*)>::apply(1, "x");
```

### 5.3 宏生成定长重载

C++14 的 `template<class... A> void f(A&&...);` 展开为 0~8 个定长重载：

```cpp
template <class _Callable>            void f(const _Callable&);
template <class _Callable, class _A1>  void f(const _Callable&, const _A1&);
// ... 到 8 元
```

**约定**：每个变参公共 API 都提供 0~8 元定长重载；超过 8 元 → 编译失败（诚实失败）。

### 5.4 上限 8 的边界

* 所有变参接口（`thread`/`async`/`bind`/`call_once`/`emplace`/`make_shared`/
  `packaged_task`）统一 `0~8`；
* 上限写进文档与负向测试（第 9 元必须编译失败）；
* 不要为个别接口私自扩到 16（保持全库一致）。

### 5.5 参数包展开

C++14 的 `f(args...)` 展开 → C++98 用**递归模板**或**定长重载**；构造用
`variadic::construct` 的偏特化；元组式打包用 `typelist` 的递归算法。

### 5.6 完美转发退化

同 §4.7：按 `const T&` 拷贝。**不要在参数包上试图模拟引用折叠**。

---

## 6. 枚举（`enum class`）

### 6.1 C++11 语义

```cpp
enum class color : unsigned char { red, green };   // 强类型 + 底层类型
enum struct color2 { red };                        // 同 enum class
color c = color::red;                              // 必须限定
// int i = c;                                      // 错误：无隐式转换
```

### 6.2 C++98 方案：`struct` 包裹枚举

```cpp
struct color
{
  enum _enum { red, green };          // 内层枚举值
  color(_enum __e = red) : _M_e(__e) {}   // 隐式转换（构造）
  operator _enum() const { return _M_e; } // 隐式转回（对齐 C++11 的常见用法）
  _enum _M_e;
};

// 位运算重载（std::launch 等需要）
inline color operator|(color __x, color __y) { ... }
```

**用途**：`std::launch`、`std::future_status`、`std::cv_status`、`std::memory_order`
（本库已按政策删除）等。

### 6.3 局限（必须文档化）

* 无法完全阻止隐式转换到整数（取决于是否提供 `operator _enum`）；
* 底层类型不可控（C++98 枚举的底层类型由实现决定）；
* 不能作为非类型模板实参的强类型常量（C++11 起可以）。

---

## 7. 其余语言特性逐项

### 7.1 `nullptr`

* **公开面不提供** `cxx14::nullptr` 常量对象或 `nullptr_t` 类型的承诺；C++98 一律用 `0`；
* 为逐字保留 GCC 原文行，实现内部确实维护一个**替身对象**
  （`detail/nullptr_obj.hpp` 的 `_Nullptr_obj`：C++98 常量对象，可隐式转任意指针类型）。
  它**不是 `nullptr_t`、不构成公开接口承诺、不改变重载解析的对外语义要求**——
  用户代码请用 `0`/`NULL`，不要依赖该名字（内部头注释已声明 detail 不承诺兼容）；
* `is_null_pointer` 判定属 C 类，不提供（见 [`cxx14差分-01-类型萃取.md`](cxx14差分-01-类型萃取.md) §7）；
* 需要「空指针」语义的模板参数用 `T*` 的 `0` 特化。

### 7.2 `constexpr`

* 一律删除关键字（函数变普通函数、变量变 `static const`、构造变普通构造）；
* 需要**编译期常量**的地方用：`enum { value = ... }`、模板特化、
  `integral_constant`、数组大小；
* **不要**承诺 `constexpr` 可求值（`int a[f(3)]` 这类用法在 C++98 下可能失败）；
* 本库 API 若在 C++14 中依赖 `constexpr`（如 `ratio`、`integral_constant`），
  用「模板 + 枚举值」实现编译期常量。

### 7.3 `noexcept`

* `noexcept` → `throw()`（GCC 原文的 `noexcept` 直接换 `throw()`）；
* `noexcept(expr)` 运算符**不可表达** → 一律删除或恒 `true`；
* 注意语义差异：C++98 `throw()` 抛异常 → `std::unexpected()` →
  C++11 `noexcept` 抛异常 → `std::terminate()`；二者最终都终止，但路径不同，
  文档化；
* 移动构造是否标 `throw()`：**按 GCC 原文**（原文 `noexcept` 则标 `throw()`），
  不要自己加。

### 7.4 `= delete` / `= default`

```cpp
// C++14
A(const A&) = delete;
A() = default;

// C++98
private:
  A(const A&);              // 声明但不定义 → 编译期拒绝（链接期才可能报错）
  A& operator=(const A&);
public:
  A() {}                    // 空实现
```

C++98 的「私有未定义」在**链接期**才报错，而 `= delete` 是编译期错误——这是
**已知边界**（运行时不会出错，因为根本用不了）。

### 7.5 `override` / `final`

* `override` → 删除（C++98 无检查，拼写错误不会被发现）；
* `final`（类）→ 删除；`final`（虚函数）→ 删除；
* 需要「禁止继承」时用私有构造/注释说明，不伪装。

### 7.6 `auto` / `decltype` / 尾置返回类型

* 全部改显式类型；
* 泛型代码中「依赖表达式的类型」用 `typename ...::type` 或本库 `result_of` 近似；
* `decltype((expr))` 的引用性不可表达 → 用 `identity<T>::type` 约定（文档化）。

### 7.7 range-for

```cpp
for (auto& x : c) ...        // C++14
for (c::iterator i = c.begin(); i != c.end(); ++i) { T& x = *i; ... }  // C++98
```

### 7.8 别名模板 / 变量模板

```cpp
// C++14
template<class T> using decay_t = typename decay<T>::type;
template<class T> constexpr T pi = T(3.14159);

// C++98
// （不能提供 decay_t 这个名字）调用处写 typename decay<T>::type
// pi<T> → static const T pi = T(...); 在类模板内，或 integral_constant
```

`_t`/`_v` 名字**不提供**（负向测试覆盖），但等价的类型/值可推导。

### 7.9 类内成员初始化 / 委托构造 / 继承构造

```cpp
// C++14
struct A { int x = 0; A() : A(0) {} };
struct B : A { using A::A; };

// C++98
struct A {
  int x;
  A() : x(0) {}
  A(int v) : x(v) {}
protected:
  void _M_init(int v) { x = v; }   // 委托构造 → 抽公共初始化函数
};
struct B : A {
  B() : A() {}
  B(int v) : A(v) {}               // 继承构造 → 手写转发
};
```

### 7.10 初始化列表 / `initializer_list`

**不模拟**。C++98 无法让 `{1,2,3}` 成为函数实参：
* 容器初始化 → 默认构造 + 逐个 `push_back`，或用数组 + 迭代器区间构造；
* `min/max({...})` → 用数组 + 算法；
* 自定义类型接收列表 → 不提供该重载；
* 负向测试覆盖「不得出现 `initializer_list` 接口」。

### 7.11 lambda

* 简单 lambda → 具名函数对象类型（局部结构体在 C++98 可用，但带成员/构造更稳妥）；
* 捕获 → 结构体成员 + 构造传入；
* 泛型 lambda → 模板化的函数对象；
* 不要在头文件中定义局部类模板（C++98 不允许）。

### 7.12 `static_assert`

```cpp
#define CXX14_STATIC_ASSERT(cond, msg) \
  typedef char cxx14_static_assert_failed[ (cond) ? 1 : -1 ]
```

* 用 `typedef` 技巧（作用域安全、可重复）；
* 无消息文本（C++14 的 `static_assert(cond)` 单参形式也不可用）；
* 宏用完 `#undef` 或放 `detail` 命名空间。

### 7.13 `alignas` / `alignof`

* `alignof(T)` → `__alignof__(T)` 内建（GCC/Clang/MSVC 均有）；
* `alignas(n)` → `__attribute__((aligned(n)))`（GCC/Clang）/ `__declspec(align(n))`（MSVC）；
* 统一封装在 `detail/platform.hpp`，**不直接散落**；
* 对齐值必须是 2 的幂。

### 7.14 `thread_local`

* 用 pthread key / Win32 TLS 实现（平台层，`detail/platform.hpp` 之后）；
* 仅支持**可析构对象**（注册析构器）；POD 可直接用 TLS 指针；
* 有运行开销（每线程一次查找）；
* 单线程/无平台后端 → 退化为普通全局变量（语义差异文档化）。

### 7.15 字面量族

| C++11/14 | C++98 写法 |
|---|---|
| `u8"x"`、`u"x"`、`U"x"` | `"x"`（编码不支持，文档化） |
| `R"(...)"` 原始字符串 | 手工转义 `"..."` |
| `1'000'000` | `1000000` |
| `0b1010` | `0xA` |
| `1s`、`"x"_s`（UDL） | `seconds(1)`、`std::string("x")` |
| `0x1p3`（十六进制浮点） | `8.0` |

### 7.16 其他 C++14 特性

| 特性 | 处置 |
|---|---|
| 泛型 lambda | 模板函数对象 |
| 变量模板 | `integral_constant::value` / 静态常量 |
| `_t` 别名 | `typename ...::type` |
| 数字分隔符 | 删除 |
| `std::integer_sequence` / `index_sequence` | 用本库 `utility/index_sequence`（纯模板实现可行） |
| `[[deprecated]]` / `[[nodiscard]]` | 删除（或 `__attribute__((deprecated))`，仅内部提示） |
| 动态数组 `new T[n]` 的尺寸推导 | 不适用 |
| 聚合初始化扩展（`Point p{1,2}`） | C++98 支持聚合初始化，但无 narrowing 检查 |

---

## 8. 编译期编程设施

| 设施 | 本库写法 |
|---|---|
| 类型列表算法 | `typelist` + 递归模板（`index_of`/`at`/`push_back`/`size` 等） |
| 条件选择 | `enable_if<B,T>::type` / `conditional<B,T,F>::type`（C++98 可用） |
| 标签分派 | `integral_constant` 类型的重载（`true_type`/`false_type`） |
| SFINAE | 返回类型/模板参数默认值中的 `typename enable_if<...>::type` |
| 编译期断言 | `CXX14_STATIC_ASSERT` |
| 整数序列 | `utility/index_sequence`（纯模板） |
| 类型推导辅助 | `result_of`（本库近似）/ `declval`（返回 `T&` 的未定义函数） |
| 检测成员/操作符 | `sizeof` + SFINAE 重载（C++98 常用技巧） |

---

## 9. 异常与 ABI

* **异常规格**：`noexcept` → `throw()`（按 GCC 原文）；不要新增 `throw()`（C++14 中无 `noexcept`
  的函数在 C++98 下也不该加 `throw()`）；
* **`exception_ptr` / `nested_exception`**：依赖 Itanium C++ ABI 的 `__cxa_*` 布局，
  必须在 `CXX14_HAS_ITANIUM_EH` 门控下提供；非 Itanium ABI（MSVC）不提供（诚实降级）；
* **ABI 自包含**：不允许 `#include <cxxabi.h>` / `<unwind.h>`；ABI 声明集中在
  `detail/exception/abi.hpp`；
* **`-fno-exceptions`**：所有 `try/catch/throw` 需要降级路径（或明确不支持该构建模式，
  文档化）。

---

## 10. 并发与平台层

| 特性宏 | 语义 | 覆盖方式 |
|---|---|---|
| `CXX14_HAS_ITANIUM_EH` | Itanium C++ 异常 ABI 可用性（`exception_ptr`/`current_exception` 等依赖） | `-D...=0/1` |
| `CXX14_RUNTIME_LOCK_POLICY` | 原子锁策略后端（lock/atomic 内建） | `-D...=...` |
| `CXX14_CHRONO_HAS_STEADY_CLOCK` | 是否存在单调时钟源；为 0 时 `steady_clock` **类型不存在**（不退化墙钟） | `-D...=0/1`（强行 =1 而无时钟源为明确 `#error`） |
| `CXX14_GTHREAD_SINGLE` | 单线程退化后端（不包含 pthread 系统头） | `-DCXX14_GTHREAD_SINGLE` |
| `CXX14_PLATFORM_NO_POSIX` | 强制走非 POSIX 退化分支（用于在 POSIX 机器上测退化路径） | `-D...` |
| `CXX14_FORCE_LOCK_BACKEND` | 强制锁池后端；此时**必须整体接管** smart_ptr 控制块的 `__atomic_*` token（混用两套同步会丢引用计数，历史缺陷记录） | `-D...` |




C++98 标准库**没有**任何线程/原子设施。所有并发接口（`thread`/`mutex`/
`condition_variable`/`future`/`atomic`/`shared_mutex`）都必须建立在平台 API 之上：

* **允许**：POSIX threads（`pthread_*`）、Win32（`CreateThread`/`SRWLOCK`/`CONDITION_VARIABLE`）、
  编译器原子内建（`__atomic_*` / `__sync_*`）；
* **禁止**：glibc/libstdc++ 专有设施（`__gthread_*` 直接引用、`_GLIBCXX_*` 宏、`<bits/atomicity.h>` 等）；
* **分层**：平台探测集中在 `detail/platform.hpp`（`CXX14_PLATFORM_POSIX/WINDOWS/HAS_PTHREAD/HAS_FUTEX/...`），
  线程原语集中在 `detail/concurrency/gthread.hpp`，其他头只调用这两层；
* **退化**：无 pthread/无 POSIX 平台必须可编译（单线程退化 + `CXX14_GTHREAD_SINGLE`）；
* **诚实**：平台无法提供的语义（如无单调时钟平台的 `steady_clock`、无 TLS 析构的
  `*_at_thread_exit`）→ 不提供，而不是近似。

---

## 11. 命名与代码风格

| 项 | 约定 |
|---|---|
| 命名空间 | 一律 `cxx14`（不污染全局、不定义 `std` 内名字） |
| 宏前缀 | 公开宏 `CXX14_*`；`ATOMIC_*` 等标准宏名保留；内部宏 `CXX14_DETAIL_*` |
| 内部头 | `cxx14/detail/**`，不承诺兼容 |
| 成员名 | 保留 GCC 原文 `_M_*` 命名（便于对照审计） |
| 参数名 | 保留 GCC 原文 `__x` 风格 |
| 文件头 | 写清来源（GCC 6.4 哪个头、C++14 分支）、改造点、已知边界 |
| 注释 | 中文说明 + 保留 GCC 英文原注释 |
| 缩进/换行 | 8 空格 Tab 展开、GNU 风格（与 GCC 原文一致） |

---

## 12. 红线（违反即打回）

1. 引入 `<bits/*>`、`<ext/*>`、`<tr1/*>`、`<cxxabi.h>`、`<unwind.h>`；
2. 使用 `_GLIBCXX_*`、`__gthread*`、`__gnu_cxx::*`、`_[...]` 内部符号；
3. 链接依赖 `__gnu_cxx` / `_GLIBCXX` 符号；
4. 伪装语义：提供 `initializer_list`/`constexpr` 求值/`nullptr_t` 类型/`char16_t`/弱内存序/
   `*_at_thread_exit` 等无法诚实兑现的接口（注：`detail/nullptr_obj.hpp` 的替身**对象**不是
   `nullptr_t` 类型，属内部实现细节，不构成公开接口，见 §7.1）；
5. 依赖 glibc 专有（而非 POSIX 标准）的接口；
6. 在公共头里直接写平台 API（必须经 `detail/platform.hpp`）；
7. 用 `#define` 宏伪造标准库类型（除内部移植辅助且严格 `#undef`）。
8. 实现/转发 C++14 及之后被废弃或移除的接口（见原则 P6 清单）。

---

## 13. 验证方法

| 检查 | 命令/位置 |
|---|---|
| **差分报告（生成）** | `python3 src/tools/gen_cxx14_diff.py --gcc-root src/third_party/gcc-6.4/include/c++/6 --out-txt /tmp/cxx14_diff_report.txt`（脚本**只产出原始差分报告**，不生成文档） |
| **差分/模拟文档（人工）** | 依据上述报告人工书写，按五域各一份：`docs/cxx14差分-0{1..5}-*.md`（差分 5 份）与 `docs/cxx14模拟-0{1..5}-*.md`（模拟 5 份） |
| 依赖面（扫描） | `src/tools/probe_std_deps.py`（S1–S12：include 分类 / 宏 / 链接 / 平台退化 / 特性退化 / 逐头自足 / 原子政策 / libc++ 交叉） |
| 逐头自足 | 同上 S11（每个 `.hpp` 单独 include 编译 0 警告） |
| 包含顺序 | `src/tools/probe/probe_include_order.py`（90 头两两/全序/重复包含/宏作用域，四编译器）。**受支持头序**：伞头 `<cxx14/cxx14.hpp>` 或 `smart_ptr` 先；`<memory>` 先于 `<smart_ptr>` 不受支持（ext_shim 兼容层与 `detail/memory/*` 是两套定义源，历史设计）；`detail/` 内部头不做单头组合承诺，`detail/ext_shim.hpp` 必须与 `detail/ext_shim_end.hpp` 成对使用 |
| 可移植性 | el6（GCC 4.4.7 / 9.1.1）、Windows MSYS2、libc++ 交叉 |
| 语义一致性 | 与 `std::` 的差分测试（C++14 编译器下对照） |
| 负向测试 | `src/tests/negative/`（不可提供的接口必须编译失败） |

**差分口径（生成脚本强制）**：
1. 以 `src/third_party/gcc-6.4/include/c++/6/` 为唯一事实来源，按 `#if __cplusplus ...`
   条件把每个声明折算成标准区间（98/11/14/17）；
2. **C++11 计入 C++14**：`min_std >= 11` 即属差分；
3. **C++17 及以后一律排除**（不计入清单，脚本内置断言防回归）；
4. 输出「C++14 相对 C++98 新增」「变更（同名两侧声明不同）」两部分，废弃项单列。
