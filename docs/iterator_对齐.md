# iterator 模块 C++14 对齐报告（GCC 6.4 C++14 分支 → C++98）

## 0. 结论摘要

| 项 | 结果 |
| --- | --- |
| 公开模块 | `src/include/cxx14/iterator/iterator.hpp`（新，1763 行） |
| 旧支撑层 | `src/include/cxx14/detail/container/iterator.hpp` 改为**纯转发头**（16 行），全部定义迁到公开层，无重复定义，容器源码零改动 |
| 自测 | `src/tests/iterator_test.cpp`（583 行，7 组、约 260 个断言） |
| 负向 | `src/tests/negative/neg_iterator_*.cpp` 5 条（该拒绝的必须拒绝且原因对） |
| C++14 差分 | `src/tests/diff/iterator_cxx14_diff.cpp`（g++-9 `-std=c++14`，std:: ↔ cxx14:: 可观察量逐项比较，0 差异） |
| 保真度（`port_audit_container.py`） | iterator 模块：有效行 653，严格同源 **574（87.9%）**，松命中 637（97.5%）；严格率高于容器模块 70~76% 口径 |
| el6 g++ 4.4.7 | 自测 55/55，警告 0，全部门禁 PASS，负向（当时快照）89/89 PASS，valgrind 干净 |
| el6 g++ 9.1.1 | 自测 55/55，警告 0，全部门禁 PASS，负向（当时快照）89/89 PASS，C++14 差分 PASS |

> 口径：按 `docs/STL与并发_缺口盘点.md` §0 的**硬性口径**，本模块以
> `#if __cplusplus` 求值 `201402L` 取 GCC 6.4 的 **C++14 分支**，逐段拷贝后只做
> C++98 词汇替换；不保留 `T&&`/`std::move`/`std::forward`，移动语义一律走本库
> `cxx14::move` 模块的 `tag<T>`/`rvalue<T>` 载体。

## 1. 源清单（GCC 6.4 libstdc++）

路径前缀：`src/third_party/gcc-6.4/include/c++/6/`。

| GCC 源文件 | 行数 | 取用分支 | 本库落地段 |
| --- | --- | --- | --- |
| `bits/stl_iterator_base_types.h` | 241 | C++14 | 第 1 段：5 类 tag、`iterator` 基类、`iterator_traits`+指针特化、`__iterator_category` |
| `bits/stl_iterator_base_funcs.h` | 232 | C++14 | 第 2 段：`__distance`/`distance`/`__advance`/`advance`/`next`/`prev` + 宿主 tag 互操作 shim |
| `bits/stl_iterator.h` | 1262 | C++14 | 第 3 段：`reverse_iterator`（24.4.1）+ `make_reverse_iterator`；第 3b 段：`back/front/insert_iterator`+工厂；第 3c 段：`move_iterator`+`make_move_iterator` |
| `bits/stream_iterator.h` | 221 | 无内部条件分支差异 | 第 4 段：`istream_iterator`/`ostream_iterator` |
| `bits/streambuf_iterator.h` | 412 | C++14（LWG 445 分支） | 第 4 段：`istreambuf_iterator`/`ostreambuf_iterator`+`==`/`!=` |
| `bits/range_access.h` | 324 | C++14 分支（begin/end/cbegin/cend/rbegin/rend/crbegin/crend）+ C++17 分支（size/empty/data，按交付清单补齐） | 第 5 段 + 文件尾 |
| `iterator`（顶层头） | 70 | — | 只取 include 结构映射（见 §7），不复制其预处理外壳 |

生成方式：`/tmp/gen_iterator.py`（可复现脚本，非交付物）按 `__cplusplus==201402L`
过滤条件块、去 `_GLIBCXX_*`/`__glibcxx_*` 宏与 `std::`→`cxx14::` 映射后，逐段拼装；
自动化无法处理的 C++11 语法点（`auto`/`decltype`/右值引用/`__void_t`）在脚本内以
**定点改写**处理，每处都在头文件里留有注释说明。

## 2. 「GCC 源 → 保留 / 改写 / 跳过」矩阵

