# cxx14 1.1.5 functional 模块审计报告（noexcept / throw / 异常规范）

| 项 | 内容 |
|---|---|
| 版本 / 主题 | cxx14 1.1.5 / noexcept、`throw()`、异常规范 |
| 模块 | `functional`（含 `include/cxx14/detail/container/functional_hash.hpp` 的 `hash` 主模板与特化） |
| 工作树 / 分支 | `/home/honor/桌面/tmp/cxx14-115-worktrees/functional`，分支 `ver115/functional`（基线 `84acc17ae`） |
| 参考真值 | GCC 6.4.0 `third_party/gcc-6.4/include/c++/6/functional`（2239 行）、`bits/functional_hash.h`（257 行）、`bits/stl_function.h`（1130 行）；C++14 标准 [func.wrap.func.*]、[func.wrap.ref]、[func.memfn]、[func.bind]、[unord.hash]；宿主 `g++ 13.3.0` / libstdc++ 13 仅作行为旁证（漂移见 B-3） |
| 审计口径 | `docs/接口属性审查范围.md` §0–§9（P0/P1/B/C/P2 定义、四轨对照、真实性红线） |
| 探针 | `/home/honor/桌面/tmp/cxx14-115-probes/functional/`（`probe_noexcept.cpp`、`base_include/`、`probe_base.txt`、`probe_after.txt`、`probe_clang.txt`） |
| 构建目录 | `/home/honor/桌面/tmp/cxx14-115-builds/functional`（`-j2`，只构建 functional 相关目标） |
| 验证环境 | `g++ 13.3.0`（C++98 严格档 + C++14 对拍）、`clang++ 18.1.3`（C++98 严格档 + C++14 对拍）；未跑全量 327 测试，未 ssh 三机 |

## 1. 结论摘要

| 类别 | 数量 | 结论 |
|---|---|---|
| P0 修复 | 6 类 / 100 处声明（4 个实现头 + 1 个文档注释头；宏展开后 110 个函数） | 全部落地并通过正/负向测试与严格档 |
| P0 测试 | +6 unit TEST / +8 cxx14 TEST / +2 negative 用例 | 全部通过 |
| P1 | 0 | 无 |
| B 登记 | 6 条（B-1 条件 noexcept、B-2 C++98 右值载体、B-3 GCC 13 参考漂移、B-4 refwrap 存储/`_Ref_manager`/既有语义、B-5 hash C++11 类型、B-6 无规范对照与无约束重载） | 均在报告登记，未误加 `throw()` |
| C 沿用 | 1 类（既有 `nullptr_t` 家族，契约 #49 等） | 与 1.1.4 口径一致，未改 |
| P2 | 3 条（契约缺行、契约 #39 描述、`_Ref_manager` 死代码） | 已记录，建议后续收口 |
| 探针对拍 | 84 行；修复前 **52 DIFF** → 修复后 **11 DIFF**（41 行翻转） | 73 行与 GCC 6.4/C++14 一致；**0 假阳性**（无 `cxx14=true` 行） |
| 回归 | `ctest -R functional` **21/21 passed**；negative `--filter functional` **20/20 PASS**；C++98 严格档 0 警告 | 1.1.4 已修的 function / reference_wrapper / mem_fn 等无回退 |

## 2. 变更文件

| 文件 | +/− | 内容 |
|---|---|---|
| `include/cxx14/functional/function.hpp` | +245 / −75 | 9 档 `function<_Res(...)>` 补 `throw()`（默认构造、tag 构造/赋值、成员 swap、safe-bool、`target_type`、`target`）；新增 9 个 `operator=(reference_wrapper<_Functor>) throw()` 专用重载；非成员 `swap` 补 `throw()`；`bad_function_call` 既有 2 处 `throw()` 保持；同步更新文件头/注释中的 GCC 6.4 行号与语义说明 |
| `include/cxx14/functional/reference_wrapper.hpp` | +13 / −8 | 模板左值构造、转换构造、`operator _Tp&`、`get`、`ref`/`cref` 四重载共 8 处补 `throw()`；`operator()` 保持无规范；注释说明 C++14 条款 |
| `include/cxx14/functional/mem_fn.hpp` | +10 / −5 | `_Mem_fn_base` 两个构造、`_Mem_fn` 构造、`mem_fn` 共 4 处补 `throw()`；`operator()` 族保持无规范（B-1） |
| `include/cxx14/detail/container/functional_hash.hpp` | +12 / −8 | 主模板（枚举/整数）、`hash<_Tp*>`、trivial 宏（11 类型）、`float`/`double`/`long double` 共 6 条声明（宏展开 16 个 `operator()`）补 `throw()`；同步注释中的 GCC 6.4 行号 |
| `include/cxx14/functional/function_objects.hpp` | +7 / −2 | 仅注释：透明 `<void>` 条件 noexcept 的 B 登记说明；修正 3 处陈旧 GCC 6.4 行号（`__is_transparent` 144、透明比较/逻辑 412–493/555–591、`less` 主模板 381–405）。**未改任何声明，未加 `throw()`** |
| `tests/unit/functional/noexcept_runtime_test.cpp` | 新增 313 行 | 6 TEST / 79 条 EXPECT_：function 不抛面与 `target`/`target_type`、refwrap 赋值、`reference_wrapper` 8 项、`mem_fn`、`hash`，以及用户可抛调用穿透（P0 未误标） |
| `tests/cxx14/functional/functional_noexcept_test.cpp` | 新增 399 行 | 8 TEST / 133 条 EXPECT_ 行：C++14 noexcept/`std::is_nothrow_*` 对照断言 + 负向对照（copy/模板构造/`operator()` 等不得伪标） |
| `tests/negative/functional/neg_functional_function_refwrap_assign_noncallable.cpp` | 新增 26 行 | 负向：不可调用体 `ref(NonCallable)` 不能赋给 `function<int()>`（NEG-LINE 锁报错行） |
| `tests/negative/functional/neg_functional_function_refwrap_assign_wrong_arity.cpp` | 新增 25 行 | 负向：0 元可调用体 `ref(Nullary)` 不能赋给 `function<int(int)>`（NEG-LINE 锁报错行） |
| `docs/验证/1.1.5/functional.md` | 新增 | 本报告 |

