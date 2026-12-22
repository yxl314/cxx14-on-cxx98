# iterator 模块 1.1.7 审查报告（virtual / override / final 接口属性族）

| 项 | 内容 |
|---|---|
| 版本 / 属性族 | 1.1.7 / **virtual / override / final（含异常规范/访问控制/内部类）** |
| 模块 | `iterator`（`include/cxx14/iterator/iterator.hpp`、`include/cxx14/detail/iterator/**`；`tests/**/iterator/**`；`docs/test-contract/iterator.md`） |
| 任务 | `task-168`（owner worker-2；顺序 task-167 algorithm → task-168 iterator → task-180 utility） |
| worktree / 分支 | `/home/wpx/桌面/tmp/cxx14-111-base` / `ver117/integration` @ `e282d19b5fba33c2fce4a8ba4a09daaf740e40f1`（共享工作树；未 commit / 未切分支 / 未建 worktree） |
| 参考 | `接口属性审查范围.md` §4（1.1.7 行与 §4.2 模块映射 iterator 行）、`docs/1.1.7计划书.md`（§1 iterator 行：N/A，仅契约/门禁/负向/审计/报告）、`docs/铁面测试规范.md`、`tests/cxx14/README.md`；GCC 6.4 `third_party/gcc-6.4/include/c++/6/bits/stl_iterator.h`、`stl_iterator_base_types.h`、`stl_iterator_base_funcs.h`、`stream_iterator.h`、`streambuf_iterator.h`、`range_access.h`（C++14 分支） |
| 编译器 / 矩阵 | 本机 `g++ (Ubuntu 15.2.0-16ubuntu1) 15.2.0`、`clang++ 22.1.2`；严格档 `-O2 -Wall -Wextra -Werror -pedantic-errors`（`-std=c++14` / `-std=c++98`）；`-Wsuggest-override` 仅作探针；全量 `ctest` 由 lead 最终轮统一执行 |
| 结论 | **P0 = 0；P1 = 0；P1-B = 0；B 类边界 0 新增；C 类 0 新增；P2 = 2**（① 访问控制/内部类负向锁定缺口 + final 用户类型 C++14 正向覆盖：新增 4 条负向与 1 个 C++14 TU；② 契约概览/§3/§7 计数与新增 §12、本报告同步）。`iterator.hpp` 与 `detail/iterator/**` **未改**；零 `virtual`/`override`/`final` 关键字、零虚析构、零多态类、`-Wsuggest-override` 探针 0 告警；访问级别与 GCC 6.4 逐项一致；1.1.6 constexpr/平凡拷贝/`noexcept` 修复不回退。 |
| 测试 | 新增 `tests/cxx14/iterator/iterator_cxx14_virtual_final_test.cpp`（974 行、4 TEST、100 处 `static_assert`、39 条 `// CONTRACT: iterator:<row>` 标记）；新增负向 4 条（`neg_iterator_override_nonvirtual_base.cpp`、`neg_iterator_reverse_current_external_access.cpp` C++98、`neg_iterator_reverse_current_external_access_cxx14.cpp` `NEG-STD: c++14`、`neg_iterator_stream_private_member_access.cpp`）；既有 `tests/cxx14/iterator/` 4 TU/10 TEST 回归 |
| 源码改动 | `include/cxx14/iterator/**` **未改**；共享平台头/`tests/CMakeLists.txt`/根文档/`version.hpp` **未改** |
| 结果 | 严格档：新 cxx14 测试 **4/4 PASS**（g++/clang++ 均编译 0 警告）；既有 cxx14 回归 **10/10 PASS**（g++/clang++ 各 4 TU）；负向 **11/11 PASS**（g++ 与 clang++）；`unit/iterator` **15 TU / 80 TEST PASS**（g++/clang++ C++98 严格档）；纯度门禁 16/16 PASS；契约对账 23/23 PASS（iterator A/B 行 37 全绿；含 §3/§12 等总行 40）；包含粒度 PASS；多标准头 g++ c++98/11/14/17/20 + clang++ c++98/11/14/17 全 OK；`-Wsuggest-override` 探针 0 告警。独立路径 `/tmp/cxx14-117-worker2`，未跑全量 `build-1.1.7`/ctest。 |

## 0. 结论摘要