| 设施（GCC 6.4 C++14） | 保留（逐行同源） | 改写（C++98 词汇替换） | 跳过（原因） |
| --- | --- | --- | --- |
| 5 类 iterator tag + 继承关系 | 全部 | — | — |
| `iterator` 基类（C++17 废弃） | 全部（结构需要） | — | 不作为推荐入口（文档化）；C++14 分支的 `reverse_iterator`/插入迭代器/流迭代器仍继承它，故必须保留 |
| `iterator_traits` 主模板 + `_Tp*`/`const _Tp*` 特化 | 指针特化 | 主模板：C++14 用 `__void_t`（alias template，SFINAE-friendly，缺陷 2408）C++98 无法表达 → 采用 GCC 同文件 C++98 回退分支的转发结构 + `__iterator_traits` 辅助表 | `_RequireInputIter`（依赖 `is_convertible`，非公开面） |
| `__iterator_category` | 全部 | — | — |
| `__distance`/`distance`/`__advance`/`advance`/`next`/`prev` | C++14 分支全部函数体 | 去 `__glibcxx_requires_*` 概念检查；`std::__distance`→`cxx14::__distance` 等；**新增**宿主 std tag 互操作 shim（见 §6） | `_GLIBCXX_USE_CXX11_ABI` 块（list 迭代器前向声明，与 C++98/ABI 无关） |
| `reverse_iterator`（24.4.1） | 类体、`base/operator*/++/--/+/+=/-/-=/[]`、全部比较、`operator-` 语义 | `operator-` 的 `auto`/`decltype` 返回类型 → `difference_type`（2 处，签名/函数体不变） | — |
| `make_reverse_iterator` / `__make_reverse_iterator` | 函数体 | 从 C++11/14 条件块中取出（改写后仍为一行转发） | — |
| `__normal_iterator`（`__gnu_cxx`） | — | — | libstdc++ 内部实现，绑定 `__niter_base`/`__miter_base` 等内部协议；本库各容器自带等价适配器（vector/deque 等），不可复用 |
| `__niter_base` / `__miter_base` / `__is_move_iterator` / `__make_move_if_noexcept_iterator` | — | — | libstdc++ 内部算法协议，C++14 `<iterator>` 公开面之外 |
| `back_insert_iterator` / `front_insert_iterator` / `insert_iterator` + 3 工厂函数 | 类体、`container_type`、`operator*`/`++` | C++14 的 `operator=(value_type&&)`+`std::move(__value)` → `operator=(const tag<value_type>&)`（容器 tag 重载消费；拷贝重载保留） | `std::__addressof` 依赖：改为等价 `iterator_detail::__addressof`（GCC `bits/move.h` 同语义） |
| `move_iterator`（C++11 分支） | 类体、`base()`、`operator*`/`->`/`++/--/±/±=/-`/`[]`、全部比较、`make_move_iterator` | `reference` 五件套：C++14 `conditional<is_reference, remove_reference::type&&, __base_ref>` → `iterator_detail::__move_iterator_ref<value_type>`（类类型 `tag<value_type>`，非类类型 `value_type`）；`operator-` 的 `auto/decltype` → `difference_type`（2 处）；`operator*`/`operator[]` 的 `std::move(*current)` → `cxx14::move(*current)` | `__make_move_if_noexcept_iterator` 及 `__niter_base` 特化（内部协议，见上） |
| `istream_iterator` | 类体、`operator*`/`->`/`++`、`==`/`!=` | 去 `noexcept`；继承的 `iterator<...>` 五件套保留（`_GLIBCXX_NOEXCEPT` 宏清除） | — |
| `ostream_iterator` | 类体、`operator=`/`*`/`++` | 去 `noexcept` | — |
| `istreambuf_iterator` / `ostreambuf_iterator` | 类体、`operator*`/`->`/`++`/`=`、`==`/`!=`、`_M_put` 主体 | 去 C++11 `= default` 拷贝/析构（C++98 隐式即可）；`__builtin_expect(...)` 条件 → 普通条件；`__gnu_cxx::__enable_if` friend 声明删除；模板默认实参 `_Traits = std::char_traits<_CharT>`（GCC 经 `<iosfwd>` 的 std 前向声明供给，跨命名空间需本处给出） | `copy`/`__copy_move_a2`/`find` 的 `streambuf_iterator` 友元优化重载（std 内部算法特化，C++14 `<iterator>` 公开面之外） |
| `range_access`：begin/end/cbegin/cend/rbegin/rend/crbegin/crend | GCC 注释与函数名/参数名保留 | C++14 的 `auto`/`decltype` 尾返回 → 按容器成员 typedef / `reverse_iterator<...>` 显式返回类型（函数体语义相同，仍单行转发） | `initializer_list` 重载（本库无 `initializer_list`） |
| `range_access`：size/empty/data（GCC 6.4 在 C++17 分支） | GCC 注释 | 按交付清单补齐；C++17 的 `auto/decltype` 函数体 → C++98 显式返回类型（数组与容器各 3 个重载） | `initializer_list` 重载 |

