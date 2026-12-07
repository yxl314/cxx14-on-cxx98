# R2-HUNT：container 关联容器（盲猎报告）

> 任务：task-10（Round-2 blind hunt，关联容器半区）
> 模块：`src/include/cxx14/container/` 的 `map`/`multimap`/`set`/`multiset`/`unordered_map`/
> `unordered_multimap`/`unordered_set`/`unordered_multiset`（支撑层 `detail/container/tree.hpp`、
> `hashtable.hpp`、`hashtable_policy.hpp` 通过探针间接覆盖）
> 口径：`docs/round2-hunting-spec.md`（只记 B1/B2/B3 运行期缺陷；语言限制、纯编译期差异、
> 契约已声明的 B/C/D 边界不记）；契约：`docs/test-contract/container-associative.md`
> 纪律：盲猎（未读 `第五轮bug审查.md`、未读 `reports/` 下历史结论）；未改产品源码与既有测试。
> 时间：2026-12-07，90 分钟窗内完成。

## 0. 结论

**未发现 B1 / B2 / B3 缺陷（0 条）。**

- 逐值/逐操作差分：22 项探针全部与 std C++14 **逐字节相同**（`evidence/run_local.log`）。
- 随机操作差分：6 个容器随机序列共 **14 006 条逐操作观测**（插入/删除/查找/越界/重复键/
  rehash 后的完整状态摘要）两侧相同（`evidence/fuzz.*.out`）。
- 跨编译器：gcc 4.4.7（centos6）、gcc 5.4.0（ubuntu16）、clang 22.1.2、`-m32` 32 位
  输出与 gcc 15.2 cxx14 基准 sha256 全部一致（`evidence/*_verify.log`）。
- 动态工具：ASan + UBSan + LSan 在全部探针与 6 个随机序列上 **0 报告**
  （`evidence/asan_verify.log`）。

报告下方给出覆盖矩阵、方法、环境与**「观察到但按口径不记缺陷」**的差异清单；无缺陷条目，
故无最小复现段（§4 要求无发现也须写清覆盖/工具/结论）。

## 1. 覆盖范围（本半区 8 个容器 × 接口族）