| 严重级 | 数量 | 处理 |
|---|---|---|
| **P0** | **0** | 公开标签/适配器/流迭代器全为非多态值类型（无虚函数/无虚析构/非抽象）；无 `override` 失效面；`final` 用户类型（宿主/本库 tag、迭代器、元素、容器、range、派生适配器/流迭代器）全路径可用；C++98/C++14 严格档与 1.1.6 回归全绿 |
| **P1 / P1-B** | **0** | 无 C++98 可近似未做项；1.1.7 无新增 `CXX14_DETAIL_OVERRIDE/FINAL` 使用点（无虚覆盖/派生面） |
| **P2** | **2** | ① 访问控制/内部类锁定补齐：新增 4 条负向（override 非虚、protected `current` C++98/C++14、private `_M_stream`）与 final 用户类型 C++14 正向测试（100 `static_assert` + 4 TEST）；② 契约/报告同步（概览 5 TU/14 TEST、负向 7→11、§3/§7、新增 §12、报告路径） |
| **B 类边界** | **0 新增** | C++98 无 `override`/`final`/`__is_final` 关键字属既有 B 口径；`iterator-tag-carrier` 3 条与 1.1.6 B-1..B-4 原样保留（见 §5） |
| **C 类（明确不提供）** | 0 新增 | 沿用 `cxx14::iterator` 基类（C++17 废弃）与 `size/empty/data`（C++17）不提供，负向锁定未变 |

- **范围对照**：`接口属性审查范围.md` §4.2 iterator 行"多态/覆盖面：无（迭代器标签/适配器/流迭代器均为非多态值类型；`__normal_iterator` 等内部类仅实现细节）"；`docs/1.1.7计划书.md` §1 iterator 行 1.1.7 工作为"契约/门禁/负向/审计；报告"，定级 N/A。本次只读审计确认无 P0，工作集中在负向/测试覆盖、契约/报告与 1.1.6 不回退验证。
- **验证概览**：见上表"结果"与 §4。

## 1. 审计口径与范围

### 1.1 P 级与判定口径（1.1.7）

- **P0**：公开多态类虚析构缺失；`override` 未生效/覆盖签名、返回型、异常规范不匹配；纯虚未实现；final 类被库内部继承或用户 final 类型触发库头硬错误；`CXX14_DETAIL_OVERRIDE/FINAL` 在 C++14 被清空或在 C++98/严格档破坏构建；C++98/严格档回归。
- **P1 / B**：C++98 无 `override`/`final` 关键字、无 `__is_final`（宏空展开，行为退化到 1.1.6 基线）；C++98 载体边界；不把 B 写成 A。
- **P2**：访问控制/内部类锁定缺口、测试缺口、契约/文档计数订正、跨模块移交登记。
- **属性基线**：GCC 6.4 `third_party/gcc-6.4` C++14 分支为统一基准；宿主 `std` 仅作标准强制可观察语义补充，不做实现定义差异断言。

### 1.2 检查面与结构扫描

