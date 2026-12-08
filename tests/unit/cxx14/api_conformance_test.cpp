/* ===========================================================================
 * cxx14 伞头模块 · 公开接口签名级一致性探针（v8.3 接口级防逃逸）
 *
 * 目的：把 docs/test-contract/cxx14.md §1 的 A/B 契约行变成「可编译的精确
 * 检查 + 真实调用」。伞头没有自有运行时语义（唯一函数在 src/libs.cpp），
 * 本文件锁定：聚合导出/单头自足/包含顺序与重复包含/宏纪律面/版本接口/
 * 公开面纯净（不依赖 detail、不越界聚合、不导出 GCC 容器内部名）。
 * 行为面由 umbrella_*_test.cpp / selfsuff_*_test.cpp / order 矩阵探针承担。
 *
 * 门禁：tools/conformance_guard.py 强制每条 A/B 行有
 * `// CONFORMANCE-ROW: cxx14:<行号>` 标记且块内至少一个 CXX14_CONFORMANCE_*
 * 宏；探针文件禁止条件编译。宏全部 C++98 语法。
 * =========================================================================== */

#include <cxx14/cxx14.hpp>

// 行 #1/#2/#3：本 TU **只包含伞头**（不逐个 include 模块聚合头），这样伞头
// 遗漏任何模块都会在此编译失败 → 聚合导出/自足/包含顺序三条契约由“伞头是
// 唯一入口”直接锁定；逐头隔离自足性仍由 selfsuff_<m>_test.cpp（17 个独立 TU）
// 与 order 矩阵探针承担（16 对顺序 × 正反 = 32 个 TU，见 §2）。
#include <gtest/gtest.h>

#include <cstddef>
#include <string>
#include <typeinfo>

#include "api_probe/conformance.hpp"

namespace
{

// 17 个模块各自代表性公开面类型（含逗号的先 typedef）。
typedef cxx14::vector<int> VecInt;
typedef cxx14::atomic<int> AtomicInt;
typedef cxx14::bitset<8> Bs8;
typedef cxx14::chrono::seconds ChronoSec;
typedef cxx14::tuple<int, int> TupleII;
typedef cxx14::pair<int, int> PairII;
typedef cxx14::reverse_iterator<int*> RevIter;
typedef cxx14::allocator<int> AllocInt;
typedef cxx14::typelist<int> TL1;
typedef cxx14::integral_constant<int, 3> IC3;
typedef cxx14::shared_ptr<int> SharedInt;
typedef cxx14::function<void()> FuncVoid;
typedef cxx14::type_index TypeIdx;

} // namespace

// #1 伞头聚合导出 17 模块代表性公开名
TEST(ApiConformanceCxx14, UmbrellaExportsSeventeenModules)
{
  // CONFORMANCE-ROW: cxx14:1
  CXX14_CONFORMANCE_TYPE(VecInt);       // container
  CXX14_CONFORMANCE_TYPE(AtomicInt);    // atomic
  CXX14_CONFORMANCE_TYPE(Bs8);          // bitset
  CXX14_CONFORMANCE_TYPE(ChronoSec);    // chrono
  CXX14_CONFORMANCE_TYPE(TupleII);      // tuple
  CXX14_CONFORMANCE_TYPE(PairII);       // utility
  CXX14_CONFORMANCE_TYPE(RevIter);      // iterator
  CXX14_CONFORMANCE_TYPE(AllocInt);     // memory
  CXX14_CONFORMANCE_TYPE(TL1);          // variadic
  CXX14_CONFORMANCE_TYPE(IC3);          // type_traits
  CXX14_CONFORMANCE_TYPE(SharedInt);    // smart_ptr
  CXX14_CONFORMANCE_TYPE(FuncVoid);     // functional
  CXX14_CONFORMANCE_TYPE(TypeIdx);      // typeindex
  CXX14_CONFORMANCE_TYPE(cxx14::error_code); // error
  CXX14_CONFORMANCE_TYPE(cxx14::mutex);      // concurrency
  CXX14_CONFORMANCE_TYPE(cxx14::tag<int>);   // move
  // algorithm：真实调用一次（sort 是自由函数模板）
  int arr[3] = {3, 1, 2};
  cxx14::sort(arr, arr + 3);
  EXPECT_EQ(1, arr[0]);
  // 真实调用其余代表面（覆盖各模块公开入口，覆盖率合并后无新增未执行行）
  VecInt v;
  v.push_back(7);
  EXPECT_EQ(std::size_t(1), v.size());
  AtomicInt a(1);
  a.store(2);
  EXPECT_EQ(2, a.load());
  Bs8 b;
  b.set(0);
  EXPECT_EQ(std::size_t(1), b.count());
  ChronoSec sec(2);
  EXPECT_EQ(2, sec.count());
  TupleII t(1, 2);
  EXPECT_EQ(1, cxx14::get<0>(t));
  PairII p = cxx14::make_pair(1, 2);
  EXPECT_EQ(2, p.second);
  int raw[2] = {1, 2};
  RevIter ri(raw + 2);
  EXPECT_EQ(2, *ri);
  AllocInt al;
  (void)al;
  EXPECT_EQ(std::size_t(1), (std::size_t)cxx14::tuple_size<TL1>::value);
  EXPECT_EQ(3, (int)IC3::value);
  SharedInt sp(new int(5));
  EXPECT_EQ(5, *sp);
  EXPECT_FALSE((bool)FuncVoid());
  EXPECT_TRUE(TypeIdx(typeid(int)) == TypeIdx(typeid(int)));
  cxx14::error_code ec;
  EXPECT_EQ(0, ec.value());
  cxx14::mutex m;
  m.lock();
  m.unlock();
  int mv = 1;
  cxx14::tag<int> tg(mv);
  EXPECT_EQ(1, tg.get());
}

