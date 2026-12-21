# cxx14 1.1.5 functional 模块审计报告（noexcept / throw / 异常规范）

| 项 | 内容 |
|---|---|
| 版本 / 主题 | cxx14 1.1.5 / noexcept、`throw()`、异常规范 |
| 模块 | `functional`（含 `include/cxx14/detail/container/functional_hash.hpp` 的 `hash` 主模板与特化） |
| 集成状态 | 分支 `ver115/integration` @ `a947fd5f5`（1.1.5 审计基线 `84acc17ae`，修复与测试已合入集成） |
| 参考真值 | GCC 6.4.0 `third_party/gcc-6.4/include/c++/6/functional`（2239 行）、`bits/functional_hash.h`（257 行）、`bits/stl_function.h`（1130 行）；C++14 标准 [func.wrap.func.*]、[func.wrap.ref]、[func.memfn]、[func.bind]、[unord.hash] |
| 审计口径 | `docs/接口属性审查范围.md` §0–§9；P0/P1/B/C/P2 分级与四轨对照 |
| 探针 | `/home/honor/桌面/tmp/cxx14-115-probes/functional/`（`probe_noexcept.cpp`、`base_include/`、`probe_base.txt`、`probe_after.txt`、`probe_clang.txt`） |
| 验证 | C++98 严格档 `-std=c++98 -pedantic-errors -Wall -Wextra -Werror`；C++14 对拍 `-std=c++14`；全量 ctest g++ 13.3 / clang++ 18.1 各 `374/374` |
| 负向 | 本模块 20 条 `--filter functional`（g++/clang++）均 PASS；三模块负向合计 48 条 |

## 1. 结论摘要

| 类别 | 数量 | 结论 |
|---|---|---|
| P0 修复 | 6 类 / 100 处声明（4 个实现头 + 1 个注释头；宏展开后 110 个函数） | 全部落地；当前以 `CXX14_DETAIL_NOEXCEPT` 表达（C++98 展开 `throw()`，C++11+ 展开 `noexcept`），C++14 `noexcept(expr)` / `std::is_nothrow_*` 为真 |
| P1 | 0 | 无 |
| B 登记 | 6 条（B-1 条件 `noexcept`、B-2 C++98 右值载体、B-3 参考实现演进、B-4 refwrap 存储语义/`_Ref_manager`、B-5 hash C++11 类型、B-6 无规范对照与无约束重载） | 均在报告登记，未误加 `CXX14_DETAIL_NOEXCEPT` |
| C 沿用 | 1 类（既有 `nullptr_t` 家族，契约 #49 等） | 与 1.1.4 口径一致，未改 |
| P2 | 3 条（契约缺 `operator=(reference_wrapper<F>)` 行、契约 #19/#39 描述、`_Ref_manager` 死代码） | 已记录，建议后续收口 |
| 探针对拍 | 84 行；基线 `84acc17ae` **52 DIFF** → 修复后 **11 DIFF**（41 行翻转）→ 集成复测 **9 DIFF** | 集成后 75 行与 GCC 6.4/C++14 一致；**0 假阳性**（无 `cxx14=true` 行）；残余 9 行 = B-1 3 + B-2 2 + B-3 3 + C 1 |
| 测试面 | unit 14 TU / 111 TEST；regression 4 TU / 13 TEST；cxx14 4 TU / 20 TEST；negative 20 条 | 本模块 ctest 标签 **22/22 passed**；全量集成 ctest **374/374**（g++/clang++）；负向 20/20 |
| 回归 | 1.1.4 已修的 function / reference_wrapper / mem_fn 语义无回退 | unit + regression + cxx14 全部通过 |

## 2. 库侧变更文件

| 文件 | 内容（当前集成树行号） |
|---|---|
| `include/cxx14/functional/function.hpp` | 9 档 `function<_Res(...)>` 的默认构造、tag 构造/赋值、成员 `swap`、safe-bool 转换、`target_type`、`target`/`target() const`（64 处）补 `CXX14_DETAIL_NOEXCEPT`；新增 9 个 `operator=(reference_wrapper<_Functor>)` 专用重载（无约束、`CXX14_DETAIL_NOEXCEPT`，9 处）；非成员 `swap` 补（1 处，`function.hpp:5666`）；`bad_function_call` 既有 2 处保持（`:102` 析构、`:105` `what()`）。代码中 `CXX14_DETAIL_NOEXCEPT` 84 处（另 21 处注释说明）。 |
| `include/cxx14/functional/reference_wrapper.hpp` | 模板左值构造（`:308`）、转换构造（`:325`）、`operator _Tp&() const`（`:342`）、`get() const`（`:345`）、`ref`/`cref` 四重载（`:405/:412/:420/:428`）共 8 处补宏；`operator()` 族（`:353–400`）保持无规范。 |
| `include/cxx14/functional/mem_fn.hpp` | `_Mem_fn_base` 成员函数/成员数据构造（`:1260/:1746`）、`_Mem_fn` 构造（`:1798`）、`mem_fn`（`:1818`）共 4 处补宏；`operator()` 族保持无规范。 |
| `include/cxx14/detail/container/functional_hash.hpp` | 主模板（枚举/整数，`:171`）、`hash<_Tp*>`（`:190`）、`CXX14_DETAIL_CONTAINER_TRIVIAL_HASH` 宏（`:203`，展开 11 个整型特化）、`hash<float>`（`:228`）、`hash<double>`（`:239`）、`hash<long double>`（`:250`）共 6 条声明补宏（宏展开 16 个 `operator()`）；`_Hash_impl`/`_Fnv_hash_impl` 保持无规范。 |
| `include/cxx14/functional/function_objects.hpp` | 仅注释（`:168–172`）：透明 `<void>` 条件 `noexcept` 登记 B-1、非透明函数对象与 GCC 6.4 一致不标、不可为条件面误加 `CXX14_DETAIL_NOEXCEPT`。**未改任何声明**。 |

