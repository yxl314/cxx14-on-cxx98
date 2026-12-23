# typeindex 模块 1.1.9 审查报告（声明 / 链接 / ODR）

| 项 | 内容 |
|---|---|
| 版本/属性族 | 1.1.9（声明与链接 / ODR：`static`/`inline`/`friend`/`using`/默认实参/`extern "C"`/`extern template`/匿名命名空间/静态数据成员类外定义/跨 TU 成员函数地址一致） |
| 模块 | typeindex（公开头 1 个 `include/cxx14/typeindex/typeindex.hpp`，133 行；**库改动 0 行**；新增 2-TU ODR 测试 1 组 2 TU + 共享头；更新契约 `docs/test-contract/typeindex.md`；新增本报告） |
| 任务 | `task-233`（1.1.9 模块队列；owner `lead`） |
| 分支 / 基线提交 | `ver119/integration` @ `966ce70c`（清空重建后基线；起点 `1df01f22` = 1.1.8 发布；工作区含 lead/T0/T1 与其它 worker 未提交改动；只读基线，未 commit / 未切分支 / 未 push） |
| 审查日期 | 2026-12-23 |
| 结论 | **P0 = 0**；**P1 = 0**；**P2 = 1**（新增 2-TU ODR 证据测试 4 TEST / 8 标记）；**B 类边界新增 1 项**（B7 外部链接类型 `type_info*`/`type_index` 跨 TU 身份）；C/D 行不变（C2 / D2）；契约 26→29 行（A 16→18 / B 6→7） |
| 测试 | 新增 `tests/unit/typeindex/typeindex_odr_link_shared.hpp`、`typeindex_odr_link_test.cpp`（4 TEST / 8 个 `// CONTRACT:` 标记）、`typeindex_odr_link_test_tu2.cpp`（辅助 TU）；`tests/unit/typeindex/` 5+2→6+3 TU / 37→41 TEST；负向 8 条不变；C++14 对拍 4 TU / 15 TEST 不变 |
| 验证 | g++ 15.2.0、clang++ 22.1.2（本机 Ubuntu x86_64）：新 2-TU 测试严格档 `-std=c++98 -O2 -Wall -Wextra -Werror -pedantic-errors` 两编译器 4/4 PASS、0 告警；`check_contract_refs --module typeindex` 5 项 PASS（18 A/B 行、7 B 行、101 标记/9 文件）；其余门禁由 lead 最终统一复跑（见 §7） |
| 文件清单 | 新增 `tests/unit/typeindex/typeindex_odr_link_shared.hpp`、`typeindex_odr_link_test.cpp`、`typeindex_odr_link_test_tu2.cpp`、`docs/验证/1.1.9/typeindex.md`；修改 `docs/test-contract/typeindex.md`；**未改** `include/cxx14/typeindex/**`、`tests/cxx14/typeindex/**`、`tests/negative/typeindex/**`、`tests/CMakeLists.txt`、其它模块写域、根文档、tools、version |

## 0. 结论摘要

| 严重级 | 数量 | 处理 |
|---|---|---|
| **P0** | **0** | `typeindex` 为单指针薄封装，公开成员均为类内 inline 定义；2-TU 链接后成员函数地址/共享类型身份/值/哈希一致；无公开声明/链接/ODR 缺陷 |
| **P1** | **0** | 无旧编译器边界需修；B7 登记外部链接类型身份由宿主 ABI 决定，库委托一致 |
| **P2** | **1** | 新增 2-TU ODR 测试（A17/A18/B7），同步契约 §0/§1/§1.4/§7/§10 与本报告 |
| **B 类边界** | 新增 1 项 | B7：外部链接类型 `type_info*`/`type_index` 跨 TU 身份（详 §4） |
| **C/D 类** | 不变 | C2（`operator<<`、`before()` 不提供）、D2（默认构造不提供） |

## 1. 范围、口径与基线

