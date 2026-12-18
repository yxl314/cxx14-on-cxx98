# bitset 模块 1.1.3 第一轮属性验证（特殊成员 / default / delete / 访问控制）

| 项 | 内容 |
|---|---|
| 版本 | **1.1.3 第一轮**（属性族：特殊成员 / `=delete` / `=default` / 访问控制） |
| 模块 | bitset（`include/cxx14/bitset/bitset.hpp`；`tests/unit/bitset/**`） |
| worktree / 分支 | `/home/wpx/桌面/tmp/cxx14-113-worktrees/bitset` / `ver113/bitset`（基于 1.1.2 `53e99d18` 新建独立 worktree） |
| 参考 | C++14 [bitset.reference]/[bitset.members]；vendored GCC 6.4 `third_party/gcc-6.4/include/c++/6/bitset`；host libstdc++ 15 / libc++（C++14 标准符合口径）对拍 |
| 审计维度 | `bitset` / `reference` / `hash` 的特殊成员（默认/拷贝/移动/析构、trivial、standard-layout、aggregate）、`=delete`/private 未定义、`explicit` 构造边界、成员与基类访问控制 |
| 结论 | **P0 = 1（已修复）**：`bitset::reference` 的 `(bitset&, size_t)` 构造在 1.1.2 及更早为 **public**（沿用 GCC 6.4 历史实现扩展），而 C++14 标准与现行 std（libstdc++ 15 / libc++）均不公开该构造 → **访问控制失效**（外部可直接构造代理；`is_constructible<reference, bitset&, size_t>` cxx14=1 vs std=0）。已收紧为 private（`bitset` 已是 friend，`operator[]` 不受影响）。修复后 44 项特殊成员/访问 traits 与 std **0 项不一致**。P1/B = 0；P2 = 4 项（保留名内部助手访问面、`is_destructible` C++98 降级、reference 默认构造诊断、API surface 文档同步） |
| 测试 | 新增 `tests/unit/bitset/special_members_test.cpp`（9 TEST，纯 C++98、黑盒、GLOB 自动注册） |
| 源码改动 | `include/cxx14/bitset/bitset.hpp`：`reference(bitset&, size_t)` 移入 private（+ 注释）；其余无改动 |
| 结果 | bitset 单元 **10/10 PASS**；全量 ctest **288/288 PASS**；属性探针 **24/24 PASS**；负向 3/3 PASS；测试纯净度 R1–R8 PASS；契约对账 5/5 PASS；include 粒度 PASS；license bad=0 |

## 1. 审计口径

- **P0**：删除/私有接口变成公开可调用；C++14 不公开的构造/成员在 cxx14 公开可调用；move-only 变可拷贝；`=default` 改变 trivial/aggregate；访问控制失效。
- **P1 / B**：C++98 不可精确表达的属性（noexcept/constexpr/move 等，其他属性轮）。
- **P2**：保留名内部名政策、诊断差异、跨模块 trait 近似、测试/文档缺口。

**bitset 模块特殊成员/访问实体全景**：