计数（`port_audit_container.py` 口径，去注释/空行、token≥4）：**有效行 653，严格
同源 574（87.9%）**、松命中 637（97.5%）。严格率高于容器模块（70~76%），原因是本模块
以整段逐字拷贝为主，C++11 语法点集中在少数几处、且改写只动类型/限定名不动语句结构。

## 3. 接口矩阵（公开面）

| C++14 `<iterator>` 设施 | GCC C++14 形态 | 本库形态（`cxx14::`） | 状态 |
| --- | --- | --- | --- |
| `input/output/forward/bidirectional/random_access_iterator_tag` | struct，继承链 | 同名 struct，继承链一致 | 保留 |
| `iterator<Cat,T,D,P,R>` | 模板类（C++17 废弃） | 同名模板类 | 保留（源结构需要；文档化） |
| `iterator_traits<I>` | 主模板 + 指针/const 指针特化（C++14 为 SFINAE-friendly `__void_t` 版） | 主模板 + 同两个指针特化；主模板用 C++98 回退结构；另有 `__iterator_traits<...>` 辅助表 | 改写（差异见 §4） |
| `__iterator_category` | 内部函数 | 同名 | 保留 |
| `distance/advance/next/prev` | C++14 分支 | 同名，语义一致 | 保留 |
| `__distance/__advance` | 内部 tag 分派 | 同名 + 宿主 std tag 转发重载 | 保留 + 新增互操作 shim |
| `reverse_iterator<I>` | C++14 分支 | 同名；`operator-` 返回 `difference_type` | 保留（2 处类型改写） |
| `make_reverse_iterator` / `__make_reverse_iterator` | C++14 | 同名 | 保留 |
| `back_insert_iterator` / `front_insert_iterator` / `insert_iterator`；`back_inserter` / `front_inserter` / `inserter` | C++14（含右值赋值） | 同名；右值赋值用 `tag<value_type>` 载体 | 保留 + 载体改写 |
| `move_iterator<I>`；`make_move_iterator` | C++11 分支 | 同名；解引用/下标返回 `tag<T>`（类类型）或 `T`（非类类型） | 保留 + 载体改写 |
| `istream_iterator` / `ostream_iterator` | C++14 | 同名；宿主 C++98 iostream 类型 | 保留 |
| `istreambuf_iterator` / `ostreambuf_iterator` | C++14 | 同名；宿主 C++98 streambuf 类型 | 保留 |
| `begin/end/cbegin/cend` | C++14 | 同名（容器 2 重载 + 数组 1 重载） | 保留 |
| `rbegin/rend/crbegin/crend` | C++14 | 同名（容器 2 重载 + 数组 1 重载） | 保留 |
| `size/empty/data` | C++17（按交付清单补齐） | 同名（容器、const 容器、数组） | 新增（C++98 函数体） |

统一性：所有设施与全部容器（array/vector/deque/list/forward_list/map/…/unordered_*）
及宿主 `std::` 容器/迭代器互操作；`cxx14::` 与 `std::` 的 tag 类型不同，故
`distance/advance` 对宿主迭代器走 §6 的 shim，行为与 GCC 单命名空间一致。

## 4. iterator_traits 的 C++98 词汇替换说明

GCC 6.4 C++14 分支的 `iterator_traits` 是 **SFINAE-friendly** 版本：

```cpp
template<typename _Iterator, typename = __void_t<>>
  struct __iterator_traits { };

template<typename _Iterator>
  struct __iterator_traits<_Iterator, __void_t<...五件套...>>
  { ... };
```

`__void_t` 在 C++11/14 是 alias template（`= void`），因此特化参数可归一到 `void`，
嵌套 typedef 缺失时是替换失败而非硬错误。**C++98 没有 alias template**，用类模板
`__void_t<...>::type` 或检测器重写都无法保持“特化参数归一为 void + 替换失败”的
同一语义（已实测 g++ 4.4/9 均不可行），故本库采用 GCC **同文件 C++98 回退分支**的
转发结构（主模板直接转发五件套 + 两个指针特化），并保留 `__iterator_traits` 辅助
模板（6 参表，与 GCC 内部表等价）。差异仅在“对不满足迭代器概念的类型实例化
`iterator_traits`”时的诊断形态（C++14 是 SFINAE 硬错误推迟，C++98 版是直接硬错误）；
对合法迭代器/指针的行为完全一致。