| # | 接口族 / 行为 | 覆盖方式（探针） | 结果 |
|---|---|---|---|
| 1 | 构造族：默认、比较器、比较器+分配器、单参分配器、范围、范围+比较器、范围+比较器+分配器、范围+桶数(+hash+eq)(+alloc)、拷贝、拷贝+分配器、tag 移动、tag 移动+分配器（8 容器全矩阵） | `probe_ctor_surface`、`probe_alloc2`、`probe_nodefault`、`probe_stateful2` | 与 std 一致 |
| 2 | 赋值：拷贝赋值、tag 移动赋值（含自赋值、分配器相等/不等两分支） | `probe_stateful2`、`probe_alloc2`、`probe_edge` | 与 std 一致（自 tag 赋值见 §4 注 1） |
| 3 | 迭代器：begin/end/cbegin/cend/rbegin/rend/crbegin/crend、iterator→const_iterator、局部迭代器（桶） | `probe_ordered`、`probe_unordered`、`probe_edge` | 与 std 一致 |
| 4 | 容量：empty/size/max_size | 全部探针 | 语义一致（数值见 §4 注 2） |
| 5 | 修改器：clear、insert(value/tag/hint/range/std::pair 互操作)、emplace(0/1/2 元)、emplace_hint(0/1/2 元)、erase(iterator/const_iterator/key/range)、swap（成员/ADL/自 swap） | `probe_ordered`、`probe_unordered`、`probe_adv`、`probe_emplace0`、`probe_edge`、随机序列 | 与 std 一致 |
| 6 | 重复键语义：map/set 唯一键拒绝并返回既有元素、multimap/multiset 全插入、等价键组内插入序（含 hint 插入）、count/equal_range 长度、erase(key) 删除整组 | `probe_ordered`、`probe_equiv`、随机序列 | 与 std 一致 |
| 7 | 查找：count/find/lower_bound/upper_bound/equal_range（const/非 const）、透明比较器异构查找（有序 4 容器） | `probe_ordered`、`probe_adv`、`probe_stateful2`、`probe_equiv` | 与 std 一致 |
| 8 | 观察器：key_comp/value_comp、hash_function/key_eq（有状态 functor 的拷贝/赋值/swap/tag 移动传播） | `probe_stateful2`、`probe_adv` | 与 std 一致 |
| 9 | map 专属：at（越界抛 `std::out_of_range`，空容器/const 形态）、operator[]（缺键插入默认值、已有键不覆盖、tag 键已存在时不消耗实参） | `probe_ordered`、`probe_unordered`、`probe_edge`、`probe_tagkey` | 与 std 一致 |
| 10 | 无序桶接口：bucket_count/max_bucket_count/bucket_size/bucket(key)、Σbucket_size==size、local begin/end/cbegin/cend、每桶遍历数==bucket_size | `probe_unordered`、`probe_edge`、`probe_final`、随机序列 | 与 std 一致 |
| 11 | 哈希策略：load_factor/max_load_factor（含 0.25/0.1/2.0 调整）、rehash(n)（含 rehash(0)、巨量失败）、reserve(n)（含 n<size） | `probe_unordered`、`probe_policy`、随机序列 | 与 std 一致（invariant 全部成立） |
| 12 | 迭代器/引用稳定性：rehash 后引用与指针保持有效、reserve 未 rehash 时迭代器有效、有序容器插入不失效/erase 仅失效被删元素、swap/tag 移动后引用随节点转移 | `probe_edge`、`probe_final` | 与 std 一致 |
| 13 | 非成员比较：有序容器 6 个运算符（字典序）、无序容器 ==/!=（唯一键逐键、multimap/multiset 按等价键组多重集比较） | `probe_ordered`、`probe_unordered`、`probe_stateful2` | 与 std 一致 |
| 14 | 异常安全：比较器/哈希器/key_equal 抛异常（含哈希全碰撞下的 eq 抛出）时容器不变且可用；元素拷贝抛异常；分配失败（insert/copy ctor/copy assign/rehash 期）；erase 不抛；alloc/dealloc 配平 | `probe_except_alloc`、`probe_except2` | 与 std 一致、无泄漏 |
| 15 | 有状态分配器：get_allocator 身份、拷贝构造/拷贝赋值/tag 移动+分配器（相等→O(1) 接管、不等→重建后清源）、跨 allocator 释放检测 | `probe_alloc2`（8 容器，owner 逐指针校验） | 与 std 一致，`badfree=0` |
| 16 | 不可默认构造的 Compare/Hasher/KeyEqual/Allocator（容器不得额外要求默认构造） | `probe_nodefault` | 与 std 一致 |
| 17 | 等价类语义（比较器/eq 把不同 key 归为等价：`a~b iff a%7==b%7`）下 8 容器的插入/查找/边界/删除/相等 | `probe_equiv` | 与 std 一致 |
| 18 | 非平凡 key：`std::string`/`std::wstring` 键（默认 hash 特化、比较）、move-only 键（`cxx14::unique_ptr` 经 tag 载体） | `probe_final`、`probe_moveonly_key`（cxx14-only 冒烟） | 与 std 一致 / 无泄漏 |

**随机操作差分**（`probe_fuzz`，每步打印操作结果 + 全容器状态摘要，两侧逐行 diff）：

| 容器 | 操作数 | 覆盖操作 |
|---|---|---|
| `map` / `unordered_map` | 3000 / 3000 | insert/insert-dup/erase(key)/erase(iterator)/operator[]/find/lower+upper_bound(仅 map)/count/equal_range/at/rehash |
| `multimap` / `unordered_multimap` | 2000 / 2000 | insert/hint-insert(有效与无效 hint)/erase(key)/erase(iterator)/equal_range 的组内序与计数 |
| `set` / `unordered_set` | 2000 / 2000 | insert/erase(key)/erase(iterator, 仅有序)/find/equal_range/rehash |

## 2. 方法与工具（实际使用）

1. **std C++14 差分**：同一份 probe 源码，`g++ -std=c++98 -I on_cxx98/src/include`（cxx14 侧）
   与 `g++ -DUSE_STD -std=c++14`（std 侧）分别编译运行，输出逐行 diff（`run_all.sh`）。