`CXX14_DETAIL_NOEXCEPT` 定义于 `include/cxx14/detail/platform/compiler/noexcept_spec.hpp:25/27`：`C++11+` 为 `noexcept`，C++98 为 `throw()`；本模块所有无条件 `noexcept` 站点均经该宏表达，无裸 `noexcept`/`throw()` 字面量。

## 3. P0 修复清单

**判定口径**：P0 = GCC 6.4 / C++14 规定某实体为无条件 `noexcept`（C++98 载体等价写法为 `throw()`）而本实现缺失，使 `noexcept(expr)` / `std::is_nothrow_*` 可观察为 `false`；或 `throw()` 内会调用用户可抛代码 / 分配而误标。本模块统一用 `CXX14_DETAIL_NOEXCEPT`。

### P0-1 `function` 九档无条件 noexcept 面（64 处）

GCC 6.4 依据：默认构造 `functional:1861`、`function(nullptr_t) noexcept` 1868、move 构造 1888、move 赋值 1947、`operator=(reference_wrapper)` 1999、`swap` 2014、`operator bool` 2042、`target_type` 2068、`target()`/`const target()` 2079/2082、非成员 `swap` 2231。C++14 标准 [func.wrap.func.con]/[func.wrap.func.mod]/[func.wrap.func.targ]/[func.wrap.func.ops] 均为无条件 `noexcept`。

| 元数 | 默认构造 | tag 构造 | tag 赋值 | 成员 `swap` | `target_type` | `target()` / `target() const` | safe-bool（P0-2） | `operator=(refwrap)`（P0-3） |
|---|---|---|---|---|---|---|---|---|
| 0 | 2888 | 2898 | 2938 | 2976 | 3010 | 3021 / 3032 | 2997 | 2957 |
| 1 | 3097 | 3107 | 3147 | 3185 | 3219 | 3230 / 3241 | 3206 | 3166 |
| 2 | 3306 | 3316 | 3356 | 3394 | 3428 | 3439 / 3450 | 3415 | 3375 |
| 3 | 3515 | 3525 | 3565 | 3603 | 3637 | 3648 / 3659 | 3624 | 3584 |
| 4 | 3724 | 3734 | 3774 | 3812 | 3846 | 3857 / 3868 | 3833 | 3793 |
| 5 | 3933 | 3943 | 3983 | 4021 | 4055 | 4066 / 4077 | 4042 | 4002 |
| 6 | 4142 | 4152 | 4192 | 4230 | 4264 | 4275 / 4286 | 4251 | 4211 |
| 7 | 4351 | 4361 | 4401 | 4439 | 4473 | 4484 / 4495 | 4460 | 4420 |
| 8 | 4560 | 4570 | 4610 | 4648 | 4682 | 4693 / 4704 | 4669 | 4629 |

非成员 `swap(function<_Signature>&, function<_Signature>&)`：`function.hpp:5666`。P0-1 计 9×(默认 + tag 构造 + tag 赋值 + 成员 swap + target_type + target×2)=63，加非成员 swap 1 = **64 处**。

**安全性（宏展开为 `throw()` 内不误调用户代码）**：
- 默认构造：`_Function_base()` 值初始化 `_Any_data`（POD 联合）并置 `_M_manager = 0`，无用户代码；空 `function` 的 `_M_invoker = 0`。
- tag 构造/赋值：C++98 无 `&&` 重载，tag 是 `function(function&&) noexcept` / `operator=(function&&) noexcept` 的载体。tag 构造复制 `_Any_data` 与两个函数指针并置空源；tag 赋值 `function(__f).swap(*this)`，临时对象析构旧目标发生在 `throw()` 内，与 GCC 6.4 move 赋值 `function(std::move(__x)).swap(*this) noexcept` 的析构位置一致（C++14 析构默认 noexcept；用户声明 `noexcept(false)` 的析构按契约 terminate；C++98 载体下同样要求用户析构不抛，见 B-2/B-4）。
- `swap`：只交换 `_Any_data`、`_M_manager`、`_M_invoker`，不调用户代码。
- `target_type()`：空返 `typeid(void)`，否则经 manager 的 `__get_type_info` 取 `&typeid(F)`（`_Base_manager` 静态存储）；不调用户代码；RTTI 关闭时该区段被 `#if CXX14_HAS_RTTI` 排除。
- `target<T>()`：先比较 `target_type() != typeid(_Tp)`，再经 manager `__get_functor_ptr` 只读指针；不调用户代码。

### P0-2 `function` safe-bool 转换（9 处）

`operator _Bool_type() const CXX14_DETAIL_NOEXCEPT`（行号见上表 safe-bool 列）。返回 `&function::_Bool_dummy` 或空成员指针，无用户代码；GCC 6.4:2042 `operator bool() const noexcept`，C++14 [func.wrap.func.ops]。

修复后探针：`static_cast<bool>(function&)`、`f == 0`、`f != 0`、`f == nullptr`、`f != nullptr` 的 `noexcept` 全为 true；`f == 0`/`!= 0` 为内建成员指针比较（不调用户代码）。

