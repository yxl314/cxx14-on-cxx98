# container 签名级接口探针记录（task-61）

> 基线：`probe/base` = 95e43b0（分支 `probe/rev-consumer`，worktree `_wt/rev-consumer-probe`）。
> 契约：`docs/test-contract/container-sequences.md`（125 行接口表）、
> `docs/test-contract/container-associative.md`（38 行接口表）。
> 规范：`docs/test-spec.md` §5.6（签名级探针）；宏：`tests/api_probe/conformance.hpp`。

## 1. 探针文件与覆盖账

| 文件 | 契约行标记 | 内容 |
|---|---|---|
| `tests/unit/container/api_conformance_sequences_test.cpp` | 115（`container-sequences:1-66,69-90,92-114,121-124`） | array 14 行、vector 38 行（含 vector<bool>）、deque 14 行、list 22 行、forward_list 23 行、B 类边界 4 行（第 125 行门禁解析器未收录，仍补 `max_size` 探针） |
| `tests/unit/container/api_conformance_associative_test.cpp` | 30（`container-associative:1-30`） | 有序 11、无序 15、adapters 4（queue/stack/priority_queue/比较口径） |
| **合计** | **145** | 对齐门禁：160 条接口行中的 145 条 A/B 行；C/D 15 行由既有负向用例覆盖 |

门禁输出（PASS）：

```
python3 tools/conformance_guard.py --repo . --module container --gate
公开接口签名级探针门禁：1 个模块 / 160 条接口契约行
  container      契约行=160  探针标记=145  探针文件=2
PASS：每个 A/B 接口契约行都有签名级编译期探针；每个 C/D 行都有负向用例
```

探针规则落实：
- 每个标记块 ≥1 个 `CXX14_CONFORMANCE_*` 宏；每个 TEST 真实调用接口（不只取地址），
  以满足覆盖率「函数体进分母即必须执行」的约束（见同任务 `_review/container-coverage-gaps.md`）。
- 逐个锁定重载：`insert(pos,v)/(pos,n,v)/(pos,first,last)/(pos,tag)`、
  `emplace(pos,args)`/`emplace_back`/`emplace_front`/`emplace_after`/`emplace_hint` 各元数、
  `erase(pos)/(first,last)`、`push_back/push_front/insert_after` 的拷贝与 tag 形态、
  `splice`/`splice_after` 三形态、`fill/range` 形态均分开锁定，且用 **const_iterator 形态**
  锁定 C++14 签名（历史 F-01 缺陷藏身处）。
- 模板边界真实实例化：迭代器类别（指针/双向/前向/随机访问）、比较器/哈希/分配器类型、
  透明比较器（`is_transparent`，B 类）、0~8 元 emplace（`Many`/`ManyA` 辅助类型，
  9 元由负向用例证明无重载）、`vector<bool>` 全部接口、`type_index` 键。
- 探针文件无条件编译；含逗号类型先 typedef；全部 C++98 语法。

## 2. 新发现接口缺陷（先红后绿，已修复）

### BUG-CONTAINER-TAG-001：`list` 的 tag 移动入口不可实例化（scalar 类型）
- 契约行：`container-sequences:77`（`insert(pos, tag)`）、`:80`（`push_back/push_front` tag 形态）。
- 现象：锁定 `list<int>::insert(const_iterator, const tag<int>&)` /
  `push_back(const tag<int>&)` / `push_front(const tag<int>&)` 的成员指针时**编译失败**
  （基线 95e43b0）：
  ```
  include/cxx14/variadic/variadic.hpp:217: error: cannot convert 'const cxx14::tag<int>' to 'int' in initialization
    ... required from _M_create_node(const cxx14::tag<_Tp>&)   (list.hpp:715)
    ... required from list::insert(const_iterator, const tag<_Tp>&) (list.hpp:1136)
  ```
- 归因：`_M_create_node(const tag<value_type>&)` 直接把 `tag` 交给
  `allocator_traits::construct`，标量/无 tag 构造类型无法从 `tag<T>` 构造；
  C++14 `T&&` 入口应在「有 tag 移动构造 → 转移，否则拷贝」之间分派。
- 修复：`include/cxx14/container/list.hpp` 增加 `__list_construct_tag` 分派
  （`move_detail::has_tag_ctor<T>` 判定），`_M_create_node(tag)` 改走该分派。
- 红证据：`_review/tag-red.txt` + `_review/red_list_tag.cpp`；绿灯：修复后成员指针探针
  与 `list` 全部探针 0 warning 编译通过。
- 语义：修复前 tag 入口对 scalar **编译期不可用**（并非「退化拷贝」）；修复后
  `list<int>` 的 tag 插入/前后插入可真实调用（移动=拷贝语义，std 等价）。

### BUG-CONTAINER-TAG-002：`forward_list` 的 tag 移动入口不可实例化（scalar 类型）
- 契约行：`container-sequences:101`（`insert_after(pos, tag)`）、`:104`（`push_front` tag 形态）。
- 现象/归因/修复：与 001 同源（`forward_list.hpp:661` 的 `_M_create_node(tag)` 未分派）；
  修复为 `__fwd_list_construct_tag` 分派。
- 红证据：`_review/tag-red.txt` + `_review/red_fl_tag.cpp`。

> 关键点：这类缺陷**不会被行为测试抓到**——行为测试调用 tag 入口时若编译失败会先红，
> 但历史用例只覆盖可编译形态（或不触发该重载的代码路径）；行覆盖率也无法度量
> 「模板未实例化」。成员指针精确签名探针使「声明存在但不可实例化」变成硬编译错误。

## 3. 其他

- vector/deque 的 tag 入口（`insert/push_back/push_front`）探针直接通过：两者已有
  `__vector_construct_tag` 分派。
- 有序/无序/adapters 探针全部编译通过；无其他接口级差异（`get_allocator` 由私有基类继承，
  成员指针转换受 inaccessible-base 限制，改用「真实调用 + 返回类型 `TYPE` 锁定」）。
- `_review/tag-red.txt` 为基线红证据；修复后同一探针文件绿灯。