## 3. P0 修复清单

**判定口径**：P0 = GCC 6.4 / C++14 规定某实体为无条件 `noexcept`（C++98 载体等价写法为 `throw()`），本实现缺失，使 `noexcept(expr)` / `std::is_nothrow_*` 可观察为 `false`；或 `throw()` 内会调用用户可抛代码 / 分配而误标。本轮统一用 `throw()`（C++98 合法；C++11+ 等价 `noexcept(true)`；在 `-std=c++14` 编译时 `noexcept(expr)` 为真）。

### P0-1 `function` 九档无条件 noexcept 面（64 处）

GCC 6.4 依据：默认构造 `functional:1861`、`function(nullptr_t) noexcept` 1868、move 构造 1888、move 赋值 1947、`operator=(reference_wrapper)` 1999、`swap` 2014、`operator bool` 2042、`target_type` 2068、`target()`/`const target()` 2079/2082、非成员 `swap` 2231（完整引用另见 `function.hpp` 文件头 1.1.5 注释）。C++14 标准 [func.wrap.func.con]/[func.wrap.func.mod]/[func.wrap.func.targ]/[func.wrap.func.ops] 均规定无条件 `noexcept`。

| 元数 | 默认构造 | tag 构造 | tag 赋值 | 成员 `swap` | `target_type` | `target()` / `target() const` | safe-bool（P0-2） | `operator=(refwrap)`（P0-3） |
|---|---|---|---|---|---|---|---|---|
| 0 | 2885 | 2895 | 2935 | 2973 | 3007 | 3018 / 3029 | 2994 | 2954 |
| 1 | 3094 | 3104 | 3144 | 3182 | 3216 | 3227 / 3238 | 3203 | 3163 |
| 2 | 3303 | 3313 | 3353 | 3391 | 3425 | 3436 / 3447 | 3412 | 3372 |
| 3 | 3512 | 3522 | 3562 | 3600 | 3634 | 3645 / 3656 | 3621 | 3581 |
| 4 | 3721 | 3731 | 3771 | 3809 | 3843 | 3854 / 3865 | 3830 | 3790 |
| 5 | 3930 | 3940 | 3980 | 4018 | 4052 | 4063 / 4074 | 4039 | 3999 |
| 6 | 4139 | 4149 | 4189 | 4227 | 4261 | 4272 / 4283 | 4248 | 4208 |
| 7 | 4348 | 4358 | 4398 | 4436 | 4470 | 4481 / 4492 | 4457 | 4417 |
| 8 | 4557 | 4567 | 4607 | 4645 | 4679 | 4690 / 4701 | 4666 | 4626 |

非成员 `swap(function<_Signature>&, function<_Signature>&)`：`function.hpp:5663`。P0-1 计 9×(默认 + tag 构造 + tag 赋值 + 成员 swap + target_type + target×2)=63，加非成员 swap 1 = **64 处**。

**安全性（`throw()` 内不误调用户代码）**：
- 默认构造：`_Function_base()` 值初始化 `_Any_data`（POD 联合）并置 `_M_manager = 0`，无用户代码；空 `function` 的 `_M_invoker = 0`。
- tag 构造/赋值：C++98 下没有 `&&` 重载，tag 是 `function(function&&) noexcept` / `operator=(function&&) noexcept` 的载体。tag 构造复制 `_Any_data` 与两个函数指针并置空源；tag 赋值 `function(__f).swap(*this)`，临时对象析构旧目标发生在 `throw()` 内，与 GCC 6.4 move 赋值 `function(std::move(__x)).swap(*this) noexcept` 的析构位置一致（C++14 析构默认 noexcept；用户声明 `noexcept(false)` 的析构按契约 terminate；C++98 载体下同样要求用户析构不抛，见 B-2/B-4）。
- `swap`：只交换 `_Any_data`、`_M_manager`、`_M_invoker`，不调用户代码。
- `target_type()`：空返 `typeid(void)`，否则经 manager 的 `__get_type_info` 取 `&typeid(F)`（`_Base_manager` 静态存储）；不调用户代码；RTTI 关闭时该区段被 `#if CXX14_HAS_RTTI` 排除。
- `target<T>()`：先比较 `target_type() != typeid(_Tp)`，再经 manager `__get_functor_ptr` 只读指针；不调用户代码。

### P0-2 `function` safe-bool 转换（9 处）

`operator _Bool_type() const throw()`（行号见上表 safe-bool 列）。返回 `&function::_Bool_dummy` 或空成员指针，无用户代码；GCC 6.4:2042 `operator bool() const noexcept`，C++14 [func.wrap.func.ops]。

修复后探针：`static_cast<bool>(function&)`、`f == 0`、`f != 0`、`f == nullptr`、`f != nullptr` 的 `noexcept` 全为 true；`f == 0`/`!= 0` 为内建成员指针比较（不调用户代码）。

### P0-3 新增 `operator=(reference_wrapper<_Functor>)` 专用重载（9 处）

GCC 6.4 `functional:1999` 声明 `template<typename _Functor> function& operator=(reference_wrapper<_Functor>) noexcept`（无约束）；C++14 标准 [func.wrap.func.con] 要求该重载并带约束。1.1.4 前本实现只有模板 `operator=(const _Functor&)`，导致 `is_nothrow_assignable<function<...>&, reference_wrapper<...>&>` 为 false、`noexcept(f = ref(...))` 为 false。

实现（9 档各一）：

```cpp
template <typename _Functor>
function&
operator=(reference_wrapper<_Functor> __f) throw()
{
  function(__f).swap(*this);
  return *this;
}
```