## 5. move 语义：`move_iterator` 与插入迭代器

硬性口径禁止 `T&&`/`std::move`，移动一律用本库 `cxx14::move` 模块的载体：

1. **`move_iterator::operator*` / `operator[]`**
   - C++14：`std::move(*current)` → 返回 `value_type&&`；
   - 本库：返回 `iterator_detail::__move_iterator_ref<value_type>::type`：
     类类型 → `cxx14::tag<value_type>`（可用 `tag::get()` 访问源对象）；
     非类类型（算术/指针/枚举等）→ `value_type`（`cxx14::move` 对这些类型本就返回副本）。
   - `operator->` 保留 DR 680 语义（返回底层迭代器，不是 `value_type*`）——因此
     `mit->member` 与 `(*mit).get().member` 的差异按 GCC 源保留原型，测试中分别断言。
2. **插入迭代器的右值赋值**
   - C++14：`operator=(value_type&&)` + `container->push_back(std::move(__value))`；
   - 本库：`operator=(const cxx14::tag<value_type>&)` + `container->push_back(__value)`，
     由容器已有的 `tag<value_type>` 重载消费（各容器 tag 载体语义见容器文档；
     deque 是拷贝载体、vector/list 走 `T(const tag<T>&)` 构造约定）。
   - 拷贝重载 `operator=(const value_type&)` 原样保留，`std::` 容器同样可用。
3. **`T(const tag<T>&)` 约定**：C++98 无移动构造，库内以 `T(const cxx14::tag<T>&)`
   构造表示“从 tag 载体移动/拷贝构造”（与 `variadic`/容器 tag 约定一致）。

## 6. 宿主 `std::` 迭代器 tag 互操作 shim

GCC 单命名空间下 `std::advance` 的 `__advance(__i, __n, __iterator_category(__i))`
自然命中 `std::__advance`。本库 `cxx14::` 与宿主 `std::` 是两个命名空间：
`cxx14::__iterator_category(宿主迭代器)` 返回的是 `std::*_iterator_tag`，而
`cxx14::__distance/__advance` 主体只收 `cxx14::` tag。为了在 C++98 下让
`cxx14::distance/advance/next/prev` 直接作用于宿主 `std::list/vector/...` 迭代器
（迁移前的 detail 版本同样支持），公开头在 `distance()`/`advance()` 定义**之前**
新增 4 个转发重载（`std::input/random_access` tag → `cxx14` 主体；
`std::bidirectional/random_access` tag 同），函数体只做 tag 归一，不改变语义。
这 4 个重载是 GCC 单命名空间下不需要的**跨库 seam**，故意放在 `distance`/`advance`
之前（模板定义点限定名查找要求如此）。

## 7. iostream 依赖决策

流迭代器（`istream_iterator`/`ostream_iterator`/`istreambuf_iterator`/
`ostreambuf_iterator`）在 GCC 源里直接依赖 `<istream>`/`<ostream>`/`<streambuf>`
的 `std::basic_*` 类型。本库**不重写 iostream**（C++98 标准库已提供，重写无 C++14
对齐收益），故：

* 公开头包含宿主 C++98 标准头 `<ios>/<istream>/<ostream>/<streambuf>/<string>`；
* 流迭代器类体逐段保留 GCC 源，只把 `basic_istream` 等**限定为 `::std::`**，并删除
  `__gnu_cxx::__enable_if` 友元与 `std` 内部 `copy/find` 优化重载；
* `streambuf_iterator` 的 `_Traits` 默认实参在 `cxx14` 命名空间下显式给出
  （`::std::char_traits<_CharT>`）；GCC 靠 `<iosfwd>` 中 std 的前向声明提供同名默认；
* 文档化 seam：若将来接入非标准 iostream，可按“模板参数化流类型/用户自备流”替换，
  当前实现与 GCC C++14 行为一致（测试含与 `std::istream_iterator` 等逐项对照）。

## 8. 与 `detail/container/iterator.hpp` 的合并

* 迁移前该文件（471 行）是容器支撑层的迭代器设施（tags/traits/distance/advance/
  reverse_iterator/插入迭代器，且缺 `move_iterator` 与范围访问）；
