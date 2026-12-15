#!/bin/bash
# 1.0.5 B-meta 边界独立复现探针（C++98 严格档）。
# 用法：在仓库根执行 bash docs/API分析/api-surface/b-actions/probes/run_boundary_probes.sh
# 或指定编译器：CXX=clang++ bash .../run_boundary_probes.sh
set -u
HERE=$(cd "$(dirname "$0")" && pwd)
ROOT=$(cd "$HERE/../../../../.." && pwd)
INC="$ROOT/include"
CXX=${CXX:-g++}
FLAGS="-std=c++98 -pedantic-errors -Wall -Wextra -Werror -I$INC"
echo "== 正例（编译期/运行期断言）"
for f in "$HERE"/p_*.cpp; do
  bin=$(mktemp /tmp/b-meta-probe.XXXXXX)
  if $CXX $FLAGS "$f" -o "$bin"; then
    echo "--- $(basename "$f")"
    "$bin"
  else
    echo "FAIL-COMPILE $(basename "$f")"
  fi
  rm -f "$bin"
done
echo "== 负例（必须编译失败）"
for f in "$HERE"/neg_*.cpp; do
  if $CXX $FLAGS -fsyntax-only "$f" >/dev/null 2>&1; then
    echo "UNEXPECTED-PASS $(basename "$f")"
  else
    echo "EXPECTED-FAIL $(basename "$f")"
  fi
done