依据：GCC 6.4 同形（无约束）；探针两行 `nothrow_assignable<function<int(C&)>&, refwrap<int>&>`、`nothrow_assignable<function<int()>&, refwrap<Nullary>>` 翻转 false→true；`function<int()>& = ref(nullary)` 表达式 `noexcept` 为 true。约束差异与内部堆分配/旧目标析构风险登记于 B-4、B-6；两条负向测试锁定非法调用仍为硬错（不静默落入错误重载）。

### P0-4 `reference_wrapper` 与 `ref`/`cref`（8 处）

| 实体 | 行号 | GCC 6.4 依据 | 安全性 |
|---|---|---|---|
| 模板左值构造 `reference_wrapper(_Up&)` | 315 | 443 `noexcept` | `_Refwrap_addressof::get` 调 `cxx14::addressof` / 取函数地址，不调用户 `operator&` |
| 转换构造 `reference_wrapper(const reference_wrapper<_Up>&)` | 332 | C++14 [func.wrap.ref] noexcept；GCC 隐式可达 | 只做指针转换 + `__other.get()` |
| `operator _Tp&() const` | 345 | 454 `noexcept` | 解引用指针 |
| `get() const` | 348 | 458 `noexcept` | 解引用指针 |
| `ref(_Tp&)` | 431 | 473 `noexcept` | 包装地址 |
| `cref(const _Tp&)` | 438 | 479 `noexcept` | 包装地址 |
| `ref(reference_wrapper<_Tp>)` | 446 | 491 `noexcept` | 转发已有包装 |
| `cref(reference_wrapper<_Tp>)` | 454 | 497 `noexcept` | 转发已有包装 |

`operator()` 家族（348–395 区域，适用于 0..8 元 / const 目标）**保持无规范**：GCC 6.4 `functional:465-471` 无 noexcept，调用用户函数可抛；隐式复制构造/赋值本就 `is_nothrow` true（探针 `reference_wrapper<int>` 四 trait 1/1），无需显式声明。

### P0-5 `mem_fn` 构造面（4 处）

| 实体 | 行号 | GCC 6.4 依据 |
|---|---|---|
| `_Mem_fn_base(_MemFunPtr) throw()` | 1257 | 596 `noexcept` |
| `_Mem_fn_base(_MemObjPtr) throw()` | 1743 | 621 `noexcept` |
| `_Mem_fn<_Res _Class::*>(_Res _Class::*) throw()` | 1795 | 构造链（596/621） |
| `mem_fn(_Tp _Class::*) throw()` | 1815 | 647 `noexcept` |

修复后：`noexcept(mem_fn(&C::f))`、`noexcept(mem_fn(&C::data))`、`_Mem_fn` 构造表达式为 true；trait `nothrow_constructible<_Mem_fn, pmf>` 翻转 false→true。`_Mem_fn_base::operator()` / `_Mem_fn::operator()` 保持无规范（GCC 6.4 条件 noexcept 且 6.4 的 `__invoke` 无 noexcept，实际值为 false；B-1）。

### P0-6 `hash` 主模板与特化（6 条声明 / 宏展开 16 个 `operator()`）

| 实体 | 行号 | GCC 6.4 依据 |
|---|---|---|
| `__hash_primary<_Tp, true>`（枚举/整数主路径）`operator()` | 168 | `bits/functional_hash.h:75 noexcept` |
| `hash<_Tp*>::operator()` | 187 | `bits/functional_hash.h:93 noexcept` |
| `CXX14_DETAIL_CONTAINER_TRIVIAL_HASH(_Tp)` 宏（展开 bool/char/signed char/unsigned char/wchar_t/short/unsigned short/int/unsigned int/long/unsigned long 共 11 个） | 200 | `bits/functional_hash.h:103 noexcept` |
| `hash<float>::operator()` | 225 | `bits/functional_hash.h:212 noexcept` |
| `hash<double>::operator()` | 236 | `bits/functional_hash.h:224 noexcept` |
| `hash<long double>::operator()` | 247 | `bits/functional_hash.h:237 noexcept` |

修复后探针翻转 13 行：`hash<int>`、`hash<bool>`、`hash<char>`、`hash<wchar_t>`、`hash<long>`、`hash<unsigned long>`、`hash<long long>`（C++14 档走整型主路径）、`hash<int*>`、`hash<const void*>`、`hash<float>`、`hash<double>`、`hash<long double>`、`hash<E>`；trait `hash<int>` / `hash<double>` 全 1/1。`_Hash_impl::hash` / `_Fnv_hash_impl::hash` 未加规范（GCC 6.4 亦无 noexcept；属 detail 实现，不对外承诺）。`hash<string>`/`hash<wstring>` 属跨模块 owner（B 表/§8）。

## 4. 审计范围与方法

**覆盖的公开 API**：

- `function`：默认构造、copy 构造/赋值、tag 构造/赋值（C++98 右值载体）、指针构造、模板构造/赋值、析构、`swap`（成员/非成员）、safe-bool、`operator()`、`target_type`、`target<T>`、空指针比较（`==0`/`!=0`/`==nullptr`/`!=nullptr`）、`operator=(reference_wrapper)`。
- `reference_wrapper`：构造族（模板左值、转换、拷贝、私有 const 构造）、`get`、`operator _Tp&`、`operator()` 全族；`ref`/`cref` 四重载。
- `mem_fn`：`_Mem_fn`、`_Mem_fn_base`（成员函数/数据指针）、`mem_fn` 工厂、`operator()` 全族。
- `invoke`（detail `__invoke` 及公开 `invoke`）、`bind`（`_Bind`/`_Bind_result`/`bind`）。
- `function_objects`：`cxx14::less<T>` 主模板、`less<void>`、`detail::container` 的 9 个透明 `<void>` 特化（greater/equal_to/not_equal_to/less_equal/greater_equal/logical_and/logical_or/logical_not）、非透明函数对象（位于 `detail/container/functional.hpp`，见 §8）。
- `result_of`、`bad_function_call`。
- `hash`：主模板（枚举/整数）、指针、trivial 11 类型、float/double/long double；并抽查跨模块特化（string/wstring、bitset、shared_ptr、shared_ptr_base、unique_ptr、type_index、thread::id、vector<bool>）。

