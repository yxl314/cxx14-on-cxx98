#!/bin/bash
# 矩阵 driver：<host 频道> 由外部传入
WT=/home/wpx/桌面/tmp/main-project/_wt/fix-code-functional
cd "$WT" || exit 1
CH="$1"
run(){ echo "--- $1"; ./_hunt/bin/local_matrix.sh "$@" 2>&1 | tail -2; }
rrun(){ echo "--- $1"; ./_hunt/bin/remote_matrix.sh "$@" 2>&1 | tail -2; }
case "$CH" in
local)
  run functional-local-gcc15-O2 gcc g++ "-O2 -Wall -Wextra -pedantic"
  run functional-local-gcc15-O3-32 gcc g++ "-O3 -m32 -Wall -Wextra -pedantic"
  run functional-local-clang22-O2 clang clang++ "-O2 -Wall -Wextra -pedantic"
  run functional-local-clang22-O3-32 clang clang++ "-O3 -m32 -Wall -Wextra -pedantic"
  run functional-local-gcc15-O1-asan gcc g++ "-O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer -Wall -Wextra -pedantic"
  run functional-local-gcc15-O3-Werror gcc g++ "-O3 -Werror -Wall -Wextra -pedantic"
  run functional-local-gcc11-O2 gcc-11 g++-11 "-O2 -Wall -Wextra -pedantic"
  ;;
ubuntu22)
  rrun ubuntu22 functional-ubuntu22-gcc11-O2 gcc g++ "-O2 -Wall -Wextra -pedantic"
  rrun ubuntu22 functional-ubuntu22-gcc11-O3-32 gcc g++ "-O3 -m32 -Wall -Wextra -pedantic"
  rrun ubuntu22 functional-ubuntu22-clang14-O2 clang clang++ "-O2 -Wall -Wextra -pedantic"
  rrun ubuntu22 functional-ubuntu22-clang14-O3 clang clang++ "-O3 -Wall -Wextra -pedantic"
  ;;
ubuntu16)
  rrun ubuntu16 functional-ubuntu16-gcc54-O2 gcc g++ "-O2 -Wall -Wextra -pedantic"
  rrun ubuntu16 functional-ubuntu16-gcc54-O3-32 gcc g++ "-O3 -m32 -Wall -Wextra -pedantic"
  rrun ubuntu16 functional-ubuntu16-clang38-O2 clang clang++ "-O2 -Wall -Wextra -pedantic"
  ;;
centos6)
  rrun centos6 functional-centos6-gcc447-O0 gcc g++ "-O0 -g -Wall -Wextra -pedantic"
  rrun centos6 functional-centos6-gcc447-O2 gcc g++ "-O2 -Wall -Wextra -pedantic"
  rrun centos6 functional-centos6-clang34-O2 clang clang++ "-O2 -Wall -Wextra -pedantic"
  ;;
macos)
  rrun macos functional-macos-clang-O2 clang clang++ "-O2 -Wall -Wextra -pedantic"
  rrun macos functional-macos-clang-O3 clang clang++ "-O3 -Wall -Wextra -pedantic"
  ;;
esac
echo "CHANNEL-$CH-DONE"