| 实体 | C++14 属性 | cxx14 1.1.2 现状 | 判定 |
|---|---|---|---|
| `bitset<N>` 默认构造 | public；全零；用户提供（非 trivial default ctor） | 一致 | A |
| `bitset<N>` 拷贝构造/拷贝赋值/移动构造/移动赋值/析构 | 隐式声明；拷贝/移动/析构均 trivial（trivially copyable、standard layout） | C++14 档与 std 逐项一致；C++98 目标档退化拷贝（无移动语义，B） | A（trivial 性/布局）；move 语言级 B |
| `bitset<N>::reference` 拷贝构造/拷贝赋值/析构/`operator bool`/`operator~`/`flip` | public（拷贝构造 public；非 trivially copyable；standard layout） | 一致 | A |
| `bitset<N>::reference` 默认构造 | 不公开（GCC 6.4 private 未定义；libstdc++ 15 private/`= delete` 语义；libc++ private） | private 未定义 | A（诊断 P2） |
| **`bitset<N>::reference(bitset&, size_t)`** | **非公开接口**（C++14 [bitset.reference] 只列 public 成员；libstdc++ 15 与 libc++ 均 private；GCC 6.4 的 public 为历史实现扩展） | **public**（1.1.2 及更早） | **P0（已修复 → private）** |
| `bitset` 私有基类 `_Base_bitset` / `reference` 数据成员 `_M_wp/_M_bpos` / `_M_check` 等 | private（外部不可访问） | private（外部访问被拒） | A |
| `bitset` 字符串/`const CharT*` 构造 | `explicit`；uint64 构造非 explicit | 一致（traits 对拍：`is_constructible` 真、`is_convertible` 假） | A |
| `_Unchecked_*` / `_Find_first/_Find_next` | SGI 扩展（GCC 6.4 与 host 均 public；契约 #53/#54 B 行） | public | A（B 扩展） |
| `_M_copy_from_ptr/_M_copy_from_string/_M_copy_to_string` | `_M_` 保留名内部助手：GCC 6.4 public；host 15 已移入 private | public（沿用 GCC 6.4） | P2（保留名政策；见 §4） |
| `hash<bitset<N>>` | 默认构造/拷贝/`operator() const`；trivially copyable | 一致 | A |
| `_Base_bitset` / `_Temporary_buffer` 等内部类型名 | 实现保留名 | 公开可见（`_` + 大写保留名） | P2（保留名政策） |

## 2. P0 详情（已修复）：`bitset::reference` 构造访问控制失效

### 2.1 缺陷

C++14 `[bitset.reference]` 只规定 `reference` 的公开成员（析构、`operator=`、`operator~`、
`operator bool`、`flip`）；`reference` 对象由 `bitset::operator[]` 产生，其
`(bitset&, size_t)` 构造**不是公开接口**：

- host libstdc++ 15（`include/c++/15/bitset:876`）与 libc++ 均为 **private**（`std::is_constructible<std::bitset<8>::reference, std::bitset<8>&, size_t>` = 0）；
- GCC 6.4 vendored（`third_party/gcc-6.4/include/c++/6/bitset:809`）把它写在 `public:` —— 属旧实现扩展（后续 libstdc++ 已收紧）。

cxx14 1.1.2 及更早逐行沿用 GCC 6.4 的 public 构造：

- 外部可直接写 `cxx14::bitset<8>::reference r(b, 0);`（1.1.2 基线编译并运行成功）；
- `cxx14::is_constructible<reference, bitset&, size_t>` = **1** vs std = **0**（44 项特殊成员/访问
  traits 中唯一不一致项）→ **访问控制失效**（1.1.3 风险清单第 4 项），判 **P0**。

### 2.2 修复

`include/cxx14/bitset/bitset.hpp`：把 `reference(bitset& __b, size_t __pos)` 移入
`private:` 区（与 `reference()` 默认构造、`_M_wp`/`_M_bpos` 同区）；`friend class bitset;`
已存在，`bitset::operator[]` 照常构造代理；`reference` 的拷贝构造仍为隐式 public。

### 2.3 证据（before / after / std）

| 档 | 命令/探针 | 结果 |
|---|---|---|
| 1.1.2 基线 | `g++ -std=c++98 -I <1.1.2 include> cases/neg_reference_direct_ctor.cpp` | **编译并运行成功**：`direct ctor ok bit0=1`（`logs/p0_before_base_direct_ctor.log`） |
| 1.1.2 基线 traits | `cases/traits14.cpp`（对 1.1.2 头 + std 同 TU 对拍） | `is_constructible<reference, bitset&, size_t>: cxx14=1 std=0`（`logs/p0_before_worktree_traits.log`） |
| 1.1.3 修复后 | 同探针对 worktree | 编译失败：`... reference(cxx14::bitset<_Nb>&, std::size_t) ... is private within this context`（`logs/p0_after_fix_direct_ctor.log`） |
| std/C++14 参考 | `g++ -std=c++14 -DUSE_STD` 同探针 | 编译失败：`std::bitset<_Nb>::reference::reference(...) is private within this context`（`logs/p0_std_direct_ctor.log`） |
| 修复后 traits | `cases/traits14.cpp` | **0 项不一致**；`is_constructible<reference, bitset&, size_t>: cxx14=0 std=0`（`logs/after_fix_traits.log`） |
| 公开面回归 | `pos_public_reference_members.cpp`（三档） | 编译+运行通过；cxx98 与 std 输出逐字节一致（`_Find_first/_Find_next`、copy/assign/flip/`~`/bool/hash） |
| 既有测试 | bitset 单元 10/10、全量 ctest 288/288 | 全部 PASS（无既有测试直接构造 `reference`） |