**四轨方法**：

1. GCC 6.4 源码 grep 逐行提取 noexcept/throw 位置（`third_party/gcc-6.4/include/c++/6/{functional,bits/functional_hash.h,bits/stl_function.h,bits/basic_string.h,...}`）；对每个公开声明判定 "GCC 6.4 有/无 noexcept"。
2. C++14 标准条款核对（无条件 noexcept 的 API 面；条件 `noexcept(noexcept(expr))` 复刻可行性）。
3. 宿主 `g++ 13.3.0` 对拍探针 `probe_noexcept.cpp`（84 行）：同一表达式分别对 `std::` 与 `cxx14::` 取 `noexcept(...)` / `std::is_nothrow_*` / 运行期异常穿透计数；`-std=c++14 -I <include>`。基线红探针用 `git archive 84acc17ae include` 生成 `base_include/` 编译。
   - GCC 13 的 libstdc++ 与 GCC 6.4 有漂移（如模板构造条件 noexcept），凡 std=true 的行都回查 GCC 6.4 源码确认，未直接以宿主为准（B-3）。
4. 严格档编译：`g++ -std=c++98 -Wall -Wextra -pedantic[-errors]` 与 `clang++ -std=c++98 -Wall -Wextra -pedantic-errors` 编译聚合头（`functional.hpp` + `container.hpp` + `type_traits.hpp`）。

**真实性**：探针每行同时输出 std 与 cxx14 值；DIFF 方向要求全为 `std=true, cxx14=false`。修复后 `grep DIFF` 11 行，其中 `cxx14=true` 的行数为 0（无假阳性）；基线中 std=false 的行修复后仍为 false（未把本应可抛的实体误标 `throw()`，如 `function` 拷贝/模板构造、非透明 `less<int>`、`less<ThrowingLess>`、`reference_wrapper::operator()`、`mem_fn` 调用、`invoke`/`bind` 调用）。**未删改任何既有断言**；1.1.4 既有修复语义保持。

**范围限制**：按任务约束未 ssh 三机，对拍在宿主 g++ 13/clang 18 完成；GCC 6.4 权威性由源码行级核对承担。未跑全量 327 测试，仅 functional 相关构建/测试/探针。

## 5. 探针对拍结果（84 行）

- 基线（`84acc17ae`）：`grep -c DIFF probe_base.txt` = **52**。
- 修复后（工作树）：`grep -c DIFF probe_after.txt` = **11**；`probe_clang.txt` 与 `probe_after.txt` 逐字节一致（11）。
- 翻转 false→true：**41 行**：
  - function 11：`function<int()>()`、`function::swap`、`swap(function&,function&)`、`static_cast<bool>(function&)`、`function& == nullptr`、`function& != nullptr`、`function& == 0`、`function::target_type()`、`function::target<int(*)()>()`、`function const::target<int(*)()>()`、`function<int()>& = ref(nullary)`；
  - `reference_wrapper` 9：`ref(x)`、`cref(x)`、`ref(rw)`、`cref(rw)`、`reference_wrapper<int>(x)`、`reference_wrapper<const int>(x)`、`reference_wrapper<const int>(rw)`、`rw.get()`、`static_cast<int&>(rw)`；
  - `mem_fn` 4：`mem_fn(&C::f)`、`mem_fn(&C::data)`、`_Mem_fn ctor (pmf)`、`_Mem_fn ctor (pmd)`；
  - `hash` 13：`hash<int>`、`hash<bool>`、`hash<char>`、`hash<wchar_t>`、`hash<long>`、`hash<unsigned long>`、`hash<long long>`、`hash<int*>`、`hash<const void*>`、`hash<float>`、`hash<double>`、`hash<long double>`、`hash<E>`；
  - traits 4：`nothrow_constructible<_Mem_fn, pmf>`、`nothrow_constructible<rw<const int>, rw<int>&>`、`nothrow_assignable<function<int(C&)>&, refwrap<int>&>`、`nothrow_assignable<function<int()>&, refwrap<Nullary>>`。
- 残余 11 行（全部 `std=true, cxx14=false`）：

| 表达式 / trait | GCC 6.4 参考 | 分级 / 处置 |
|---|---|---|
| `function<int()>(nullptr)` | `functional:1868`（C++11 `nullptr_t` 构造；C++98 载体无 `nullptr_t`，契约 #49） | C（既有不提供） |
| `function<int()>(gfun)` | `functional:1906` 模板构造无 noexcept；GCC 6.4 无专用函数指针构造 | B-3（GCC 13 漂移） |
| `function<int(C&)>(&C::f)` | 同上（模板构造 1906） | B-3 |
| `function<int()>(ref(nullary))` | `functional:1906` 模板构造无 noexcept（经 `_Ref_manager` 存指针） | B-3 |
| `function<int()>(move rvalue)` | 6.4 move 构造 1888 noexcept，但 cxx14 无 `&&` 重载，只能走 `cxx14::move` 的 tag 载体 | B-2 + §8 跨模块（`move.hpp:436`） |
| `function::operator=(move)` | 6.4 move 赋值 1947 noexcept，同上 | B-2 + §8 跨模块 |
| `mem_fn(&C::data)(c)` | 6.4 `functional:626` 条件 `noexcept(noexcept(__invoke(...)))`，而 `__invoke` 242–245 无 noexcept ⇒ 6.4 实际 false | B-1（GCC 13 漂移） |
| `hash<string>()(s)` | 6.4 `bits/basic_string.h:5657-5662` noexcept | 跨模块 `string_hash.hpp:76`（§8） |
| `hash<wstring>()(s)` | 6.4 `bits/basic_string.h:5672-5678` noexcept | 跨模块 `string_hash.hpp:97`（§8） |
| `greater<void>()(1,2)` | 6.4 `bits/stl_function.h:442-450` 条件 noexcept | B-1 |
| `less<void>()(1,2)` | 6.4 `bits/stl_function.h:457-465` 条件 noexcept | B-1 |