### P0-3 新增 `operator=(reference_wrapper<_Functor>)` 专用重载（9 处）

GCC 6.4 `functional:1999` 声明 `template<typename _Functor> function& operator=(reference_wrapper<_Functor>) noexcept`（无约束）；C++14 标准 [func.wrap.func.con] 要求该重载并带约束。1.1.4 前本实现只有模板 `operator=(const _Functor&)`，导致 `is_nothrow_assignable<function<...>&, reference_wrapper<...>&>` 为 false、`noexcept(f = ref(...))` 为 false。

实现（9 档各一，行号见上表）：

```cpp
template <typename _Functor>
function&
operator=(reference_wrapper<_Functor> __f) CXX14_DETAIL_NOEXCEPT
{
  function(__f).swap(*this);
  return *this;
}
```

依据：GCC 6.4 同形（无约束）；探针两行 `nothrow_assignable<function<int(C&)>&, refwrap<int>&>`、`nothrow_assignable<function<int()>&, refwrap<Nullary>>` 翻转 false→true；`function<int()>& = ref(nullary)` 表达式 `noexcept` 为 true。约束差异与内部堆分配/旧目标析构风险登记于 B-4、B-6；负向用例锁定非法调用仍为硬错（不静默落入错误重载）。

### P0-4 `reference_wrapper` 与 `ref`/`cref`（8 处）

| 实体 | 行号 | GCC 6.4 依据 | 安全性 |
|---|---|---|---|
| 模板左值构造 `reference_wrapper(_Up&)` | 308 | 443 `noexcept` | `_Refwrap_addressof::get` 调 `cxx14::addressof` / 取函数地址，不调用户 `operator&` |
| 转换构造 `reference_wrapper(const reference_wrapper<_Up>&)` | 325 | C++14 [func.wrap.ref] noexcept；GCC 隐式可达 | 只做指针转换 + `__other.get()` |
| `operator _Tp&() const` | 342 | 454 `noexcept` | 解引用指针 |
| `get() const` | 345 | 458 `noexcept` | 解引用指针 |
| `ref(_Tp&)` | 405 | 473 `noexcept` | 包装地址 |
| `cref(const _Tp&)` | 412 | 479 `noexcept` | 包装地址 |
| `ref(reference_wrapper<_Tp>)` | 420 | 491 `noexcept` | 转发已有包装 |
| `cref(reference_wrapper<_Tp>)` | 428 | 497 `noexcept` | 转发已有包装 |

`operator()` 家族（`:353–400` 区域，适用于 0..8 元 / const 目标）**保持无规范**：GCC 6.4 `functional:465-471` 无 noexcept，调用用户函数可抛；隐式复制构造/赋值本就 `is_nothrow` true（探针 `reference_wrapper<int>` 四 trait 1/1），无需显式声明。

### P0-5 `mem_fn` 构造面（4 处）

| 实体 | 行号 | GCC 6.4 依据 |
|---|---|---|
| `_Mem_fn_base(_MemFunPtr) CXX14_DETAIL_NOEXCEPT` | 1260 | 596 `noexcept` |
| `_Mem_fn_base(_MemObjPtr) CXX14_DETAIL_NOEXCEPT` | 1746 | 621 `noexcept` |
| `_Mem_fn<_Res _Class::*>(_Res _Class::*) CXX14_DETAIL_NOEXCEPT` | 1798 | 构造链（596/621） |
| `mem_fn(_Tp _Class::*) CXX14_DETAIL_NOEXCEPT` | 1818 | 647 `noexcept` |

修复后：`noexcept(mem_fn(&C::f))`、`noexcept(mem_fn(&C::data))`、`_Mem_fn` 构造表达式为 true；trait `nothrow_constructible<_Mem_fn, pmf>` 翻转 false→true。`_Mem_fn_base::operator()` / `_Mem_fn::operator()` 保持无规范（GCC 6.4 条件 noexcept 且 6.4 的 `__invoke` 无 noexcept，实际值为 false；B-1）。

### P0-6 `hash` 主模板与特化（6 条声明 / 宏展开 16 个 `operator()`）

| 实体 | 行号 | GCC 6.4 依据 |
|---|---|---|
| `__hash_primary<_Tp, true>`（枚举/整数主路径）`operator()` | 171 | `bits/functional_hash.h:75 noexcept` |
| `hash<_Tp*>::operator()` | 190 | `bits/functional_hash.h:93 noexcept` |
| `CXX14_DETAIL_CONTAINER_TRIVIAL_HASH(_Tp)` 宏（展开 bool/char/signed char/unsigned char/wchar_t/short/unsigned short/int/unsigned int/long/unsigned long 共 11 个） | 203 | `bits/functional_hash.h:103 noexcept` |
| `hash<float>::operator()` | 228 | `bits/functional_hash.h:212 noexcept` |
| `hash<double>::operator()` | 239 | `bits/functional_hash.h:224 noexcept` |
| `hash<long double>::operator()` | 250 | `bits/functional_hash.h:237 noexcept` |

修复后探针翻转 13 行：`hash<int>`、`hash<bool>`、`hash<char>`、`hash<wchar_t>`、`hash<long>`、`hash<unsigned long>`、`hash<long long>`（C++14 档走整型主路径）、`hash<int*>`、`hash<const void*>`、`hash<float>`、`hash<double>`、`hash<long double>`、`hash<E>`；trait `hash<int>` / `hash<double>` 全 1/1。`_Hash_impl::hash` / `_Fnv_hash_impl::hash` 未加规范（GCC 6.4 亦无 noexcept；属 detail 实现，不对外承诺）。`hash<string>`/`hash<wstring>` 见 §9 X-2。