2. **边界矩阵**：空/单元素/重复键/极大极小键（含 `0x7f7f7f7f`、负数）、键空间 ±40、越界查询、
   0 元 emplace/emplace_hint、错误 hint、等价类 key、非默认构造 functor/allocator。
3. **异常注入**：armed 比较器/哈希器/key_equal（含全碰撞 hash 下 eq 抛出）、分配器定点失败
   （insert / copy ctor / copy assign / 触发 rehash 的 insert）。
4. **分配器探针**：带 id 的有状态 allocator + 逐指针 owner 记录，检测跨 allocator deallocate
   （`badfree`）、alloc/dealloc 配平、get_allocator 身份、相等/不等两分支。
5. **动态工具**：ASan + UBSan + LSan（本机 gcc 15.2）；`_GLIBCXX_DEBUG` 对 cxx14 命名空间容器
   不适用（库自带独立实现，不消费 std 容器），故未作为独立项（见 §5 限制）。
6. **老编译器**：centos6 gcc 4.4.7、ubuntu16 gcc 5.4.0；**-m32** 32 位；**clang 22.1.2**。
7. **契约对照**：逐条核对 `container-associative.md` §1.1/§1.2 A/B/C/D 判定与 §6 边界声明；
   A 类行为按 std 逐值比对，B 类（tag 载体/透明比较器/allocator 近似）按**声明语义**验证。

## 3. 复现命令与证据

最小复现工程：`hunt-reports/container-assoc/`（16 个探针 + 运行脚本），证据：
`hunt-reports/container-assoc/evidence/`（README 说明各文件）。

```bash
cd /home/wpx/桌面/tmp/cxx14-local/hunt-reports/container-assoc
./run_all.sh /tmp/r2hunt-assoc2
# 期望最后一行：ALL PROBES IDENTICAL TO std C++14

# 单探针示例（本机）
INC=-I ../../on_cxx98/src/include
g++ -std=c++98 $INC -O1 probe_equiv.cpp -o /tmp/eq.c14 && /tmp/eq.c14 > /tmp/eq.c14.out
g++ -std=c++14 -DUSE_STD -O1 probe_equiv.cpp -o /tmp/eq.std && /tmp/eq.std > /tmp/eq.std.out
diff /tmp/eq.c14.out /tmp/eq.std.out && echo IDENTICAL     # 无输出 = 一致

# 老编译器（探针已 scp 到远端 ~/r2hunt-assoc2/，include 为仓库 src/include 的 tar 副本）
ssh centos6 'cd ~/r2hunt-assoc2 && g++ -std=c++98 -I include -O1 probe_equiv.cpp -o p && ./p'
ssh ubuntu16 'cd ~/r2hunt-assoc2 && g++ -std=c++98 -I include -O1 probe_equiv.cpp -o p && ./p'
# -m32
g++ -m32 -std=c++98 $INC -O1 probe_equiv.cpp -o /tmp/eq32 && /tmp/eq32
# ASan/UBSan/LSan
g++ -std=c++98 $INC -g -O1 -fsanitize=address,undefined \
    -fno-sanitize=signed-integer-overflow probe_equiv.cpp -o /tmp/eq.asan
ASAN_OPTIONS=verify_asan_link_order=0:detect_leaks=1 /tmp/eq.asan
```

证据摘要（详见 `evidence/`）：

| 项 | 结果 |
|---|---|
| 本机 22 项差分 | 全部逐字节相同（`run_local.log`） |
| 随机序列 14 006 条观测 | 全部相同（`fuzz.*.c14.out` vs `fuzz.*.std.out`） |
| centos6 gcc 4.4.7 | 21/21 输出 sha256 == 本机 cxx14 基准（`remote_verify.log`） |
| ubuntu16 gcc 5.4.0 | 21/21 相同（`remote_verify.log`） |
| -m32 32 位 | 21/21 相同（`m32_verify.log`） |
| clang 22.1.2 | 22/22 相同（`clang_verify.log`） |
| ASan+UBSan+LSan | 22/22 干净，0 报告（`asan_verify.log`） |

