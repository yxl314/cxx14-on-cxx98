# R2-HUNT-typeindex（Round-2 盲猎报告 · typeindex 模块）

- 任务：`task-18`；认领 revision 1（2026-12-07 11:22），完成 ~11:40（约 18 分钟，未超 90 分钟）。
- 范围：`src/include/cxx14/typeindex/typeindex.hpp`、`src/tests/unit/typeindex/**`、`src/tests/negative/typeindex/**`。
- 判定口径：`docs/round2-hunting-spec.md` §0（只记 **B1 背离 std / B2 接口缺失 / B3 行为有误**；纯编译期差异、C++98 语言限制、契约已声明的 B/C/D 边界不记）。
- 契约：`docs/test-contract/typeindex.md`（A1–A16 / B1–B3 / C1–C2 / D1–D2）。
- 纪律：未读 `第五轮bug审查.md`、未读 `reports/` 历史结论；未改产品源码与既有测试；实验代码在 `/tmp/ti-hunt/`，副本落 `hunt-reports/typeindex/`。

## 0. 结论（先给结果）

**未发现 B1 / B2 / B3 缺陷（B1=0，B2=0，B3=0）。**
覆盖了构造/拷贝/赋值、`==/!=/</<=/>/>=`、`hash_code()`、`name()`、`hash<type_index>`、有序/无序容器键、跨 TU、跨 `.so`（dlopen）、内部链接/函数局部类 ABI 边界、`-fno-rtti`、混合标准 TU（C++98/C++11/C++14，含 LTO-ODR）、`-m32`、老编译器（gcc 4.4.7/5.4，clang 3.4.2/3.8）、ASan/UBSan/TSan/valgrind；在 6 套编译器组合上全部与 `std::type_index` 运行期行为一致。
唯一数值差异（`hash_code()` 具体数值 ≠ 宿主 `std::type_index::hash_code()`）是契约 **B2 已明确声明**的边界，且实测 **libstdc++ 自身的 `type_info::hash_code()` 对内部链接同名类型的碰撞行为与 cxx14 完全同型**，不构成缺陷（详见 §3.6/§4）。

## 1. 被测实现速读

`typeindex.hpp`（119 行，无 detail 子目录）是薄封装：

- `type_index` 只持有 `const ::std::type_info* _M_target`；
- `operator==/!=` 委托宿主 `type_info::operator==/!=`；`< <= > >=` 委托宿主 `type_info::before()`（与 libstdc++ `std::type_index` 逐字相同的形态）；
- `hash_code()` 统一为 `name()` 的 FNV-1a 字节哈希（`_Hash_impl::hash`，seed `0xc70f6907`，与 `__cplusplus` 无关，BUG-TYPEINDEX-002 单一定义口径）；
- `hash<type_index>::operator()` 返回 `hash_code()`；
- 无默认构造（D2）、`before` 成员（C1）、`operator<<`（C2）、`raw_name`（D1）。

**结构级推理（重要，决定 hash 不变量不可能被违反）**：`hash_code()` 只依赖 `name()`。宿主 `type_info::operator==` 为真时，两对象要么同一 `__name` 指针、要么（去 `*` 前缀后）`strcmp` 相等的同一字符串 ⇒ 两边 `name()` 字节串必相同 ⇒ `hash_code()` 必相同。因此「相等 type_index 必须同 hash」这一标准唯一硬性要求由构造保证，不存在运行期反例。实测也全部符合（§3.1/§3.2）。

## 2. 方法与覆盖矩阵

