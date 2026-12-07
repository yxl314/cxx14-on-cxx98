# R2-HUNT-cxx14-umbrella（伞头 / 跨模块集成 blind hunt 报告）

> 任务：task-22（hunter-umbrella），Round-2 blind hunt 的「伞头 / 跨模块集成」视角。
> 范围：`src/include/cxx14/cxx14.hpp`、`src/tests/unit/cxx14/**`（只读）、跨模块交互
> （容器 × 智能指针 × algorithm × functional × iterator × tuple × chrono/typeindex/atomic）。
> 基线：本机 `~/桌面/tmp/cxx14-local/on_cxx98` HEAD `5e0eab7`（只读，`git status` 干净；
> 未修改任何产品源码/既有测试）。
> 判定口径：`docs/round2-hunting-spec.md` §0（只记 B1/B2/B3；**纯编译期差异/语言限制不记**）；
> 契约对照 `docs/test-contract/cxx14.md`、`algorithm.md`、`container-sequences.md`、
> `functional.md`、`iterator.md`、`smart_ptr.md`、`memory.md`。
> 盲猎纪律：未读取 `第五轮bug审查.md` 与 `reports/` 历史结论；未读取其它 hunter 的
> Round-2 报告结论。
> 实验源码留档：`hunt-reports/evidence-umbrella/`（本报告所有探针的完整源码）。

## 0. 结论摘要

| 项 | 数量 |
|---|---|
| B1（背离 std，运行期） | **0** |
| B2（应提供的接口缺失） | **2**（均为**编译期可观察**的接口缺口，按 §0「只记运行期」口径是否计入请 lead 裁决；见 §1/§2 的分类说明） |
| B3（接口存在但运行期行为错误） | **0** |
| P1（运行结果错误/UB/崩溃/泄漏） | **0** |
| 已核实为「契约已声明/语言限制/std 同形」而不计的面 | 5 条（§4） |

**一句话**：伞头自足性、宏卫生、与宿主 std 头双向共存、ODR/多 TU、以及 17 组跨模块组合
运行期差分全部与 std C++14 逐值一致、ASan/UBSan/LSan/TSan 全净；唯一实质发现是
**`vector<bool>` 位代理迭代器与 algorithm 模块的交叉面**（`iter_swap` 族对代理引用不可用，
std C++98/C++14 均可用，契约 A 类）以及 **GCC 4.4.7 上 `function<…shared_ptr…> ← bind/mem_fn`
的编译期缺口**，二者均不进入运行期。

## 1. R2-UMBRELLA-001（P2 / B2）`cxx14::iter_swap` 族作用于 `cxx14::vector<bool>` 位迭代器硬编译失败，std C++98/C++14 均可用

- **现象**：`cxx14::iter_swap/reverse/rotate/swap_ranges/remove/unique/partition/sort/stable_sort`
  作用在 `cxx14::vector<bool>` 的迭代器上时编译失败（代理引用 `_Bit_reference` 是右值，
  C++98 下不能绑定到 `T&`）；`std::vector<bool>` 在 `-std=c++98` 与 `-std=c++14` 下同一场景
  **均可编译并运行**（libstdc++ 在 `std::` 里提供了按值 `swap(_Bit_reference,_Bit_reference)`
  的 ADL 重载，纯 C++98 语法；GCC 4.4.7 宿主同样可用）。
- **分类**：B2（接口缺失）。`docs/test-contract/algorithm.md:124`（#101 `iter_swap`）判 **A**，
  并明确「被 reverse/rotate/sort 等复用」；`docs/test-contract/container-sequences.md:83-84`
  （#48 位代理 / #49 位迭代器全部随机访问运算）判 **A**。契约未声明该交叉面不支持；
  C++98 语言可表达（std 参考实现即 C++98 可用）→ 按 B2 记（非「语言限制」、非「仅报错文本差异」）。
- **重复包含/包含顺序无关**：仅需 `<cxx14/cxx14.hpp>` 单头。
- **最小复现**（`evidence-umbrella/vb_iter_swap.cpp`）：