## 4. 观察到但按口径**不记缺陷**的差异（逐条说明理由）

1. **自 tag 移动赋值的源容器状态**：`m = cxx14::move(m)` 后 cxx14 为安全 no-op（size 不变），
   libstdc++ 会清空（size=0）。C++14 对 self-move-assignment 只要求「valid but unspecified」，
   契约 §1.1 #3 明确声明「自 tag 赋值安全 no-op」→ 不记。
2. **`max_size()` / `max_bucket_count()` 的数值**：实现定义。例：无序 64 位 cxx14 报
   `max_size=2305843009213693951`，libstdc++ 报 `576460752303423487`；32 位
   `max_bucket_count` 268435455 vs 178956970。std 不要求跨实现一致，两者均为理论上界 →
   不记（比较仅用 `>=1`、invariant 与相对关系）。
3. **移动/构造路径的分配次数**：例如无序容器 tag 移动构造 cxx14 分配 1 次桶数组、libstdc++
   0 次；拷贝+分配器的路径常数不同。分配次数不属于 std 语义（复杂度类同为 O(1)/O(n)）→ 不记。
4. **`rehash(n)`（n > max_bucket_count）的异常类型**：`container-associative.md` 未声明该边界；
   实测 cxx14 与**宿主 libstdc++ 15.2 行为相同**（抛 `bad_alloc`，而非标准文本的
   `length_error`；因 `max_bucket_count` 实现定义，构造该输入的 `max+1` 也可能溢出）→
   非 cxx14 特有偏差，不记。
5. **`set::value_compare` 是 `key_compare` 的 typedef（而非独立的嵌套类）**：纯类型标识
   差异（编译期），运行期行为一致 → 按口径不记。
6. **C++98 载体边界（契约已声明）**：`insert(hint, std::make_pair(move(k),v))` 无转发入口；
   `set<unique_ptr>` 1 元 emplace/insert(tag)、move-only mapped 的 `m[k]`/`insert(value)`
   等不可用——契约 §6 #2/#3 声明为语言载体近似 → 不记。
7. **C/D 类不提供项**：`initializer_list`、`insert_or_assign`、`try_emplace`、node handle、
   `contains`、无序容器异构查找（C++20）——按契约 §1.4 不提供，负向用例已锁定 → 不记。
8. **有状态分配器的 POCMA/POCS/is_always_equal**：本库以「运行期 allocator 相等性」近似，
   契约 §1.2 #13/#14 与 §6 A-011 已声明 → 按声明语义验证（相等铺路/不等重建），与声明一致，
   不记。

## 5. 未覆盖 / 限制（如实说明）

1. **并发**：关联容器无内建同步，标准亦不要求；本次不做多线程访问测试（不属该模块契约）。
2. **MSVC / Windows（win11）**：任务时限内未覆盖（方法清单中为可选环境）；已用
   gcc 4.4.7/5.4/15.2、clang 22、-m32 覆盖主要 ABI/编译器差异面。
3. **`_GLIBCXX_DEBUG`**：作用于宿主 `std::` 容器；cxx14 关联容器为自带实现（不消费 std
   容器），该宏不改变其代码路径，故未作为独立判据（改以 ASan/UBSan/LSan 覆盖越界/UB/泄漏）。
4. **契约 C/D 类负向用例**未重复执行（既有 8 条负向用例已锁定「不提供」）。
5. **复杂度**（大 O 上界）：仅以既有契约 §5 计数器证据为准，本次未重复计数；本次随机序列
   规模（≤3000 元素）下未观察到行为退化。

## 6. 盲猎纪律声明

- 未阅读 `第五轮bug审查.md`；未阅读 `reports/` 目录下任何历史缺陷清单/结论；未参考既有
  `R2-HUNT-*` 报告。
- 仅使用：`docs/round2-hunting-spec.md`、`docs/test-contract/container-associative.md`
  与产品源码/头文件本身。
- 未修改任何产品源码与既有测试；全部实验代码与证据位于
  `hunt-reports/container-assoc/`（探针 `.cpp`、`run_all.sh`、`evidence/`）。