- **依据**：`接口属性审查范围.md` §6（1.1.9 专章）、`docs/1.1.9计划书.md`、`docs/铁面测试规范.md` R1–R16、`tests/cxx14/README.md`、`docs/test-contract/typeindex.md`（1.1.8 基线 26 行）、`docs/验证/1.1.8/typeindex.md`。
- **基准**：GCC 6.4 `third_party/gcc-6.4/include/c++/6/typeindex:52-105` 为唯一实现基准；宿主 `std::type_info` 仅作 ABI/可观察语义对拍。
- **写域**：`include/cxx14/typeindex/**`、`tests/unit/typeindex/**`、`docs/test-contract/typeindex.md`、`docs/验证/1.1.9/typeindex.md`；本轮未改库头、未改 CMake、未碰其它模块。
- **基线状态**：`ver119/integration` 自 `main` `1df01f22`；T0/T1/less 基线提交 `966ce70c`；清空重建后 1.1.9 报告为 6/20，typeindex 的 1.1.9 测试与报告在清空中丢失，本轮重做。

## 2. 审计：声明 / 链接 / ODR

- **公开面**：`struct type_index` 持 `const std::type_info* _M_target`（private）；构造 `type_index(const std::type_info&)`；6 个比较成员 `operator==/!=/</<=/>/>=`；`hash_code()`；`name()`；`hash<type_index>` 特化与 `operator()`。全部成员类内定义（隐式 inline），无类外静态数据成员定义。
- **`static`**：公开头 0 个 static 数据成员/静态成员函数；无函数局部静态缓存；`hash_code()` 走 `_Hash_impl` 无状态哈希。
- **`extern`/链接**：无 `extern "C"`、无 `extern template`/显式实例化、无匿名命名空间；公开头不定义非 inline 强符号。
- **`friend`/重载**：无 friend；比较运算符均为成员函数，无隐藏友元重载；无 `using` 别名模板、无默认实参（构造无默认实参，D2 负向锁定）。
- **ODR 风险点**：类内 inline 成员函数跨 TU 应指向同一实体（A17/A18）；共享外部链接类型 `typeid` 应唯一（B7）；`hash_code()` 为单一 inline 实现（B2 边界，数值不承诺）；内部链接/函数局部类身份按宿主 ABI（B1，1.1.8 已覆盖）。
- **对照 GCC 6.4**：`type_index` 结构、成员顺序/签名、`hash<type_index>` 特化、`hash_code()` 委托口径一致；cxx14 额外将 `hash_code()` 统一为 `name()` FNV-1a 哈希（BUG-TYPEINDEX-002，1.1.8 已登记 B2），不改变 A 类语义。

## 3. P0 修复

无。P0 = 0；库文件 0 改动。`git diff --stat -- include/cxx14/typeindex` 为空。

## 4. P1 / B 类边界登记

- **P1 = 0**。
- **B7（新增）**：外部链接类型（ODR 唯一定义）的 `typeid(T)` 地址跨 TU 唯一、`type_index` 值/`name()`/`hash_code()` 一致；该身份由宿主 ABI 与 ODR 保证，库只委托 `std::type_info`。测试：`unit/typeindex/typeindex_odr_link_test.cpp:TEST(TypeIndexOdrLink, ExternalLinkageTypeInfoIsUniqueAcrossTUs)` 与 `ValuesAndHashesAreInterchangeableAcrossTUs`。
- **B1/B2 沿用**：内部链接/函数局部类跨 TU 身份由宿主 ABI 决定（B1，1.1.8 已测）；`hash_code()` 数值只测关系不测具体数值（B2）。
- **B3–B6 沿用**：`-fno-rtti` 边界、TLS 载体、标准属性零消费点、对齐/over-aligned 边界，均见契约 §1.4 与 `docs/验证/1.1.8/typeindex.md`。

## 5. P2 / 测试补充

- 新增 `tests/unit/typeindex/typeindex_odr_link_shared.hpp`：共享外部链接类型 `typeindex_odr_shared_type`、成员函数指针 typedef 与 7 个 TU2 查询函数。
- 新增 `tests/unit/typeindex/typeindex_odr_link_test.cpp`（主 TU，4 TEST / 8 个 `CONTRACT:` 标记 A4/A10/A12/A16/A17/A18/B7）：
  1. `MemberFunctionAddressesHaveSingleEntityAcrossTUs`（A17）：`&type_index::hash_code`、`&name`、`&operator==` 两 TU 相等；
  2. `HashFunctorMemberHasSingleEntityAcrossTUs`（A18）：`&hash<type_index>::operator()` 两 TU 相等，结果与 `hash_code()` 一致；
  3. `ExternalLinkageTypeInfoIsUniqueAcrossTUs`（B7）：共享类型 `type_info*` 唯一、`type_index` 相等、`name()`/`hash_code()` 一致；
  4. `ValuesAndHashesAreInterchangeableAcrossTUs`（A4/A10/A12/A16）：两 TU 构造的 `type_index` 可互换比较/排序/哈希/取 name。