```cpp
#include <cxx14/cxx14.hpp>
int main() {
  cxx14::vector<bool> v; v.push_back(true); v.push_back(false);
  cxx14::iter_swap(v.begin(), v.begin() + 1);   // 编译期失败
  return v[0] ? 0 : 1;
}
```

- **复现命令**（本机 gcc 15.2.0）：

```bash
g++ -std=c++98 -Wall -Wextra -pedantic \
    -I ~/桌面/tmp/cxx14-local/on_cxx98/src/include vb_iter_swap.cpp
```

- **实际输出**（逐字，取前 2 条）：

```
.../cxx14/detail/container/algorithm.hpp:150:50: error: cannot bind non-const lvalue reference
  of type ‘cxx14::_Bit_reference&’ to an rvalue of type ‘cxx14::_Bit_iterator::reference’
  {aka ‘cxx14::_Bit_reference’}
.../cxx14/detail/container/algorithm.hpp:151:30: error: cannot bind non-const lvalue reference
  of type ‘cxx14::_Bit_reference&’ to an rvalue of type ‘cxx14::_Bit_iterator::reference’
```

- **std 输出**（同一段语义，`-std=c++98` 与 `-std=c++14` 均 rc=0，运行结果正确）：

```cpp
#include <vector>
#include <algorithm>
int main(){ std::vector<bool> v; v.push_back(true); v.push_back(false);
           std::iter_swap(v.begin(), v.begin()+1); return v[0]?0:1; }   // rc=0, return 1
```

```
$ g++ -std=c++98 std_iter.cpp -o std_iter && ./std_iter; echo $?     # -> 1（v[0] 已交换为 false）
$ g++ -std=c++14 std_iter.cpp -o std_iter14 && ./std_iter14; echo $?  # -> 1
$ ssh centos6 'g++ -std=c++98 vb_sort_std.cpp'                        # GCC 4.4.7 宿主：rc=0
```

- **逐算法编译矩阵**（cxx14 侧 `-std=c++98`；std 侧 `-std=c++14` 全部可编译，两侧运行输出逐字节 SAME）：

| 算法 | cxx14 编译 | std 编译 | 运行值 |
|---|---|---|---|
| fill / fill_n / copy / copy_backward / count / find / equal / search | OK | OK | SAME |
| max_element / min_element / accumulate / transform / replace | OK | OK | SAME |
| for_each / generate / is_sorted / count_if / find_if / adjacent_find / minmax_element | OK | OK | SAME |
| **iter_swap / reverse / rotate / swap_ranges / remove / unique / partition** | **FAIL** | OK | （无法进入运行期） |
| **sort / stable_sort** | **FAIL**（另有 `algorithm.hpp:1555 move_if_noexcept(*__i)` 代理右值绑定失败） | OK | （无法进入运行期） |

- **可疑归属模块**：`container`（`vector<bool>` 未移植 GCC 的按值 `swap(_Bit_reference,…)`
  ADL 辅助，见 `/usr/include/c++/15/bits/stl_bvector.h:154`）+ `algorithm`（`move_if_noexcept`
  路径的代理引用处理）。两者都有责任面，主责建议记 `container`（缺辅助重载）——
  `cxx14::_Bit_reference`/`_Bit_iterator` 属 container 模块 owner。
- **复现目录**：`hunt-reports/evidence-umbrella/vb_iter_swap.cpp`、`vb_reverse.cpp`、
  `vb_sort_min.cpp`。

## 2. R2-UMBRELLA-002（P3 / B2）GCC 4.4.7（centos6 基线机）上 `cxx14::function<R(shared_ptr<T>,…)>` 从 `bind`/`mem_fn` 构造硬编译失败

- **现象**：将「以本库 `shared_ptr<T>` 为对象实参的成员函数」经 `bind` 或 `mem_fn` 包成
  `cxx14::function` 时，GCC 4.4.7 编译失败；同一份源码在新编译器（g++ 9/15、clang 22、
  ubuntu16 g++ 5.4）上编译运行正常。裸 `mem_fn(...)(sp, x)` 与裸 `bind(...)(sp, x)`
  在 4.4.7 上**可用**；失败点只在 `function` 构造的 SFINAE 探测路径。
