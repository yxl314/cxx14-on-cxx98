# 参考项目 CXX14 评估与吸收决策

> 评估对象：`~/桌面/code/tmp_code/CXX14`（构建机 `ubuntu`，只读）
> 评估方式：4 个专项（历史 bug 比对 / 架构工程 / 技巧与 std 贴近度 / make_unique），
> 45 个缺陷类逐条核对 + 26 组编译实验 + 271 提交历史分析；所有编译验证在构建机
> `g++ 15.2` / `clang++ 21.1`、`-std=c++98` 下执行（本机不编译不运行）。
> 决策日期：2026-12-06。

## 0. 结论摘要

CXX14 是**同一批作者**在 2026-09 做的 4 模块、23k 行前序工程（本仓 17 模块、92k 行），
**不是可整段吸收的第三方资产**。真正值得吸收的是：

- **2 条真实缺陷修复**（已转入本轮修复）；
- **3 项本仓从未建立的工程环节**（install/export、许可校验门、反假绿自检）；
- **3 条方法论纪律**（零成本）。

代码层面：**只借思路、不抄代码**（见 §1 许可约束）。

## 1. 背景与许可约束（决定一切的前提）

| 项 | CXX14 | 本仓 |
|---|---|---|
| 定位 | C++98 模拟 C++11/14，4 模块 | 纯 C++98 的 C++14 兼容层，17 模块 |
| 许可见状 | **无 LICENSE**，自有源码头 0 版权声明 | GPLv3 + GCC RLE（派生自 GCC 6.4 libstdc++） |
| 关系 | 本仓的前序小规模工程（作者邮箱重合）；本仓 `check_layout.py` 自述的「参考项目 libs」即 CXX14 | 继任者，规模/测试/门禁/平台覆盖全面超过 |

**硬约束**：CXX14 无许可证 → 默认「保留所有权利」，**禁止搬代码，注释也不能整段抄**；
仅可借鉴思路（架构/算法/流程不受版权保护）。且 CXX14 把 libstdc++ 派生代码的 FSF 头
剥掉了，把它搬进本仓等于「去掉版权的 GPL 代码再分发」，比不抄更糟。

## 2. 已采纳（本轮已转任务）

| 项 | CXX14 的做法 | 本仓缺陷 | 状态 |
|---|---|---|---|
| **clang 私有 tag 构造硬错误** | `has_tag_ctor` 改内建优先 + 探针兜底 | 私有 tag 构造 + 公有拷贝构造的类型，g++ 能编、**clang 硬错误**（`move.hpp:315`） | task-11（`fix/r5-move`） |
| **`is_default_constructible` C++98 假阳性** | `sizeof(new X)` 探针 + 析构探针 + 剥顶层 cv + 按编译器分档 | 含 const 非类成员的类判 1（std 判 0），根因是直接用了随语言档变化的内建 | task-10（`fix/r5-traits`） |

两条都是本仓 v8.0.0 上真实存在、可复现、C++98 可表达的缺陷。

## 3. 排期吸收（本仓应做，非本轮）