### 2.4 影响与兼容性

- **无源码级破坏**：合法 C++14 用法只能经 `operator[]` 获取 `reference`；`reference` 拷贝构造/
  赋值/析构/`flip`/`~`/bool 全部保持 public。既有 bitset 单测、集成测试、伞头自足测试全部通过。
- 若用户代码曾直接 `bitset<N>::reference r(b, pos)` 构造代理（依赖 GCC 6.4 实现扩展），
  该用法在 C++14 标准下不可移植，属本次 P0 收紧对象；替代写法即 `b[pos]`。
- header-only 模板，无 ABI 影响。

## 3. 特殊成员 / traits 对拍矩阵（P0 专项）

> 探针：`/home/wpx/桌面/tmp/cxx14-113-probes/bitset/cases/traits14.cpp`（C++14 档，同一 TU 内
> `cxx14::` 与 `std::` 逐项对拍 44 行）；修复后 **0 项不一致**（修复前唯一不一致即 §2 的
> `is_constructible<reference, bitset&, size_t>`）。
> `SpecialTest` 列 = 新增 `tests/unit/bitset/special_members_test.cpp`。

| # | 实体 / 属性 | std/C++14 | cxx14（C++14 档） | cxx14（C++98 目标档） | 判定 | 证据 |
|---|---|---|---|---|---|---|
| 1 | `bitset<8>` default/copy/move constructible、copy/move assignable、destructible | 全 1 | 全 1 | 全 1（move 由拷贝近似，C++98 无移动） | A | `SpecialTest.BitsetSpecialMemberTraits` |
| 2 | `bitset<8>` trivially copy/move constructible/assignable/destructible、trivially copyable、standard layout | 全 1 | 全 1 | 全 1 | A | 同上；traits 对拍 |
| 3 | `bitset<0>` 特殊成员与 trivially copyable/standard layout | 全 1 | 全 1 | 全 1 | A | 同上；`SpecialTest.ZeroWidthAndLargeBitsetCopy` |
| 4 | `reference` default constructible | 0 | 0 | 0 | A | `SpecialTest.ReferenceSpecialMemberTraits`；探针 `neg_default_reference`（三档 FAIL） |
| 5 | `reference` copy/move constructible、copy/move assignable | 全 1 | 全 1 | 全 1 | A | 同上 |
| 6 | `reference` trivially copyable | 0 | 0 | 0 | A | 同上 |
| 7 | `reference` standard layout | 1 | 1 | 1 | A | 同上 |
| 8 | **`is_constructible<reference, bitset&, size_t>`** | **0** | **0（修复后；修复前 1）** | **0** | **P0 修复** | §2；`ReferenceSpecialMemberTraits` |
| 9 | `is_constructible<reference, const bitset&, size_t>` | 0 | 0 | 0 | A | 同上 |
| 10 | `is_convertible<reference, bool>` / `is_convertible<bool, reference>` / `is_constructible<reference, bool>` | 1 / 0 / 0 | 1 / 0 / 0 | 1 / 0 / 0 | A | 同上；探针 `neg_bool_to_reference`（三档 FAIL） |
| 11 | `hash<bitset<8>>` default/copy constructible、trivially copyable、const 调用 | 1/1/1/1 | 1/1/1/1 | 1/1/1/1 | A | `SpecialTest.HashSpecialMembers`；traits 对拍 |
| 12 | `is_constructible<bitset, const char*>` / `is_convertible<const char*, bitset>` | 1 / 0 | 1 / 0 | 1 / 0 | A | `SpecialTest.ExplicitConstructionBoundary` |
| 13 | `is_convertible<uint64, bitset>`（uint64 构造非 explicit） | 1 | 1 | 1 | A | 同上 |
| 14 | `is_destructible<reference>` | 1 | 1 | **0**（type_traits C++98 降级，见 §4-P2-2） | 跨模块 P2 | traits 对拍；`/tmp/a113/des98` 观察 |