- 新增 `tests/unit/typeindex/typeindex_odr_link_test_tu2.cpp`（辅助 TU，按 `<stem>_*.cpp` 自动链接，不改 CMake）。
- 契约同步：§0 计数（A18/B7/C2/D2=29、unit 6+3 TU/41 TEST、完成状态 1.1.9）、A17/A18/B7 行、§10 1.1.9 章节。
- 负向 8 条不变；C++14 对拍 4 TU / 15 TEST 不变。

## 6. 验证命令与结果（真实执行）

- 环境：本机 Linux x86_64；`g++` 15.2.0、`clang++` 22.1.2；gtest 静态库取自 `/home/wpx/桌面/tmp/cxx14-119-build-w118b-4/scratch/gtest_gcc` 与 `gtest_clang`（1.8.1，gtest 头用 `-isystem` 避免 pedantic 报错）。
- 严格档编译运行（两编译器，C++98 主交付档）：
  `g++/clang++ -std=c++98 -O2 -Wall -Wextra -Werror -pedantic-errors -Iinclude -Itests -isystem third_party/googletest/include tests/unit/typeindex/typeindex_odr_link_test.cpp tests/unit/typeindex/typeindex_odr_link_test_tu2.cpp <libgtest.a> <libgtest_main.a> -pthread`
  → **g++ 4/4 PASS、clang++ 4/4 PASS，0 告警**（2026-12-23 09:28–09:29）。
- 契约：`python3 tools/check_contract_refs.py --repo . --module typeindex` → **5 项 PASS，FAIL 0**（A/B 18 行、B 边界 7 行、101 标记/9 文件）。
- 纯度：`python3 tools/test_purity.py --repo . --module typeindex --gate` → **16 项 PASS，FAIL 0**（2026-12-23 09:30）。
- 负向：`python3 tools/run_negative_tests.py --repo . --module typeindex --cxx g++ --gate` → **8/8 PASS**；clang++ 同 → **8/8 PASS**（2026-12-23 09:30）。
- 未在本次单独运行：`ctest -R typeindex`、覆盖率门禁、license/platform/layer/includes 门禁——由 lead 在集成阶段统一复跑（见 §7）。

## 7. 跨模块登记与集成门禁

- 无跨模块改动；`typeindex` 不依赖其它模块实现，仅公开 `type_index`/`hash` 与宿主 `type_info`。
- 需 lead 最终统一复跑：`test_purity --module typeindex --gate`、`run_negative_tests --module typeindex`（g++/clang++）、`ctest -R typeindex`、`check_contract_refs`、`coverage_report --module typeindex --gate`、license/platform/layer/includes 门禁、`git diff --check`；结果回填本节或发布记录。
- 三机验证（centos6/win11/macos）在 1.1.9 发布前统一执行；本报告不声称已实机。

## 8. 未执行 / 边界声明

- 未在 GCC 4.4.7/Clang 3.4.2（centos6）、MSVC x64/x86（win11）、AppleClang/GCC14（macos）实机运行新增 2-TU TU；未跑 `-m32`、ASan/UBSan/TSan、覆盖率；未跑 C++14 标准模式下的 2-TU ODR（本测试为 C++98 主交付档，C++14 对拍由既有 4 TU 覆盖）。
- 未改 CMake；依赖既有 `<stem>_*.cpp` 自动链接约定；若 CMake 行为变化需回归。
- 链接期负向无法用编译期负向表达，故以 2-TU 正向测试覆盖（接口属性审查范围 §6.3）。
- 清空重建导致 1.1.9 历史执行证据丢失；本报告只记录本轮真实重跑结果，不引用丢失的旧证据。

## 9. 结论

typeindex 在 1.1.9 声明与链接审查中 **P0 = 0、P1 = 0、P2 = 1**；新增 2-TU ODR 测试锁定成员函数地址唯一、外部链接类型身份唯一与跨 TU 值/哈希一致；契约与报告已同步；库实现 0 改动；B7 边界已登记；待 lead 集成门禁与三机验证后随 1.1.9 发布。
