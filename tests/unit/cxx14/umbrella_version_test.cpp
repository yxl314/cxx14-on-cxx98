// cxx14 伞头单元测试（五）：版本契约 + ext_shim 双重包含防护（F8）正向路径。
//
// 契约来源：docs/test-contract/cxx14.md 的 §1 A/B 行
//   #8 version.hpp：编译期版本宏 CXX14_VERSION_MAJOR/MINOR/PATCH、
//      CXX14_VERSION（编码）、CXX14_VERSION_STRING、CXX14_VERSION_ATLEAST 与
//      运行期 cxx14::smart_ptr_module_version() 三者不漂移（version.hpp 是单一
//      事实源，伞头包含它因此只 include 伞头即可用）；
//   #15 F8 ext_shim 双重包含防护：正常路径（不成对包含 detail 头）下伞头必须
//      可编译可用；#error 诊断本身只在误包含 detail 时触发，黑盒测试禁止 include
//      detail，故本 TU 锁定「伞头正常路径」。
//
// 纯 C++98、只用 gtest 断言、无平台/编译器/语言标准分支。

#include <gtest/gtest.h>

#include <cxx14/cxx14.hpp>
// 重复包含幂等（契约 #3 的包含面部分，也覆盖伞头 include guard）。
#include <cxx14/cxx14.hpp>

#include <cstring>
#include <sstream>
#include <string>

namespace
{

// 编译期合同（任一条不成立本 TU 编译失败）：
// 编码整数 == 三元组展开（major*10000 + minor*100 + patch）。
typedef char version_encode_matches_triplet
  [(CXX14_VERSION == CXX14_VERSION_MAJOR * 10000
                         + CXX14_VERSION_MINOR * 100
                         + CXX14_VERSION_PATCH)
       ? 1
       : -1];

// ATLEAST 对自身三元组必为真，对更高版本必为假。
typedef char version_at_least_self
  [CXX14_VERSION_ATLEAST(CXX14_VERSION_MAJOR, CXX14_VERSION_MINOR,
                         CXX14_VERSION_PATCH)
       ? 1
       : -1];
typedef char version_at_least_higher_is_false
  [CXX14_VERSION_ATLEAST(CXX14_VERSION_MAJOR + 1, 0, 0) ? -1 : 1];

// 段边界单调：x.99.99 < (x+1).0.0。
typedef char version_encode_is_monotone
  [((CXX14_VERSION_ENCODE(0, 99, 99) < CXX14_VERSION_ENCODE(1, 0, 0))
    && (CXX14_VERSION_ENCODE(1, 99, 99) < CXX14_VERSION_ENCODE(2, 0, 0))
    && (CXX14_VERSION_ENCODE(7, 99, 99) < CXX14_VERSION_ENCODE(8, 0, 0)))
       ? 1
       : -1];

} // namespace

// CONTRACT: cxx14:8 —— 编译期版本宏：三元组 / 编码 / 版本串 / ATLEAST 一致
TEST(UmbrellaVersion, CompileTimeVersionMacrosAreConsistent)
{
  // 版本串 == 三元组逐段展开（version.hpp 单一事实源，版本升级自动跟随）。
  std::ostringstream expected;
  expected << CXX14_VERSION_MAJOR << '.' << CXX14_VERSION_MINOR << '.'
           << CXX14_VERSION_PATCH;
  EXPECT_EQ(expected.str(), std::string(CXX14_VERSION_STRING));

  // 编码整数与三元组一致，且编码单调可比。
  EXPECT_EQ(CXX14_VERSION_MAJOR * 10000 + CXX14_VERSION_MINOR * 100
              + CXX14_VERSION_PATCH,
            CXX14_VERSION);
  EXPECT_TRUE(CXX14_VERSION_ATLEAST(CXX14_VERSION_MAJOR, CXX14_VERSION_MINOR,
                                    CXX14_VERSION_PATCH));
  EXPECT_FALSE(CXX14_VERSION_ATLEAST(CXX14_VERSION_MAJOR + 1, 0, 0));
  EXPECT_TRUE(CXX14_VERSION_ATLEAST(0, 0, 0));
}

// CONTRACT: cxx14:8 —— 运行期版本函数反映同一版本串（编译期/运行期不漂移）
TEST(UmbrellaVersion, RuntimeVersionFunctionReflectsCompileTimeVersion)
{
  const char *version = cxx14::smart_ptr_module_version();
  ASSERT_TRUE(version != 0);
  EXPECT_TRUE(std::strlen(version) > 0);
  // 运行期串必须嵌入编译期版本串（本头抽取出的发布版本）。
  EXPECT_TRUE(std::strstr(version, CXX14_VERSION_STRING) != 0);
  EXPECT_TRUE(std::strstr(version, "cxx14") != 0);
}

// CONTRACT: cxx14:15 —— F8 ext_shim 双重包含防护的正常路径：
// 伞头在未激活 detail shim 的情况下可编译、可重复包含、聚合导出可用
//（触发 #error 的误用路径需要 include detail，黑盒测试禁止，属负向/探针范畴）。
TEST(UmbrellaVersion, ExtShimGuardNormalPathIsUsable)
{
  EXPECT_TRUE((bool)(cxx14::is_same<cxx14::remove_const<const int>::type, int>::value));
  cxx14::pair<int, long> pair_value = cxx14::make_pair(1, 2L);
  EXPECT_EQ(1, pair_value.first);
  EXPECT_EQ(2L, pair_value.second);

  cxx14::vector<int> values;
  values.push_back(4);
  ASSERT_EQ(1u, values.size());
  EXPECT_EQ(4, values.front());
}