| 面 | 位置（当前行号） | 现状 | 判定与处置 |
|---|---|---|---|
| 公开类/多态类 | `include/cxx14/iterator/iterator.hpp`（2207 行） | 无多态类：标签（5 类别 Tag + `forward : input`、`bidirectional : forward`、`random_access : bidirectional`）、适配器（`reverse_iterator`、`move_iterator`、`back/front/insert_iterator`、`istream/ostream_iterator`、`istreambuf/ostreambuf_iterator`）全为非多态值类型；GCC 6.4 同样无虚函数/虚析构 | **A**：无虚析构、无抽象类、无 `has_virtual_destructor`（新测试 `static_assert` + 运行时复核） |
| `virtual` 关键字 | `iterator.hpp` 与 `detail/iterator/**` 全文 | **0 处**（`grep -nE '\bvirtual\b'` 无命中） | **A**：无可覆盖虚函数面 |
| `override` / `final` 关键字 | 同上全文 | **0 处**（注释/代码均无） | **A**：无需 `CXX14_DETAIL_OVERRIDE/FINAL` 标记；公开分类标签/适配器/流迭代器不标 `final`（GCC 6.4 无 `final`，并允许用户派生访问 protected 成员） |
| `-Wsuggest-override` 探针 | `g++ -std=c++14 -O2 -Wall -Wextra -Wsuggest-override -pedantic-errors -Iinclude -fsyntax-only`（仅含 `iterator.hpp` 的 TU） | **0 告警**（exit 0） | **A**：无 override 缺口 |
| 异常规范（`noexcept`/`throw`） | `iterator.hpp` 全文 | 10 处 `CXX14_DETAIL_NOEXCEPT`：`istreambuf_iterator` 3 构造、`ostreambuf_iterator` 2 构造、`failed()`、数组 `begin/end/cbegin/cend`；无 `throw(...)` 说明；`istream_iterator` 默认构造按 1.1.5 契约不加 `noexcept`（a5 测试锁定），`istreambuf_iterator` 默认构造 `constexpr`+`noexcept`（1.1.6 修复） | **A**：与 1.1.5/1.1.6 契约一致。GCC 6.4 对照：`stl_iterator.h` 的 `noexcept` 仅在其内部 `__normal_iterator`（本库不实现该内部类）；`stream_iterator.h` 0 处；`streambuf_iterator.h` 仅拷贝构造 `noexcept = default`；`range_access.h` 仅泛型 `cbegin/cend` 条件 `noexcept`（本库 B-1 既登记，恒假并按 `!noexcept` 断言）；数组 4 重载 `noexcept` 为 1.1.5 已登记强化（a5 测试） |
| 访问控制 | `reverse_iterator::current`（:613）、`move_iterator::_M_current`（:930）、`back/front/insert_iterator::container`/`iter`（:1033/:1125/:1226）为 **protected**；`istream_iterator::_M_stream/_M_value/_M_ok`（:1450/:1505/:1561）、`istreambuf_iterator::_M_sbuf/_M_c`（:1633/:1706/:1767）为 **private**；`ostream_iterator`/`ostreambuf_iterator` 无 protected/private 数据成员 | 与 GCC 6.4 逐项一致：`stl_iterator.h:104/452/544/639/759/1009`（`current`/`_M_current`/`container`/`iter` protected）、`stream_iterator.h:57/114/165`（`_M_stream/_M_ok/_M_value` private）、`streambuf_iterator.h:89/175/235`（`_M_sbuf/_M_c/_M_failed` private） | **A**：不开放、不改访问级别；派生适配器可复用 protected 状态（正测），外部访问被拒（负向 #9–#11 锁定） |
| 内部类/final 候选 | `detail/iterator/**`（范围探测、tag 归一、`__addressof` 转发） | 不导出公开面（负向 #7 锁定 `cxx14::iterator_detail::*` 不存在）；无虚函数/无 `final`；不承诺稳定 | **A**：不加 `final`；保持内部实现细节自由 |
| 互操作/外部类继承 | 算法/适配器只要求迭代器概念（五件套、可解引用/比较/`--`/`+=`） | 无 `is_base_of`/派生假设；final 宿主 tag（派生自 std tag）按最派生类别归一，final 本库派生 tag 原样保留；final 迭代器/容器/range/元素/派生适配器全路径可用 | **A**：新测试覆盖（见 §2） |
| 1.1.6 修复不回退 | 数组/泛型 `begin/end/cbegin/cend` constexpr；`istream_iterator` 删除手写拷贝构造（字面/平凡拷贝）；`istreambuf_iterator` 默认构造 `constexpr`+`noexcept` | `iterator.hpp` 未改 | **A**：`iterator_cxx14_a5_noexcept_test`（3 TEST）、`iterator_cxx14_constexpr_test`（5 TEST）两编译器 PASS；新测试亦断言 `!std::is_final` 等属性 |
| 跨模块（back_insert_iterator 等） | `back_insert_iterator` 的 tag 载体重载与别名缺陷规避（1.1.6 已修） | 未改；新测试 `FinalIntSink` 走 `back_insert_iterator::operator=(tag<int>)` 与普通 `int` 两条重载 | **A**：无回退；algorithm（task-167）与 container 复用相关迭代器，未受影响 |

### 1.3 与 GCC 6.4 对照摘要