| # | 实验 | 资产（`hunt-reports/typeindex/`） | 结果 |
|---|---|---|---|
| E1 | 语义差分：同一份探针分别 `-std=c++98`+cxx14 与 `-std=c++14`+std，逐值比较全部成员/容器键 | `probe_sem.cpp` | 两侧均 `checks=1424 mismatches=0`，输出逐字相同 |
| E2 | 同进程直接差分：同一 `std::type_info*` 同时用 `std::type_index` 与 `cxx14::type_index` 包，逐对比较 8×8 全运算符 | `diff_same_process.cpp` | `checks=552 fails=0` |
| E3 | 跨 TU：外部链接身份/name/序/hash/容器键跨 TU | `tu_a.cpp`+`tu_b.cpp` | `checks=42 mismatches=0` |
| E4 | 同名内部链接类型 + 同名函数局部类跨 TU（真 ABI 边界） | `hidden_a.cpp`+`hidden_b.cpp` | cxx14 判等 = 宿主判等（6 套编译器逐一验证，§3.5） |
| E5 | hash 碰撞复合：两个不同身份但**同 mangled name** 的内部链接类型 → cxx14 hash 相同，验证无序容器仍按 `==` 区分 | `collision_main.cpp` | GCC≥4.5/clang：`usize=2 insert_a=1 insert_b=1`，不塌缩 |
| E6 | 跨 `.so`（dlopen RTLD_LOCAL）：同一外部类型在两个 `.so` 各有独立 `type_info` 副本 | `so1.cpp`/`so2.cpp`/`so_main.cpp` | 宿主跨 so 判等=1 ⇒ hash 一致=1，容器键跨 so 命中 |
| E7 | `-fno-rtti`：头文件单 TU 编译、RTTI TU ↔ no-rtti TU 混链、比较/hash/容器、以及 `typeid` 显式报错 | `nrtti_*` | 全部符合契约 B3（§3.7） |
| E8 | 混合标准 TU：C++98/C++11/C++14 各自 TU 计算同类型 hash 并交叉比较；`-flto -Wodr` | `mix98.cpp`/`mix14.cpp` | 三标准 hash 逐位相同；LTO 无 ODR 告警 |
| E9 | 动态工具：ASan+UBSan、UBSan、TSan、valgrind | `probe_sem.cpp`/`tu_*`/`tsan_probe.cpp` | 全绿（ASan 需 `LD_PRELOAD` 绕过本机注入库，见 §3.9） |
| E10 | `-m32`（32 位 size_t 的 FNV-32 分支） | E1/E3/E8 用 `-m32` 重编 | 全绿，跨标准 hash 仍一致 |
| E11 | 老编译器：centos6 gcc 4.4.7、clang 3.4.2；ubuntu16 gcc 5.4、clang 3.8；±`-m32` | 同上传目录 | E1/E3/E4/E5 全绿（§3.10） |
| E12 | 边界形态：`typeid(void)`、函数类型、成员指针、多维数组、cv、隐式 `type_info→type_index` 转换 | `exotic.cpp` | 两侧各 `checks=11 failures=0` |
| E13 | 并发：8 线程 × 20000 次 hash/比较/每线程 unordered 容器插入 | `tsan_probe.cpp` | TSan 无告警，`size=4 ok=1` |

复现：`sh hunt-reports/typeindex/run_local.sh <repo>/src/include`（E1–E8 本地一键复现）。

## 3. 关键实测证据（逐字摘要）

### 3.1 E1 语义差分
```
$ g++ -std=c++98 -Wall -Wextra -pedantic -I src/include -DCXX14 probe_sem.cpp -o probe98 && ./probe98
checks=1424 mismatches=0
RESULT=PASS
$ g++ -std=c++14 -Wall -Wextra -pedantic probe_sem.cpp -o probe14 && ./probe14
checks=1424 mismatches=0
RESULT=PASS
$ diff out98.txt out14.txt   # 输出逐字相同（hash 数值不打印）
IDENTICAL
```
覆盖：构造/拷贝/赋值、8×8 全运算符（含 `<` vs 宿主 `before`、`<=/>/>=` 对偶公理、非自反、三歧、传递、相等⇒同 hash）、`name()` 与宿主逐字相等且非空、`hash_code()` 稳定、`hash<>`==`hash_code()`、有序/无序容器键插入/去重/查找/删除、异常动态类型（`typeid(*catch-ref)` 给动态类型）。

### 3.2 E2 同进程 std vs cxx14 直接差分
```
checks=552 fails=0
RESULT=PASS
```
8×8 对：6 个关系运算符 + `name()` 全部一致；std 侧 `hash<type_index>(s)==s.hash_code()==t.hash_code()` 成立；两侧各自满足「相等⇒同 hash」。注意：**没有**任何类型出现 `cxx14 hash_code == 宿主 type_info::hash_code()`（数值不同，契约 B2 声明，见 §3.6）。

