// fuzz_cc.cpp —— 被测侧：cxx14 容器（C++98）
#include <cstdio>
#include <cstdlib>

#include <cxx14/container/container.hpp>

namespace C = cxx14;

#include "fuzz_common.inc"

int main(int argc, char** argv) {
  if (argc < 2) {
    fprintf(stderr, "usage: fuzz_cc ops.bin\n");
    return 2;
  }
  run_all_containers(argv[1]);
  return 0;
}