## 4. 访问控制矩阵与 P2 登记

### 4.1 访问控制（否定形态：std 与 cxx14 均拒绝）

| # | 场景 | std/C++14 | cxx14/C++98 | cxx14/C++14 档 | 判定 | 证据 |
|---|---|---|---|---|---|---|
| 15 | 直接构造 `reference(bitset&, size_t)` | 拒绝（private） | 拒绝（private，**1.1.2 前后对比见 §2**） | 拒绝 | **P0 修复** | `neg_reference_direct_ctor`（三档 FAIL；1.1.2 基线曾 PASS） |
| 16 | 默认构造 `reference` | 拒绝 | 拒绝 | 拒绝 | A | `neg_default_reference`；既有负向 `neg_bitset_reference_default_ctor.cpp` |
| 17 | 访问 `reference::_M_wp`（private） | 拒绝 | 拒绝 | 拒绝 | A | `neg_private_members`（三档 FAIL） |
| 18 | 访问 `bitset::_M_check`（private） | 拒绝 | 拒绝 | 拒绝 | A | 同上 |
| 19 | 外部转私有基类 `_Base_bitset` | 拒绝 | 拒绝 | 拒绝 | A | `neg_private_base`（三档 FAIL） |
| 20 | `bool` 隐式/显式构造 `reference` | 拒绝 | 拒绝 | 拒绝 | A | `neg_bool_to_reference`（三档 FAIL） |

### 4.2 P2（登记，不改）

| # | 项 | 说明 | 证据 |
|---|---|---|---|
| P2-1 | `_M_copy_from_ptr/_M_copy_from_string/_M_copy_to_string` 等 `_M_` 保留名内部助手在 cxx14 为 public（沿用 GCC 6.4）；host libstdc++ 15 已移入 private | `_M_` 前缀为保留名（用户不可移植使用）；GCC 6.4 基线同为 public；收紧需为 free `operator>>/<<` 增补 friend 声明并改动实现结构，属内部名政策（与 1.1.0 起「内部名泄漏」P2 登记同族），本轮不做 | 探针 `access_internal_helpers`（cxx14 两档 P / std F） |
| P2-2 | `cxx14::is_destructible<reference>` 在 **C++98 目标档** 为 0（C++14 档为 1，与 std 一致） | type_traits 的 C++98 无表达式 SFINAE 降级路径把「非平凡析构的类类型」一律判 0（同一编译器下 `is_destructible<struct S{~S(){}}>` 亦为 0）；属 type_traits 模块 C++98 近似，非 bitset 缺陷 | traits 对拍（C++14 档 1=1）；`/tmp/a113/des98.cpp` 观察 |
| P2-3 | `reference` 默认构造：C++14 std 为 private/`= delete` 语义，cxx14 为 private 未定义（诊断措辞差异） | 「不可调用」语义一致；既有负向用例 `neg_bitset_reference_default_ctor.cpp` 锁定 | 既有负向 3/3 PASS |
| P2-4 | API 公共面文档同步：`docs/API分析/api-surface/target/bitset.md` 仍把 `reference(bitset&, size_t)` 列为 public constructor（GCC 6.4 提取产物） | 本轮 P0 修复后该行应转为 private/删除（文档轮统一重生成；写范围外） | `docs/API分析/api-surface/target/bitset.md:12` |

> 另：`is_literal_type` 属 type_traits D 类（不提供；constexpr 族留 1.1.6），本轮不评。

## 5. 变更文件