## 4. 审计范围与方法

**覆盖的公开 API**：

- `function`：默认构造、copy 构造/赋值、tag 构造/赋值（C++98 右值载体）、指针构造、模板构造/赋值、析构、`swap`（成员/非成员）、safe-bool、`operator()`、`target_type`、`target<T>`、空指针比较（`==0`/`!=0`/`==nullptr`/`!=nullptr`）、`operator=(reference_wrapper)`。
- `reference_wrapper`：构造族（模板左值、转换、拷贝、私有 const 构造）、`get`、`operator _Tp&`、`operator()` 全族；`ref`/`cref` 四重载。
- `mem_fn`：`_Mem_fn`、`_Mem_fn_base`（成员函数/数据指针）、`mem_fn` 工厂、`operator()` 全族。
- `invoke`（`__invoke` 及公开 `invoke`）、`bind`（`_Bind`/`_Bind_result`/`bind`）。
- `function_objects`：`cxx14::less<T>` 主模板、`less<void>`、透明 `<void>` 特化（greater/equal_to/not_equal_to/less_equal/greater_equal/logical_and/logical_or/logical_not），以及非透明函数对象（`detail/container/functional.hpp`）。
- `result_of`、`bad_function_call`。
- `hash`：主模板（枚举/整数）、指针、trivial 11 类型、float/double/long double；并抽查跨模块特化（string/wstring、bitset、shared_ptr、shared_ptr_base、unique_ptr、type_index、thread::id、vector<bool>）。

**方法**：

1. 对 GCC 6.4 源码逐行提取 `noexcept`/`throw()` 位置，对每个公开声明判定“参考实现有/无 noexcept”。
2. 核对 C++14 标准条款（无条件 `noexcept` 的 API 面；条件 `noexcept(noexcept(expr))` 的 C++98 可表达性）。
3. C++14 对拍探针 `probe_noexcept.cpp`（84 行）：同一表达式分别对 `std::` 与 `cxx14::` 取 `noexcept(...)` / `std::is_nothrow_*` / 运行期异常穿透计数；`-std=c++14 -I <include>`。基线红探针用 `git archive 84acc17ae include` 生成 `base_include/` 编译。
4. 严格档编译：g++/clang++ `-std=c++98 -Wall -Wextra -pedantic-errors` 编译聚合头（`functional.hpp` + `container.hpp` + `type_traits.hpp`）。

**真实性**：探针每行同时输出 std 与 cxx14 值；DIFF 方向要求全为 `std=true, cxx14=false`。修复后 `grep DIFF` 11 行，其中 `cxx14=true` 的行数为 0（无假阳性）；基线中 std=false 的行修复后仍为 false（未把本应可抛的实体误标 `CXX14_DETAIL_NOEXCEPT`，如 `function` 拷贝/模板构造、非透明 `less<int>`、`less<ThrowingLess>`、`reference_wrapper::operator()`、`mem_fn` 调用、`invoke`/`bind` 调用）。1.1.4 既有语义保持。

## 5. 探针对拍结果（84 行）

- 基线（`84acc17ae`）：`grep -c DIFF probe_base.txt` = **52**。
- 修复后（功能分支）：`grep -c DIFF probe_after.txt` = **11**；`probe_clang.txt` 与 `probe_after.txt` 逐字节一致（11）。
- 翻转 false→true：**41 行**：
  - function 11：`function<int()>()`、`function::swap`、`swap(function&,function&)`、`static_cast<bool>(function&)`、`function& == nullptr`、`function& != nullptr`、`function& == 0`、`function::target_type()`、`function::target<int(*)()>()`、`function const::target<int(*)()>()`、`function<int()>& = ref(nullary)`；
  - `reference_wrapper` 9：`ref(x)`、`cref(x)`、`ref(rw)`、`cref(rw)`、`reference_wrapper<int>(x)`、`reference_wrapper<const int>(x)`、`reference_wrapper<const int>(rw)`、`rw.get()`、`static_cast<int&>(rw)`；
  - `mem_fn` 4：`mem_fn(&C::f)`、`mem_fn(&C::data)`、`_Mem_fn ctor (pmf)`、`_Mem_fn ctor (pmd)`；
  - `hash` 13：`hash<int>`、`hash<bool>`、`hash<char>`、`hash<wchar_t>`、`hash<long>`、`hash<unsigned long>`、`hash<long long>`、`hash<int*>`、`hash<const void*>`、`hash<float>`、`hash<double>`、`hash<long double>`、`hash<E>`；
  - traits 4：`nothrow_constructible<_Mem_fn, pmf>`、`nothrow_constructible<rw<const int>, rw<int>&>`、`nothrow_assignable<function<int(C&)>&, refwrap<int>&>`、`nothrow_assignable<function<int()>&, refwrap<Nullary>>`。
- 审计时残余 11 行（全部 `std=true, cxx14=false`；功能分支状态），按最终归属：