**Trait 行**（`std/cxx14`）：`function<int()>` def:1/1、copyC:0/0、copyA:0/0、**moveC:1/0、moveA:1/0**（B-2）；`reference_wrapper<int>` def:0/0、copyC:1/1、copyA:1/1、moveC:1/1、moveA:1/1；`hash<int>` / `hash<double>` 全 1/1；`_Mem_fn<int(C::*)()>` def:0/0、copyC:1/1、copyA:1/1、moveC:1/1、moveA:1/1；`nothrow_constructible<rw<const int>, rw<int>&>` 1/1；`cxx14 tag move ctor/assign: 1/1`。

**运行期行**：`runtime caught count = 6 (expect 6)`——`function` 调抛异常用户函数、`reference_wrapper` 调抛异常目标、`invoke`、`bind`、非透明 `less<ThrowingLess>` 异常穿透均按预期捕获；`mem_fn(&C::f)(c)` 抛错亦正确穿透（但该表达按 GCC 6.4 无 noexcept 承诺）。对应新增测试 `tests/unit/functional/noexcept_runtime_test.cpp` 的 `UserCallExceptionPropagation`。

## 6. B 登记（不修复/不误加 `throw()` 的边界）

- **B-1 条件 noexcept（C++14 `noexcept(noexcept(expr))`）**：GCC 6.4 对透明 `<void>` 函数对象（算术 230–311、比较 412–493、逻辑 555–591、位运算 654–704）与 `_Mem_fn_base::operator()`（601/626）声明条件 noexcept；C++98 无 `noexcept(expr)` 运算符，无法表达。本实现 9 个透明 `<void>` 特化（`function_objects.hpp`）与 `mem_fn` `operator()` 族保留无规范；非透明 `less<T>` 等（`detail/container/functional.hpp`）在 GCC 6.4 亦无 noexcept，保持无规范。探针显示 `greater<void>`/`less<void>`/`mem_fn(&C::data)(c)` 为残余 DIFF；`less<int>`/`less<ThrowingLess>`/`mem_fn(&C::f)(c)`/`refwrap::operator()`/`invoke`/`bind` 两边均 false，未误标。**不可**为追求对拍而在这些调用面加 `throw()`（用户 `operator<`/`operator()` 可抛，会 terminate）。
- **B-2 C++98 右值载体 / move 语义**：C++98 头文件无 `&&`，`function(function&&) noexcept`、`operator=(function&&) noexcept` 不能声明；以 `function(const cxx14::tag<function>&) throw()` / `operator=(const cxx14::tag<function>&) throw()` 承载。后果：`std::is_nothrow_move_constructible<function<...>>` 与 `is_nothrow_move_assignable` 在 C++14 档为 false（宿主 true），因为 `function(T&&)` 绑定到 `const function&` 拷贝构造；而 `is_nothrow_constructible<F, tag<F>>` 与 `is_nothrow_assignable<F&, const tag<F>&>` 为 1/1。另 `noexcept(function(cxx14::move(f)))` 为 false——取决于 `move` 模块的 `tag<T>(T&)` 构造缺 `throw()`（§8 跨模块），不属本模块可改范围。
- **B-3 GCC 13 参考漂移**：宿主 libstdc++ 13 给 `function(_Functor)` 模板构造加了条件 `noexcept(_S_nothrow_init)`，并对函数指针/refwrap 构造产生 `std=true`；GCC 6.4 模板构造（1906）与指针构造均无 noexcept，且 C++14 标准该项为条件；本实现与 GCC 6.4 一致，残余 3 行 `function<int()>(gfun)` / `function<int(C&)>(&C::f)` / `function<int()>(ref(nullary))` 登记为宿主漂移，不修。`mem_fn(&C::data)(c)` 同属漂移（6.4 实际 false）。
- **B-4 reference_wrapper 存储语义、`_Ref_manager` 死代码与既有 1.1.4 语义**：
  - `function.hpp:2777` 定义 `_Ref_manager` 但**未被使用**；9 个 `reference_wrapper` handler（4986 起）继承 `_Base_manager<reference_wrapper<_Functor>>`，`_Local_storage = false_type`，构造时 `new reference_wrapper<F>`（堆分配），target_type 报 `typeid(reference_wrapper<F>)`。
  - GCC 6.4 handler（1737–1779）继承 `_Ref_manager<_Functor>`（1651–1690）：内联存 `F*`（`_M_init_functor` → `addressof(__f.get())`），无分配，target_type 报 `typeid(_Functor)`（= F）。
  - 契约 #19/#39 将「target_type 报 wrapper 类型」称为 "known B1 semantic（GCC 6.4 行为）"，与 GCC 6.4 源码不符；但该语义被 1.1.4 回归测试锁定，本轮按规则不回退、不改语义（仅修正 `operator=(refwrap)` 与文件头注释使其如实），登记为 B/后续收口项。
  - 据此，`operator=(reference_wrapper<F>) throw()` 与 tag 赋值/成员 swap 的 `throw()` 声明与 GCC 6.4 一致，但本实现 `function(__f)` 内部有堆分配：`bad_alloc` 发生在 `throw()` 内将 terminate（GCC 6.4 无分配）。探针未触发分配失败；风险如实登记。旧目标析构在 throw() 内执行：C++14 默认 noexcept 析构、声明 `noexcept(false)` 用户析构按契约 terminate；C++98 载体要求用户析构不抛。
  - C++98 高约束场景（如 `function<int()>` 从 `ref(Nullary)` 赋值）行为与 GCC 6.4 相同；`f = ref(noncallable)`/错误元数仍为编译错误（2 条负向测试锁定）。