| 优先级 | 项 | 理由 | 成本 |
|---|---|---|---|
| **P0** | **工厂支持 `ctor(T&)`**：`make_shared`/`allocate_shared`/`make_unique` 对 `cxx14::ref(x)` 解包 | 现在模板形参是 `const A&`，构造 `S(int&)` 的类型无法经工厂构造（`make_shared<S>(x)` 编译失败）。**采纳能力，不采纳它的 `mut_ref` 载体形式**——用我们自己的 `reference_wrapper` 解包 | 小 |
| **P0** | **CMake install/export 包**：`find_package(cxx14)` + `cxx14::<module>` imported targets | 本仓至今只能被 `add_subdirectory`/手工 `-I` 使用，是「能编译的测试仓库」而非「可交付库」 | ~1 人日 |
| **P1** | **许可校验门 `license_guard`** | LICENSE 已恢复，但缺机器校验：派生文件必须带 FSF+GPLv3+RLE 头，`third_party/gcc-6.4` 的许可引用必须可解析 | ~0.5 人日 |
| **P1** | **反假绿自检三检查** | ①ctest 登记 0 个用例=红；②测试源文件数 ≠ ctest 登记数=红；③构建目录无 `CTestTestfile`=红。直接防「门禁假装全绿」 | 小 |
| **P2** | **编译期版本宏** `CXX14_VERSION_MAJOR/MINOR/PATCH` + `CXX14_VERSION_STRING` + `CXX14_VERSION_ATLEAST` | 现在只有运行时函数，下游无法 `#if` 条件编译；可加编译期合同测试（编码==三元组展开） | ~0.5 人日 |
| **P2** | **文档代码块可编译门** | 抽取 ```cpp 块用 `-fsyntax-only` 校验，支持 must-fail/fragment 标记；防文档示例漂移（本仓已出现多起计数/路径漂移） | ~1 人日 |

**v8.1 落地状态（2026-12-06，分支 `fix/p0-absorb`）**：§3 六项全部落地 ——
`find_package(cxx14)` install/export 包（`cxx14::cxx14` + 17 个 `cxx14::<module>`，
`tools/install_export_guard.py` 端到端验证）；`license_guard`（许可文件/派生清单/
分发头 GPLv3+RLE 声明/安装清单，并借此修复 8 个派生头缺失或不全的许可声明）；
反假绿门禁 `fake_green_guard`（ctest 登记数/测试源数对账/CTestTestfile + 负向规格 +
oracle C++14 参考侧真编译）；编译期版本宏 `CXX14_VERSION_MAJOR/MINOR/PATCH/STRING/
ATLEAST`（契约测试 + CMake 从 `version.hpp` 抽取单一事实源）；文档代码块可编译门
`doc_block_guard`（支持 `statement`/`must-fail`/`fragment`/`cxx14` 标记）。

> 完整的树内自包含 CI（替代对外部 `cxx_tools` 私有克隆的依赖）留作 v8.3 候选：
> 收益明确但成本 ~1.5 人日，且当前 20 个门禁脚本已能独立运行。

## 4. 明确不吸收（含理由）

| 项 | 不吸收的理由 |
|---|---|
| **泛型 `atomic<T>`**（`double`/POD） | **用户已裁决：不考虑**。需要者自行用 `mutex` 保护即可；本仓「单一 seq_cst + 仅整型/指针/bool」的口径保持 |
| **`mut_ref` 载体** | 只采纳「工厂能转发非 const 左值引用」的能力，不采纳其载体形式（见 §3 P0）；我们的 `reference_wrapper` 解包更贴近 std 惯用法 |
| **载体「成员 swap 窃取档」** | 代价大于收益：①要求 T 默认可构造（当前不要求）；②需成员名探测，而成员指针探针在 clang 对私有成员是**硬错误**（要引入 5 能力位 + friend 才救得回）；③改写已验收的「跨 std 边界只能拷贝」B 边界与相关负向用例；④改变 moved-from 源状态 |
| **`static_assert` 合并为单宏** | 纯易用性改进、非缺陷；会改动大量调用点（含负向用例的诊断文本匹配）；现双宏方案已文档化且稳定 |
| **`aligned_storage` 扩到 512/1024** | 需求极低（x86 上 >64 已罕见）；现有 1..256 桶 + 实例化期拒绝已够用 |
| **`shared_ptr::unique()`** | C++17 已弃用、C++20 移除；本仓已按 **D 类**固化负向用例，不应为它破坏已验收口径 |
| **双标准条件编译**（`-std=c++11` 档启用原生 trait/`noexcept`/`std::hash`） | 验证矩阵翻倍，且会改变 tag 移动体系的公开语义承诺；与本仓「纯 C++98 单一构建」定位冲突 |
| **5 能力位 + 成员名探针体系** | 本仓靠 `tag` 构造 + `move_traits` 公开特化已覆盖同等需求；不探测成员名也就没有 clang 硬错误面 |
| **`guard`/`mark_moved` 复位协议** | 非 std 语义（std 不要求 moved-from 复位），属自设超集 |
| **`libs::null_ptr` 代理** | 与「不伪造 `nullptr_t`」的 C 类判定冲突（已有负向用例固化） |
| **类侧移动样板宏族**（`LIBS_MOVABLE*`） | 宏是公开 API；CXX14 自己用大段注释承认有 UB 坑（标量成员未定值、构造体内 placement-new 二次析构） |
| **元数 8 → 16 全面扩张** | 收益边缘（CXX14 自己的工厂也只到 8）；代码/测试/编译时间线性膨胀 |
| **`make_unique` 代理方案**（返回派生自 `unique_ptr` 的代理以支持 copy-init） | POC 证明可行（`-fno-elide-constructors` 也过），但代价：返回类型变更、负向用例反转、重载二义（`f(unique_ptr)` vs `f(tag<unique_ptr>)`）、`make_unique<T>(1).get()` 二义、**跨型 copy-init 仍不可行**。收益仅为同型语法糖 → 不做。今天可用的替代：`unique_ptr<T> p; p = make_unique<T>(...)` |
| **它的 `.clang-format` 排版风格** | 要恢复就恢复本仓自己的历史 `config/clang-format`，不要抄它的风格 |

## 5. 方法论借鉴（零成本，可直接用）

1. **反假绿**：门禁必须能证明自己真的在检查——0 个登记用例、测试源数与登记数不符、
   构建目录缺 `CTestTestfile`，一律判红。
2. **SKIP 不是通过**：父级门禁必须把子项「未检查」传成 **SKIP** 而不是 OK。
3. **能力判定用探针，不 grep 错误文本**：老工具链诊断是本地化中文，grep 英文关键词必漏。

## 6. 反向价值：它证明「哪些坑不能踩」

- **双向依赖**：它的 `type_traits` ↔ `atomic` 互相 include，靠 include guard 兜底；本仓有
  `layer_guard` 方向门，照搬会破。
- **只在 GCC/Clang 验证**，MSVC 直接 `#error`；本仓有 MSVC 矩阵，扛不住它的技巧。
- **成员名探测在 clang 对私有成员硬错误**（需能力位 + friend 逃生门）。
- `Docs/C++官方文档/` 是 348MB / 6,756 文件的 cppreference 离线镜像，无许可文件 → 禁止迁移。

## 7. 证据索引

| 内容 | 位置 |
|---|---|
| 历史 bug 比对（45 类，映射表 40+ 行） | 构建机 `ubuntu:/tmp/survey/report-A-cxx14-bugs.md` |
| 探针与实验代码 | `ubuntu:/tmp/survey/probes/`（24 个 TU） |
| 技巧/贴近度实验（E1–E26） | `ubuntu:/tmp/cxx14-tech/` |
| make_unique 代理 POC | `ubuntu:/tmp/mu-exp/proxy.diff`（+121 行，仅改 `unique_ptr.hpp`） |
| 本轮修复任务 | task-10（is_default_constructible）、task-11（clang 私有 tag 构造） |