| 文件 | 类型 | 说明 |
|---|---|---|
| `include/cxx14/bitset/bitset.hpp` | **P0 修复** | `reference(bitset&, size_t)` 移入 private（`bitset` friend 保留；拷贝构造保持公开）；附注释说明 C++14 口径与 GCC 6.4 历史差异 |
| `tests/unit/bitset/special_members_test.cpp` | 新增 | 特殊成员/traits/访问控制/显式构造/扩展面专项测试（9 TEST，纯 C++98，GLOB 自动注册） |
| `docs/验证/1.1.3/bitset.md` | 新增 | 本报告 |

## 6. 验证记录（串行 `-j3`）

构建与测试（`/home/wpx/桌面/tmp/cxx14-113-build-bitset`，g++ 15.2.0，Release，`-j3`）：

```text
cmake -S cxx14-113-worktrees/bitset -B cxx14-113-build-bitset -DCMAKE_BUILD_TYPE=Release  # OK
cmake --build cxx14-113-build-bitset -j3                                                 # OK
ctest -j3 -R bitset --output-on-failure                                                  # 10/10 PASS
ctest -j3                                                                                # 288/288 PASS
```

门禁（worktree 根，只读检查）：

| 门禁 | 结果 |
|---|---|
| `python3 tools/test_purity.py --repo . --gate` | **PASS**（R1–R8 违规 0） |
| `python3 tools/check_test_includes.py --repo .` | **PASS**（936 条 cxx14 include / 21 头） |
| `python3 tools/check_contract_refs.py --repo . --module bitset` | **PASS**（契约行/标记对上） |
| `python3 tools/run_negative_tests.py --repo . --module bitset --jobs 2` | **3/3 PASS** |
| `python3 tools/check_license_headers.py --repo .` | **PASS**（803 文件，bad=0） |

属性探针（`/home/wpx/桌面/tmp/cxx14-113-probes/bitset/`）：

```text
bash run_probes.sh   # SUMMARY fail=0（24/24 PASS；日志在 logs/）
```

探针要点：

- `traits14.cpp`：C++14 档同 TU 对拍 44 项特殊成员/访问 traits → **0 项不一致**；
- `pos_public_reference_members`：公开 reference 成员/扩展/hash 三档通过且 cxx98 与 std 输出一致；
- 6 个访问控制否定用例 × 3 档 = 18 项按预期拒绝；
- `access_internal_helpers`：`_M_copy_from_string` 访问面差异（P2 观察：cxx14 P / std F）；
- P0 before 证据：1.1.2 基线直接构造 `reference` 编译+运行成功（`logs/p0_before_base_direct_ctor.log`）。

## 7. 复现

```bash
# 构建与测试（桌面 tmp，串行 -j3）
cd /home/wpx/桌面/tmp
cmake -S cxx14-113-worktrees/bitset -B cxx14-113-build-bitset -DCMAKE_BUILD_TYPE=Release
cmake --build cxx14-113-build-bitset -j3
ctest --test-dir cxx14-113-build-bitset -j3 -R bitset --output-on-failure
ctest --test-dir cxx14-113-build-bitset -j3

# 属性探针（traits 对拍 + 访问控制否定矩阵 + P0 before 证据）
cd /home/wpx/桌面/tmp/cxx14-113-probes/bitset
bash run_probes.sh
```

## 8. 后续（写范围外）

1. **负向用例入库**：建议在 `tests/negative/bitset/` 增加 `neg_bitset_reference_direct_ctor.cpp`
   （锁定「直接构造 reference 必须编译失败」；本轮写范围不含 `tests/negative`，由负向用例轮统一补）。
2. **API 文档同步**：`docs/API分析/api-surface/target/bitset.md` 的 `reference(bitset&, size_t)`
   行按私有化重生成（`docs/API分析` 不在本模块写范围）。
3. `_M_copy_from_*` 保留名助手访问面（P2-1）与 `is_destructible` C++98 降级（P2-2）为既有政策/跨模块
   近似，分别留待内部名清理与 type_traits 轮。
4. 本版其余接口无签名变化。