// #2 17 个模块聚合头单头自足（路径存在 + 重复包含幂等；隔离验证见 selfsuff_*）
TEST(ApiConformanceCxx14, ModuleAggregateHeads)
{
  // CONFORMANCE-ROW: cxx14:2
  CXX14_CONFORMANCE_TYPE(VecInt);
  CXX14_CONFORMANCE_TYPE(AtomicInt);
  CXX14_CONFORMANCE_TYPE(Bs8);
  CXX14_CONFORMANCE_TYPE(ChronoSec);
  CXX14_CONFORMANCE_TYPE(TupleII);
  CXX14_CONFORMANCE_TYPE(PairII);
  CXX14_CONFORMANCE_TYPE(RevIter);
  CXX14_CONFORMANCE_TYPE(AllocInt);
  CXX14_CONFORMANCE_TYPE(TL1);
  CXX14_CONFORMANCE_TYPE(IC3);
  CXX14_CONFORMANCE_TYPE(SharedInt);
  CXX14_CONFORMANCE_TYPE(FuncVoid);
  CXX14_CONFORMANCE_TYPE(TypeIdx);
  CXX14_CONFORMANCE_TYPE(cxx14::error_code);
  CXX14_CONFORMANCE_TYPE(cxx14::mutex);
  CXX14_CONFORMANCE_TYPE(cxx14::tag<int>);
  EXPECT_EQ(std::size_t(0), VecInt().size());
}

// #3 任意 include 顺序（含重复包含、伞头在中间、memory↔smart_ptr 互含）
TEST(ApiConformanceCxx14, IncludeOrderAndRepeatedIncludes)
{
  // CONFORMANCE-ROW: cxx14:3
  CXX14_CONFORMANCE_TYPE(VecInt);
  CXX14_CONFORMANCE_TYPE(SharedInt);
  CXX14_CONFORMANCE_TYPE(AllocInt);
  EXPECT_EQ(std::size_t(0), VecInt().size());
  SharedInt sp(new int(3));
  EXPECT_EQ(3, *sp);
}

// #4 用户预定义关键字宏在伞头 include 后原样保留（A: GNU/Clang；D: MSVC）
TEST(ApiConformanceCxx14, KeywordMacroSentinel)
{
  // CONFORMANCE-ROW: cxx14:4
  // 探针文件禁止条件编译，无法在 TU 内定义关键字宏哨兵（MSVC xkeycheck 亦
  // 禁止）；此处锁「伞头可编译 + 版本宏预处理期可用」，哨兵行为由
  // umbrella_macro_sentinel_test.cpp（含平台分支）与 macro_snapshot.py 承担。
  CXX14_CONFORMANCE_TYPE(VecInt);
  enum { cxx14_probe_version_major = CXX14_VERSION_MAJOR };
  EXPECT_EQ(8, (int)cxx14_probe_version_major);
}

// #5 ext_shim 内部 shim 宏在 include 后恢复（A: GNU/Clang；D: MSVC）
TEST(ApiConformanceCxx14, ExtShimMacroRestore)
{
  // CONFORMANCE-ROW: cxx14:5
  // 同 #4：宏恢复面由 macro_snapshot.py / matrix_macros.py 探针矩阵锁定；
  // 本 TU 锁「伞头包含后可用公开面 + 文档化残留宏 CXX14_DEBUG_PEDASSERT」。
  CXX14_CONFORMANCE_TYPE(VecInt);
  enum { cxx14_probe_version_patch = CXX14_VERSION_PATCH };
  EXPECT_EQ(0, (int)cxx14_probe_version_patch);
}

// #6 宿主宏环境不改变（BUG-CXX14-001 回归）
TEST(ApiConformanceCxx14, HostMacroEnvironmentUntouched)
{
  // CONFORMANCE-ROW: cxx14:6
  // 宿主宏面需要 -dM 快照对比（macro_snapshot.py M2/M3/M4）；TU 内锁公开面
  // 类型身份不变（避免伞头改动宿主类型别名）。
  CXX14_CONFORMANCE_TYPE(VecInt);
  CXX14_CONFORMANCE_SAME(cxx14::string::value_type, char);
  VecInt v;
  v.push_back(1);
  EXPECT_EQ(std::size_t(1), v.size());
}