- **分类**：B2（接口缺失；按 §0「纯编译期差异不算」口径属**边界情形**——不是报错文本差异，
  而是受支持基线编译器上合法用法不可用；C++98 可表达（新版 C++98 模式编译器可编译），
  契约 `docs/test-contract/functional.md` 未声明 GCC 4.4.7 限制 → 记 B2 候选，P3）。
- **最小复现**（`evidence-umbrella/m_bind_sptr.cpp`）：

```cpp
#include <cxx14/cxx14.hpp>
#include <cstdio>
struct Acc { int base; Acc(): base(5) {} int add(int x) const { return base + x; } };
int main() {
  using namespace cxx14::placeholders;
  cxx14::shared_ptr<Acc> sp(new Acc);
  int c = 3;
  cxx14::function<int(cxx14::shared_ptr<Acc>, int)> f = cxx14::bind(&Acc::add, _1, _2);
  std::printf("C=%d\n", f(sp, c));   // 期望 C=8
  return 0;
}
```

- **复现命令（失败）**：

```bash
# centos6 = 192.168.253.130，GCC 4.4.7 20120313（Round-3 矩阵基线机）
scp m_bind_sptr.cpp centos6:/tmp/hunt-umb/
ssh centos6 'cd /tmp/hunt-umb && mkdir -p include && tar xzf ...   # include 树见 TEAM-CONTEXT §5
             g++ -std=c++98 -I include m_bind_sptr.cpp -o m1'
```

- **实际输出**（逐字节摘要）：

```
include/cxx14/functional/mem_fn.hpp:593: 错误：对
  ‘cxx14::detail::functional::_Invoke_obj_deref<cxx14::shared_ptr<Acc> >::__get(
      const cxx14::shared_ptr<Acc>&)’的调用没有匹配的函数
include/cxx14/functional/invoke.hpp:93: 附注：备选为: static typename _Tp::element_type&
  cxx14::detail::functional::_Invoke_obj_deref<_Tp>::__get(_Tp&) [with _Tp = cxx14::shared_ptr<Acc>]
（实例化链：function.hpp:1565 __is_lvalue_callable_2 → function.hpp:1507 _Lvalue_conv_probe_2
  → mem_fn.hpp:593 / bind.hpp:1098）
```

- **std / 其它编译器对照**（同一源码，语义同 `std::function<int(std::shared_ptr<Acc>,int)> f = std::bind(...)`）：

| 编译器 | 编译 | 运行 |
|---|---|---|
| centos6 `/usr/local/bin/g++-9 -std=c++98` | rc=0 | `C=8` |
| 本机 g++ 15.2 / clang++ 22（`-std=c++98`，cxx14 侧） | rc=0 | `C=8` |
| ubuntu16 g++ 5.4.0（`-std=c++98`，cxx14 侧） | rc=0 | `C=8` |
| centos6 g++ 4.4.7（`-std=c++98`，cxx14 侧） | **FAIL** | — |

- **参数形态定位矩阵**（centos6 g++ 4.4.7，`-D F1..F6` 逐形态编译）：
  `F1 function<int(Acc*,int)> ← bind(&Acc::add,_1,_2)` OK、
  `F2 function<int(Acc&,int)>` OK、`F3 function<int(const Acc&,int)>` OK、
  `F4 function<int(Acc,int)>` OK、
  `F5 function<int(shared_ptr<Acc>,int)> ← mem_fn(&Acc::add)` **FAIL**、
  `F6 function<int(shared_ptr<Acc>,int)> ← bind(&Acc::add,_1,_2)` **FAIL**。
  → 触发条件 = `function` 的 lvalue-callable 探测实例化到「智能指针对象 INVOKE 回退」且
  形参走 `const _Obj&` 族；4.4.7 上该族被选中后 `_Invoke_obj_deref::__get` 缺少 `const _Tp&`
  重载（invoke.hpp:93 只有 `_Tp&`）。
