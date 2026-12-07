// fuzz_ref.cpp —— 参考侧：宿主 std:: 容器（C++14）
#include <cstdio>
#include <cstdlib>
#include <deque>
#include <forward_list>
#include <list>
#include <map>
#include <queue>
#include <set>
#include <stack>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace C = std;

#include "fuzz_common.inc"

int main(int argc, char** argv) {
  if (argc < 2) {
    fprintf(stderr, "usage: fuzz_ref ops.bin\n");
    return 2;
  }
  run_all_containers(argv[1]);
  return 0;
}