| 表达式 / trait | GCC 6.4 参考 | 分级 / 最终状态 |
|---|---|---|
| `function<int()>(nullptr)` | `functional:1868`（C++11 `nullptr_t` 构造；C++98 载体无 `nullptr_t`，契约 #49） | C（既有不提供）；集成后仍 DIFF |
| `function<int()>(gfun)` | `functional:1906` 模板构造无 noexcept；GCC 6.4 无专用函数指针构造 | B-3（参考实现演进）；仍 DIFF |
| `function<int(C&)>(&C::f)` | 同上（模板构造 1906） | B-3；仍 DIFF |
| `function<int()>(ref(nullary))` | `functional:1906` 模板构造无 noexcept（经 `_Ref_manager` 存指针） | B-3；仍 DIFF |
| `function<int()>(move rvalue)` | 6.4 move 构造 1888 noexcept；C++98 以 `tag<function>` 载体承接 | B-2；**集成后仍 DIFF**（探针表达式是直接 `function&&` 实参 `CD<CF&&>()`，C++98 类无 `&&` 重载 → 选中 copy 构造；`cxx14::move(f)` tag 路线为 true，见 §6 B-2） |
| `function::operator=(move)` | 6.4 move 赋值 1947 noexcept；C++98 tag 赋值 | B-2；**集成后仍 DIFF**（直接 `function&&` 实参 → 模板 `operator=(const _Functor&)` 约束失败后回退 copy 赋值；tag 路线 true） |
| `mem_fn(&C::data)(c)` | 6.4 `functional:626` 条件 `noexcept(noexcept(__invoke(...)))`，而 `__invoke` 242–245 无 noexcept ⇒ 6.4 实际 false | B-1（参考实现演进）；仍 DIFF |
| `hash<string>()(s)` | 6.4 `bits/basic_string.h:5657-5662` noexcept | 跨模块 `string_hash.hpp:79`；**X-2 已修 → 集成后不再 DIFF** |
| `hash<wstring>()(s)` | 6.4 `bits/basic_string.h:5672-5678` noexcept | 跨模块 `string_hash.hpp:100`；**X-2 已修 → 集成后不再 DIFF** |
| `greater<void>()(1,2)` | 6.4 `bits/stl_function.h:442-450` 条件 noexcept | B-1；仍 DIFF |
| `less<void>()(1,2)` | 6.4 `bits/stl_function.h:457-465` 条件 noexcept | B-1；仍 DIFF |

**集成复测（HEAD `a947fd5f5`）**：`g++ -std=c++14 -I include probe_noexcept.cpp` → `grep -c DIFF` = **9**（无 `cxx14=true` 行）：B-1 3 行（`mem_fn(&C::data)(c)`、`greater<void>`、`less<void>`）、B-2 2 行（直接 `function&&` 构造/赋值）、B-3 3 行（`gfun`、`&C::f`、`ref(nullary)`）、C 1 行（`nullptr`）。X-2 的 `hash<string>`/`hash<wstring>` 2 行随 `string_hash.hpp` 修复闭合；X-1 的 move/forward/tag 载体修复使 `cxx14::move(f)` 路线与 `move`/`forward` 表达式不再 DIFF，但上表两行直接 rvalue 探针行属 B-2，不随 X-1 关闭。

**Trait 行**（`std/cxx14`）：`function<int()>` def:1/1、copyC:0/0、copyA:0/0、**moveC:1/0、moveA:1/0**（B-2）；`reference_wrapper<int>` def:0/0、copyC:1/1、copyA:1/1、moveC:1/1、moveA:1/1；`hash<int>` / `hash<double>` 全 1/1；`_Mem_fn<int(C::*)()>` def:0/0、copyC:1/1、copyA:1/1、moveC:1/1、moveA:1/1；`nothrow_constructible<rw<const int>, rw<int>&>` 1/1；`cxx14 tag move ctor/assign: 1/1`。

**运行期行**：`runtime caught count = 6 (expect 6)`——`function` 调抛异常用户函数、`reference_wrapper` 调抛异常目标、`invoke`、`bind`、非透明 `less<ThrowingLess>` 异常穿透均按预期捕获；`mem_fn(&C::f)(c)` 抛错亦正确穿透（该表达按 GCC 6.4 无 noexcept 承诺）。对应测试 `tests/unit/functional/noexcept_runtime_test.cpp` 的 `UserCallExceptionPropagation`。

## 6. B / C 登记

- **B-1 条件 noexcept（C++14 `noexcept(noexcept(expr))`）**：GCC 6.4 对透明 `<void>` 函数对象（算术 230–311、比较 412–493、逻辑 555–591、位运算 654–704）与 `_Mem_fn_base::operator()`（601/626）声明条件 noexcept；C++98 无 `noexcept(expr)` 运算符，无法表达。本实现透明 `<void>` 特化（`function_objects.hpp`）与 `mem_fn` `operator()` 族保留无规范；非透明 `less<T>` 等（`detail/container/functional.hpp`）在 GCC 6.4 亦无 noexcept，保持无规范。探针显示 `greater<void>`/`less<void>`/`mem_fn(&C::data)(c)` 为残余 DIFF；`less<int>`/`less<ThrowingLess>`/`mem_fn(&C::f)(c)`/`refwrap::operator()`/`invoke`/`bind` 两边均 false，未误标。**不可**为追求对拍而在这些调用面加 `CXX14_DETAIL_NOEXCEPT`（用户 `operator<`/`operator()` 可抛，会 terminate）。
- **B-2 C++98 右值载体 / move 语义**：C++98 头文件无 `&&`，`function(function&&) noexcept`、`operator=(function&&) noexcept` 不能声明；以 `function(const cxx14::tag<function>&) CXX14_DETAIL_NOEXCEPT` / `operator=(const cxx14::tag<function>&) CXX14_DETAIL_NOEXCEPT` 承载。
  - 集成后 `move` 模块 `tag<T>`/`move`/`forward` 链已 `CXX14_DETAIL_NOEXCEPT`（`move.hpp:441/459/469/726/747/756/764/876/898/904/910/916/922/928`；X-1 关闭）：`noexcept(function(cxx14::move(f)))`、`noexcept(f = cxx14::move(f2))`、`is_nothrow_constructible<function<...>, tag<function<...>>>` 与 `is_nothrow_assignable<function<...>&, const tag<function<...>>&>` 均为 true（`static_assert` + 探针复核）。
  - 但 `std::is_nothrow_move_constructible<function<...>>` / `is_nothrow_move_assignable` 仍为 false：C++14 trait 按 `function(function&&)` / `operator=(function&&)` 判定，本类无 `&&` 重载 → 分别落到 copy 构造与模板 `operator=(const _Functor&)` 失配后的 copy 赋值；直接 rvalue 表达式 `noexcept(function<int()>(std::declval<function<int()>&&>()))`、`noexcept(std::declval<function<int()>&>() = std::declval<function<int()>&&>())` 为 false（探针两行仍 DIFF）。经 `tag` 载体的调用点（`cxx14::move(f)`）为 true；`function(cxx14::move(f))` 与 GCC 6.4 move 构造语义等价（接管旧值、源为空）。