- **可疑归属模块**：`functional`（`function.hpp` lvalue-callable probe × `mem_fn.hpp`/`invoke.hpp`
  const 引用族）；不涉及 smart_ptr 本身（裸 mem_fn/bind 调用在 4.4.7 正常）。
- **复现目录**：`hunt-reports/evidence-umbrella/m_bind_sptr.cpp`、`m_bind_forms.cpp`。

## 3. 覆盖矩阵（全部逐值/逐字节与 std 差分，结果 SAME）

方法：同一份语义源码双编译——被测侧 `g++ -std=c++98 -I <repo>/src/include`（`namespace UMB=cxx14`），
参考侧 `g++ -std=c++14`（`namespace UMB=std`，逐模块 include 标准头），运行输出 `diff`
逐字节比较；另做 ASan/UBSan/LSan、TSan、`-m32`、`-D_GLIBCXX_DEBUG`、多 TU 链接、
`-flto -Wodr`、centos6 GCC 4.4.7、ubuntu16 GCC 5.4、centos6 的 g++-9 C++98 模式复核。
探针源码全部留档于 `hunt-reports/evidence-umbrella/`。

| # | 探针 | 覆盖的跨模块组合 | 结果 |
|---|---|---|---|
| P1 | `p1_vec_shared.cpp` | `vector<shared_ptr<Tracked>>`：拷贝共享所有权、use_count、erase/resize/push_back、`sort/stable_sort`（按 pointee 比较）、析构计数 | SAME（gcc15/clang、-m32、`_GLIBCXX_DEBUG`、ASan/UBSan/LSan、centos6、ubuntu16） |
| P2 | `p3_algo_containers.cpp` | algorithm × 本库容器：vector/deque/list/forward_list + sort/stable_sort/partial_sort/nth_element/heap/unique/remove/transform/accumulate/lower_bound + `vector<std::string>`（宿主类型元素）+ `vector<pair>` | SAME（同上全环境） |
| P3 | `p4_functional.cpp` | bind/mem_fn/function/ref/cref 组合：嵌套 bind、成员函数/数据指针、shared_ptr 对象 INVOKE、容器 `vector<function>`、`map<string,function>`、function 作算法谓词、target/empty | SAME（gcc15；centos6 除 §2 的 K 行外 SAME；ubuntu16 SAME） |
| P4 | `p5_atomic_sptr.cpp` | 跨模块 smart_ptr × atomic：`atomic_load/store/exchange/compare_exchange_strong/weak`、失败时 expected 更新语义、use_count/析构计数 | SAME（gcc15、centos6、ASan；单线程） |
| P5 | `p6_selfswap.cpp` | 自赋值/自 tag 赋值、容器与 function 的 tag 移动（源清空）、swap、function 空态抛 `bad_function_call`、`map<string,shared_ptr>` move ctor | SAME |
| P6 | `p7_exception.cpp` | 异常安全：`vector<int>` sort 比较器中途抛 → 元素置换保持；`vector<shared_ptr>` sort 抛 → 无泄漏/无双重释放、容器可用；`vector<function>` 目标抛 → 异常类型原样传播且其余 function 可用 | SAME（+ ASan/UBSan/LSan 净；centos6/ubuntu16 SAME） |
| P7 | `p8_hosttypes.cpp` | 宿主类型进本库设施：`mem_fn(&std::string::size/c_str)`、`function` 存 `std::plus<std::string>`、`bind(cref)`；`std::vector<cxx14::shared_ptr>` + `std::sort`、`std::map<string, cxx14::shared_ptr>`、`std::vector<cxx14::function>`；`cxx14::vector<std::string>` 的 sort/insert/erase；`cxx14::map<std::string, shared_ptr>`；`cxx14::unordered_map<std::string,int>` | SAME（含 `-D_GLIBCXX_DEBUG`、ASan/UBSan/LSan；centos6/ubuntu16 SAME） |
| P8 | `p9_nested.cpp` | 嵌套容器：`map<string, vector<shared_ptr>>` 深拷贝/erase/clear/swap、`vector<map<string,shared_ptr>>`、tuple/pair 作 map/set 键、引用计数与实时对象计数 | SAME（含 -m32、ASan、centos6、ubuntu16） |
| P9 | `p10b_vbool.cpp` | `vector<bool>` × algorithm 的**可编译子集**运行正确性（count/find/any/all/none/mismatch/copy/fill_n/lower_bound/upper_bound/iterator 运算/flip） | SAME（两侧逐字节一致） |
| P10 | `p13_iterator.cpp` | iterator × container × algorithm：reverse_iterator 排序/查找/算术、distance/advance/next/prev、back_inserter/inserter/front_inserter、`make_move_iterator` + `copy` + `back_inserter` 搬 shared_ptr、deque/list 反向迭代器、const_iterator | SAME（含 -m32、centos6、ubuntu16） |
| P11 | `p14_fuzz.cpp` | 确定性 LCG 操作 fuzz（2000 步 vector / 1500 步 deque / list splice+merge+unique+reverse / 1000 步 map / 800 步 `vector<shared_ptr>` 含 sort+clear），逐检查点指纹 | SAME（两侧指纹逐字相同，live=0） |
| P12 | `p15_final.cpp` | `vector<unique_ptr>` 中间 insert/erase（tag 载体）、`map<string,unique_ptr>` 就地插入/move ctor/erase/clear、`unordered_set<shared_ptr,PtrHash,PtrEq>` 按 pointee 等价、`set<shared_ptr,PtrCmp>` 按值 find、type-erased 比较器（function/bind）进 sort、`transform(bind(&T::get,_1))` 于 shared_ptr 向量 | SAME（ASan/UBSan/LSan 净；centos6/ubuntu16 SAME） |
| P13 | `p16_misc.cpp` | 适配器与杂项：`priority_queue<shared_ptr,vector,cmp>`、`queue<function>`、`stack`、`array<int,3>` 作 vector 元素/`array<int,2>` 作 map 键、chrono duration/time_point 进 vector/map + duration_cast、`type_index` 作 map/set 键 | SAME（含 -m32、centos6、ubuntu16） |
| P14 | `p17_except.cpp` | error × functional × container：function 目标抛 → `current_exception` 捕获进 `vector<exception_ptr>`、跨上下文 `rethrow_exception`、空 exception_ptr 比较、`make_exception_ptr`、bind 目标经 for_each 抛的传播 | SAME（centos6/ubuntu16 SAME） |
| P15 | `p21_esft.cpp` | `enable_shared_from_this` 经容器/`shared_from_this`、节点间 `weak_ptr` 环打断、`map<string,weak_ptr>` 过期/加锁、`function<int&()>` 引用返回与写穿、`bind(&Node::v, _1)` 于 `shared_ptr` 对象、`unique_ptr` 自定义删除器状态在 vector/map 中的保持与逐次调用 | SAME（ASan/UBSan/LSan 净） |
| P16 | `p22_conc.cpp` | concurrency × functional × container × smart_ptr：2 生产者/2 消费者，`mutex/condition_variable/lock_guard/unique_lock` + `deque<function<int()>>` + `shared_ptr` 负载捕获进 bind，1000 任务确定性校验（consumed/sum/live/tasks_left） | SAME（std C++14 对照）；TSan 3 次 0 race report |
| P17 | `p20_wrap.cpp` | `vector<reference_wrapper<int>>` 排序/累加/写回、`reference_wrapper<T>` + mem_fn、`cxx14::exchange` 作用于 vector/list（move 载体，源清空）、`list::sort(function 比较器)`、bind 8 绑定实参、tuple 内含 vector 的拷贝/比较、`array<shared_ptr>` sort+拷贝引用计数 | SAME |