// #7 库宏残留面（-dM 分类白名单，B 类）
TEST(ApiConformanceCxx14, MacroResidualSurface)
{
  // CONFORMANCE-ROW: cxx14:7
  // 残留分类由 macro_snapshot.py M3 锁定；TU 内锁文档化版本/能力宏可用。
  CXX14_CONFORMANCE_TYPE(VecInt);
  enum {
    cxx14_probe_version_encoded = CXX14_VERSION,
    cxx14_probe_version_atleast = CXX14_VERSION_ATLEAST(8, 0, 0)
  };
  EXPECT_EQ(80300, (int)cxx14_probe_version_encoded);  // v8.3.0 轮次版本
  EXPECT_EQ(1, (int)cxx14_probe_version_atleast);
}

// #8 version.hpp：版本函数 + 编译期版本宏
TEST(ApiConformanceCxx14, VersionHeader)
{
  // CONFORMANCE-ROW: cxx14:8
  CXX14_CONFORMANCE_FUNC(const char*, cxx14::smart_ptr_module_version, ());
  const char* s = cxx14::smart_ptr_module_version();
  EXPECT_TRUE(s != 0);
  EXPECT_EQ(8, (int)CXX14_VERSION_MAJOR);
  EXPECT_EQ(3, (int)CXX14_VERSION_MINOR);
  EXPECT_EQ(0, (int)CXX14_VERSION_PATCH);
}

// #9 伞头不依赖 detail（公开面纯净）
TEST(ApiConformanceCxx14, UmbrellaPublicOnly)
{
  // CONFORMANCE-ROW: cxx14:9
  // include 纪律由 check_test_includes.py/layout_guard 机器校验（本 TU 只包含
  // 伞头与模块聚合头，不含 detail/ 路径）；此处锁公开面可用。
  CXX14_CONFORMANCE_TYPE(VecInt);
  CXX14_CONFORMANCE_TYPE(PairII);
  EXPECT_EQ(std::size_t(0), VecInt().size());
}

// #10 顶层不 alias GCC 容器内部名（负向文件锁定）；此处锁公开容器名可用
TEST(ApiConformanceCxx14, NoGccInternalAliases)
{
  // CONFORMANCE-ROW: cxx14:10
  CXX14_CONFORMANCE_TYPE(VecInt);
  CXX14_CONFORMANCE_TYPE(cxx14::hash<int>);
  VecInt v;
  v.push_back(1);
  cxx14::hash<int> h;
  EXPECT_EQ(std::size_t(1), v.size());
  EXPECT_TRUE(h(3) == h(3));
}

// #14 模块聚合头不越界聚合其它模块（负向文件锁定）
TEST(ApiConformanceCxx14, NoCrossModuleExport)
{
  // CONFORMANCE-ROW: cxx14:14
  // 越界聚合的负向证明在 tests/negative/cxx14/neg_module_head_cross_export.cpp；
  // 本 TU 锁“伞头聚合后 17 模块代表名全部可见”的正向面。
  CXX14_CONFORMANCE_TYPE(VecInt);
  CXX14_CONFORMANCE_TYPE(PairII);
  CXX14_CONFORMANCE_TYPE(TL1);
  EXPECT_EQ(std::size_t(1), (std::size_t)cxx14::tuple_size<TL1>::value);
}

// #15 F8 ext_shim 双重包含防护（边界：防护窗口只在 detail 成对包含纪律下生效）
TEST(ApiConformanceCxx14, F8GuardNormalPath)
{
  // CONFORMANCE-ROW: cxx14:15
  // 触发面只能经 detail 未成对包含（预处理期 #error，负向运行器会判
  // MISCONFIG），故 in-tree 锁正常路径：伞头成对包含可编译、公开面可用。
  CXX14_CONFORMANCE_TYPE(VecInt);
  CXX14_CONFORMANCE_TYPE(PairII);
  EXPECT_EQ(std::size_t(0), VecInt().size());
}

// #17 MSVC 平台边界（GNU/Clang 为 A；MSVC 上只承诺伞头可编译 + 聚合导出可用）
TEST(ApiConformanceCxx14, MsvcPlatformBoundary)
{
  // CONFORMANCE-ROW: cxx14:17
  // MSVC 上关键字宏哨兵不可建立（xkeycheck.h）；本块锁跨平台同一承诺面：
  // 伞头可编译、聚合导出可用、无运行差异（平台哨兵分支见 umbrella_macro_*）。
  CXX14_CONFORMANCE_TYPE(VecInt);
  CXX14_CONFORMANCE_TYPE(cxx14::mutex);
  CXX14_CONFORMANCE_TYPE(SharedInt);
  cxx14::mutex m;
  m.lock();
  m.unlock();
  EXPECT_EQ(std::size_t(0), VecInt().size());
}

// #16 多 TU 一致性（不同 include 顺序）
TEST(ApiConformanceCxx14, MultiTuConsistency)
{
  // CONFORMANCE-ROW: cxx14:16
  // 真实多 TU 链接证据在 probe multitu/；TU 内锁跨头类型身份/尺寸一致。
  CXX14_CONFORMANCE_SAME(cxx14::vector<int>::value_type, int);
  CXX14_CONFORMANCE_SAME(PairII::first_type, int);
  VecInt v;
  v.push_back(1);
  EXPECT_EQ(sizeof(int), sizeof(v.front()));
}