* 本任务把公开层 `<cxx14/iterator/iterator.hpp>` 作为**唯一实现**（GCC C++14 全量），
  `detail/container/iterator.hpp` 改为 16 行转发头 `#include <cxx14/iterator/iterator.hpp>`；
* 兼容性：容器模块（memory/algorithm/tree/hashtable/各容器）的 include 与全部
  `cxx14::` 名字（tags、`iterator_traits`、`distance/advance/next/prev`、
  `reverse_iterator`、插入迭代器）**100% 不变**；旧 detail 文件不再重复定义任何名字，
  避免 ODR 冲突；
* 旧 detail 头从未对外承诺；公开层成为新入口，容器源码 0 改动，54 个既有自测全部通过。

## 9. 负向测试（5 条）

| 用例 | 期望拒绝原因 | GCC 依据 |
| --- | --- | --- |
| `neg_iterator_size_scalar.cpp` | `size(42)` 无匹配 | 范围访问只接受容器/数组 |
| `neg_iterator_begin_scalar.cpp` | `begin(42)` 无匹配 | 同上 |
| `neg_iterator_move_deref_bind_ref.cpp` | `int& r = *move_iterator<int*>` 非法绑定 | C++14 `operator*` 返回 `value_type&&`/非类类型值；本库同语义（非类类型返回值） |
| `neg_iterator_reverse_readonly.cpp` | `reverse_iterator<const int*>` 解引用赋值 → read-only | 保留底层迭代器 const 性 |
| `neg_iterator_istream_ctor_scalar.cpp` | `istream_iterator<int>(0)` 无匹配 | 必须由流对象构造 |

runner 加固口径（`NEG-LINE` 行号 + `NEG-EXPECT` 诊断正则 + 预处理检查）不变；
两编译器各 **89/89 PASS**（84 条既有 + 5 条新增）。

## 10. el6 验证数据（仅 el6 编译，符合任务口径）

环境：CentOS 6.10（el6），g++ 4.4.7（`g++`）与 g++ 9.1.1（`/usr/local/bin/g++-9`），
无 CMake/ASAN，python3.11 跑 `src/tools/el6_ci.py`；C++98 口径
`-std=c++98 -O2 -pthread -Wall -Wextra -pedantic -I src/include`。

| 项 | g++ 4.4.7 | g++ 9.1.1 |
| --- | --- | --- |
| 全量自测 | **55/55 PASS**（54 既有 + `iterator_test`） | **55/55 PASS** |
| 警告 | **0 行** | **0 行** |
| 门禁（负向/布局/审计） | 全部通过 | 全部通过 |
| `iterator_test` 单测 | PASS | PASS（另加 `-Werror` 复编，0 警告） |
| 负向 | 89/89 PASS | 89/89 PASS |
| valgrind（`iterator_test`，`--leak-check=full -q`） | 0 error / 0 leak | —（el6 valgrind 3.8.1 同机执行以 g++4.4 为准） |
| C++14 差分（g++-9 `-std=c++14 -Werror`） | — | **PASS（fails=0）** |

命令（el6）：

```sh
python3.11 src/tools/el6_ci.py --repo . --cxx g++ --jobs 2
python3.11 src/tools/el6_ci.py --repo . --cxx /usr/local/bin/g++-9 --jobs 2
python3.11 src/tools/run_negative_tests.py --repo src --cxx g++   # 89/89
python3.11 src/tools/run_negative_tests.py --repo src --cxx /usr/local/bin/g++-9
g++ -std=c++98 -O1 -g -pthread -I src/include \
    src/tests/iterator_test.cpp src/src/libs.cpp -o /tmp/itt && \
    valgrind --error-exitcode=9 --leak-check=full -q /tmp/itt
/usr/local/bin/g++-9 -std=c++14 -O2 -Wall -Wextra -pedantic -Werror \
    -I src/include src/tests/diff/iterator_cxx14_diff.cpp -o /tmp/itdiff && /tmp/itdiff
```

## 11. 保真度审计与门禁建议

```sh
python3 src/tools/port_audit_container.py --repo . --fail-under iterator=87
# iterator  有效行 653  严格 574（87.9%） 松 637（97.5%） → OK
```

`src/tools/port_audit_container.py` 的 `MODULES` 中 iterator 条目已从旧
`detail/container/iterator.hpp` 更新为公开 `iterator/iterator.hpp`，参考源扩为 6 个
GCC 头（stl_iterator_base_types / stl_iterator_base_funcs / stl_iterator /
stream_iterator / streambuf_iterator / range_access）。建议 W1 汇总门禁采用
`iterator=87`（当前 87.9%，留 0.9 个点余量；低于容器 70~76% 口径是因为本模块以全量
拷贝为主）。

