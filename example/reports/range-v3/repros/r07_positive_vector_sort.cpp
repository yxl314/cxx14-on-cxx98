// 正向探针（§8 末段「正向探针」）：cxx14::vector<int> + 迭代器 + cxx14::sort
// 在 -std=c++14 消费方方言下编译并运行；排序结果 123 即 OK。
// 复验（fbe61649，g++ 15.2 / clang++ 22.1）：PASS(OK)。
#include <cxx14/cxx14.hpp>
#include <cstdio>
int main() {
  cxx14::vector<int> v;
  v.push_back(3);
  v.push_back(1);
  v.push_back(2);
  cxx14::sort(v.begin(), v.end());
  int sum = 0;
  for (cxx14::vector<int>::iterator it = v.begin(); it != v.end(); ++it) sum = sum * 10 + *it;
  std::printf("sorted-sum=%d %s\n", sum, sum == 123 ? "OK" : "FAIL");
  return sum == 123 ? 0 : 1;
}