### 3.3 E3 跨 TU
```
INFO hidden: host_cross_tu_equal=0 other_name_first=N this_name_first=N
INFO hidden: cxx_hash_equal=0
INFO local: host_cross_tu_equal=0 other_name_first=Z this_name_first=Z
checks=42 mismatches=0
RESULT=PASS
```
外部链接类型跨 TU：`==`、`name`、`<`、`hash_code`、`hash<>` 跨 TU 全一致；`unordered_map` 在一 TU 插入、另一 TU 命中（含有序容器）。内部/局部类：cxx14 判等**逐项等于**宿主 `type_info` 判等。

### 3.4 E6 跨 `.so`
```
INFO alpha: host_eq(so1,so2)=1 host_eq(so1,main)=1
INFO hidden: host_eq(so1,so2)=0 host_eq(so1,main)=0 names_equal(so1,so2)=1
INFO hidden: cxx_hash_eq(so1,so2)=1
checks=14 mismatches=0
RESULT=PASS
```
两个 `.so` 各自持有同一外部类型 `shared::alpha` 的独立 `type_info` 副本：宿主判等=1 ⇒ cxx14 判等=1 且 **hash 一致**（不变量成立）；由 `.so1` 的 `type_index` 插入的 `unordered_map` 能用 `.so2`/main 的 `type_index` 命中；有序容器跨 so 去重正确。内部链接同名类型跨 so：宿主不等 ⇒ cxx14 不等（严格委托）；hash 因同名而相同（合法碰撞，§3.6）。

### 3.5 E4 内部链接 ABI 边界（线索 P2）—— 6 套编译器逐一动态对拍宿主

| 编译器/平台 | 匿名 ns 同名类型跨 TU：宿主判等 | cxx14 判等 | 函数局部类同名跨 TU：宿主判等 | cxx14 判等 | 与契约 `docs/cxx14兼容说明.md` §6 表一致 |
|---|---|---|---|---|---|
| g++ 15.2.0（本机） | 0（不等） | 0 | 0 | 0 | ✅ |
| g++ 5.4.0（ubuntu16） | 0 | 0 | 0 | 0 | ✅ |
| g++ 4.4.7（centos6，GCC<4.5） | **1（判等）** | **1** | 0 | 0 | ✅（契约：el6 匿名 ns 判等） |
| clang 22.1.2 + libstdc++ | **1（判等）** | **1** | **1** | **1** | ✅（契约：clang+libstdc++ 判等） |
| clang 3.8.0 + libstdc++（ubuntu16） | 1 | 1 | 1 | 1 | ✅ |
| clang 3.4.2 + libstdc++（centos6） | 1 | 1 | 1 | 1 | ✅ |

即：**类型身份可区分性完全由宿主 ABI 决定，cxx14 严格等于宿主 `std::type_index` 行为**（不是"更聪明"或"更保守"）。容器层面的后果也同型：g++4.4.7/clang 下两个同名内部链接类型作 `unordered_set` 键按宿主判等塌缩为 size=1（与宿主 `std::type_index` 一样）；g++≥4.5 下 size=2 且两键可分别命中（E5：`checks=8 mismatches=0`）。契约 B1 已把该边界文档化（"库无法修复"），**不记缺陷**。

### 3.6 `hash_code()` 数值与碰撞（B2 声明项，非缺陷）
```
std-type_info-hash(alpha)=13099717501958570165
std-type_index-hash(alpha)=13099717501958570165
std-hash-functor(alpha)=13099717501958570165
cxx14-hash_code(alpha)=10620071470815051238
cxx14-hash-functor(alpha)=10620071470815051238
std-hidden cross-TU: eq=0 names_equal=1 hash_equal=1 h1=5574402200991807448 h2=5574402200991807448
```
- cxx14 数值 ≠ 宿主数值：契约 §1.4 **B2 明确声明**"具体数值跨实现不承诺；cxx14 为 name() FNV-1a；宿主数值不同" ⇒ 按 hunting-spec §0/§5 **不记 bug**。
- 对内部链接同名类型，宿主 `std::type_info::hash_code()`（libstdc++ 自身）也给出**相同** hash（`5574402200991807448`），说明"同 name 必同 hash"的碰撞是 **std 同型行为**，不是 cxx14 引入的偏差；标准只要求"相等⇒同 hash"，碰撞合法。E5 证明容器仍靠 `==` 正确区分（无数据丢失）。