- **B-3 参考实现演进 / 条件 noexcept 模板构造**：GCC 6.4 的 `function(_Functor)` 模板构造（`functional:1906`）与函数指针构造无 noexcept；本实现一致，模板构造/赋值保持无规范。下游 libstdc++ 版本对模板构造增加条件 `noexcept(_S_nothrow_init)`，产生 3 行参考实现 std 侧 `std=true` 残余；C++14 标准该项为条件 noexcept，C++98 不可表达，不追随、不误加无条件宏。
- **B-4 reference_wrapper 存储语义、`_Ref_manager` 死代码与既有 1.1.4 语义**：
  - `function.hpp:2780` 定义 `_Ref_manager` 但**未被使用**；9 个 `reference_wrapper` handler（`:5034` 起）继承 `_Base_manager<reference_wrapper<_Functor>>`，`_Local_storage = false_type`，构造时 `new reference_wrapper<F>`（堆分配），target_type 报 `typeid(reference_wrapper<F>)`。
  - GCC 6.4 handler（`functional:1737–1779`）继承 `_Ref_manager<_Functor>`（`1651–1690`）：内联存 `F*`（`_M_init_functor` → `addressof(__f.get())`），无分配，target_type 报 `typeid(_Functor)`（= F）。
  - 契约 #19/#39 将「target_type 报 wrapper 类型」称为 "known B1 semantic（GCC 6.4 行为）"，与 GCC 6.4 源码不符；但该语义被 1.1.4 回归测试锁定，本轮按规则不回退、不改语义（仅如实注释），登记为 B/后续收口项。
  - 据此，`operator=(reference_wrapper<F>)` 与 tag 赋值/成员 swap 的无条件声明与 GCC 6.4 一致，但本实现 `function(__f)` 内部有堆分配：`bad_alloc` 发生在 `CXX14_DETAIL_NOEXCEPT` 内将 terminate（GCC 6.4 无分配）。旧目标析构在 noexcept 内执行：C++14 默认 noexcept 析构、声明 `noexcept(false)` 用户析构按契约 terminate；C++98 载体要求用户析构不抛。C++98 高约束场景（如 `function<int()>` 从 `ref(Nullary)` 赋值）行为与 GCC 6.4 相同。
- **B-5 `hash` 的 C++11 类型覆盖**：`char16_t`/`char32_t`/`__int128` 无特化（`functional_hash.hpp` 头注释既有限定；C++98 `-pedantic` 头不可引用这些类型）。`long long`/`unsigned long long` 在 C++14 档经整型主路径 `__hash_primary<integral>` 得到 true；在严格 C++98 档它们不是标准类型、不承诺。`hash<string>`/`wstring` 归 `string_hash.hpp`（X-2）。
- **B-6 保持无规范（与 GCC 6.4 一致）的实体与无约束重载**：
  - `function`：copy 构造/赋值、模板构造/赋值、`operator()`、指针构造、析构（无显式规范；C++14 下析构隐式 noexcept(true)，GCC 6.4 亦无显式 noexcept）；`reference_wrapper::operator()`；`mem_fn` `operator()` 族；`invoke`/`bind` 调用面；`_Hash_impl` 内部函数。测试 `FunctionNonNoexceptControls` 等锁定这些实体在 C++14 档不得为 nothrow。
  - `operator=(reference_wrapper<F>)` 在 GCC 6.4 无约束（C++14 标准有约束）；本实现按 GCC 6.4 无约束，负向用例验证非法实参仍在重载解析处硬错（不会误走模板 `operator=(const _Functor&)` 静默成功）。后续若对齐 C++14 约束需另行评估，属 B。
  - `bad_function_call::~bad_function_call()` / `what()` 既有（`function.hpp:102/105`），与 GCC 6.4:1430/1432 一致，本轮未改。

**C 类沿用**：`function(nullptr_t)`、`operator=(nullptr_t)`、与 `nullptr` 比较等 `nullptr_t` 家族在 C++98 载体不提供（契约 #49 C 已登记）；探针 `function<int()>(nullptr)` 残余一行属此类，保持不变。C++14 档 `f == nullptr` 经 safe-bool 转换可用（探针为 true）。

## 7. 测试面与异常规范口径