- **B-5 `hash` 的 C++11 类型覆盖**：`char16_t`/`char32_t`/`__int128` 无特化（`functional_hash.hpp` 头注释既有限定；C++98 `-pedantic` 头不可引用这些类型）。`long long`/`unsigned long long` 在 C++14 档经整型主路径 `__hash_primary<integral>` 得到 true；在严格 C++98 档它们不是标准类型、不承诺。`hash<string>`/`wstring` 等不在本模块。
- **B-6 保持无规范（与 GCC 6.4 一致）的实体与无约束重载**：
  - `function`：copy 构造/赋值、模板构造/赋值、`operator()`、指针构造、析构（无显式规范；C++14 下析构隐式 noexcept(true)，GCC 6.4 亦无显式 noexcept）；`reference_wrapper::operator()`；`mem_fn` `operator()` 族；`invoke`/`bind` 调用面；`_Hash_impl` 内部函数。探针/新增 cxx14 测试的 `FunctionNonNoexceptControls` 等锁定这些实体在 C++14 档不得为 nothrow。
  - `operator=(reference_wrapper<F>)` 在 GCC 6.4 无约束（C++14 标准有约束）；本实现按 GCC 6.4 无约束，负向用例验证非法实参仍在重载解析处硬错（不会误走模板 `operator=(const _Functor&)` 静默成功）。后续若要对齐 C++14 约束需另行评估，属 B。
  - `bad_function_call::~bad_function_call() throw()` / `what() const throw()` 既有（`function.hpp:99/102`），与 GCC 6.4:1430/1432 一致，本轮未改。

**C 类沿用**：`function(nullptr_t)`、`operator=(nullptr_t)`、与 `nullptr` 比较等 `nullptr_t` 家族在 C++98 载体不提供（契约 #49 C 已登记）；探针 `function<int()>(nullptr)` 残余一行属此类，保持不变。C++14 档 `f == nullptr` 经 safe-bool 转换可用（探针修复后为 true）。

## 7. 验证证据（最终树，含注释校正后）

```bash
# 1) 构建两个新增测试目标
cmake --build /home/honor/桌面/tmp/cxx14-115-builds/functional \
  --target cxx14_test_unit_functional_noexcept_runtime_test \
           cxx14_test_cxx14_functional_functional_noexcept_test -j2
# 结果：4 步 EXIT=0，无警告（/tmp/final_build.log）

# 2) 模块 ctest（含 1.1.4 regression 与既有 unit）
ctest --test-dir /home/honor/桌面/tmp/cxx14-115-builds/functional \
  -R "functional" --output-on-failure -j2
# 结果：100% tests passed, 0 tests failed out of 21
#   cxx14_module_functional 20 + xintegration_functional_tuple 1
#   新增 2 项（unit noexcept_runtime、cxx14 functional_noexcept）在列

# 3) 负向测试（新增 2 条 + 既有 18 条）
python3 tools/run_negative_tests.py --repo . --cxx g++ --filter functional --jobs 2
# 结果：小结 20 项，FAIL 0 项（A 0 / C 0 / B 0），新增 2 条 PASS
#   （/tmp/final_neg.log）

# 4) C++98 严格档（聚合头）
printf '#include <cxx14/functional/functional.hpp>\n#include <cxx14/container/container.hpp>\n#include <cxx14/type_traits/type_traits.hpp>\nint main(){return 0;}\n' > /tmp/strict_final.cpp
g++     -std=c++98 -Wall -Wextra -pedantic        -I include -c /tmp/strict_final.cpp -o /tmp/strict_final.o
g++     -std=c++98 -Wall -Wextra -pedantic-errors -I include -c /tmp/strict_final.cpp -o /tmp/strict_final.o
clang++ -std=c++98 -Wall -Wextra -pedantic-errors -I include -c /tmp/strict_final.cpp -o /tmp/strict_final.o
# 结果：三条 EXIT=0，stderr 均 0 字节

# 5) 对拍探针（基线 vs 修复后 vs clang）
cd /home/honor/桌面/tmp/cxx14-115-probes/functional
g++ -std=c++14 -I base_include probe_noexcept.cpp -o probe_base && ./probe_base > probe_base.txt
g++ -std=c++14 -I /home/honor/桌面/tmp/cxx14-115-worktrees/functional/include probe_noexcept.cpp -o probe_after && ./probe_after > probe_after.txt
clang++ -std=c++14 -I /home/honor/桌面/tmp/cxx14-115-worktrees/functional/include probe_noexcept.cpp -o probe_clang && ./probe_clang > probe_clang.txt
grep -c DIFF probe_base.txt probe_after.txt probe_clang.txt
# 结果：base=52，after=11，clang=11；diff probe_after.txt probe_clang.txt 无差异
grep DIFF probe_after.txt | grep -c 'cxx14=true'   # 0（无假阳性）
```

**新增测试内容摘要**：

- `tests/unit/functional/noexcept_runtime_test.cpp`（313 行，6 TEST，已接入 CMake，目标 `cxx14_test_unit_functional_noexcept_runtime_test`）：
  - `FunctionOpsAndInvariants`：默认/拷贝/tag 搬运/空判断/`target_type`/`target` 行为不回归；`swap`；`operator=(refwrap)` 目标生效。
  - `FunctionRefWrapperAssignment`：空 `function` 直接 `= ref(non-nullary)` 走专用重载（不经过模板构造失败路径）。
  - `ReferenceWrapperOps`：8 个 noexcept 面 + `operator()` 调用值/异常（不误标）。
  - `MemFnOps`：`mem_fn(&C::f)` 成员调用、`mem_fn(&C::data)` 数据成员读取、`mem_fn` 后赋值/调用。
  - `HashOps`：整数/枚举/指针/浮点 hash 值调用与 `noexcept` 静态断言。
  - `UserCallExceptionPropagation`：用户可抛函数对象经 `function::operator()`、`invoke`、`bind`、非透明 `less<ThrowingLess>` 传播（`EXPECT_THROW(..., int)`），以及 `less<int>`/`plus<int>` 正常值。