- `bits/stl_iterator_base_types.h` / `stl_iterator_base_funcs.h` / `stl_iterator.h` / `stream_iterator.h` / `streambuf_iterator.h` / `range_access.h`：无 `virtual`/`override`/`final` 关键字（`final` 仅出现在 smart_ptr/future 等其它模块，见 §5）；无多态类层次；无虚析构。
- 访问级别、`protected`/`private` 成员集合与本库逐项一致（见 1.2 表）；GCC 6.4 的 `__normal_iterator` 为内部实现类（本库不提供，也不在公开契约内）。
- GCC 6.4 `stream_iterator.h` / `streambuf_iterator.h` 除 `istreambuf_iterator` 拷贝构造 `noexcept = default` 外无 `noexcept`；本库 10 处 `noexcept` 为 1.1.5 契约强化，1.1.7 不改；`range_access.h` 的泛型 `cbegin/cend` 条件 `noexcept` 差异为 1.1.6 B-1 已登记项（本库 C++98 恒假，a5 测试 `!noexcept` 锁定）。
- GCC 6.4 `stl_iterator.h` 的 `reverse_iterator::current` 等均为 protected，`istream_iterator` 状态为 private；`istreambuf_iterator` 的 `_M_sbuf/_M_c` 为 private——本库同形，1.1.7 不改。

## 2. 新增/修改文件清单

- **新增** `tests/cxx14/iterator/iterator_cxx14_virtual_final_test.cpp`（974 行；4 TEST；100 `static_assert`；39 条 `// CONTRACT: iterator:<row>` 标记）：
  - `IteratorCxx14VirtualFinal.PublicClassesAreNonPolymorphicAndNotFinal`：5 类别标签与 9 个适配器/流迭代器的 `is_polymorphic`/`has_virtual_destructor`/`is_final`/`is_abstract` 编译期断言 + 运行时复核；标签层次向上转换；`iterator_traits` 指针/const 指针/通用转发/适配器五件套。
  - `IteratorCxx14VirtualFinal.FinalUserTypesParticipateInNormalizationAndDispatch`：final 宿主派生 tag（`FinalHostTag : std::random_access_iterator_tag`）归一为 cxx14 随机访问、final 本库派生 tag（`FinalCxxTag : cxx14::random_access_iterator_tag`）原样保留；final 迭代器 `FinalArrayIterator`/`FinalHostIterator`/`FinalCxxIterator` 经 `distance/advance/next/prev`/`reverse_iterator`/`make_reverse_iterator`/`move_iterator`/`make_move_iterator` 全路径；final 元素类 `FinalElem` 走 `tag<FinalElem>` 载体，`move_iterator<const FinalElem*>` 保留 `const FinalElem&`（B 边界类型断言）。
  - `IteratorCxx14VirtualFinal.FinalContainersRangesAndInsertersAcceptFinalTypes`：final 容器 `FinalIntSink`（typedef 档）与 `FinalMemberRange`（成员-only range，B9 兜底档）经 `cxx14::begin/end/cbegin/cend/rbegin/rend/crbegin/crend` 返回类型与行为逐项验证；final 容器的 `back/front/insert` 插入器普通赋值与 `tag<int>` 载体重载；内建数组对照组。
  - `IteratorCxx14VirtualFinal.DerivedAdaptersReuseProtectedStateAndStreamsStayUsable`：final 派生适配器读写 `reverse_iterator::current`、`move_iterator::_M_current`、插入器 `container`/`iter`；`istream/ostream/istreambuf/ostreambuf_iterator` 行为非回归；final 派生流迭代器 `FinalDerivedStream` 可构造并读取。
  - 覆盖契约行：#1–#4、#6–#13、#17–#27、#28–#31、#35、#37、#39、#40。
- **新增** `tests/negative/iterator/neg_iterator_override_nonvirtual_base.cpp`（`NEG-STD: c++14`）：派生类对非虚 `reverse_iterator::base()` 标 `override` → 硬错误（覆盖签名的 override 语义）。
- **新增** `tests/negative/iterator/neg_iterator_reverse_current_external_access.cpp`（C++98；A 类访问控制）：外部读 protected `reverse_iterator::current` → 编译失败。
- **新增** `tests/negative/iterator/neg_iterator_reverse_current_external_access_cxx14.cpp`（`NEG-STD: c++14`）：C++14 模式同形访问仍被拒（访问控制不回退）。
- **新增** `tests/negative/iterator/neg_iterator_stream_private_member_access.cpp`（`NEG-STD: c++14`）：外部读 private `istream_iterator::_M_stream` → 编译失败。
- **修改** `docs/test-contract/iterator.md`：概览（`tests/cxx14/iterator/` 5 TU/14 TEST、负向 7→11 条、1.1.7 复核/报告路径）、§3（7→11 条 + #8–#11 四行）、§7 清单（cxx14 5 TU/14 TEST、负向 11/11、1.1.7 标记）、新增 §12（1.1.7 virtual/override/final 复核）。
- **未改** `include/cxx14/iterator/**`、`include/cxx14/detail/iterator/**`、其它模块、共享平台头、`tests/CMakeLists.txt`、根文档、`version.hpp`。
- **新增**本报告 `docs/验证/1.1.7/iterator.md`。