## 12. 已知差异与未实现清单（全部文档化）

1. `iterator_traits` 非 SFINAE-friendly（C++98 无 alias template；采用 C++98 回退结构）。
2. `std::iterator` 基类保留（C++14 源结构需要）但不推荐作为新代码入口。
3. `__normal_iterator`、`__niter_base`/`__miter_base`/`__is_move_iterator`/
   `__make_move_if_noexcept_iterator`：libstdc++ 内部实现，跳过；容器各自提供适配器。
4. `streambuf_iterator` 的 `copy/find/__copy_move_a2` 友元优化重载跳过（std 内部算法特化）。
5. `range_access` 的 `initializer_list` 重载跳过（本库无 `initializer_list`）。
6. 范围访问函数体按 C++98 词汇重写（无 `decltype`/`auto`），注释/函数名/参数名保留。
7. `size/empty/data` 来自 GCC 6.4 同文件 C++17 分支（C++14 标准未定义），按任务交付清单补齐。
8. 宿主 `std::` 迭代器 tag 互操作 shim 为跨命名空间 seam，GCC 源无对应物。
9. `move_iterator` 类类型解引用返回 `tag<T>` 而非 `T&&`；消费约定为容器 `tag` 重载/
   `T(const tag<T>&)` 构造。
10. 流迭代器依赖宿主 C++98 iostream（见 §7）。

## 13. 集成指引（交给 lead / W1 汇总）

本任务**不修改**伞头与目录守卫（避免与其它 W1 任务冲突），提交后需要 lead 做两处集成：

1. `src/include/cxx14/cxx14.hpp` 增加一行
   `#include <cxx14/iterator/iterator.hpp>`（位置建议在 `variadic` 之后、`atomic` 之前；
   自测时用的是同一行，el6 上验证通过）；
2. `src/tools/check_layout.py` 的 `MODULES` 增加 `"iterator"`（自测时临时加过，
   L1~L7 全过：L3 要求伞头入口齐全、L2 手工聚合头 ok、L4 细头 19、L5 detail 17、
   L6 消费者 162、L7 头 45）；
3. `src/tools/port_audit_container.py` 的 iterator 条目**已在本任务提交内更新**，
   lead 无需再改（若与其它任务同文件冲突，以本条为准合并）。

自测时的临时改动仅为 el6 工作副本的伞头一行 + 守卫 MODULES 一项，**未提交**；
提交内容见 `git show --stat`（8 个文件，见 §14）。

## 14. 交付物清单

| 文件 | 说明 |
| --- | --- |
| `src/include/cxx14/iterator/iterator.hpp` | 公开模块，1763 行，GCC C++14 全量 |
| `src/include/cxx14/detail/container/iterator.hpp` | 转发头，16 行（旧定义迁出，兼容保留） |
| `src/tests/iterator_test.cpp` | 自测，583 行，7 组断言 |
| `src/tests/diff/iterator_cxx14_diff.cpp` | C++14 std:: 差分，317 行，只编译不进 C++98 门禁 |
| `src/tests/negative/neg_iterator_*.cpp` | 5 条负向 |
| `src/tools/port_audit_container.py` | iterator MODULES 条目更新（公开头 + 6 源） |
| `docs/iterator_对齐.md` | 本文件 |

提交规范：仅在 `feat/stl-iterator` 分支提交，不 push、不碰 main、不合并；
task-43 一个提交（本文件与上述 7 个文件）。

## 15. 复现生成脚本说明

生成脚本 `/tmp/gen_iterator.py`（非交付物）流程：读 GCC 6.4 六个头 →
`filter_cpp`（`__cplusplus=201402L`，未知宏如 `_GLIBCXX_USE_CXX11_ABI` 按假处理）→
去宏/概念检查 → `std::`→`cxx14::` 与宿主 std 限定映射 → 分段拼装 → 定点改写
（`__void_t`→C++98 结构、`auto/decltype`→显式类型、`std::move`→`cxx14::move`、
插入迭代器右值→tag、streambuf 默认实参/friend/`=default` 清理、`make_reverse_iterator`、
范围访问 C++98 版、宿主 std tag shim 插入位置）→ 写出。若需重新对齐，运行脚本后
按 §2 矩阵核查即可。