- `tests/cxx14/functional/functional_noexcept_test.cpp`（399 行，8 TEST，只经公开聚合头，CMake 以 `-std=c++14` 编译）：
  - `FunctionUnconditionalNoexcept`：默认构造、tag 构造/赋值、成员/非成员 swap、safe-bool、`target_type`、`target`、`operator=(refwrap)` 的 `noexcept` / `std::is_nothrow_*` 静态断言。
  - `FunctionNonNoexceptControls`：copy/模板构造/模板赋值/`operator()` 不得 nothrow；`f == 0`/`!=0`/`==nullptr` 可用。
  - `FunctionRefWrapperAssignment`：`f = std::ref(u)`、`f = ref(rw)`、目标与返回值；与 `-/std` 对照。
  - `ReferenceWrapperNoexcept`：8 面 + 转换构造；`operator()` 不要求 nothrow。
  - `MemFnNoexcept`：`mem_fn(&C::f)`/`mem_fn(&C::data)` 构造 nothrow；调用面不伪标。
  - `HashNoexcept`：整数/枚举/指针/浮点/`long long` 等 `noexcept` 与 trait。
  - `FunctionObjectsNoexceptControls`：非透明 `less<int>`、`plus<int>` 保持非 nothrow；透明 `greater<void>` 不伪标（B-1）。
  - `ThrowingCallablesPropagate`：异常穿透运行时。
- 两条负向测试（`tests/negative/functional/`）：
  - `neg_functional_function_refwrap_assign_noncallable.cpp`：`function<int()> f; NonCallable n; f = ref(n);` 必须编译失败，NEG-LINE 锁 `function.hpp` 构造/`enable_if` 报错行。
  - `neg_functional_function_refwrap_assign_wrong_arity.cpp`：`function<int(int)> g; Nullary n; g = ref(n);` 必须编译失败，NEG-LINE 锁对应报错行。

## 8. 跨模块发现与后续建议（未在本 worktree 修改）

| # | 位置 | 现象 | GCC 6.4 依据 / 影响 | 建议 owner |
|---|---|---|---|---|
| X-1 | `include/cxx14/move/move.hpp:436` `tag(_M_value_type& v)`（及 `cxx14::move(T&)` 742 行的载体链） | 构造无 `throw()`；导致 `noexcept(function(cxx14::move(f)))`、`noexcept(f = cxx14::move(f2))` 为 false（残余 2 行） | GCC 6.4 `std::move` 为纯 cast，`function` move 构造 1888/1947 noexcept；C++14 标准 [func.wrap.func.con] | move 模块 owner（1.1.5 主题同形项） |
| X-2 | `include/cxx14/detail/container/string_hash.hpp:76, 97` | `hash<string>`/`hash<wstring>::operator()` 无 noexcept（残余 2 行）→ **汇总轮已修**：两处补 `throw()`；`tests/cxx14/functional/functional_noexcept_test.cpp` 的 `HashNoexcept` 增两断言 | GCC 6.4 `bits/basic_string.h:5657-5662, 5672-5678` 均 `const noexcept`；影响 `hash<string>` trait/`noexcept` | container 模块 owner（lead 汇总轮关闭） |
| X-3 | `include/cxx14/bitset/bitset.hpp:1464, 1476`（struct 1460/1472） | `hash<bitset<_Nb>>` / `hash<bitset<0>>::operator()` 无 noexcept | GCC 6.4 `bitset:1561-1579` `const noexcept` | container/bitset owner |
| X-4 | `include/cxx14/smart_ptr/shared_ptr.hpp:957`、`shared_ptr_base.hpp:2257`、`unique_ptr.hpp:1094` | 三个 `hash` 特化 `operator()` 无 noexcept | GCC 6.4 `bits/shared_ptr.h:645`、`bits/shared_ptr_base.h:1592`、`bits/unique_ptr.h:764` 均 `const noexcept` | memory/smart_ptr owner |
| X-5 | `include/cxx14/typeindex/typeindex.hpp:122` | `hash<type_index>::operator()` 无 noexcept | GCC 6.4 `typeindex:103` `const noexcept` | typeindex owner |
| X-6 | `include/cxx14/detail/container/functional.hpp`（非透明函数对象实现） | 全文件无 `noexcept`/`throw()`；对照 GCC 6.4 非透明 `less<T>`/`plus<T>` 等亦无 noexcept | 本轮判定**不需要修改**（与 GCC 6.4 一致）；容器模块 1.1.5 审计可复核 | container owner（信息同步） |
| X-7 | `include/cxx14/concurrency/thread.hpp:497` / `include/cxx14/container/vector.hpp:4588` | `hash<thread::id>` 已 `noexcept`；`hash<vector<bool>>` 已 `throw()`（声明+定义分离） | 与本轮 `throw()` 约定一致；仅提示其他 owner 可参考 `vector.hpp` 的「声明 `throw()` + 定义 `throw()`」写法 | 信息同步 |

**P2 记录**：

1. `docs/test-contract/functional.md` 未登记 `operator=(reference_wrapper<F>)` 行（#19/#39 只覆盖 `function(refwrap)` 构造与 target_type）；建议补一行并注明 no-throw 语义与分配风险。
2. 契约 #39（以及 #19 相关表述）称 `target_type()==typeid(reference_wrapper<F>)` 为 "GCC 6.4 behavior"，不准确（GCC 6.4 `_Ref_manager` 报 `typeid(F)` 且内联存 `F*`）；建议更新契约描述并在后续版本决定是否切到 `_Ref_manager`。
3. `function.hpp:2777` 的 `_Ref_manager` 为未使用死代码；建议后续收口 refwrap handler（切换后同步改契约 #19/#39、1.1.4 测试与 B-4 风险），届时 `operator=(refwrap)` 分配风险与 `target_type` 语义一并解决。