### 3.7 `-fno-rtti`（契约 B3）
- 头文件单独在 `-fno-rtti` 下编译通过（头内无 `typeid` 使用）：`hdr-only -fno-rtti exit=0`。
- RTTI TU 产出 `type_info*` → `-fno-rtti` TU 构造/比较/hash/容器键：`checks=9 mismatches=0 / RESULT=PASS`。
- `-fno-rtti` TU 内写 `typeid` 被**编译层明确拒绝**（不是静默坏语义）：
```
nrtti_typeid.cpp:4:53: error: cannot use 'typeid' with '-fno-rtti'
```
与契约 B3 描述完全一致，且属 C++98 语言/宿主限制，不记缺陷。

### 3.8 混合标准 TU / ODR
```
mixed-alpha: c++14=10620071470815051238 c++98=10620071470815051238 equal=1
mixed-int  : c++14=1110541182161659370 c++98=1110541182161659370 equal=1
```
C++11 与 C++98 混链同值；`-m32` 下 `c++14=4187282598 c++98=4187282598 equal=1`；`-flto -Wodr` 链接无 ODR 告警。BUG-TYPEINDEX-002 的"单一 inline 定义、与 `__cplusplus` 无关"口径实测成立。

### 3.9 动态工具 / 架构
- ASan+UBSan：`probe_sem`、跨 TU、`-fno-rtti`、碰撞复合、跨 `.so` 全绿（本机 ASan 被注入库 `/opt/.trld/lib/libtr_inject64.so` 抢占，需 `LD_PRELOAD=$(g++ -print-file-name=libasan.so)`；跨 so 探针因测试代码不 `dlclose`，用 `ASAN_OPTIONS=detect_leaks=0`，泄漏来自 dlopen 句柄，非库代码）。
- UBSan 单独：`checks=1424 mismatches=0`。
- TSan：8 线程并发 hash/比较/每线程容器插入，无 data race（首轮告警定位在**探针自己**的无锁共享 map，改为每线程容器后 TSan 干净：`tsan: size=4 ok=1`）。
- valgrind：`probe98`、`collision_probe` 均 rc=0。
- `-m32`（g++/clang 本机 + ubuntu16 gcc5.4）：E1 `1424/0`、E3 `42/0`、E8 混合标准 hash 一致。

### 3.10 老编译器
centos6 g++ 4.4.7：E1 `checks=1424 mismatches=0`、E3 `42/0`、E4/E5 与宿主一致；centos6 clang 3.4.2：E1 `1424/0`、E3 `42/0`；ubuntu16 g++ 5.4：E1 `1424/0`、E3 `42/0`、E4/E5 一致；ubuntu16 clang 3.8：E1 `1424/0`。全部无告警（`-Wall -Wextra -pedantic`）。

## 4. 契约逐条核对

| 契约点 | 核对方式 | 结论 |
|---|---|---|
| A1 构造（隐式，非 explicit） | E2 隐式 `T t = typeid(int)`；E12 | 符合（与 std 一样可隐式转换） |
| A2/A3 拷贝/赋值值语义 | E1 构造+copy+assign 后相等/name/hash 跟随 | 符合 |
| A4/A5 `==`/`!=` 委托宿主 | E1 8×8 + E3 跨 TU + E4 动态对拍 | 符合（逐项等于宿主） |
| A6–A9 `< <= > >=` 委托 `before` | E1 逐项 + 序公理 + 传递性；E2 | 符合 |
| A10 `hash_code()` | E1/E2 相等⇒同 hash、稳定、O(name) | 符合；数值差异见 B2 |
| A11 `name()` | E1 与 `typeid(...).name()` 逐字相等、非空稳定、跨 TU 一致 | 符合 |
| A12 `hash<type_index>` | E1/E2 `operator()==hash_code()`，`result_type/argument_type` | 符合 |
| A13 有序容器键 | E1/E3/E6 set/map/multiset | 符合 |
| A14 无序容器键 | E1/E3/E5/E6 unordered_* | 符合（含同 hash 异身份碰撞不塌缩） |
| A15 `swap` 回归 | 既有测试已覆盖；E1 容器操作正常 | 无回归 |
| A16 与宿主互操作 | E2/E3/E4/E6 | 符合 |
| B1 内部链接跨 TU | E4/E5 6 套编译器动态对拍宿主 | 实现与声明一致，**不记** |
| B2 `hash_code` 数值 | §3.6 | 实现与声明一致，**不记** |
| B3 `-fno-rtti` | §3.7 | 实现与声明一致，**不记** |
| C1/C2/D1/D2 不提供 | 负向用例按契约 4/4 PASS（产品既有测试，未改）；E1 使用面未提供 | 符合 |

