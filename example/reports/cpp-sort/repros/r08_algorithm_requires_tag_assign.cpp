// B 类：cxx14 算法（如 3 参 move）内部按 tag 模型赋值元素：
// `*result = cxx14::move(*first)`，要求元素类型提供 `operator=(tag<T>)`。
// 宿主类型（std::string 等）无法扩展，因此这类路径需保留宿主 std 算法。
// 期望：编译失败。
#include <cxx14/cxx14.hpp>
#include <string>

int main()
{
    cxx14::vector<std::string> src, dst(3);
    src.push_back("a"); src.push_back("b"); src.push_back("c");
    cxx14::move(src.begin(), src.end(), dst.begin());   // 需要 string 的 tag 赋值
}