**测试面（最终状态）**：

| 目录 | 规模 | 说明 |
|---|---|---|
| `tests/unit/functional/` | 14 TU / 111 TEST | 含 1.1.5 新增 `noexcept_runtime_test.cpp`（311 行 / 6 TEST / 78 EXPECT）；C++98 严格档，只做本库契约直接断言，断言行不含 `std::`（`std::` 仅作输入数据或类型别名） |
| `tests/regression/functional/` | 4 TU / 13 TEST | 1.1.4/1.1.5 回归（含 `hunt_ex_a5_mem_fn_sfinae_test.cpp`、`hunt_r1_c6_01..03`） |
| `tests/cxx14/functional/` | 4 TU / 20 TEST | C++14 模式（`-std=c++14`）std 对拍：`functional_cxx14_a_review_test.cpp`（7 TEST）、`functional_noexcept_test.cpp`（8 TEST / 412 行 / 138 EXPECT）、`functional_cxx14_trait_parity_test.cpp`（2 TEST / 158 行 / 19 static_assert）、`functional_cxx14_lvalue_ref_result_test.cpp`（3 TEST / 207 行） |
| `tests/negative/functional/` | 20 条 | 含 1.1.5 新增 2 条 `refwrap` 赋值非可调用/元数错误；其余既有用例 |

- **零平台/编译器内容**：测试源码无平台/编译器/标准库实现宏，无 `#if/#ifdef/#elif`（除 include guard），无 `GTEST_SKIP`/`DISABLED_`/条件断言/提前 return/弱化宏；所有机器运行同一断言集。
- **std 对拍统一 C++14**：`tests/cxx14/functional/` 用 `-std=c++14` 编译，对 `noexcept`/`std::is_nothrow_*`/透明与非透明函数对象/`hash` 等逐项与 `std::` 对拍；C++98 测试不出现 std 对拍断言。
- **标准强制项**：无条件 `noexcept` 面严格对拍（`noexcept(cxx14::expr) == noexcept(std::expr) == true`）或直接断言；不得为 nothrow 的实体（copy/模板构造/`operator()`/条件面）以负向对照锁定。
- **标准未规定项**：透明 `<void>`/`mem_fn` 调用面的条件 noexcept 登记 B-1（不做无条件断言）；`function(nullptr_t)` 家族登记 C。
- **1.1.4 修复保持**：`function` safe-bool/显式构造、`reference_wrapper` 隐式转换构造、`mem_fn` SFINAE 等语义由既有 unit/regression/cxx14 测试覆盖。

**新增/补强测试内容摘要**：

- `tests/unit/functional/noexcept_runtime_test.cpp`（6 TEST）：`FunctionOpsAndInvariants`、`FunctionRefWrapperAssignment`、`ReferenceWrapperOps`、`MemFnOps`、`HashOps`、`UserCallExceptionPropagation`（用户可抛函数对象经 `function::operator()`、`invoke`、`bind`、非透明 `less<ThrowingLess>` 传播，`EXPECT_THROW(..., int)`）。
- `tests/cxx14/functional/functional_noexcept_test.cpp`（8 TEST）：`FunctionUnconditionalNoexcept`、`FunctionNonNoexceptControls`、`FunctionRefWrapperAssignment`、`ReferenceWrapperNoexcept`、`MemFnNoexcept`、`HashNoexcept`、`FunctionObjectsNoexceptControls`、`ThrowingCallablesPropagate`。
- `tests/cxx14/functional/functional_cxx14_trait_parity_test.cpp`（2 TEST）：`ClassTraitsMatchStd`（bind 结果/tag 载体、mem_fn、refwrap、function 构造/拷贝 trait 与 std 对拍）、`StringHashNoexceptMatchesStd`（`hash<std::string>`/`hash<std::wstring>` noexcept 与 `std::hash` 对拍，锁定 X-2）。
- `tests/cxx14/functional/functional_cxx14_lvalue_ref_result_test.cpp`（3 TEST）：0~8 元返回 `int&` 的 `function` 构造/调用结果引用身份、`mem_fn` 目标、const 引用/按值语义回归。
- 负向 `tests/negative/functional/neg_functional_function_refwrap_assign_noncallable.cpp`、`neg_functional_function_refwrap_assign_wrong_arity.cpp`：`f = ref(noncallable)` / 元数不匹配必须编译失败（NEG-LINE 锁报错行）。

## 8. 验证证据