## 3. 负向测试（新增 4 条：override 语义 + 访问控制）

| # | 契约点 | 用例文件 | NEG-EXPECT | 期望 |
|---|---|---|---|---|
| 8 | 1.1.7 override 语义：派生类对非虚 `reverse_iterator::base()` 使用 `override` | `tests/negative/iterator/neg_iterator_override_nonvirtual_base.cpp`（`NEG-STD: c++14`） | `marked .override.\|does not override\|did not override\|but does not override` | 编译失败（`NEG-LINE` 定位到 `base()`） |
| 9 | 1.1.7 访问控制（C++98）：`reverse_iterator::current` 保持 protected | `tests/negative/iterator/neg_iterator_reverse_current_external_access.cpp` | `is protected\|protected member\|within this context` | 编译失败（`NEG-LINE` 定位到外部访问行） |
| 10 | 1.1.7 访问控制（C++14）：`reverse_iterator::current` 仍为 protected | `tests/negative/iterator/neg_iterator_reverse_current_external_access_cxx14.cpp`（`NEG-STD: c++14`） | 同上 | 编译失败（C++14 访问控制不回退） |
| 11 | 1.1.7 访问控制：`istream_iterator::_M_stream` 等状态保持 private | `tests/negative/iterator/neg_iterator_stream_private_member_access.cpp`（`NEG-STD: c++14`） | `is private\|private member\|within this context` | 编译失败（`NEG-LINE` 定位到外部访问行） |

运行：`python3 tools/run_negative_tests.py --repo . --module iterator --cxx g++` → **11/11 PASS**（FAIL 0）；`--cxx clang++` → **11/11 PASS**（FAIL 0）。既有 7 条（`iterator` 基类、`size/empty/data`、traits 缺成员、代理 `operator->`、`initializer_list`、成员-only 缺 `end()`、内部名不导出）全部保持 PASS。

## 4. 真实轻量验证（2026-12-22，worker-2 独立路径 `/tmp/cxx14-117-worker2`）