### 3.1 伞头专项（自足性 / 宏 / 宿主共存 / ODR）

| 项 | 做法 | 结果 |
|---|---|---|
| 伞头自足 | 单 TU 只 `#include <cxx14/cxx14.hpp>` 即用 vector/shared_ptr/unique_ptr/bind/mem_fn/function/sort/atomic/chrono 等；P1–P17 大量 TU 仅含伞头 | 通过 |
| 宿主 std 头**先**包含（C++98） | `<vector>/<memory>/<functional>/<map>/<string>/<algorithm>` 先，再伞头，两侧设施混用 | rc=0，运行正确（`std_interop` 既有测试同向） |
| 伞头**先**包含，宿主 std 头后（C++98） | 伞头 → `<vector>/<memory>/<algorithm>/<string>/<bitset>/<sstream>` → 混用 `std::sort`/`cxx14::sort`/`std::map`/`std::bitset` | rc=0 运行正确 |
| C++14 宿主共存（契约外模式 B-7） | `-std=c++14`：伞头 ↔ `<atomic>/<memory>/<vector>/<functional>/<thread>` 双向包含 + `std::atomic<int/long>`/`std::shared_ptr`/`cxx14::vector` 混用 | 双向 rc=0，**0 warning**，运行正确（`std::atomic` 正常 fetch_add） |
| 宏污染：宿主 `min/max` 函数式宏先定义 + 伞头 + 后续宿主头 | `-DPRE_MINMAX` 变体；伞头本身编译通过（in-tree `umbrella_minmax_macro_test` 同向），运行正确 | 通过（见 §4-4 的 std 同形边界说明） |
| 宏污染：`noexcept/constexpr/alignas/alignof/static_assert/nullptr/final` 先定义 + 伞头 | `-DPRE_KEYWORDS`：含后使用 vector/sort/atomic/shared_ptr/function/bind，运行值正确，0 warning | 通过（与契约 #4 A 类一致） |
| 宏污染：`ATOMIC_*` 先定义 | `-DPRE_ATOMIC`（预定义 `ATOMIC_INT_LOCK_FREE=0` 等）：库 `#ifndef` 保护尊重宿主定义，0 warning，`atomic<int>` 运行正确 | 通过（与契约 #6/#7 一致） |
| 重复包含 | 伞头显式包含两次 + `-include` 二次注入 | 通过（宏残留面按契约 #7） |
| ODR / 多 TU | 3 TU 不同 include 顺序（host-first / umbrella-first / main），各自实例化容器+shared_ptr+bind+function+tuple 并跨 TU 传递：`&make_pair<int,int>` 地址相等、`typeid(VecT).name()` 一致、hash 一致、运行值一致；`-O2/-O0/-O1` 混合链接；`-flto -Wodr` | 全部 0 warning/0 error，`odrprog` 与 LTO 版输出一致 |
| version | `cxx14::smart_ptr_module_version()` 与 `CXX14_VERSION_*` 宏一致性、`#if CXX14_VERSION_ATLEAST(...)` | 与契约 #8 口径一致（函数返回模块实现串，非包版本串，契约已声明） |

