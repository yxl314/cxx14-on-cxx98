/* ===========================================================================
 * 编译期版本宏契约（v8.1 吸收项：参考项目 CXX14 的「编译期版本宏」）
 *
 * 契约（src/include/cxx14/version.hpp + docs/test-contract/cxx14.md）：
 *   * 伞头 <cxx14/cxx14.hpp> 包含 version.hpp，因此包含伞头即可在 #if 中
 *     使用 CXX14_VERSION_MAJOR / MINOR / PATCH / CXX14_VERSION /
 *     CXX14_VERSION_STRING / CXX14_VERSION_ATLEAST；
 *   * 三元组、编码整数、版本串三者一致（编码 == major*10000+minor*100+patch，
 *     版本串 == "major.minor.patch"）；
 *   * CXX14_VERSION_ATLEAST 为真/假两向可判定，编码在段边界单调；
 *   * 运行时函数 smart_ptr_module_version() 仍是独立口径（模块实现串）。
 * =========================================================================== */

#include <cxx14/cxx14.hpp>

#include <gtest/gtest.h>

#include <sstream>
#include <string>

// ---------------------------------------------------------------------------
// 编译期合同（不依赖运行期断言；任一条不成立则本 TU 编译失败）。
// ---------------------------------------------------------------------------
namespace
{

// 编码 == 三元组展开。
typedef char version_encode_matches_triplet
    [(CXX14_VERSION ==
      CXX14_VERSION_MAJOR * 10000 + CXX14_VERSION_MINOR * 100 +
          CXX14_VERSION_PATCH)
         ? 1
         : -1];

// ATLEAST 对自身三元组必为真、对更高版本必为假。
typedef char version_atleast_self
    [CXX14_VERSION_ATLEAST(CXX14_VERSION_MAJOR, CXX14_VERSION_MINOR,
                           CXX14_VERSION_PATCH)
         ? 1
         : -1];
typedef char version_atleast_higher_is_false
    [CXX14_VERSION_ATLEAST(CXX14_VERSION_MAJOR + 1, 0, 0) ? -1 : 1];

// 段边界单调：x.99.99 < (x+1).0.0。
typedef char version_encode_is_monotone
    [((CXX14_VERSION_ENCODE(0, 99, 99) < CXX14_VERSION_ENCODE(1, 0, 0)) &&
      (CXX14_VERSION_ENCODE(1, 99, 99) < CXX14_VERSION_ENCODE(2, 0, 0)) &&
      (CXX14_VERSION_ENCODE(7, 99, 99) < CXX14_VERSION_ENCODE(8, 0, 0)))
         ? 1
         : -1];

// #if 预处理期可用（下游条件编译的真实使用形态）。
enum
{
  k_preprocessor_atleast =
#if CXX14_VERSION_ATLEAST(8, 1, 0)
      1
#else
      0
#endif
};

enum
{
  k_preprocessor_version_ge =
#if CXX14_VERSION >= 80100
      1
#else
      0
#endif
};

} // namespace

TEST(VersionMacros, TripletIsAvailableViaUmbrellaHeader)
{
  EXPECT_TRUE(CXX14_VERSION_MAJOR >= 0);
  EXPECT_TRUE(CXX14_VERSION_MINOR >= 0);
  EXPECT_TRUE(CXX14_VERSION_PATCH >= 0);
}

TEST(VersionMacros, StringMatchesTripletExpansion)
{
  std::ostringstream __expected;
  __expected << CXX14_VERSION_MAJOR << '.' << CXX14_VERSION_MINOR << '.'
             << CXX14_VERSION_PATCH;
  EXPECT_EQ(__expected.str(), std::string(CXX14_VERSION_STRING));
}

TEST(VersionMacros, AtLeastIsUsableInPreprocessorDirective)
{
  EXPECT_EQ(1, (int)k_preprocessor_atleast);
  EXPECT_EQ(1, (int)k_preprocessor_version_ge);
  EXPECT_TRUE(CXX14_VERSION_ATLEAST(CXX14_VERSION_MAJOR, CXX14_VERSION_MINOR,
                                    CXX14_VERSION_PATCH));
  EXPECT_FALSE(CXX14_VERSION_ATLEAST(CXX14_VERSION_MAJOR + 1, 0, 0));
}

TEST(VersionMacros, RuntimeFunctionRemainsSeparateModuleString)
{
  const char *__v = cxx14::smart_ptr_module_version();
  ASSERT_TRUE(__v != 0);
  EXPECT_TRUE(std::string(__v).size() > 0);
}