```sh
# 1) 全量集成 ctest（g++ 与 clang++ 各一次，O2 构建）
ctest --test-dir /home/honor/桌面/tmp/cxx14-final-builds/build-gcc-O2  -j2 --output-on-failure
ctest --test-dir /home/honor/桌面/tmp/cxx14-final-builds/build-clang-O2 -j2 --output-on-failure
# 结果（两份日志 gcc-O2-ctest2.log / clang-O2-ctest2.log）：
#   100% tests passed, 0 tests failed out of 374
#   cxx14_module_functional = 22 tests；cxx14_std14 = 46 tests
# 本模块标签：unit 14 + regression 4 + cxx14 4 = 22/22

# 2) 负向（本模块）
python3 tools/run_negative_tests.py --repo . --cxx g++     --filter functional --jobs 2
python3 tools/run_negative_tests.py --repo . --cxx clang++ --filter functional --jobs 2
# 结果：20 项，FAIL 0（含 1.1.5 新增 2 条）

# 3) C++98 严格档（聚合头）
printf '#include <cxx14/functional/functional.hpp>\n#include <cxx14/container/container.hpp>\n#include <cxx14/type_traits/type_traits.hpp>\nint main(){return 0;}\n' > /tmp/strict_functional.cpp
g++     -std=c++98 -Wall -Wextra -pedantic-errors -I include -c /tmp/strict_functional.cpp -o /tmp/strict_functional.o
clang++ -std=c++98 -Wall -Wextra -pedantic-errors -I include -c /tmp/strict_functional.cpp -o /tmp/strict_functional.o
# 结果：两条 EXIT=0，0 警告

# 4) 对拍探针（基线 vs 修复后 vs clang）
cd /home/honor/桌面/tmp/cxx14-115-probes/functional
g++ -std=c++14 -I base_include probe_noexcept.cpp -o probe_base && ./probe_base > probe_base.txt
g++ -std=c++14 -I /home/honor/桌面/tmp/cxx14-115-worktrees/functional/include probe_noexcept.cpp -o probe_after && ./probe_after > probe_after.txt
clang++ -std=c++14 -I /home/honor/桌面/tmp/cxx14-115-worktrees/functional/include probe_noexcept.cpp -o probe_clang && ./probe_clang > probe_clang.txt
grep -c DIFF probe_base.txt probe_after.txt probe_clang.txt
# 结果：base=52，after=11，clang=11；diff probe_after.txt probe_clang.txt 无差异
grep DIFF probe_after.txt | grep -c 'cxx14=true'   # 0（无假阳性）

# 5) 集成树复测（HEAD a947fd5f5）
cd /home/honor/桌面/tmp/cxx14-115-probes/functional
g++ -std=c++14 -I /home/honor/桌面/code/cxx14-on-cxx98/include probe_noexcept.cpp -o /tmp/probe_int && /tmp/probe_int | grep DIFF
# 结果：9 行（B-1 3 + B-2 2 + B-3 3 + C 1；无 cxx14=true 行）
```

- 测试侧严格档：新增/改动 C++14 TU 在 `-std=c++14 -pedantic-errors -Wall -Wextra -Werror` 下 g++/clang++ 均通过；C++98 TU 在 `-std=c++98 -pedantic-errors -Wall -Wextra -Werror` 下通过（残余基线告警见集成清理提交 `a947fd5f5`，已去未用函数/悬垂引用误报等，不弱化断言）。

## 9. 跨模块事项（集成树最终状态）

| # | 位置 | 状态 / 说明 |
|---|---|---|
| X-1 | `include/cxx14/move/move.hpp`（`tag` 载体链、`move`/`forward`/`move_if_noexcept`） | **已关闭**：`tag` 构造（`:441/459/469`）与 `move`（`:726/747/756/764/776/782/796/812/825`）、`move_if_noexcept`（`:876`）、`fwd`/`forward`（`:898–928`）等已 `CXX14_DETAIL_NOEXCEPT`。`cxx14::move(f)` 路线为 true；直接 `function&&` 表达式仍属 B-2（见 §6），不随 X-1 关闭 |
| X-2 | `include/cxx14/detail/container/string_hash.hpp:79/100` | **已关闭**：`hash<string>`/`hash<wstring>::operator()` 已 `CXX14_DETAIL_NOEXCEPT`；`functional_cxx14_trait_parity_test.cpp` 的 `StringHashNoexceptMatchesStd` 锁定 |
| X-3 | `include/cxx14/bitset/bitset.hpp:1468/1480` | **已关闭**：`hash<bitset<_Nb>>`/`hash<bitset<0>>::operator()` 已 `CXX14_DETAIL_NOEXCEPT` |
| X-4 | `include/cxx14/smart_ptr/shared_ptr.hpp:995`、`shared_ptr_base.hpp:2288`、`unique_ptr.hpp:1104` | **已关闭**：三个 `hash` 特化 `operator()` 已 `CXX14_DETAIL_NOEXCEPT` |
| X-5 | `include/cxx14/typeindex/typeindex.hpp:127` | **已关闭**：`hash<type_index>::operator()` 已 `CXX14_DETAIL_NOEXCEPT` |
| X-6 | `include/cxx14/detail/container/functional.hpp` | 非透明函数对象（`less<T>`/`plus<T>` 等）；GCC 6.4 亦无 noexcept，保持一致，无需修改 |
| X-7 | `include/cxx14/concurrency/thread.hpp:504`、`include/cxx14/container/vector.hpp:4595/4601` | `hash<thread::id>` 与 `hash<vector<bool>>` 已按无条件 noexcept 表达，与本模块口径一致 |

**P2 登记（最终状态；契约/后续版本收口）**：

1. `docs/test-contract/functional.md` 的公开头行数与清单仍为旧版（如 `function.hpp 5388` 行）；且未登记 `operator=(reference_wrapper<F>)` 行（#19/#39 仅覆盖构造与 target_type），建议同步并注明 no-throw 语义与分配风险。
2. 契约 #39（及 #19 相关表述）称 `target_type()==typeid(reference_wrapper<F>)` 为 "GCC 6.4 behavior" 不准确（GCC 6.4 `_Ref_manager` 报 `typeid(F)` 且内联存 `F*`）；建议更新描述并在后续版本决定是否切换 `_Ref_manager`。
3. `function.hpp:2780` 的 `_Ref_manager` 为未使用死代码；建议后续收口 refwrap handler（切换后同步改契约 #19/#39、1.1.4 测试与 B-4 风险），届时 `operator=(refwrap)` 分配风险与 `target_type` 语义一并解决。