### 3.2 动态工具 / 平台矩阵

| 工具/环境 | 结果 |
|---|---|
| ASan+UBSan+LSan（gcc 15.2，`ASAN_OPTIONS=verify_asan_link_order=0`：本机全局 preload 环境需该开关） | P1–P9、P12、P14、P15、P16 全净：0 leak、0 runtime error |
| TSan（P4：4 线程 × 2000 轮 shared_ptr 原子槽 + 每线程 `vector<shared_ptr>` + function/bind；P16：生产者/消费者 deque<function> 1000 任务） | 两组均 0 race report；P4 live=0/total=8000/sum 确定；P16 consumed=1000、sum=249500、live=0（连续 3 次一致） |
| `-m32`（g++ 15.2 `-m32 -std=c++98`） | P1/P8/P10/P12/P13 SAME |
| `-D_GLIBCXX_DEBUG`（宿主 debug 迭代器 + 本库容器/算法/`std::string` 混用） | P1/P2/P7 SAME |
| centos6 GCC 4.4.7（C++98 侧）× g++-9 C++14（std 参考侧） | P1/P2/P4/P5/P6/P7/P8/P9/P10/P12/P13/P14 SAME（P3 除 §2 失败行外 SAME） |
| ubuntu16 GCC 5.4.0（C++98 侧）对照本机 std 输出 | P1/P2/P6/P7/P8/P9/P10/P12/P13/P14 SAME |
| clang++ 22（`-std=c++98`，伞头 + 关键探针） | 编译 0 warning，运行 SAME |