## 9. 复现与状态

- 分支 `ver115/functional`（基线 `84acc17ae`），工作树 `/home/honor/桌面/tmp/cxx14-115-worktrees/functional`。
- 本轮改动：5 个既有头 + 4 个新增测试 + 本报告（见 §2）；仅本模块范围（`include/cxx14/functional/**`、`include/cxx14/detail/container/functional_hash.hpp`、`tests/{unit,cxx14,negative}/functional/**`、`docs/验证/1.1.5/functional.md`）。
- 1.1.4 回归：契约 #15/#16/#17/#19/#39/#43 等既有语义未变；`functional_cxx14_a_review_test`、regression 均在 21/21 内通过。

---

## 铁面测试整改（G4，2026-12-19）

依据 `docs/铁面测试规范.md` 与 Lead 补充要求，对 functional 测试面（`tests/unit|regression|negative/cxx14/functional/**`、`tests/unit/functional/support_functional_fixtures.hpp`）执行去闸门、去平台化、std 对拍迁移与弱化断言恢复。基线 `b81b27b5f`，分支 `ver115/iron-g4`。

### 1. 删除闸门/条件/宏
- `tests/unit/functional/explicit_safe_bool_test.cpp`：删除 `support/cxx14_trait_exact.hpp` 与 6 处 `CXX14_EXPECT_TRAIT_TRUE`（`is_constructible` Nullary/Unary 绑定体与 tag 载体，L145/151/162/170/202/204）。
- `tests/unit/functional/special_members_test.cpp`：删除 trait_exact include 与 4 处闸门（L93/97/131/149）。
- `tests/regression/functional/hunt_r1_c6_03_test.cpp`：删除 `CXX14_HAS_STABLE_LVALUE_CALLABLE_PROBE` 双分支分派（probe_switch/classic/stable），C++98 直接实例化稳定探针；R& 结果 `function` 载体用例移入 C++14。
- `tests/regression/functional/hunt_ex_a5_mem_fn_sfinae_test.cpp`：探针辅助宏 `CXX14_A5_*` 更名 `HUNT_A5_*`（纯参数展开，无 `#if`/无跳过）。
- 本模块 PT 目录无 `#if/#ifdef/#elif`（除 include guard）、无 `CXX14_TEST_*`/`CXX14_TT_*`/`CXX14_EXPECT_TRAIT_*`/`CXX14_STD14_*`/`CXX14_HAS_STABLE_*`。

### 2. std 对拍迁移与新增 C++14 TU
- 新增 `tests/cxx14/functional/functional_cxx14_trait_parity_test.cpp`（158 行、2 TEST）：bind 结果/tag 载体构造、mem_fn（const 成员函数/成员数据指针）、`reference_wrapper` 构造、`function` 构造/拷贝 trait 与 std 对拍；`hash<std::string>`/`hash<std::wstring>` 的 noexcept 与 `std::hash` 对拍并断言本库无条件 noexcept（1.1.5 X-2 收口）。
- 新增 `tests/cxx14/functional/functional_cxx14_lvalue_ref_result_test.cpp`（207 行、3 TEST）：0~8 元返回 `int&` 的 `function` 构造/调用结果引用身份、`mem_fn` 目标、const 引用/按值语义回归（自 `hunt_r1_c6_03` 拆分迁入）。
- `tests/cxx14/functional/functional_noexcept_test.cpp`：保留 1.1.5 精确 noexcept 断言，注释去平台/编译器化。

### 3. C++98 侧严格化（断言行不含 std::）
- `function_hash_test.cpp`：`::std::size_t` 断言改 `cxx14::size_t`；字符串 hash 的 std 对拍迁入 cxx14 X-2 用例。
- `function_lifecycle_test.cpp`：`std::string(what).size() > 0` → `what != 0 && what[0] != '\0'` 直接断言。
- `function_objects_test.cpp`、`bind_test.cpp`：`std::string` 仅作具名输入数据，断言直接对可观察值。
- 其余文件去平台/编译器/档位注释（`libstdc++`→`std 实现`、`GCC 6.4`→`C++14 参考实现` 等）。

### 验证
- 构建目录：`/home/honor/桌面/tmp/cxx14-iron-builds/g4`（CMake+Ninja，Debug，`-DCXX14_BUILD_TESTS=ON -DCXX14_ENABLE_INFRA_TESTS=OFF -DCXX14_ENABLE_API_GUARD=OFF`；基线 b81b27b5f）。
- 本模块相关 52 项测试（functional/utility/error × unit/regression/cxx14）全部通过：`100% tests passed, 0 tests failed out of 52`。
- 新增/改动 C++14 TU 在 g++ 13 与 clang++ 18 的 `-std=c++14 -pedantic-errors -Wall -Wextra -Werror` 下语法干净；改动 C++98 TU 在 `-std=c++98 -pedantic-errors -Wall -Wextra -Werror` 下语法通过。
- 严格档残余告警（基线既有，非本轮断言口径）：`unit/functional/noexcept_runtime_test.cpp`（C++11 `long long` 字面量）、`unit/functional/rvalue_call_test.cpp`、`unit/utility/const_volatile_mutable_test.cpp`、`unit/utility/ref_value_test.cpp`（GCC 13 `-Wdangling-reference` 误报）、`unit/utility/conversion_safety_test.cpp`（clang 字面量窄化）、`unit/utility/special_members_test.cpp`（clang 自赋值）等；未改动其断言语义。
- 负向测试文件仅做注释平台词中性化，未改动 `// expect-error` 指令。