## 5. 考虑过但按口径不记的项

1. `hash_code()` 数值 ≠ 宿主 `std::type_index::hash_code()` → 契约 B2 已声明（§0"已声明边界不算 bug"）。
2. `hash<type_index>::operator()` 形参为 `const type_index&`（C++14 标准为按值）→ **仅接口形状/SFINAE 层差异**，运行期等价（type_index 为指针大小值类型）→ hunting-spec §0"仅编译期差异不算"，且契约 A12 按 `const&` 声明。
3. 无 `noexcept`/`constexpr` 标注 → C++98 语言限制，契约已写"不声明异常规范（不抛异常的行为等价）"。
4. `hash_code()` 复杂度 O(name 长度)（std 为宿主 O(1)）→ 标准无复杂度要求，契约 A10 已声明。
5. 内部链接同名类型跨 TU 的 hash 碰撞 → 标准允许碰撞；且 libstdc++ 的 `type_info::hash_code()` 同型碰撞（§3.6）；容器仍按 `==` 区分（E5）。
6. 跨 `.so` 同名内部链接类型宿主判等/不等差异 → 宿主 ABI 决定，cxx14 严格委托（§3.4/E4）。
7. `type_index` 存 `type_info*`，若所在 `.so` 被 `dlclose` 后使用 → 与 `std::type_index` 完全相同的既有语义（标准不提供保护），非本库偏差。

## 6. 未覆盖 / 环境限制

- Windows（MSVC `/GR-`、MSVC 14.5x）与 macOS（Apple clang + libc++）本轮未实机验证；契约 §1.4 B1 表已登记其宿主行为（MSVC 对函数局部类判等、libc++ 不等）。Linux 侧 6 套编译器（含 clang+libstdc++、gcc4.4.7）已覆盖，行为与契约表一致。
- 混合标准 TU 只验证了 typeindex 单一头路径（C++98/C++11/C++14）；库整体仍按"单一标准编译"口径（契约/文档已声明）。
- 本机 ASan 需 `LD_PRELOAD` 才能启动（环境注入库问题，非库缺陷）。

## 7. 交付资产

- 本报告：`~/桌面/tmp/cxx14-local/hunt-reports/R2-HUNT-typeindex.md`
- 可复现探针源码 + 一键脚本：`~/桌面/tmp/cxx14-local/hunt-reports/typeindex/`
  - `run_local.sh`（E1–E8 本地复现）、`env.txt`（工具链版本）
  - `probe_sem.cpp` `diff_same_process.cpp` `tu_a.cpp` `tu_b.cpp` `hidden_a.cpp` `hidden_b.cpp` `collision_main.cpp` `so1.cpp` `so2.cpp` `so_main.cpp` `mix98.cpp` `mix14.cpp` `nrtti_a.cpp` `nrtti_main.cpp` `nrtti_typeid.cpp` `exotic.cpp` `tsan_probe.cpp` `shared.hpp`
- 远端老编译器 scratch：`centos6:/tmp/ti-hunt`、`ubuntu16:/tmp/ti-hunt`（含同一套探针与 `include/` 树副本）。

## 8. 时间线

11:22 认领并读规范/契约 → 11:24 速读实现、建报告骨架 → 11:26 E1/E2 差分通过 → 11:28 跨 TU/内部链接/混合标准 → 11:30 跨 so/-fno-rtti → 11:31 ASan/UBSan/m32/老编译器 → 11:33 资产落盘 → 11:34 碰撞复合/TSan/valgrind/契约核对 → 11:40 报告定稿。**结论：0 B1 / 0 B2 / 0 B3。**