| 项 | 命令（要点） | 结果 |
|---|---|---|
| 新 cxx14 测试 g++ | `g++ -std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -Iinclude -isystem third_party/googletest/include tests/cxx14/iterator/iterator_cxx14_virtual_final_test.cpp /tmp/cxx14-117-worker2/gtest_build/libgtest117w2.a -lpthread -o /tmp/cxx14-117-worker2/iterator_vf_gcc && ./iterator_vf_gcc` | 编译 0 警告；**4/4 PASS** |
| 新 cxx14 测试 clang++ | 同上，`clang++` 构建 `/tmp/cxx14-117-worker2/iterator_vf_clang` | 编译 0 警告；**4/4 PASS** |
| 既有 cxx14 回归 | `iterator_cxx14_a5_noexcept_test.cpp`（3 TEST）、`iterator_cxx14_constexpr_test.cpp`（5 TEST）、`iterator_cxx14_exact_traits_test.cpp`（1 TEST）、`iterator_cxx14_range_sfinae_test.cpp`（1 TEST），同严格档 g++ 与 clang++ 分别编译运行 | 两编译器各 **10/10 PASS**（4 TU；含 a5 `!noexcept(cxx14::istream_iterator<int>())` 与 constexpr 断言） |
| 单元测试（C++98 严格档） | 15 个 `tests/unit/iterator/*_test.cpp`：`g++`/`clang++ -std=c++98 -O2 -Wall -Wextra -Werror -pedantic-errors -Iinclude -Itests -isystem third_party/googletest/include ... /tmp/cxx14-117-worker2/gtest98/gtest-all.o gtest_main.o -lpthread` | g++ **15/15 TU、80/80 TEST PASS**；clang++ **15/15 TU、80/80 TEST PASS** |
| 负向测试 | `python3 tools/run_negative_tests.py --repo . --module iterator --cxx g++`；`--cxx clang++` | g++ **11/11 PASS**；clang++ **11/11 PASS**；FAIL 0 |
| 纯度门禁 | `python3 tools/test_purity.py` | 16 项 FAIL 0（EXIT 0；R1–R16 全 PASS） |
| 包含粒度守卫 | `python3 tools/check_test_includes.py` | PASS（1292 条 cxx14 include，0 细粒度/detail include） |
| 契约对账 | `python3 tools/check_contract_refs.py` | 23 项 FAIL 0（EXIT 0；iterator A/B 行覆盖 PASS、无幽灵标记） |
| 多标准头检查 | `/tmp/cxx14-117-worker2/iter_headers.cpp` 含 `iterator.hpp` + 运行 `begin/rbegin`；g++ c++98/11/14/17/20、clang++ c++98/11/14/17，严格档 `-fsyntax-only` | 全部 exit 0 |
| override 建议探针 | `/tmp/cxx14-117-worker2/probe_iter_suggest.cpp`（仅 `iterator.hpp`）：`g++ -std=c++14 -O2 -Wall -Wextra -Wsuggest-override -pedantic-errors -Iinclude -fsyntax-only` | **0 告警**，exit 0 |
| 改动量复核 | `git status --short docs/test-contract/iterator.md tests/cxx14/iterator tests/negative/iterator docs/验证/1.1.7 include/cxx14/iterator`、`git diff --stat` | `iterator.hpp`/`detail/iterator/**` 零改动；新增测试/负向/报告 + 契约修改 |

> 注：未跑全量 `build-1.1.7`/ctest（遵守独立构建约束，由 lead 最终轮执行）；上表为独立路径真实验证。gtest 库由本 worker 独立路径构建（`/tmp/cxx14-117-worker2/gtest_build/libgtest117w2.a`、C++98 用 `gtest98/` 对象），以 `-isystem` 引入 gtest 头避免严格档被 gtest 头污染。未修改/未并发使用 `build-1.1.7`。

## 5. 跨模块登记与残余风险

- **跨模块登记（无 P0 移交）**：
  - algorithm（task-167，已完成）与 container/utility 复用 `iterator.hpp` 的标签/适配器/插入器；1.1.6 `back_insert_iterator` 别名缺陷规避、流迭代器修复未回退；algorithm 报告登记的 `_Temporary_buffer` 负向属 algorithm 写域，本报告不重复。
  - `-Wsuggest-override` 全伞头（`#include <cxx14/cxx14.hpp>`）的 37 处告警来自 smart_ptr/error/concurrency/functional 写域；本模块 `iterator.hpp` 0 告警（本报告探针口径）。
  - `detail/container/algorithm.hpp` 的堆族与 `detail/iterator/**` 内部设施不属于公开属性面；1.1.7 未改。
- **残余风险**：
  - `final` 用户类型只验证了 C++14 正向路径；C++98 模式 `CXX14_DETAIL_FINAL` 为空（T0 宏），final 语义在 C++98 不生效属既有 B 口径（1.1.7 计划书已登记），C++98 单元/负向测试（15 TU / 80 TEST）未测 final 关键字（C++98 语法不支持）——由 C++14 新测试覆盖 final 行为，C++98 侧以“宏为空、公共类未标 final、访问级别不变”为不回归证据。
  - 负向诊断措辞随编译器变化，已用措辞无关正则并在 g++/clang++ 双编译器实测；其他编译器/平台（GCC 6.4、MSVC、macOS）未实测，由 lead 三机矩阵覆盖。
  - GCC 6.4 仅有源码对照（`third_party/gcc-6.4`），无实机运行；访问级别/关键字/内部类对照按源码行号给出。
  - 未跑全量 `ctest`/覆盖率 gate；覆盖率为 lead 统一门禁口径。`test_purity.py` 为全仓扫描（非仅 iterator 子集）。
  - 内部类 `_Temporary_buffer` 等非 iterator 模块项见 algorithm 报告；iterator 内部设施不承诺稳定，未加 `final`。