## 4. 已核实「不计缺陷」的面（对照契约/语言限制/std 同形）

1. **`std::distance/std::advance/std::copy/reverse` 等宿主 std 设施作用于 cxx14 迭代器编译失败**：
   `docs/test-contract/iterator.md:60`（#38）与 `:105` 已明确登记为 **B 类文档化边界**
   （cxx14 tag 与 std tag 不可兼容，探针 `probe/iterator/t54_reverse_host_interop.cpp`
   预期编译失败）；反方向（宿主迭代器 → cxx14 distance/advance，`__host_iterator_tag` 归一）
   可用并已验证。**非缺陷**。
2. **无 `result_type` 的可调用体经 `bind` 直接调用（不经 `function<R>`）硬失败**：
   `docs/test-contract/functional.md:122`（§2 #5）已声明弱结果类型边界（「无 `result_type`
   的可调用体经 bind 为 void 结果类型（绑定到 function<R> 时报错）」）；本次探针
   `for_each(..., bind(FnThrowNoResultType(), _1))` 的报错是该 B 类近似的延伸形态，
   契约已覆盖同一根因 → 不计。**注**：若 lead 认为「直接调用也应可用」属新边界，可另立
   条目（编译期，非运行期）。
3. **`std::vector<bool>` 的 `count()` 成员**：std 的 `vector<bool>` 也没有 `count`（那是
   bitset 接口）；本库同样没有 → 非缺陷（我最初探针的误用）。
4. **`min/max` 宏 + 先包含过任一宿主 C++ 头 + 伞头**：宿主 libstdc++ 的
   `bits/c++config.h:792-793` 自己 `#undef min/#undef max`（windows.h 卫生），因此
   「先包含宿主 C++ 头 → 用户定义 min/max → 再包含伞头（内部含 `<limits>`）」会因用户宏
   展开 `<limits>` 的 `min()/max()` 而报错；**同一序列在纯 std 侧（`-std=c++98` / `-std=c++14`，
   gcc 15）同样报错**（std parity）→ 非本库缺陷。伞头在「用户宏先定义、无前置宿主头」的
   真实 windows.h 场景下编译+运行正常（in-tree `umbrella_minmax_macro_test` 同向）。
5. **`<cxx14/...>` 双方向包含 C++14 宿主模式**：契约 `cxx14.md` §7 B-7 声明 C++11/17 宿主为
   契约外模式；本次实测该模式下双向包含 0 warning、运行正确，无额外问题。

## 5. 未覆盖 / 未解决项

- 未跑 win11（MSVC/Clang-cl）与 macOS：本 hunter 时间窗内只覆盖 Linux 三档编译器 + `-m32`；
  §2 的 GCC 4.4.7 缺口在 MSVC 上是否另有形态未验证（MSVC 属契约 D 类平台边界）。
- 未做 8 小时级并发压力/长时间 soak；TSan 压力为 4×2000 轮短跑。
- §1/§2 两条均为编译期接口缺口；**运行期 B1/B3 为 0**（本报告结论）。
- 未改任何产品源码/既有测试；所有实验代码在 `hunt-reports/evidence-umbrella/`（可复跑）。

## 6. 复现环境速查

```bash
REPO=~/桌面/tmp/cxx14-local/on_cxx98
I=$REPO/src/include
# 被测侧 / 参考侧（同一源码，-DUSE_STD 切 std 侧）
g++ -std=c++98 -Wall -Wextra -pedantic -I $I  pX.cpp -o pX_cxx
g++ -std=c++14 -Wall -Wextra -DUSE_STD      pX.cpp -o pX_std
./pX_cxx > cxx.out; ./pX_std > std.out; diff cxx.out std.out
# 老编译器：见 TEAM-CONTEXT §5（tar 同步 src → centos6/ubuntu16；centos6 用 g++ 4.4.7 / g++-9）
# sanitizer：g++ -fsanitize=address,undefined ...，运行时加 ASAN_OPTIONS=verify_asan_link_order=0
```
