// ===========================================================================
// cxx14_on_cxx98 官方使用示例 —— 框架入口
//
// main.cpp **只做框架**：打印运行环境与分节标题、按固定顺序调用 5 个域的
// 入口函数。每个域的"演示什么 / 为什么 / 边界与坑"都写在对应的 .cpp 里，
// 这里不写任何 cxx14:: 用法，方便读者按域阅读。
//
// 编译口径（任选其一，均要求纯 C++98）：
//   * CMake 独立工程（兼容 CMake 2.8.12 起）：
//       cd example && mkdir -p build-example && cd build-example
//       cmake .. && cmake --build . -j && ./cxx14_example
//   * 直接编译（不依赖 CMake）：
//       g++ -std=c++98 -O2 -pthread -I src/include example/*.cpp
//           src/src/libs.cpp -o /tmp/cxx14_example && /tmp/cxx14_example
//
// 预期：各域演示正常运行、退出码 0，运行总耗时 < 2 秒，输出不含随机数/地址/
// 时间戳（两次运行输出完全一致）。
// ===========================================================================

#include "examples.hpp"

#include <cxx14/cxx14.hpp>

#include <cstdio>

namespace
{

// 分节标题：统一格式，便于读者在长输出里定位 5 个域。
void
section(const char *title)
{
  std::printf("\n==================================================================\n");
  std::printf("%s\n", title);
  std::printf("==================================================================\n");
}

} // namespace

int
main()
{
  std::printf("cxx14_on_cxx98 官方使用示例（%s）\n",
              cxx14::smart_ptr_module_version());
  std::printf("编译标准：纯 C++98（本程序只使用 C++98 语法与 cxx14:: 公开头）\n");
  std::printf("说明：示例打印可观察结果并注释边界；退出码 0 表示运行完成。\n");

  section("① STL：容器 / 迭代器 / 算法 / 支撑层");
  example_stl();

  section("② 智能指针：unique_ptr / shared_ptr / weak_ptr / <memory>");
  example_smart_ptr();

  section("③ 并发套件：thread / mutex / condition_variable / future / atomic / shared_timed_mutex");
  example_concurrency();

  section("④ 时间：<chrono> / <ratio>（含时间相关 <system_error>）");
  example_chrono();

  section("⑤ 类型萃取：A 类等价 + B 类有边界的构造/trivial/nothrow 族");
  example_type_traits();

  std::printf("\n==================================================================\n");
  std::printf("全部 5 个域示例运行完毕，退出码 0。\n");
  std::printf("==================================================================\n");
  return 0;
}
